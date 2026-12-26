#include "apps/shell/tools_session.h"
#include "core/tools/activity.h"
#include "core/tools/sign_in_code.h"
#include "platform/windows/control_center/control_center_window.h"
#include "platform/windows/diagnostics/runtime_log.h"
#include "platform/windows/local_settings_file_store.h"
#include "platform/windows/text_util.h"
#include "platform/windows/tools/ai_limits_files.h"
#include "platform/windows/tools/color_picker.h"
#include "platform/windows/tools/notification_reader.h"
#include "platform/windows/tools/privacy_watch.h"
#include "platform/windows/tools/screenshot_store.h"
#include "platform/windows/tools/search_window.h"
#include "platform/windows/tools/switcher_window.h"
#include "platform/windows/tools/tool_keys.h"
#include "platform/windows/widget_ui/style.h"
#include "vendor/nlohmann/json.hpp"
#include <shellapi.h>
#include <algorithm>
#include <deque>
#include <filesystem>
#include <map>
#include <mutex>
#include <thread>
#include <utility>

namespace lume::shell {
using namespace platform::windows;
namespace {
namespace win = platform::windows::tools;
using lume::tools::Tool;
using lume::tools::ToolKey;
constexpr UINT Keys = WM_APP + 160, Arrived = WM_APP + 161;
constexpr UINT_PTR ClipboardTimer = 1, NoticeTimer = 2, LimitsTimer = 3, FirstCountdown = 100;
constexpr wchar_t Class[] = L"UyutToolsSession";
std::int64_t Now() { FILETIME t{}; GetSystemTimeAsFileTime(&t); return ((static_cast<std::int64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime) / 10000000 - 11644473600; }
bool PutText(HWND owner, const std::wstring& text, bool secret) {
    if (text.empty() || !OpenClipboard(owner)) return false;
    EmptyClipboard(); bool ok = false; const auto bytes = (text.size() + 1) * sizeof(wchar_t);
    if (const HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void* at = GlobalLock(data)) { std::memcpy(at, text.c_str(), bytes); GlobalUnlock(data); ok = SetClipboardData(CF_UNICODETEXT, data) != nullptr; }
        if (!ok) GlobalFree(data);
    }
    // A sign-in code has no business in any clipboard history, ours included.
    if (ok && secret) for (const auto* name : {L"ExcludeClipboardContentFromMonitorProcessing", L"CanIncludeInClipboardHistory", L"CanUploadToCloudClipboard"})
        if (const HGLOBAL no = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DWORD))) if (!SetClipboardData(RegisterClipboardFormatW(name), no)) GlobalFree(no);
    CloseClipboard(); return ok;
}
// The picture on the clipboard as it lies there: a PNG file or a DIB.
enum class Picture { Ready, Busy, None };
Picture ReadPicture(HWND owner, std::vector<unsigned char>& bytes, bool& png) {
    static const UINT pngFormat = RegisterClipboardFormatW(L"PNG");
    // Text and files come with pictures of themselves from some programs.
    if (IsClipboardFormatAvailable(CF_UNICODETEXT) || IsClipboardFormatAvailable(CF_HDROP)) return Picture::None;
    png = IsClipboardFormatAvailable(pngFormat) != FALSE;
    if (!png && !IsClipboardFormatAvailable(CF_DIB)) return Picture::None;
    if (!OpenClipboard(owner)) return Picture::Busy;
    if (const HANDLE data = GetClipboardData(png ? pngFormat : CF_DIB)) {
        const auto size = GlobalSize(data);
        if (size && size < 300u * 1024 * 1024) if (const auto* at = static_cast<const unsigned char*>(GlobalLock(data))) { bytes.assign(at, at + size); GlobalUnlock(data); }
    }
    CloseClipboard(); return bytes.empty() ? Picture::None : Picture::Ready;
}
std::uint64_t Hash(const std::vector<unsigned char>& bytes) {
    std::uint64_t value = 1469598103934665603ull;
    for (std::size_t i = 0, step = std::max<std::size_t>(1, bytes.size() / 65536); i < bytes.size(); i += step) value = (value ^ bytes[i]) * 1099511628211ull;
    return value ^ bytes.size();
}
std::wstring Spaced(const std::wstring& code) {
    return code.size() == 6 && std::all_of(code.begin(), code.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; }) ? code.substr(0, 3) + L" " + code.substr(3) : code;
}
bool OpenIt(const std::wstring& target, const wchar_t* verb = L"open", const std::wstring& arguments = {}) {
    SHELLEXECUTEINFOW info{sizeof(info)}; info.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_ASYNCOK; info.lpVerb = verb;
    info.lpFile = target.c_str(); info.lpParameters = arguments.empty() ? nullptr : arguments.c_str(); info.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&info) != FALSE;
}
}
struct ToolsSession::Impl {
    using Preferences = lume::tools::ToolsPreferences;
    // What the threads bring, taken over by the UI thread.
    struct Inbox {
        std::mutex mutex; std::deque<std::pair<std::wstring, std::wstring>> codes; std::deque<win::SavedShot> shots;
        std::optional<win::PrivacyUse> privacy; std::optional<std::vector<lume::tools::AiPlan>> plans;
    };
    struct Countdown { int seconds; std::wstring label; };
    struct Pending { IslandNotification notice; ULONGLONG until; bool alarm; };

