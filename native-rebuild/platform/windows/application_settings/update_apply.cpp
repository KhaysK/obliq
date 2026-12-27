#include "platform/windows/application_settings/update_apply.h"
#include "platform/windows/installer_shutdown.h"
#include <windows.h>
#include <shellapi.h>
#include <fstream>
#include <vector>

namespace lume::platform::windows {
namespace {
namespace fs = std::filesystem;
// A virus scanner or the icon cache may hold a file for a moment.
bool Move(const fs::path& from, const fs::path& to, DWORD patience) {
    const auto until = GetTickCount64() + patience;
    for (;;) {
        if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH)) return true;
        const DWORD error = GetLastError();
        if ((error != ERROR_SHARING_VIOLATION && error != ERROR_ACCESS_DENIED && error != ERROR_USER_MAPPED_FILE) || GetTickCount64() >= until) return false;
        Sleep(150);
    }
}
struct Step { fs::path target, backup, source; bool saved = false, placed = false; };
bool Start(const fs::path& program) {
    std::wstring command = L"\"" + program.wstring() + L"\""; STARTUPINFOW startup{}; startup.cb = sizeof(startup); PROCESS_INFORMATION made{};
    if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, program.parent_path().c_str(), &startup, &made)) return false;
    CloseHandle(made.hThread); CloseHandle(made.hProcess); return true;
}
}
int ApplyUpdate(const std::wstring& commandLine) {
    int count = 0; const auto list = CommandLineToArgvW(commandLine.c_str(), &count); if (!list) return 2;
    const fs::path install = count == 3 ? fs::path(list[2]) : fs::path{}; LocalFree(list);
    std::wstring own(32768, L'\0'); own.resize(GetModuleFileNameW(nullptr, own.data(), static_cast<DWORD>(own.size()))); const auto fresh = fs::path(own).parent_path(); std::error_code error;
    // Only from the folder made for it, and only over a folder with this program.
    if (install.empty() || !install.is_absolute() || !fs::equivalent(fresh, install / UpdateWorkFolder / L"new" / L"obliq", error) || !fs::is_regular_file(install / L"Obliq.exe", error)) return 2;
    const auto work = install / UpdateWorkFolder; std::ofstream log(work / L"log.txt", std::ios::app);
    const auto stopped = StopInstalledLume(install); log << "stopped " << static_cast<int>(stopped) << "\n";
    const auto program = install / L"Obliq.exe";
    if (stopped != InstallShutdownResult::Stopped && stopped != InstallShutdownResult::Forced) { Start(program); return 3; }
    std::vector<Step> steps; bool ok = true;
    for (fs::recursive_directory_iterator at(fresh, error), end; !error && at != end; at.increment(error)) if (at->is_regular_file(error)) {
        const auto name = fs::relative(at->path(), fresh, error); if (error) break; steps.push_back({install / name, work / L"old" / name, at->path()});
    }
    if (error || steps.empty()) ok = false;
    for (auto& step : steps) {
        if (!ok) break;
        fs::create_directories(step.target.parent_path(), error); fs::create_directories(step.backup.parent_path(), error);
        if (fs::exists(step.target, error)) { step.saved = Move(step.target, step.backup, 15000); if (!step.saved) ok = false; }
        if (ok) { step.placed = Move(step.source, step.target, 15000); if (!step.placed) ok = false; }
        if (!ok) log << "failed code " << GetLastError() << " at " << step.target.u8string() << "\n";
    }
    if (!ok) for (auto step = steps.rbegin(); step != steps.rend(); ++step) {
        if (step->placed) Move(step->target, step->source, 5000);
        if (step->saved && !Move(step->backup, step->target, 5000)) log << "not put back: " << step->target.u8string() << "\n";
    }
    log << (ok ? "done\n" : "put back\n"); log.close();
    if (ok) std::ofstream(work / L"done.txt") << "1";
    return Start(program) && ok ? 0 : 1;
}
void ShowInstalledVersion(const fs::path& install, const std::wstring& version) {
    constexpr wchar_t Key[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Obliq_is1";
    std::wstring folder(32768, L'\0'); DWORD size = static_cast<DWORD>(folder.size() * sizeof(wchar_t)); std::error_code error;
    if (RegGetValueW(HKEY_CURRENT_USER, Key, L"InstallLocation", RRF_RT_REG_SZ, nullptr, folder.data(), &size) != ERROR_SUCCESS) return;
    if (!fs::equivalent(fs::path(folder.c_str()), install, error)) return;
    RegSetKeyValueW(HKEY_CURRENT_USER, Key, L"DisplayVersion", REG_SZ, version.c_str(), static_cast<DWORD>((version.size() + 1) * sizeof(wchar_t)));
}
void CleanAfterUpdate(const fs::path& install) {
    std::error_code error; const auto work = install / UpdateWorkFolder;
    if (!fs::exists(work / L"done.txt", error)) return;
    // The process that swapped the files is just leaving.
    for (int i = 0; i < 20; ++i) { Sleep(1500); error.clear(); fs::remove_all(work, error); if (!fs::exists(work, error)) return; }
}
}
