#include "apps/shell/activity_session.h"
#include "apps/shell/widget_shell.h"
#include "core/tools/activity.h"
#include "platform/windows/activity/activity_view.h"
#include "platform/windows/text_util.h"
#include "platform/windows/tools/program_name.h"
#include "platform/windows/tools/watcher.h"
#include "platform/windows/widget_ui/LumeWidgetMenu.h"
#include <winhttp.h>
#include <atomic>
#include <map>
#include <mutex>
#include <algorithm>

namespace lume::shell {
using namespace platform::windows;
namespace {
namespace win = platform::windows::tools;
constexpr UINT_PTR kCount = 0x7110;
constexpr int Every = 5;          // Seconds between two looks at the window in front.
constexpr DWORD Away = 180000;    // Nobody at the computer for this long.
int Today() { SYSTEMTIME now{}; GetLocalTime(&now); return calendar::DaysSinceUnixEpoch({now.wYear, now.wMonth, now.wDay}); }
struct Handle { HINTERNET value = nullptr; ~Handle() { if (value) WinHttpCloseHandle(value); } explicit operator bool() const { return value != nullptr; } };
// The status and the page, or zero when there was no answer.
int Download(const wchar_t* server, const std::wstring& path, std::string& out, const std::function<bool()>& cancelled) {
    Handle session{WinHttpOpen(L"Obliq", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)};
    if (!session || !WinHttpSetTimeouts(session.value, 8000, 8000, 10000, 10000)) return 0;
    Handle host{WinHttpConnect(session.value, server, INTERNET_DEFAULT_HTTPS_PORT, 0)}; if (!host) return 0;
    Handle request{WinHttpOpenRequest(host.value, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)};
    if (!request || !WinHttpSendRequest(request.value, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(request.value, nullptr)) return 0;
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX)) return 0;
    char buffer[16384]; DWORD got = 0;
    while (!cancelled() && out.size() < 4 * 1024 * 1024 && WinHttpReadData(request.value, buffer, sizeof(buffer), &got) && got) out.append(buffer, got);
    return static_cast<int>(status);
}
}
struct ActivitySession::Impl {
    Impl(HINSTANCE instance, ActivityKind which, ActivityOptions value) : kind(which), options(std::move(value)),
        shell(instance, options.path, [this](const std::wstring&, bool) { if (options.changed) options.changed(); }, options.openSettings, nullptr, Ports()) {
        std::string text;
        if (kind == ActivityKind::ScreenTime && !DataPath().empty() && shell.Files().ReadBounded(DataPath(), 2 * 1024 * 1024, text)) time = lume::tools::ScreenTime::Decode(text);
    }
    std::string DataPath() const { return options.path.empty() ? std::string{} : options.path + ".event"; }
    bool English() const { return options.english && options.english(); }
    WidgetShellPorts Ports() {
        using C = ui::PageCommand; const auto pick = [this](auto a, auto b, auto c) { return kind == ActivityKind::ScreenTime ? a : kind == ActivityKind::GitHub ? b : c; };
        WidgetShellPorts ports;
        ports.type = pick("screenTime", "github", "formula"); ports.windowTitle = pick(L"Экранное время", L"GitHub", L"Формула 1");
        ports.enable = pick(C::ScreenTimeEnable, C::GitHubEnable, C::FormulaEnable); ports.disable = pick(C::ScreenTimeDisable, C::GitHubDisable, C::FormulaDisable);
        ports.liquid = pick(C::ScreenTimeLiquidGlass, C::GitHubLiquidGlass, C::FormulaLiquidGlass); ports.frosted = pick(C::ScreenTimeFrostedGlass, C::GitHubFrostedGlass, C::FormulaFrostedGlass);
        ports.acrylic = pick(C::ScreenTimeAcrylic, C::GitHubAcrylic, C::FormulaAcrylic); ports.none = pick(C::ScreenTimeMaterialNone, C::GitHubMaterialNone, C::FormulaMaterialNone);
        ports.reset = pick(C::ScreenTimeReset, C::GitHubReset, C::FormulaReset);
        ports.draw = [this](WidgetCanvas& canvas, float w, float h) { Draw(canvas, w, h); };
        ports.menu = [](HWND owner, POINT point, const widget::Preferences& prefs, bool) {
            return LumeWidgetMenu::ShowPanel(owner, point, {}, nullptr, {}, 0, prefs.frosted, prefs.locked, nullptr, prefs.transparent, true, prefs.acrylic); };
        ports.event = [this](HWND, UINT message, WPARAM w, LPARAM) -> std::optional<LRESULT> {
            if (message == WM_TIMER && w == kCount) { if (kind == ActivityKind::Formula) shell.Paint(); else Count(); return 0; }
            return {};
        };
        ports.running = [this](bool on) { Run(on); };
        ports.update = [this] { shell.Paint(); };
        return ports;
    }
    void Run(bool on) {
        const HWND hwnd = shell.Handle();
        if (kind == ActivityKind::ScreenTime) {
            if (on && hwnd) { SetTimer(hwnd, kCount, Every * 1000, nullptr); lastLook = GetTickCount64(); }
            else { if (hwnd) KillTimer(hwnd, kCount); Save(); }
        } else if (on && hwnd && !options.verification) {
            if (kind == ActivityKind::GitHub) Fetch(hwnd); else { SetTimer(hwnd, kCount, 30000, nullptr); FetchFormula(hwnd); }
        } else { if (hwnd) KillTimer(hwnd, kCount); fetcher.Stop(); }
    }
    // --- screen time ------------------------------------------------------------
    void Count() {
        // By the clock, not by the timer: Windows stretches timers.
        const auto now = GetTickCount64(); const int passed = static_cast<int>(std::min<ULONGLONG>((now - std::exchange(lastLook, now) + 500) / 1000, 60));
        LASTINPUTINFO input{sizeof(input)};
        const bool away = GetLastInputInfo(&input) && GetTickCount() - input.dwTime > Away;
        const HWND front = GetForegroundWindow(); DWORD pid = 0; if (front) GetWindowThreadProcessId(front, &pid);
        if (!away && pid && !options.verification) {
            const auto path = win::ProcessPath(pid); wchar_t name[32]{}; GetClassNameW(front, name, 32);
            // The bare desktop and the lock screen are nobody's time.
            if (!path.empty() && wcscmp(name, L"Progman") && wcscmp(name, L"WorkerW") && path.find(L"LockApp.exe") == std::wstring::npos) time.Add(Today(), lume::text::Utf8(path), passed);
        }
        if (++ticks % 12) return;
        Save(); shell.Paint();
    }
    void Save() {
        if (kind != ActivityKind::ScreenTime || DataPath().empty()) return;
        auto text = time.Encode(); if (text == saved) return;
        if (shell.Files().Write(DataPath() + ".tmp", text) && shell.Files().Rename(DataPath() + ".tmp", DataPath())) saved = std::move(text);
    }
    void Draw(WidgetCanvas& canvas, float w, float h) {
        if (kind == ActivityKind::GitHub) {
            GitHubReading reading; { std::lock_guard lock(mutex); reading = github; }
            reading.today = Today(); DrawGitHub(canvas, w, h, reading, English()); return;
        }
        if (kind == ActivityKind::Formula) {
            FormulaReading reading; { std::lock_guard lock(mutex); reading = formula; }
            FILETIME file{}; GetSystemTimeAsFileTime(&file); reading.now = Seconds(file);
            if (const auto* race = lume::tools::NextRace(reading.season, reading.now)) reading.when = When(*race);
            DrawFormula(canvas, w, h, reading, English()); return;
        }
        ScreenTimeReading reading; const int today = Today(); const bool english = English();
        reading.today = time.Total(today); reading.yesterday = time.Total(today - 1);
        const std::wstring letters = english ? L"SMTWTFS" : L"ВПВСЧПС";
        for (int day = today - 6; day <= today; ++day) { reading.week.push_back(time.Total(day)); reading.weekdays += letters[static_cast<std::size_t>((day + 4) % 7)]; }
        for (const auto& row : time.Top(today, 4)) {
            const auto path = lume::text::Wide(row.program); auto name = names.find(path);
            if (name == names.end()) name = names.emplace(path, win::ProgramName(path)).first;
            reading.programs.push_back({name->second, row.seconds});
        }
        DrawScreenTime(canvas, w, h, reading, english);
    }
    // --- GitHub -------------------------------------------------------------------
    void Fetch(HWND hwnd) {
        fetcher.Stop();
        const auto name = options.name ? options.name() : std::string{};
        const bool valid = lume::tools::ValidGitHubName(name);
        {
            std::lock_guard lock(mutex); const auto wide = lume::text::Wide(name);
            if (github.name != wide || !valid) github = {wide, valid ? GitHubStatus::Loading : name.empty() ? GitHubStatus::NoName : GitHubStatus::NotFound, {}, 0};
        }
        shell.Paint();
        if (!valid) return;
        fetcher.Start([this, hwnd, name](HANDLE stop) {
            for (;;) {
                std::string page; const int status = Download(L"github.com", L"/users/" + lume::text::Wide(name) + L"/contributions", page, [stop] { return WaitForSingleObject(stop, 0) == WAIT_OBJECT_0; });
                auto days = status == 200 ? lume::tools::ReadContributions(page) : std::vector<lume::tools::Contribution>{};
                const bool ok = !days.empty();
                {
                    std::lock_guard lock(mutex);
                    // Yesterday's picture is better than none while there is no connection.
                    if (ok) { github.days = std::move(days); github.status = GitHubStatus::Ready; }
                    else if (status == 404) { github.days.clear(); github.status = GitHubStatus::NotFound; }
                    else if (github.days.empty()) github.status = GitHubStatus::Offline;
                }
                PostMessageW(hwnd, NativeWidgetWindow::UpdateMessage, 0, 0);
                if (WaitForSingleObject(stop, ok || status == 404 ? 30 * 60 * 1000 : 3 * 60 * 1000) != WAIT_TIMEOUT) return;
            }
        });
    }
    // --- Formula 1 ----------------------------------------------------------------
    static std::int64_t Seconds(FILETIME t) { return ((static_cast<std::int64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime) / 10000000 - 11644473600; }
    std::wstring When(const lume::tools::Race& race) const {
        constexpr const wchar_t* ru[]{L"января", L"февраля", L"марта", L"апреля", L"мая", L"июня", L"июля", L"августа", L"сентября", L"октября", L"ноября", L"декабря"};
        constexpr const wchar_t* en[]{L"January", L"February", L"March", L"April", L"May", L"June", L"July", L"August", L"September", L"October", L"November", L"December"};
        const auto units = static_cast<ULONGLONG>(race.start + 11644473600) * 10000000; FILETIME file{static_cast<DWORD>(units), static_cast<DWORD>(units >> 32)}; SYSTEMTIME utc{}, local{}; FileTimeToSystemTime(&file, &utc);
        // Without an hour it is a day of the calendar, the same everywhere.
        if (!race.timed || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local)) local = utc;
        std::wstring out = std::to_wstring(local.wDay) + L" " + (English() ? en : ru)[std::clamp<int>(local.wMonth, 1, 12) - 1];
        if (race.timed) { wchar_t hour[16]{}; swprintf(hour, 16, L", %02d:%02d", local.wHour, local.wMinute); out += hour; }
        return out;
    }
    void FetchFormula(HWND hwnd) {
        fetcher.Stop();
        fetcher.Start([this, hwnd](HANDLE stop) {
            const auto cancelled = [stop] { return WaitForSingleObject(stop, 0) == WAIT_OBJECT_0; };
            const auto load = [&](const std::wstring& path) { std::string page; const int status = Download(L"api.jolpi.ca", L"/ergast/f1/" + path, page, cancelled); WaitForSingleObject(stop, 400); return status == 200 ? page : std::string{}; };
            for (;;) {
                SYSTEMTIME now{}; GetSystemTime(&now); FILETIME file{}; GetSystemTimeAsFileTime(&file); const int year = now.wYear;
                auto season = lume::tools::ReadSeason(load(std::to_wstring(year) + L"/races/?format=json&limit=100"));
                // After the last race the next calendar is worth more than the old one.
                if (!season.races.empty() && !lume::tools::NextRace(season, Seconds(file))) if (auto next = lume::tools::ReadSeason(load(std::to_wstring(year + 1) + L"/races/?format=json&limit=100")); !next.races.empty()) season = std::move(next);
                auto table = lume::tools::ReadStandings(load(std::to_wstring(year) + L"/driverstandings/?format=json&limit=40"));
                if (table.drivers.empty()) table = lume::tools::ReadStandings(load(std::to_wstring(year - 1) + L"/driverstandings/?format=json&limit=40"));
                const bool ok = !season.races.empty() || !table.drivers.empty();
                { std::lock_guard lock(mutex); if (!season.races.empty()) formula.season = std::move(season); if (!table.drivers.empty()) formula.standings = std::move(table); formula.offline = !ok; }
                if (cancelled()) return;
                PostMessageW(hwnd, NativeWidgetWindow::UpdateMessage, 0, 0);
                if (WaitForSingleObject(stop, ok ? 3 * 3600 * 1000 : 5 * 60 * 1000) != WAIT_TIMEOUT) return;
            }
        });
    }
    ActivityKind kind; ActivityOptions options;
    lume::tools::ScreenTime time; std::string saved; std::map<std::wstring, std::wstring> names; ULONGLONG lastLook = 0; int ticks = 0;
    std::mutex mutex; GitHubReading github; FormulaReading formula; win::Watcher fetcher;
    WidgetShell shell;
};
ActivitySession::ActivitySession(HINSTANCE instance, ActivityKind kind, ActivityOptions options) : impl_(std::make_unique<Impl>(instance, kind, std::move(options))) {}
ActivitySession::~ActivitySession() { Shutdown(); }
bool ActivitySession::Restore() { return impl_->shell.Restore(); }
std::optional<std::wstring> ActivitySession::HandlePage(ui::PageCommand command) { return command == ui::PageCommand::Ready ? std::nullopt : impl_->shell.HandlePage(command); }
void ActivitySession::SetMaterialSelectionHandler(MaterialSelectionHandler handler) { impl_->shell.SetMaterialSelectionHandler(std::move(handler)); }
void ActivitySession::NameChanged() { if (impl_->kind == ActivityKind::GitHub && impl_->shell.Running() && !impl_->options.verification) impl_->Fetch(impl_->shell.Handle()); }
void ActivitySession::Redraw() { impl_->shell.Paint(); }
bool ActivitySession::Enabled() const { return impl_->shell.Preferences().enabled; }
HWND ActivitySession::Handle() const { return impl_->shell.Handle(); }
void ActivitySession::Shutdown() { impl_->shell.Shutdown(); }
}