    Impl(HINSTANCE module, ToolsSessionOptions value, Notify changed) : instance(module), options(std::move(value)), notify(std::move(changed)) {
        std::string text; LocalSettingsFileStore files;
        if (!options.path.empty() && files.ReadBounded(options.path, 64 * 1024, text)) prefs = lume::tools::DecodeTools(text);
        if (!UsedPath().empty() && files.ReadBounded(UsedPath(), 256 * 1024, text)) {
            const auto json = nlohmann::json::parse(text, nullptr, false);
            if (json.is_object()) for (const auto& [id, count] : json.items()) if (count.is_number_integer()) used[lume::text::Wide(id)] = std::clamp(count.get<int>(), 0, 100000);
        }
    }
    ~Impl() { notify = {}; Shutdown(); }
    std::string UsedPath() const { const auto dot = options.path.rfind(".json"); return dot == std::string::npos ? std::string{} : options.path.substr(0, dot) + "-used.json"; }
    std::filesystem::path Shots() const { return std::filesystem::path(options.data) / L"Screenshots"; }
    bool English() const { return options.english && options.english(); }
    std::wstring T(const wchar_t* ru, const wchar_t* en) const { return English() ? en : ru; }
    bool On(Tool tool) const { return running && !gameIdle && prefs.On(tool); }

