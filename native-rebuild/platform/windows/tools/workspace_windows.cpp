#include "platform/windows/tools/workspace_windows.h"
#include "platform/windows/text_util.h"
#include "platform/windows/tools/program_name.h"
#include "platform/windows/tools/search_sources.h"
#include <appmodel.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <algorithm>
#include <map>
#include <set>
#include <objbase.h>

namespace lume::platform::windows::tools {
namespace {
using lume::tools::Box;
using lume::tools::WorkspaceWindow;
Box ToBox(const RECT& r) { return {r.left, r.top, r.right, r.bottom}; }
DWORD ProcessOf(HWND window) {
    DWORD pid = 0; GetWindowThreadProcessId(window, &pid); wchar_t name[64]{}; GetClassNameW(window, name, 64);
    // An app from the Store lives in a frame that belongs to somebody else.
    if (!wcscmp(name, L"ApplicationFrameWindow")) if (const HWND core = FindWindowExW(window, nullptr, L"Windows.UI.Core.CoreWindow", nullptr)) GetWindowThreadProcessId(core, &pid);
    return pid;
}
std::string ProgramOf(HWND window) {
    const DWORD pid = ProcessOf(window); std::string out;
    if (const HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t id[256]{}; UINT32 size = 256;
        if (GetApplicationUserModelId(process, &size, id) == ERROR_SUCCESS && id[0]) out = "app:" + lume::text::Utf8(id);
        CloseHandle(process);
    }
    if (out.empty()) out = lume::text::Utf8(ProcessPath(pid));
    return out;
}
struct Open { HWND window; std::string program; };
std::vector<Open> Now() {
    std::vector<Open> out;
    for (const auto& one : OpenWindows()) {
        if (ProcessOf(one.handle) == GetCurrentProcessId()) continue;
        auto program = ProgramOf(one.handle); if (!program.empty()) out.push_back({one.handle, std::move(program)});
    }
    return out;
}
std::vector<std::string> Programs(const std::vector<Open>& all) { std::vector<std::string> out; for (const auto& one : all) out.push_back(one.program); return out; }
MONITORINFOEXW ScreenOf(const std::string& name) {
    struct Seek { std::wstring name; MONITORINFOEXW found{}; } seek{lume::text::Wide(name)};
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR monitor, HDC, LPRECT, LPARAM at) -> BOOL {
        auto& s = *reinterpret_cast<Seek*>(at); MONITORINFOEXW info{}; info.cbSize = sizeof(info); if (!GetMonitorInfoW(monitor, &info)) return TRUE;
        // A screen that is not connected today: the main one stands in for it.
        if (s.name == info.szDevice) { s.found = info; return FALSE; }
        if (info.dwFlags & MONITORINFOF_PRIMARY) s.found = info;
        return TRUE;
    }, reinterpret_cast<LPARAM>(&seek));
    return seek.found;
}
void Put(HWND window, const WorkspaceWindow& to) {
    const auto screen = ScreenOf(to.screen); if (screen.rcWork.right <= screen.rcWork.left) return;
    const auto box = lume::tools::PlaceOn(to.place, ToBox(screen.rcWork));
    if (IsIconic(window) || IsZoomed(window)) {
        WINDOWPLACEMENT p{sizeof(p)}; p.flags = WPF_ASYNCWINDOWPLACEMENT; p.showCmd = SW_SHOWNOACTIVATE; p.rcNormalPosition = {box.left, box.top, box.right, box.bottom}; SetWindowPlacement(window, &p);
    }
    RECT whole{}, seen{}; LONG edge[4]{};
    // The invisible edges that are there to be grabbed.
    if (GetWindowRect(window, &whole) && SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &seen, sizeof(seen)))) {
        const LONG found[]{seen.left - whole.left, seen.top - whole.top, whole.right - seen.right, whole.bottom - seen.bottom}; for (int i = 0; i < 4; ++i) edge[i] = std::clamp(found[i], 0L, 32L);
    }
    // On a screen with another scale it changes its size by itself, so it is told twice.
    for (int i = 0; i < 2; ++i) SetWindowPos(window, nullptr, box.left - edge[0], box.top - edge[1], box.right - box.left + edge[0] + edge[2], box.bottom - box.top + edge[1] + edge[3], SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
    if (to.maximized) ShowWindowAsync(window, SW_MAXIMIZE);
}
bool Launch(const std::string& program) {
    const auto wide = lume::text::Wide(program); if (wide.empty()) return false;
    const bool app = wide.rfind(L"app:", 0) == 0; const auto target = app ? L"shell:AppsFolder\\" + wide.substr(4) : wide;
    if (!app && GetFileAttributesW(target.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    const auto slash = target.find_last_of(L'\\'); const auto folder = app || slash == std::wstring::npos ? std::wstring{} : target.substr(0, slash);
    SHELLEXECUTEINFOW info{sizeof(info)}; info.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC; info.lpVerb = L"open"; info.lpFile = target.c_str(); info.lpDirectory = folder.empty() ? nullptr : folder.c_str(); info.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&info) != FALSE;
}
}
std::vector<WorkspaceWindow> RememberWindows() {
    std::vector<WorkspaceWindow> out; std::map<std::string, std::wstring> names;
    for (const auto& one : Now()) {
        if (IsIconic(one.window)) continue;     // Put away means not part of it.
        MONITORINFOEXW screen{}; screen.cbSize = sizeof(screen); if (!GetMonitorInfoW(MonitorFromWindow(one.window, MONITOR_DEFAULTTONEAREST), &screen)) continue;
        RECT place{}; if (FAILED(DwmGetWindowAttribute(one.window, DWMWA_EXTENDED_FRAME_BOUNDS, &place, sizeof(place))) && !GetWindowRect(one.window, &place)) continue;
        WorkspaceWindow w; w.program = one.program; w.screen = lume::text::Utf8(screen.szDevice); w.maximized = IsZoomed(one.window) != FALSE;
        if (w.maximized) { WINDOWPLACEMENT p{sizeof(p)}; if (GetWindowPlacement(one.window, &p)) { place = p.rcNormalPosition; OffsetRect(&place, screen.rcWork.left - screen.rcMonitor.left, screen.rcWork.top - screen.rcMonitor.top); } }
        w.place = lume::tools::PlaceIn(ToBox(place), ToBox(screen.rcWork));
        auto name = names.find(one.program); if (name == names.end()) name = names.emplace(one.program, ProgramName(lume::text::Wide(one.program.rfind("app:", 0) == 0 ? one.program.substr(4) : one.program))).first;
        w.name = lume::text::Utf8(name->second); out.push_back(std::move(w));
        if (out.size() == lume::tools::MostWorkspaceWindows) break;
    }
    return out;
}
void WorkspaceOpener::Open(lume::tools::Workspace set, std::function<void(int)> done) {
    watcher_.Stop();
    watcher_.Start([set = std::move(set), done = std::move(done)](HANDLE stop) {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        std::vector<std::string> wanted; for (const auto& w : set.windows) wanted.push_back(w.program);
        auto open = Now(); auto match = lume::tools::MatchWindows(wanted, Programs(open)); std::set<HWND> placed; std::vector<std::size_t> waiting; int missing = 0;
        if (set.closeOthers) {
            std::set<int> kept(match.begin(), match.end());
            // Politely, like its cross: a program with unsaved work asks about it.
            for (std::size_t i = 0; i < open.size(); ++i) if (!kept.count(static_cast<int>(i))) PostMessageW(open[i].window, WM_CLOSE, 0, 0);
        }
        // From the back to the front, so that the front one ends in front.
        for (std::size_t i = set.windows.size(); i-- > 0;) if (match[i] >= 0) { const HWND window = open[static_cast<std::size_t>(match[i])].window; Put(window, set.windows[i]); SetWindowPos(window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS); placed.insert(window); }
        for (const auto& one : open) placed.insert(one.window);
        for (std::size_t i = 0; i < set.windows.size(); ++i) if (match[i] < 0) { if (Launch(set.windows[i].program)) waiting.push_back(i); else ++missing; if (WaitForSingleObject(stop, 150) == WAIT_OBJECT_0) break; }
        const auto until = GetTickCount64() + 30000;
        while (!waiting.empty() && GetTickCount64() < until && WaitForSingleObject(stop, 400) == WAIT_TIMEOUT) {
            for (const auto& one : Now()) {
                if (placed.count(one.window)) continue;
                const auto at = std::find_if(waiting.begin(), waiting.end(), [&](std::size_t i) { return _stricmp(set.windows[i].program.c_str(), one.program.c_str()) == 0; }); if (at == waiting.end()) continue;
                // Many programs put themselves somewhere right after they appear.
                if (WaitForSingleObject(stop, 350) == WAIT_OBJECT_0) break;
                if (IsWindow(one.window)) { Put(one.window, set.windows[*at]); placed.insert(one.window); waiting.erase(at); }
            }
        }
        if (SUCCEEDED(com)) CoUninitialize();
        if (WaitForSingleObject(stop, 0) != WAIT_OBJECT_0 && done) done(missing + static_cast<int>(waiting.size()));
    });
}
}
