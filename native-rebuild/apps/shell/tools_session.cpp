#include "apps/shell/tools_session.h"
#include "core/tools/activity.h"
#include "core/tools/phrases.h"
#include "core/tools/sign_in_code.h"
#include "core/ui/wallpaper_page_protocol.h"
#include "platform/windows/control_center/control_center_window.h"
#include "platform/windows/diagnostics/runtime_log.h"
#include "platform/windows/local_settings_file_store.h"
#include "platform/windows/text_util.h"
#include "platform/windows/tools/agent_files.h"
#include "platform/windows/tools/ai_limits_files.h"
#include "platform/windows/tools/color_picker.h"
#include "platform/windows/tools/microphones.h"
#include "platform/windows/tools/notification_reader.h"
#include "platform/windows/tools/privacy_watch.h"
#include "platform/windows/tools/screen_text.h"
#include "platform/windows/tools/screenshot_store.h"
#include "platform/windows/tools/search_window.h"
#include "platform/windows/tools/switcher_window.h"
#include "platform/windows/tools/tool_keys.h"
#include "platform/windows/tools/workspace_windows.h"
#include "platform/windows/widget_ui/style.h"
#include "vendor/nlohmann/json.hpp"
#include <shellapi.h>
#include <algorithm>
#include <deque>
#include <filesystem>
#include <map>
#include <mutex>
#include <thread>
#include <tuple>
#include <utility>