    static LRESULT CALLBACK Procedure(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
        if (message == WM_NCCREATE) SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto* self = reinterpret_cast<Impl*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (self) switch (message) {
        case Keys: self->Key(static_cast<ToolKey>(w), static_cast<UINT>(l)); return 0;
        case Arrived: self->Drain(); return 0;
        case WM_CLIPBOARDUPDATE: self->clipboardTries = 0; self->LookAtClipboard(); return 0;
        case WM_TIMER: self->Tick(w); return 0;
        case WM_TIMECHANGE: self->ShowLimits(); return 0;
        default: break;
        }
        return DefWindowProcW(hwnd, message, w, l);
    }
    bool Restore() {
        if (running) return true;
        WNDCLASSEXW wc{sizeof(wc)}; wc.hInstance = instance; wc.lpfnWndProc = Procedure; wc.lpszClassName = Class;
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
        window = CreateWindowExW(0, Class, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instance, this);
        if (!window) return false;
        running = true;
        search = std::make_unique<win::SearchWindow>(instance, win::SearchPorts{[this] { return English(); }, [this] { return prefs.engine; },
            [this](const lume::tools::Found& found, bool other) { Choose(found, other); }});
        search->SetUsed(&used);
        switcher = std::make_unique<win::SwitcherWindow>(instance, [this] { return English(); }, [this] { if (keys) keys->Switching(false); });
        keys = std::make_unique<win::ToolKeys>(window, Keys);
        picker = std::make_unique<win::ColorPicker>(instance);
        Apply(); return true;
    }
    // Starts what is wanted and stops everything else.
    void Apply() {
        if (!window) return;
        keys->Want(On(Tool::Search), On(Tool::Switcher), On(Tool::Screenshots));
        if (!On(Tool::Search)) search->Close();
        if (!On(Tool::Switcher)) switcher->Close();
        if (On(Tool::Screenshots) != listening) {
            if (listening) RemoveClipboardFormatListener(window);
            listening = !listening && AddClipboardFormatListener(window);
        }
        if (On(Tool::Codes)) {
            if (!notes.Running()) notes.Start([this](win::WindowsNote note) {
                auto code = lume::tools::SignInCode(note.text); if (code.empty()) return;
                { std::lock_guard lock(inbox.mutex); inbox.codes.emplace_back(std::move(note.app), std::move(code)); }
                PostMessageW(window, Arrived, 0, 0);
            }, [this] { PostMessageW(window, Arrived, 1, 0); });
        } else notes.Stop();
        if (On(Tool::Privacy)) {
            if (!privacy.Running()) { privacyKnown = false; privacy.Start([this](win::PrivacyUse now) {
                { std::lock_guard lock(inbox.mutex); inbox.privacy = std::move(now); }
                PostMessageW(window, Arrived, 0, 0); }); }
        } else { privacy.Stop(); use = {}; }
        if (On(Tool::Limits)) {
            if (!limits.Running()) limits.Start([this, file = win::ClaudeLimitsFile(options.data)](HANDLE stop) {
                do {
                    auto read = win::ReadAiLimits(file);
                    { std::lock_guard lock(inbox.mutex); inbox.plans = std::move(read); }
                    PostMessageW(window, Arrived, 0, 0);
                } while (WaitForSingleObject(stop, 30000) == WAIT_TIMEOUT);
            });
        } else { limits.Stop(); plans.clear(); }
        ShowSignals();
        // These follow their switch even while a game runs: they only show when asked for.
        ControlCenterWindow::Extras extras; extras.mixer = running && prefs.On(Tool::Mixer); extras.power = running && prefs.On(Tool::PowerMode);
        if (running && prefs.On(Tool::ColorPicker)) extras.pickColor = [this] { PickColor(); };
        ControlCenterWindow::SetExtras(std::move(extras));
        if (options.dock) options.dock(running && prefs.On(Tool::DockDrag), running && prefs.On(Tool::DockTint));
    }
    void Shutdown() {
        if (!running && !window) return;
        running = false;
        if (keys) Apply();
        pending.clear(); countdowns.clear();
        if (shotThread.joinable()) shotThread.join();
        search.reset(); switcher.reset(); picker.reset(); keys.reset();
        if (window) { SetWindowLongPtrW(window, GWLP_USERDATA, 0); DestroyWindow(window); window = nullptr; }
    }
    bool Save() const {
        if (options.path.empty()) return true;
        LocalSettingsFileStore files; return files.Write(options.path + ".new", lume::tools::EncodeTools(prefs)) && files.Rename(options.path + ".new", options.path);
    }
    bool Change(const Preferences& next) {
        const auto before = std::exchange(prefs, next);
        if (!Save()) { prefs = before; error = "save"; return false; }
        error.clear(); Apply(); return true;
    }
    std::wstring State() const {
        auto on = nlohmann::json::object(); for (std::size_t i = 0; i < lume::tools::ToolCount; ++i) on[lume::tools::ToolNames[i]] = prefs.on[i];
        const auto claude = win::ClaudeLineState(); const auto access = notes.Access();
        const auto text = nlohmann::json{{"version", 1}, {"type", "tools-state"}, {"enabled", prefs.enabled}, {"running", running && prefs.enabled}, {"on", std::move(on)},
            {"engine", lume::tools::EngineName(prefs.engine)}, {"claude", claude == win::ClaudeLine::On ? "on" : claude == win::ClaudeLine::Off ? "off" : "missing"},
            {"notifications", access == win::NotesAccess::Denied ? "denied" : access == win::NotesAccess::Allowed ? "allowed" : "unknown"},
            {"screenTime", options.widgetOn && options.widgetOn(false)}, {"githubWidget", options.widgetOn && options.widgetOn(true)}, {"github", prefs.github},
            {"island", options.islandRunning && options.islandRunning()}, {"error", error}}.dump(-1, ' ', true);
        return std::wstring(text.begin(), text.end());
    }
    void Tell() { if (notify) notify(State()); }

