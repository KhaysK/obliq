#include "platform/windows/tools/privacy_watch.h"
#include "platform/windows/tools/program_name.h"
#include <objbase.h>
#include <algorithm>

namespace lume::platform::windows::tools {
namespace {
constexpr wchar_t Store[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore";
std::vector<std::wstring> Children(const std::wstring& path) {
    std::vector<std::wstring> out; HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return out;
    for (DWORD i = 0; i < 4096; ++i) {
        wchar_t name[256]{}; DWORD size = 256;
        if (RegEnumKeyExW(key, i, name, &size, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        out.emplace_back(name, size);
    }
    RegCloseKey(key); return out;
}
bool InUse(const std::wstring& path) {
    const auto read = [&](const wchar_t* name, ULONGLONG& out) {
        DWORD bytes = sizeof(out);
        return RegGetValueW(HKEY_CURRENT_USER, path.c_str(), name, RRF_RT_REG_QWORD, nullptr, &out, &bytes) == ERROR_SUCCESS;
    };
    ULONGLONG start = 0, stop = 1;
    return read(L"LastUsedTimeStart", start) && start && read(L"LastUsedTimeStop", stop) && !stop;
}
std::vector<std::wstring> Using(const wchar_t* what) {
    const auto base = std::wstring(Store) + L"\\" + what, desktop = base + L"\\NonPackaged";
    std::vector<std::wstring> out;
    const auto add = [&](const std::wstring& program) {
        auto low = program; CharLowerBuffW(low.data(), static_cast<DWORD>(low.size()));
        if (low.find(L"\\windows\\system32\\") != std::wstring::npos) return;   // Windows' own parts are no news.
        auto name = ProgramName(program);
        if (!name.empty() && std::find(out.begin(), out.end(), name) == out.end()) out.push_back(std::move(name));
    };
    for (const auto& app : Children(base)) if (app != L"NonPackaged" && InUse(base + L"\\" + app)) add(app + L"!App");
    for (auto app : Children(desktop)) if (InUse(desktop + L"\\" + app)) { std::replace(app.begin(), app.end(), L'#', L'\\'); add(app); }
    return out;
}
}
void PrivacyWatch::Start(std::function<void(PrivacyUse)> changed) {
    watcher_.Start([changed = std::move(changed)](HANDLE stop) {
        const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
        HKEY key = nullptr; const HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (event && RegOpenKeyExW(HKEY_CURRENT_USER, Store, 0, KEY_NOTIFY | KEY_READ, &key) == ERROR_SUCCESS) {
            PrivacyUse last; bool first = true;
            while (RegNotifyChangeKeyValue(key, TRUE, REG_NOTIFY_CHANGE_NAME | REG_NOTIFY_CHANGE_LAST_SET, event, TRUE) == ERROR_SUCCESS) {
                PrivacyUse now{Using(L"microphone"), Using(L"webcam")};
                if (first || !(now == last)) changed(now);
                first = false; last = std::move(now);
                const HANDLE waits[]{stop, event};
                if (WaitForMultipleObjects(2, waits, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) break;
            }
        }
        if (key) RegCloseKey(key);
        if (event) CloseHandle(event);
        if (com) CoUninitialize();
    });
}
}