namespace lume::shell {
using namespace platform::windows;
namespace {
namespace win = platform::windows::tools;
using lume::tools::Tool;
using lume::tools::ToolKey;
constexpr UINT Keys = WM_APP + 160, Arrived = WM_APP + 161;
constexpr UINT_PTR ClipboardTimer = 1, NoticeTimer = 2, MinuteTimer = 3, FirstCountdown = 100;
constexpr int MicHotKey = 1, TextHotKey = 2;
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
        std::deque<win::AgentWatch::News> agents; std::optional<std::optional<std::wstring>> read; std::optional<int> missing;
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
        if (!options.path.empty()) {
            if (files.ReadBounded(Beside("phrases"), 2 * 1024 * 1024, text)) phrases = lume::tools::DecodePhrases(text);
            if (files.ReadBounded(Beside("workspaces"), 1024 * 1024, text)) workspaces = lume::tools::DecodeWorkspaces(text);
        }
    }
    ~Impl() { notify = {}; Shutdown(); }
    std::string Beside(const char* name) const { const auto dot = options.path.rfind(".json"); return dot == std::string::npos ? std::string{} : options.path.substr(0, dot) + "-" + name + ".json"; }
    std::string UsedPath() const { return Beside("used"); }
    bool Write(const char* name, const std::string& text) const {
        const auto path = Beside(name); if (path.empty()) return true;
        LocalSettingsFileStore files; return files.Write(path + ".new", text) && files.Rename(path + ".new", path);
    }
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
        case WM_HOTKEY: if (w == MicHotKey) self->ToggleMicrophone(); else if (w == TextHotKey) self->PickText(); return 0;
        case WM_TIMECHANGE: self->ShowLimits(); self->Clock(); return 0;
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
        picker = std::make_unique<win::ColorPicker>(instance); region = std::make_unique<win::RegionPicker>(instance);
        // The program ended while the microphone was off: nobody else would turn it on again.
        { std::string text; LocalSettingsFileStore files; if (files.ReadBounded(MutedFile(), 16384, text) && !text.empty()) { win::UnmuteMicrophones(Lines(text)); SaveMuted(); } }
        SetTimer(window, MinuteTimer, 20000, nullptr);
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
        if (On(Tool::Agents)) {
            if (!agents.Running()) agents.Start(options.data, [this](win::AgentWatch::News news) {
                { std::lock_guard lock(inbox.mutex); inbox.agents.push_back(std::move(news)); }
                PostMessageW(window, Arrived, 0, 0); });
        } else { agents.Stop(); board.Clear(); }
        {
            std::vector<std::wstring> list; if (On(Tool::Phrases)) for (const auto& phrase : phrases) list.push_back(phrase.key);
            keys->Phrases(std::move(list));
        }
        std::vector<lume::tools::SearchSet> sets; if (On(Tool::Workspaces)) for (const auto& set : workspaces) sets.push_back({lume::text::Wide(set.id), lume::text::Wide(set.name)});
        search->SetTools(std::move(sets), prefs.On(Tool::MicKey), prefs.On(Tool::ScreenText));
        HotKeys(); if (micOff && !(running && prefs.On(Tool::MicKey))) Microphone(false);
        Clock();
        ShowSignals();
        // These follow their switch even while a game runs: they only show when asked for.
        ControlCenterWindow::Extras extras; extras.mixer = running && prefs.On(Tool::Mixer); extras.power = running && prefs.On(Tool::PowerMode);
        if (running && prefs.On(Tool::ColorPicker)) extras.pickColor = [this] { PickColor(); };
        ControlCenterWindow::SetExtras(std::move(extras));
        if (options.dock) options.dock(running && prefs.On(Tool::DockDrag), running && prefs.On(Tool::DockTint));
    }
    void Shutdown() {
        if (!running && !window) return;
        if (micOff) Microphone(false);
        running = false;
        if (keys) Apply();
        pending.clear(); countdowns.clear();
        if (shotThread.joinable()) shotThread.join();
        if (textThread.joinable()) textThread.join();
        opener.Stop(); region.reset();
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
    // --- the microphone ---------------------------------------------------------
    std::string MutedFile() const { return lume::text::Utf8((std::filesystem::path(options.data) / L"muted.txt").wstring()); }
    static std::vector<std::wstring> Lines(const std::string& text) {
        std::vector<std::wstring> out; for (std::size_t from = 0; from < text.size();) { const auto end = std::min(text.find('\n', from), text.size()); if (end > from) out.push_back(lume::text::Wide(text.substr(from, end - from))); from = end + 1; } return out;
    }
    void SaveMuted() const {
        std::string text; if (micOff) for (const auto& id : mutedIds) text += lume::text::Utf8(id) + "\n";
        std::error_code ec; std::filesystem::create_directories(options.data, ec); LocalSettingsFileStore files; files.Write(MutedFile(), text);
    }
    void Microphone(bool off) {
        if (off) mutedIds = win::MuteMicrophones(); else win::UnmuteMicrophones(std::exchange(mutedIds, {}));
        micOff = off; SaveMuted(); ShowSignals();
    }
    void ToggleMicrophone() {
        if (!running || !prefs.On(Tool::MicKey)) return;
        const auto muted = win::MicrophonesMuted();
        if (!muted) { Say(Notice("tools-mic", T(L"Микрофон не найден", L"No microphone"), T(L"Подключите его и нажмите ещё раз", L"Connect one and press again"), IslandGlyph::Microphone, 3000), 1500); return; }
        Microphone(!*muted);
        // Louder than the picture: a call goes on in another window.
        MessageBeep(micOff ? MB_ICONHAND : MB_OK);
        auto notice = micOff ? Notice("tools-mic", T(L"Вас никто не слышит", L"Nobody hears you"), T(L"Микрофон выключен", L"Microphone is off"), IslandGlyph::MicrophoneOff, 2500) :
            Notice("tools-mic", T(L"Вас снова слышно", L"You can be heard again"), T(L"Микрофон включён", L"Microphone is on"), IslandGlyph::Microphone, 2500);
        notice.tint = micOff ? style::Current().danger : style::Current().good; Say(std::move(notice), 1500);
    }
    void HotKeys() {
        const bool mic = running && prefs.On(Tool::MicKey), text = running && !gameIdle && prefs.On(Tool::ScreenText);
        const int wanted = mic ? static_cast<int>(prefs.micKey) : -1;
        if (wanted != micRegistered || (mic && micTaken)) {
            UnregisterHotKey(window, MicHotKey); micRegistered = wanted;
            const UINT mod = prefs.micKey == lume::tools::MicKeyChoice::CtrlAltM ? MOD_CONTROL | MOD_ALT : 0, key = prefs.micKey == lume::tools::MicKeyChoice::CtrlAltM ? 'M' : prefs.micKey == lume::tools::MicKeyChoice::Pause ? VK_PAUSE : VK_SCROLL;
            micTaken = mic && !RegisterHotKey(window, MicHotKey, mod | MOD_NOREPEAT, key);
        }
        if (text != textRegistered || (text && textTaken)) {
            UnregisterHotKey(window, TextHotKey); textRegistered = text;
            textTaken = text && !RegisterHotKey(window, TextHotKey, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'T');
        }
    }
    // --- text from the screen -----------------------------------------------------
    void PickText() {
        if (!running || !prefs.On(Tool::ScreenText) || !region || region->Active() || reading) return;
        search->Close(); switcher->Close();
        region->Start(T(L"Выделите текст мышью. Esc: отмена", L"Drag over the text. Esc cancels"), [this](capture::Image image) {
            if (textThread.joinable()) textThread.join();
            reading = true;
            textThread = std::thread([this, image = std::move(image)] {
                auto text = win::ReadPicture(image);
                { std::lock_guard lock(inbox.mutex); inbox.read = std::move(text); }
                PostMessageW(window, Arrived, 0, 0);
            });
        });
    }
    void TextRead(std::optional<std::wstring> text) {
        reading = false;
        if (!text) {
            auto notice = Notice("tools-text", T(L"Нажмите, чтобы добавить язык", L"Click to add a language"), T(L"В Windows нет распознавания текста", L"Windows has no text recognition"), IslandGlyph::Text, 8000);
            notice.activate = [] { OpenIt(L"ms-settings:regionlanguage"); }; Say(std::move(notice), 3000); return;
        }
        if (text->empty()) { Say(Notice("tools-text", T(L"Попробуйте выделить чуть больше", L"Try a slightly larger area"), T(L"Текст не найден", L"No text found"), IslandGlyph::Text, 3000), 2000); return; }
        if (!PutText(window, *text, false)) return;
        auto line = text->substr(0, text->find(L'\r')); auto notice = Notice("tools-text", T(L"Текст скопирован", L"Text copied"), line, IslandGlyph::Text, 4000); notice.tint = style::Current().good; Say(std::move(notice), 2000);
    }
    // --- phrases --------------------------------------------------------------------
    void TypePhrase(std::size_t index) {
        if (index >= phrases.size() || !On(Tool::Phrases)) return;
        SYSTEMTIME now{}; GetLocalTime(&now); const auto text = lume::tools::FillPhrase(phrases[index].text, now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute);
        std::vector<INPUT> input; const auto press = [&](WORD key, WORD scan, DWORD flags) {
            for (const DWORD up : {0ul, static_cast<unsigned long>(KEYEVENTF_KEYUP)}) { INPUT one{}; one.type = INPUT_KEYBOARD; one.ki.wVk = key; one.ki.wScan = scan; one.ki.dwFlags = flags | up; one.ki.dwExtraInfo = win::ToolKeys::Ours; input.push_back(one); } };
        // The last letter never arrived, so there is one less to take back.
        for (std::size_t i = 1; i < phrases[index].key.size(); ++i) press(VK_BACK, 0, 0);
        for (const wchar_t c : text) {
            if (c == L'\r') continue;
            if (c != L'\n') { press(0, c, KEYEVENTF_UNICODE); continue; }
            // Shift+Enter: in a chat a plain Enter would send the first line.
            INPUT shift{}; shift.type = INPUT_KEYBOARD; shift.ki.wVk = VK_SHIFT; shift.ki.dwExtraInfo = win::ToolKeys::Ours; input.push_back(shift); press(VK_RETURN, 0, 0); shift.ki.dwFlags = KEYEVENTF_KEYUP; input.push_back(shift);
        }
        for (std::size_t from = 0; from < input.size(); from += 200) SendInput(static_cast<UINT>(std::min<std::size_t>(200, input.size() - from)), input.data() + from, sizeof(INPUT));
    }
    // --- workspaces -------------------------------------------------------------------
    void OpenWorkspace(const std::string& id) {
        const auto at = std::find_if(workspaces.begin(), workspaces.end(), [&](const auto& set) { return set.id == id; }); if (at == workspaces.end() || !On(Tool::Workspaces)) return;
        if (!at->wallpaper.empty() && options.setWallpaper) options.setWallpaper(at->wallpaper);
        Say(Notice("tools-set", T(L"Открываем программы", L"Opening the apps"), lume::text::Wide(at->name), IslandGlyph::Workspace, 3000), 1500);
        opener.Open(*at, [this](int missing) { { std::lock_guard lock(inbox.mutex); inbox.missing = missing; } PostMessageW(window, Arrived, 0, 0); });
    }
    // --- wallpapers by the clock ----------------------------------------------------------
    void Clock() {
        if (!On(Tool::WallpaperClock) || (prefs.clock.day.empty() && prefs.clock.night.empty())) return;
        SYSTEMTIME now{}; GetLocalTime(&now);
        const auto slot = lume::tools::SlotAt(prefs.clock, calendar::DaysSinceUnixEpoch({now.wYear, now.wMonth, now.wDay}), now.wHour * 60 + now.wMinute);
        if (slot.number == prefs.clockSlot) return;
        prefs.clockSlot = slot.number; Save();
        const auto& id = slot.night ? prefs.clock.night : prefs.clock.day; if (!id.empty() && options.setWallpaper) options.setWallpaper(id);
    }
    // --- Claude Code and Codex -----------------------------------------------------------
    void Agents(win::AgentWatch::News news) {
        for (const auto& event : news.touched) board.Touched(event.agent, event.session, event.at);
        for (auto& event : news.events) {
            const auto told = board.Take(std::move(event), news.first); if (!told) continue;
            const HWND place = win::AgentWindow(*told); if (place && GetForegroundWindow() == place) continue;   // They are looking at it.
            const auto name = std::wstring(told->agent == "codex" ? L"Codex" : L"Claude"), folder = lume::text::Wide(told->folder), text = lume::text::Wide(told->text);
            const bool asks = told->state == lume::tools::AgentState::Waiting;
            auto notice = Notice("tools-agent-" + told->agent, name + (asks ? T(L" ждёт ответа", L" is waiting for you") : T(L" закончил", L" has finished")) + (folder.empty() ? L"" : L" · " + folder),
                !text.empty() ? text : asks ? T(L"Нажмите, чтобы ответить", L"Click to answer") : T(L"Нажмите, чтобы посмотреть", L"Click to see"), asks ? IslandGlyph::Question : IslandGlyph::Agent, asks ? 20000 : 9000);
            notice.tint = asks ? style::Current().focus : style::Current().good;
            notice.activate = [event = *told] { if (const HWND window_ = win::AgentWindow(event)) win::BringForward(window_); };
            Say(std::move(notice), asks ? 600000 : 60000);
        }
        ShowSignals();
    }
    std::pair<std::wstring, std::uint32_t> AgentWord(lume::tools::AgentState state) const {
        const auto& s = style::Current(); using S = lume::tools::AgentState;
        return state == S::Waiting ? std::pair{T(L"ждёт", L"asks"), s.focus} : state == S::Working ? std::pair{T(L"занят", L"busy"), s.warning} : std::pair{T(L"готов", L"done"), s.good};
    }
    std::wstring State() const {
        auto on = nlohmann::json::object(); for (std::size_t i = 0; i < lume::tools::ToolCount; ++i) on[lume::tools::ToolNames[i]] = prefs.on[i];
        const auto claude = win::ClaudeLineState(); const auto access = notes.Access(); const auto codex = win::CodexHooksState();
        auto said = nlohmann::json::array(); for (const auto& phrase : phrases) said.push_back({{"key", lume::text::Utf8(phrase.key)}, {"text", lume::text::Utf8(phrase.text)}});
        auto sets = nlohmann::json::array(); for (const auto& set : workspaces) {
            auto names = nlohmann::json::array(); for (const auto& w : set.windows) names.push_back(w.name);
            sets.push_back({{"id", set.id}, {"name", set.name}, {"closeOthers", set.closeOthers}, {"wallpaper", set.wallpaper}, {"programs", std::move(names)}});
        }
        const auto text = nlohmann::json{{"version", 1}, {"type", "tools-state"}, {"enabled", prefs.enabled}, {"running", running && prefs.enabled}, {"on", std::move(on)},
            {"engine", lume::tools::EngineName(prefs.engine)}, {"claude", claude == win::ClaudeLine::On ? "on" : claude == win::ClaudeLine::Off ? "off" : "missing"},
            {"codex", codex == win::CodexHooks::On ? "on" : codex == win::CodexHooks::Off ? "off" : "missing"},
            {"micKeyChoice", lume::tools::MicKeyNames[static_cast<std::size_t>(prefs.micKey)]}, {"micKeyTaken", micTaken}, {"textKeyTaken", textTaken},
            {"clock", {{"day", prefs.clock.day}, {"night", prefs.clock.night}, {"dayStart", prefs.clock.dayStart}, {"nightStart", prefs.clock.nightStart}}},
            {"phrases", std::move(said)}, {"workspaces", std::move(sets)}, {"formulaWidget", options.widgetOn && options.widgetOn(DeskWidget::Formula)},
            {"notifications", access == win::NotesAccess::Denied ? "denied" : access == win::NotesAccess::Allowed ? "allowed" : "unknown"},
            {"screenTime", options.widgetOn && options.widgetOn(DeskWidget::ScreenTime)}, {"githubWidget", options.widgetOn && options.widgetOn(DeskWidget::GitHub)}, {"github", prefs.github},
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
        signals.muted = micOff;
        const auto now = Now();
        for (const auto& [id, name] : {std::pair{"claude", L"Claude"}, std::pair{"codex", L"Codex"}}) {
            IslandSignals::Limit row; row.name = name; row.used = -1;
            for (const auto& plan : plans) if (plan.id == id) if (const auto* window_ = plan.Fullest(now)) row.used = static_cast<int>(window_->Used(now) + .5);
            if (const auto shown = board.Shown(id, now)) { std::tie(row.state, row.tint) = AgentWord(shown->state); signals.waiting = signals.waiting || shown->state == lume::tools::AgentState::Waiting; }
            if (row.used >= 0 || !row.state.empty()) signals.limits.push_back(std::move(row));
        }
        if (!signals.limits.empty()) signals.openLimits = [this] { LimitsDetail(); };
        options.signals(signals);
    }
    void Drain() {
        std::deque<std::pair<std::wstring, std::wstring>> codes; std::deque<win::SavedShot> shots; std::optional<win::PrivacyUse> privacyNow; std::optional<std::vector<lume::tools::AiPlan>> plansNow;
        std::deque<win::AgentWatch::News> agentsNow; std::optional<std::optional<std::wstring>> readNow; std::optional<int> missingNow;
        { std::lock_guard lock(inbox.mutex); codes.swap(inbox.codes); shots.swap(inbox.shots); privacyNow.swap(inbox.privacy); plansNow.swap(inbox.plans); agentsNow.swap(inbox.agents); readNow.swap(inbox.read); missingNow.swap(inbox.missing); }
        if (!running) return;
        for (auto& [app, code] : codes) Code(app, code);
        for (auto& shot : shots) Shot(std::move(shot));
        if (privacyNow && On(Tool::Privacy)) Privacy(std::move(*privacyNow));
        if (plansNow && On(Tool::Limits)) Limits(std::move(*plansNow));
        if (On(Tool::Agents)) for (auto& news : agentsNow) Agents(std::move(news));
        if (readNow) TextRead(std::move(*readNow));
        if (missingNow && *missingNow > 0) Say(Notice("tools-set", T(L"Не удалось открыть программ: ", L"Apps that did not open: ") + std::to_wstring(*missingNow), T(L"Набор открыт не полностью", L"The workspace is incomplete"), IslandGlyph::Workspace, 5000), 3000);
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
        std::wstring text; const auto now = Now();
        for (const auto& event : board.All()) {
            const auto word = event.state == lume::tools::AgentState::Waiting ? T(L"ждёт ответа", L"is waiting for you") : event.state == lume::tools::AgentState::Working ? T(L"работает", L"is working") : T(L"закончил", L"has finished");
            text += (text.empty() ? L"" : L"\n") + std::wstring(event.agent == "codex" ? L"Codex" : L"Claude") + (event.folder.empty() ? L"" : L" · " + lume::text::Wide(event.folder)) + L": " + word;
        }
        if (plans.empty() && text.empty()) return;
        for (const auto& plan : plans) {
            if (!text.empty()) text += L"\n\n";
            text += lume::text::Wide(plan.name);
            for (const auto& row : plan.windows) {
                const bool week = row.length >= 2 * 86400; const auto reset = ResetText(row.resetsAt);
                text += L"\n" + (week ? T(L"За неделю: ", L"This week: ") : T(L"За 5 часов: ", L"Last 5 hours: ")) + std::to_wstring(static_cast<int>(row.Used(now) + .5)) + L" %" + (reset.empty() ? L"" : L", " + reset);
                if (const auto out = row.RunsOut(now)) text += L"\n" + T(L"При таком темпе хватит на ", L"At this pace it lasts ") + lume::tools::DurationText(static_cast<int>(std::max<std::int64_t>(60, *out / 60 * 60)), English());
            }
        }
        auto notice = Notice("tools-limits", T(L"Claude и Codex", L"Claude and Codex"), text, IslandGlyph::Limits, 30000); notice.tint = 0x5e5ce6; notice.open = true;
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
    void ShowLimits() { if (!plans.empty() || !board.All().empty()) ShowSignals(); }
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
        case ToolKey::Phrase: TypePhrase(code); break;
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
        case K::Workspace: OpenWorkspace(lume::text::Utf8(found.value)); break;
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
        else if (id == L"microphone") ToggleMicrophone();
        else if (id == L"text") PickText();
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
        else if (id == MinuteTimer) {
            Clock();
            if (micOff && win::MicrophonesMuted() == std::optional<bool>(false)) { micOff = false; mutedIds.clear(); SaveMuted(); ShowSignals(); }   // Turned on somewhere else.
            if (board.Tidy(Now()) || !board.All().empty()) ShowSignals();
        }
        else if (const auto at = countdowns.find(id); at != countdowns.end()) {
            KillTimer(window, id); const auto done = at->second; countdowns.erase(at);
            MessageBeep(MB_ICONASTERISK);
            auto notice = Notice("tools-timer-" + std::to_string(id), T(L"Время вышло", L"Time is up"), done.label.empty() ? T(L"Таймер на ", L"Timer for ") + lume::tools::DurationText(done.seconds, English()) : done.label, IslandGlyph::Timer, 60000);
            notice.activate = [] {};   // A click is enough to say it was seen.
            Say(std::move(notice), 5000, true);
        }
    }
    std::optional<std::wstring> HandleMessage(std::wstring_view raw) {
        if (raw.size() > 16384 || raw.find(L"\"tools\"") == std::wstring_view::npos) return {};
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
            if ((key == "screenTime" || key == "githubWidget" || key == "formulaWidget") && value->is_boolean()) {
                if (options.setWidget) options.setWidget(key == "githubWidget" ? DeskWidget::GitHub : key == "formulaWidget" ? DeskWidget::Formula : DeskWidget::ScreenTime, value->get<bool>()); return State();
            }
            if (key == "micKeyChoice" && value->is_string()) { for (std::size_t i = 0; i < lume::tools::MicKeyNames.size(); ++i) if (value->get<std::string>() == lume::tools::MicKeyNames[i]) next.micKey = static_cast<lume::tools::MicKeyChoice>(i); Change(next); return State(); }
            if ((key == "clockDay" || key == "clockNight") && value->is_string()) {
                const auto id = value->get<std::string>(); if (!id.empty() && !ui::ValidWallpaperId(id)) return State();
                (key == "clockDay" ? next.clock.day : next.clock.night) = id; next.clockSlot = 0; Change(next); return State();
            }
            if ((key == "clockDayStart" || key == "clockNightStart") && value->is_number_integer()) {
                const int minute = value->get<int>(); if (minute < 0 || minute > 1439) return State();
                (key == "clockDayStart" ? next.clock.dayStart : next.clock.nightStart) = minute; next.clockSlot = 0; Change(next); return State();
            }
            if (key == "engine" && value->is_string()) { if (!lume::tools::ParseEngine(value->get<std::string>(), next.engine)) return State(); }
            else if (value->is_boolean()) { for (std::size_t i = 0; i < lume::tools::ToolCount; ++i) if (key == lume::tools::ToolNames[i]) next.on[i] = value->get<bool>(); if (key == "wallpaperClock") next.clockSlot = 0; }
            Change(next);
        } else if (action == "claude" && value != json.end() && value->is_boolean()) {
            std::wstring program(32768, L'\0'); program.resize(GetModuleFileNameW(nullptr, program.data(), static_cast<DWORD>(program.size())));
            error = (*value ? win::ConnectClaudeLine(program, options.data) : win::DisconnectClaudeLine(options.data)) ? "" : "claude";
        } else if (action == "codex" && value != json.end() && value->is_boolean()) {
            std::wstring program(32768, L'\0'); program.resize(GetModuleFileNameW(nullptr, program.data(), static_cast<DWORD>(program.size())));
            error = (*value ? win::ConnectCodex(program) : win::DisconnectCodex()) ? "" : "codex";
        } else if (action == "phrase") {
            // `old` is the key of the one that is being changed.
            auto next = phrases; lume::tools::Phrase phrase{lume::text::Wide(key), lume::text::Wide(text("text"))}; const auto old = lume::text::Wide(text("old"));
            if (!lume::tools::ValidPhraseKey(phrase.key) || phrase.text.empty() || phrase.text.size() > lume::tools::LongestPhrase) { error = "phrase"; return State(); }
            const auto at = std::find_if(next.begin(), next.end(), [&](const auto& p) { return p.key == (old.empty() ? phrase.key : old); });
            if (std::any_of(next.begin(), next.end(), [&](const auto& p) { return p.key == phrase.key && (at == next.end() || p.key != at->key); }) || (at == next.end() && next.size() >= lume::tools::MostPhrases)) { error = "phrase"; return State(); }
            if (at == next.end()) next.push_back(std::move(phrase)); else *at = std::move(phrase);
            if (Write("phrases", lume::tools::EncodePhrases(next))) { phrases = std::move(next); error.clear(); Apply(); } else error = "save";
        } else if (action == "phraseRemove") {
            auto next = phrases; next.erase(std::remove_if(next.begin(), next.end(), [&](const auto& p) { return p.key == lume::text::Wide(key); }), next.end());
            if (Write("phrases", lume::tools::EncodePhrases(next))) { phrases = std::move(next); error.clear(); Apply(); } else error = "save";
        } else if (action == "workspaceSave") {
            lume::tools::Workspace set; set.name = text("name"); set.windows = lume::tools::ValidWorkspaceName(set.name) ? win::RememberWindows() : decltype(set.windows){};
            if (set.windows.empty()) { error = "workspace"; return State(); }
            auto next = workspaces; const auto at = std::find_if(next.begin(), next.end(), [&](const auto& one) { return one.name == set.name; });
            // The same name remembers the places anew and keeps the rest.
            if (at != next.end()) at->windows = std::move(set.windows);
            else { if (next.size() >= lume::tools::MostWorkspaces) { error = "workspace"; return State(); } set.id = std::to_string(Now()) + "-" + std::to_string(GetTickCount64() % 1000); next.push_back(std::move(set)); }
            KeepWorkspaces(std::move(next));
        } else if (action == "workspaceRemove") {
            auto next = workspaces; next.erase(std::remove_if(next.begin(), next.end(), [&](const auto& one) { return one.id == text("id"); }), next.end()); KeepWorkspaces(std::move(next));
        } else if (action == "workspaceSet" && value != json.end()) {
            auto next = workspaces; for (auto& one : next) if (one.id == text("id")) {
                if (key == "closeOthers" && value->is_boolean()) one.closeOthers = value->get<bool>();
                if (key == "wallpaper" && value->is_string() && (value->get<std::string>().empty() || ui::ValidWallpaperId(value->get<std::string>()))) one.wallpaper = value->get<std::string>();
            }
            KeepWorkspaces(std::move(next));
        } else if (action == "workspaceOpen") OpenWorkspace(text("id"));
        else if (action == "microphone") ToggleMicrophone();
        else if (action == "screenText") PickText();
        else if (action == "search") { if (On(Tool::Search)) search->Show(options.look ? options.look() : win::Look::Solid); }
        else if (action == "shots") { std::error_code ec; std::filesystem::create_directories(Shots(), ec); OpenIt(Shots().wstring()); }
        else if (action == "notifications") OpenIt(L"ms-settings:privacy-notifications");
        return State();
    }
    void KeepWorkspaces(std::vector<lume::tools::Workspace> next) {
        if (Write("workspaces", lume::tools::EncodeWorkspaces(next))) { workspaces = std::move(next); error.clear(); Apply(); } else error = "save";
    }
    HINSTANCE instance; ToolsSessionOptions options; Notify notify; Preferences prefs; HWND window = nullptr;
    bool running = false, gameIdle = false, listening = false, privacyKnown = false; std::string error;
    Inbox inbox; win::NotificationReader notes; win::PrivacyWatch privacy; win::Watcher limits;
    win::NotesAccess shownAccess = win::NotesAccess::Unknown; win::PrivacyUse use;
    std::vector<lume::tools::AiPlan> plans; std::map<std::string, double> lastUsed;
    std::unique_ptr<win::ToolKeys> keys; std::unique_ptr<win::SearchWindow> search; std::unique_ptr<win::SwitcherWindow> switcher; std::unique_ptr<win::ColorPicker> picker;
    std::map<std::wstring, int> used; std::deque<Pending> pending; std::map<UINT_PTR, Countdown> countdowns;
    std::vector<lume::tools::Phrase> phrases; std::vector<lume::tools::Workspace> workspaces;
    win::AgentWatch agents; lume::tools::AgentBoard board; win::WorkspaceOpener opener; std::unique_ptr<win::RegionPicker> region;
    std::vector<std::wstring> mutedIds; bool micOff = false, micTaken = false, textTaken = false, textRegistered = false, reading = false; int micRegistered = -1;
    std::thread textThread;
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