    // --- the island ---------------------------------------------------------
    // The island may step aside for a moment (a full-screen picture, the
    // screenshot tool itself): try again for a while.
    void Say(IslandNotification notice, unsigned patience = 12000, bool alarm = false) {
        if (!alarm && (!options.islandRunning || !options.islandRunning())) return;
        if (options.notice && options.notice(notice)) return;
        pending.push_back({std::move(notice), GetTickCount64() + patience, alarm});
        SetTimer(window, NoticeTimer, 700, nullptr);
    }
    void SayPending() {
        for (auto at = pending.begin(); at != pending.end();) {
            if (options.notice && options.notice(at->notice)) { at = pending.erase(at); continue; }
            if (GetTickCount64() < at->until) { ++at; continue; }
            // A timer must be heard, with the island or without.
            if (at->alarm) try { std::thread([title = at->notice.title, body = at->notice.body] {
                MessageBoxW(nullptr, body.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND); }).detach(); } catch (...) {}
            at = pending.erase(at);
        }
        if (pending.empty()) KillTimer(window, NoticeTimer);
    }
    static IslandNotification Notice(std::string id, std::wstring title, std::wstring body, IslandGlyph glyph, unsigned ms) {
        IslandNotification notice{id, std::move(title), std::move(body), {}}; notice.coalesceKey = id.substr(0, 32); notice.glyph = glyph; notice.durationMs = ms; notice.answer = true;
        // Shown at once; what was there comes back after it. A ringing timer must not hide the screenshot just taken.
        notice.immediate = glyph != IslandGlyph::Limits; return notice;
    }
    void ShowSignals() {
        if (!options.signals) return;
        IslandSignals signals; signals.microphone = !use.microphone.empty(); signals.camera = !use.camera.empty();
        const auto now = Now();
        for (const auto& plan : plans) if (const auto* window_ = plan.Fullest(now)) signals.limits.push_back({plan.id == "claude" ? L"Claude" : lume::text::Wide(plan.name), static_cast<int>(window_->Used(now) + .5)});
        if (!signals.limits.empty()) signals.openLimits = [this] { LimitsDetail(); };
        options.signals(signals);
    }
    void Drain() {
        std::deque<std::pair<std::wstring, std::wstring>> codes; std::deque<win::SavedShot> shots; std::optional<win::PrivacyUse> privacyNow; std::optional<std::vector<lume::tools::AiPlan>> plansNow;
        { std::lock_guard lock(inbox.mutex); codes.swap(inbox.codes); shots.swap(inbox.shots); privacyNow.swap(inbox.privacy); plansNow.swap(inbox.plans); }
        if (!running) return;
        for (auto& [app, code] : codes) Code(app, code);
        for (auto& shot : shots) Shot(std::move(shot));
        if (privacyNow && On(Tool::Privacy)) Privacy(std::move(*privacyNow));
        if (plansNow && On(Tool::Limits)) Limits(std::move(*plansNow));
        if (const auto access = notes.Access(); access != shownAccess) { shownAccess = access; Tell(); }
    }
    void Code(const std::wstring& app, const std::wstring& code) {
        if (!On(Tool::Codes)) return;
        auto notice = Notice("tools-code", (app.empty() ? T(L"Код для входа", L"Sign-in code") : T(L"Код · ", L"Code · ") + app) + T(L" · нажмите, чтобы скопировать", L" · click to copy"), Spaced(code), IslandGlyph::Code, 20000);
        notice.activate = [this, code] {
            if (PutText(window, code, true)) Say(Notice("tools-copied", T(L"Готово, вставьте его: Ctrl + V", L"Done, paste it: Ctrl + V"), T(L"Код скопирован", L"Code copied"), IslandGlyph::Copied, 2500));
        };
        Say(std::move(notice));
    }
    void Privacy(win::PrivacyUse next) {
        const auto fresh = [](const std::vector<std::wstring>& now, const std::vector<std::wstring>& before) {
            for (const auto& name : now) if (std::find(before.begin(), before.end(), name) == before.end()) return name; return std::wstring{}; };
        const auto microphone = fresh(next.microphone, use.microphone), camera = fresh(next.camera, use.camera);
        const bool first = !std::exchange(privacyKnown, true);
        use = std::move(next); ShowSignals();
        if (first) return;   // What was on before we looked is shown, not announced.
        if (!camera.empty()) { auto notice = Notice("tools-privacy", use.microphone.empty() ? T(L"Камера включена", L"Camera is on") : T(L"Камера и микрофон включены", L"Camera and microphone are on"), camera, IslandGlyph::Camera, 3500); notice.tint = style::Current().camera; Say(std::move(notice), 3000); }
        else if (!microphone.empty()) { auto notice = Notice("tools-privacy", T(L"Микрофон включён", L"Microphone is on"), microphone, IslandGlyph::Microphone, 3500); notice.tint = style::Current().microphone; Say(std::move(notice), 3000); }
    }
    // --- limits ---------------------------------------------------------------
    std::wstring ResetText(std::int64_t at) const {
        const auto left = at - Now(); if (at <= 0) return {};
        if (left <= 0) return T(L"уже обновился", L"already reset");
        FILETIME file{}; const auto ticks = static_cast<ULONGLONG>(at + 11644473600) * 10000000; file.dwLowDateTime = static_cast<DWORD>(ticks); file.dwHighDateTime = static_cast<DWORD>(ticks >> 32);
        SYSTEMTIME utc{}, local{}; FileTimeToSystemTime(&file, &utc); SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local);
        wchar_t time[16]{}; swprintf(time, 16, L"%02d:%02d", local.wHour, local.wMinute);
        if (left < 20 * 3600) return T(L"обновится в ", L"resets at ") + time;
        lume::tools::QuickEvent when; when.day = {local.wYear, local.wMonth, local.wDay};
        SYSTEMTIME today{}; GetLocalTime(&today);
        return T(L"обновится ", L"resets ") + lume::tools::EventWhen(when, {today.wYear, today.wMonth, today.wDay}, English()) + T(L" в ", L" at ") + time;
    }
    void LimitsDetail() {
        if (plans.empty()) return;
        std::wstring text; const auto now = Now();
        for (const auto& plan : plans) {
            if (!text.empty()) text += L"\n\n";
            text += lume::text::Wide(plan.name);
            for (const auto& row : plan.windows) {
                const bool week = row.length >= 2 * 86400; const auto reset = ResetText(row.resetsAt);
                text += L"\n" + (week ? T(L"За неделю: ", L"This week: ") : T(L"За 5 часов: ", L"Last 5 hours: ")) + std::to_wstring(static_cast<int>(row.Used(now) + .5)) + L" %" + (reset.empty() ? L"" : L", " + reset);
                if (const auto out = row.RunsOut(now)) text += L"\n" + T(L"При таком темпе хватит на ", L"At this pace it lasts ") + lume::tools::DurationText(static_cast<int>(std::max<std::int64_t>(60, *out / 60 * 60)), English());
            }
        }
        auto notice = Notice("tools-limits", T(L"Лимиты ИИ", L"AI limits"), text, IslandGlyph::Limits, 30000); notice.tint = 0x5e5ce6; notice.open = true;
        if (options.notice) options.notice(notice);
    }
    void Limits(std::vector<lume::tools::AiPlan> next) {
        const auto now = Now();
        for (const auto& plan : next) {
            const auto* row = plan.Fullest(now); if (!row) continue;
            const double used_ = row->Used(now); const auto before = lastUsed.find(plan.id);
            if (before != lastUsed.end()) {
                const auto turn = lume::tools::LimitChange(before->second, used_); const auto name = lume::text::Wide(plan.name);
                if (turn == lume::tools::LimitTurn::NearlyOut) { auto n = Notice("tools-limits", T(L"Лимит почти закончился", L"The limit is nearly used up"), name + L": " + std::to_wstring(static_cast<int>(used_ + .5)) + L" %, " + ResetText(row->resetsAt), IslandGlyph::Limits, 9000); n.tint = style::Current().danger; Say(std::move(n), 60000); }
                if (turn == lume::tools::LimitTurn::Fresh) { auto n = Notice("tools-limits", T(L"Лимит обновился", L"The limit has reset"), name, IslandGlyph::Limits, 6000); n.tint = style::Current().good; Say(std::move(n), 60000); }
            }
            lastUsed[plan.id] = used_;
        }
        plans = std::move(next); ShowSignals();
    }
    void ShowLimits() { if (!plans.empty()) ShowSignals(); }
    // --- screenshots ----------------------------------------------------------
    void LookAtClipboard() {
        if (!On(Tool::Screenshots)) return;
        const auto sequence = GetClipboardSequenceNumber(); if (sequence && sequence == lastSequence) return;
        const unsigned since = keys->SinceScreenshotKeys();
        if (GetClipboardOwner() == window || !(win::FromScreenshotProgram() || since < 90)) { lastSequence = sequence; return; }
        std::vector<unsigned char> bytes; bool png = false;
        const auto got = ReadPicture(window, bytes, png);
        if (got == Picture::Busy) { if (++clipboardTries <= 20) SetTimer(window, ClipboardTimer, 90, nullptr); return; }
        lastSequence = sequence;
        if (got == Picture::None) return;
        // The Snipping Tool puts the same picture there more than once.
        const auto hash = Hash(bytes); if (hash == lastShot && GetTickCount64() - lastShotAt < 5000) return;
        lastShot = hash; lastShotAt = GetTickCount64();
        if (shotThread.joinable()) shotThread.join();
        shotThread = std::thread([this, bytes = std::move(bytes), png, folder = Shots()] {
            auto shot = win::SaveShot(bytes, png, folder);
            { std::lock_guard lock(inbox.mutex); inbox.shots.push_back(std::move(shot)); }
            PostMessageW(window, Arrived, 0, 0);
        });
    }
    void Shot(win::SavedShot shot) {
        if (shot.path.empty()) { diag::Log("tools", "screenshot-not-saved"); return; }
        if (options.stage) { options.stage(shot.path, stagedShot); stagedShot = shot.path; }
        auto notice = Notice("tools-shot", T(L"Снимок экрана · ", L"Screenshot · ") + std::to_wstring(shot.width) + L" × " + std::to_wstring(shot.height),
            T(L"Перетащите в чат", L"Drag it into a chat"), IslandGlyph::None, 12000);
        // A new picture is a new notice, so that the previous one is replaced.
        notice.id += "-" + std::to_string(++shotCount); notice.picture = shot.picture; notice.dragFile = shot.path;
        notice.activate = [path = shot.path] { OpenIt(path); };
        Say(std::move(notice), 6000);
    }
    // --- search, Alt+Tab --------------------------------------------------------
    void Key(ToolKey key, UINT code) {
        if (!running) return;
        const auto look = options.look ? options.look() : win::Look::Solid;
        switch (key) {
        case ToolKey::Search: if (On(Tool::Search)) { switcher->Close(); search->Show(look); } break;
        case ToolKey::Switch: case ToolKey::SwitchBack: if (On(Tool::Switcher)) { search->Close(); switcher->Step(look, key == ToolKey::SwitchBack); } break;
        case ToolKey::SwitchKey: switcher->Press(code); break;
        case ToolKey::SwitchDone: switcher->Accept(); break;
        default: break;
        }
    }
    void Count(const std::wstring& id) {
        ++used[id];
        // The rarest go first once the list gets long.
        while (used.size() > 300) used.erase(std::min_element(used.begin(), used.end(), [](const auto& a, const auto& b) { return a.second < b.second; }));
        if (UsedPath().empty()) return;
        auto json = nlohmann::json::object(); for (const auto& [key, count] : used) json[lume::text::Utf8(key)] = count;
        LocalSettingsFileStore files; if (files.Write(UsedPath() + ".new", json.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace))) files.Rename(UsedPath() + ".new", UsedPath());
    }
    void Choose(const lume::tools::Found& found, bool other) {
        using K = lume::tools::FoundKind;
        switch (found.kind) {
        case K::Copy: if (PutText(window, found.value, false)) Say(Notice("tools-copied", T(L"Скопировано", L"Copied"), found.value, IslandGlyph::Copied, 2500), 1500); break;
        case K::Timer: StartTimer(static_cast<int>(found.number), found.value); break;
        case K::Event: AddEvent(found.event); break;
        case K::App: {
            Count(found.value);
            if (found.value.rfind(L"steam:", 0) == 0) OpenIt(L"steam://rungameid/" + found.value.substr(6));
            else if (!OpenIt(L"shell:AppsFolder\\" + found.value, other ? L"runas" : L"open") && !other) diag::Log("tools", "search-open-failed code=" + std::to_string(GetLastError()));
            break;
        }
        case K::Window: win::BringForward(reinterpret_cast<HWND>(static_cast<std::uintptr_t>(found.number))); break;
        case K::File:
            Count(found.value);
            if (other) OpenIt(L"explorer.exe", L"open", L"/select,\"" + found.value + L"\""); else OpenIt(found.value);
            break;
        case K::Address: case K::Settings: OpenIt(found.value); break;
        case K::Command: Command(found.value); break;
        }
    }
    void Command(const std::wstring& id) {
        if (id == L"lock") LockWorkStation();
        else if (id == L"sleep") {
            if (const HMODULE module = LoadLibraryExW(L"powrprof.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
                const auto sleep = reinterpret_cast<BOOLEAN(WINAPI*)(BOOLEAN, BOOLEAN, BOOLEAN)>(reinterpret_cast<void*>(GetProcAddress(module, "SetSuspendState")));
                if (sleep) sleep(FALSE, FALSE, FALSE);
                FreeLibrary(module);
            }
        }
        // Without force: a program with unsaved work can still stop it.
        else if (id == L"restart") OpenIt(L"shutdown.exe", L"open", L"/r /t 0");
        else if (id == L"shutdown") OpenIt(L"shutdown.exe", L"open", L"/s /t 0");
        else if (id == L"signout") OpenIt(L"shutdown.exe", L"open", L"/l");
        else if (id == L"screenshot") OpenIt(L"ms-screenclip:");
        else if (id == L"tasks") OpenIt(L"taskmgr.exe");
        else if (id == L"color") PickColor();
        else if (id == L"settings" && options.openSettings) options.openSettings();
    }
    void PickColor() {
        if (!picker) return;
        picker->Start(English(), [this](std::optional<std::uint32_t> color) {
            if (!color || !running) return;
            wchar_t text[16]{}; swprintf(text, 16, L"#%06X", *color);
            if (!PutText(window, text, false)) return;
            auto notice = Notice("tools-color", T(L"Цвет скопирован", L"Colour copied"), text, IslandGlyph::Color, 4000); notice.tint = *color ? *color : 0x000001; Say(std::move(notice), 2000);
        });
    }
    void AddEvent(const lume::tools::QuickEvent& event) {
        const bool ok = options.addEvent && options.addEvent(event); SYSTEMTIME now{}; GetLocalTime(&now);
        auto notice = ok ? Notice("tools-event", T(L"Добавлено в календарь · ", L"Added to the calendar · ") + lume::tools::EventWhen(event, {now.wYear, now.wMonth, now.wDay}, English()), event.title, IslandGlyph::Calendar, 5000) :
            Notice("tools-event", T(L"Не удалось добавить", L"Could not add it"), event.title, IslandGlyph::Calendar, 5000);
        notice.tint = ok ? style::Current().good : style::Current().danger; notice.activate = options.openCalendar; Say(std::move(notice), 3000);
    }
    void StartTimer(int seconds, const std::wstring& label) {
        if (seconds <= 0 || countdowns.size() >= 32) return;
        UINT_PTR id = FirstCountdown; while (countdowns.count(id)) ++id;
        if (!SetTimer(window, id, static_cast<UINT>(seconds) * 1000u, nullptr)) return;
        countdowns[id] = {seconds, label};
        Say(Notice("tools-timer", T(L"Таймер пошёл", L"Timer started"), lume::tools::DurationText(seconds, English()) + (label.empty() ? L"" : L" · " + label), IslandGlyph::Timer, 3000), 2000);
    }
    void Tick(UINT_PTR id) {
        if (id == ClipboardTimer) { KillTimer(window, id); LookAtClipboard(); }
        else if (id == NoticeTimer) SayPending();
        else if (const auto at = countdowns.find(id); at != countdowns.end()) {
            KillTimer(window, id); const auto done = at->second; countdowns.erase(at);
            MessageBeep(MB_ICONASTERISK);
            auto notice = Notice("tools-timer-" + std::to_string(id), T(L"Время вышло", L"Time is up"), done.label.empty() ? T(L"Таймер на ", L"Timer for ") + lume::tools::DurationText(done.seconds, English()) : done.label, IslandGlyph::Timer, 60000);
            notice.activate = [] {};   // A click is enough to say it was seen.
            Say(std::move(notice), 5000, true);
        }
    }
    std::optional<std::wstring> HandleMessage(std::wstring_view raw) {
        if (raw.size() > 1024 || raw.find(L"\"tools\"") == std::wstring_view::npos) return {};
        const auto json = nlohmann::json::parse(raw, nullptr, false);
        if (!json.is_object() || json.value("scope", nlohmann::json{}) != "tools" || json.value("version", nlohmann::json{}) != 1) return {};
        const auto text = [&](const char* key) { const auto at = json.find(key); return at != json.end() && at->is_string() ? at->get<std::string>() : std::string{}; };
        const auto action = text("action"), key = text("key"); const auto value = json.find("value");
        if (action == "set" && value != json.end()) {
            auto next = prefs;
            if (key == "github" && value->is_string()) {
                const auto name = value->get<std::string>(); if (!name.empty() && !lume::tools::ValidGitHubName(name)) { error = "github"; return State(); }
                next.github = name; if (Change(next) && options.githubChanged) options.githubChanged(); return State();
            }
            if ((key == "screenTime" || key == "githubWidget") && value->is_boolean()) { if (options.setWidget) options.setWidget(key == "githubWidget", value->get<bool>()); return State(); }
            if (key == "engine" && value->is_string()) { if (!lume::tools::ParseEngine(value->get<std::string>(), next.engine)) return State(); }
            else if (value->is_boolean()) { for (std::size_t i = 0; i < lume::tools::ToolCount; ++i) if (key == lume::tools::ToolNames[i]) next.on[i] = value->get<bool>(); }
            Change(next);
        } else if (action == "claude" && value != json.end() && value->is_boolean()) {
            std::wstring program(32768, L'\0'); program.resize(GetModuleFileNameW(nullptr, program.data(), static_cast<DWORD>(program.size())));
            error = (*value ? win::ConnectClaudeLine(program, options.data) : win::DisconnectClaudeLine(options.data)) ? "" : "claude";
        } else if (action == "search") { if (On(Tool::Search)) search->Show(options.look ? options.look() : win::Look::Solid); }
        else if (action == "shots") { std::error_code ec; std::filesystem::create_directories(Shots(), ec); OpenIt(Shots().wstring()); }
        else if (action == "notifications") OpenIt(L"ms-settings:privacy-notifications");
        return State();
    }
    HINSTANCE instance; ToolsSessionOptions options; Notify notify; Preferences prefs; HWND window = nullptr;
    bool running = false, gameIdle = false, listening = false, privacyKnown = false; std::string error;
    Inbox inbox; win::NotificationReader notes; win::PrivacyWatch privacy; win::Watcher limits;
    win::NotesAccess shownAccess = win::NotesAccess::Unknown; win::PrivacyUse use;
    std::vector<lume::tools::AiPlan> plans; std::map<std::string, double> lastUsed;
    std::unique_ptr<win::ToolKeys> keys; std::unique_ptr<win::SearchWindow> search; std::unique_ptr<win::SwitcherWindow> switcher; std::unique_ptr<win::ColorPicker> picker;
    std::map<std::wstring, int> used; std::deque<Pending> pending; std::map<UINT_PTR, Countdown> countdowns;
    std::thread shotThread; DWORD lastSequence = 0; int clipboardTries = 0, shotCount = 0; std::uint64_t lastShot = 0; ULONGLONG lastShotAt = 0; std::wstring stagedShot;
};
ToolsSession::ToolsSession(HINSTANCE instance, ToolsSessionOptions options, Notify notify) : impl_(std::make_unique<Impl>(instance, std::move(options), std::move(notify))) {}
ToolsSession::~ToolsSession() = default;
bool ToolsSession::Restore() { return impl_->Restore(); }
std::optional<std::wstring> ToolsSession::HandlePage(ui::PageCommand command) {
    if (command != ui::PageCommand::ToolsEnable && command != ui::PageCommand::ToolsDisable) return {};
    auto next = impl_->prefs; next.enabled = command == ui::PageCommand::ToolsEnable; impl_->Change(next); return impl_->State();
}
std::optional<std::wstring> ToolsSession::HandleMessage(std::wstring_view json) { return impl_->HandleMessage(json); }
std::wstring ToolsSession::State() const { return impl_->State(); }
const lume::tools::ToolsPreferences& ToolsSession::Snapshot() const { return impl_->prefs; }
void ToolsSession::SetGameIdle(bool idle) { if (impl_->gameIdle != idle) { impl_->gameIdle = idle; impl_->Apply(); } }
void ToolsSession::IslandChanged() { impl_->ShowSignals(); impl_->Tell(); }
void ToolsSession::Shutdown() { impl_->Shutdown(); }
HWND ToolsSession::SearchHandle() const { return impl_->search && impl_->search->IsOpen() ? impl_->search->Handle() : nullptr; }
}
