#include "platform/windows/tools/search_sources.h"
#include "core/tools/words.h"
#include "platform/windows/steam_location.h"
#include "platform/windows/text_util.h"
#include "platform/windows/tools/flyout_window.h"
#include "platform/windows/tools/program_name.h"
#include <dwmapi.h>
#include <knownfolders.h>
#include <shlguid.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Search.h>
#include <algorithm>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <set>
#include <thread>

namespace lume::platform::windows::tools {
namespace {
namespace fs = std::filesystem;
using lume::tools::SearchApp;
using lume::tools::SearchFile;
// PKEY_Link_TargetParsingPath: the program behind a shortcut.
constexpr PROPERTYKEY LinkTarget{{0xb9b4b3fc, 0x2b51, 0x4a42, {0xb5, 0xd8, 0x32, 0x41, 0x46, 0xaf, 0xcf, 0x25}}, 2};
std::wstring Property(IShellItem2* item, const PROPERTYKEY& key) {
    wchar_t* text = nullptr; std::wstring out;
    if (SUCCEEDED(item->GetString(key, &text)) && text) out = text;
    CoTaskMemFree(text); return out;
}
std::wstring Name(IShellItem* item, SIGDN kind) {
    wchar_t* text = nullptr; std::wstring out;
    if (SUCCEEDED(item->GetDisplayName(kind, &text)) && text) out = text;
    CoTaskMemFree(text); return out;
}
// Manuals and links next to programs only get in the way.
bool Useful(const SearchApp& app) {
    auto target = app.target; CharLowerBuffW(target.data(), static_cast<DWORD>(target.size()));
    if (app.name.empty() || app.id.empty() || target.rfind(L"http", 0) == 0 || app.id.rfind(L"http", 0) == 0) return false;
    for (const auto* end : {L".url", L".chm", L".txt", L".pdf", L".html", L".htm", L".rtf"}) {
        const auto size = wcslen(end); if (target.size() >= size && target.compare(target.size() - size, size, end) == 0) return false;
    }
    return true;
}
void StartMenu(std::vector<SearchApp>& out) {
    winrt::com_ptr<IShellItem> folder; winrt::com_ptr<IEnumShellItems> list;
    if (FAILED(SHGetKnownFolderItem(FOLDERID_AppsFolder, KF_FLAG_DEFAULT, nullptr, __uuidof(IShellItem), folder.put_void())) ||
        FAILED(folder->BindToHandler(nullptr, BHID_EnumItems, __uuidof(IEnumShellItems), list.put_void()))) return;
    for (int i = 0; i < 4000; ++i) {
        winrt::com_ptr<IShellItem> item; ULONG got = 0;
        if (list->Next(1, item.put(), &got) != S_OK || !got) break;
        SearchApp app{Name(item.get(), SIGDN_PARENTRELATIVEPARSING), Name(item.get(), SIGDN_NORMALDISPLAY), {}};
        if (const auto more = item.try_as<IShellItem2>()) app.target = Property(more.get(), LinkTarget);
        if (Useful(app)) out.push_back(std::move(app));
    }
}
// `"key"  "value"` in a file of Steam.
std::vector<std::string> Values(const fs::path& path, std::string_view key) {
    std::vector<std::string> out; std::ifstream in(path); std::string line;
    for (int i = 0; i < 5000 && std::getline(in, line); ++i) {
        std::vector<std::string> parts; std::size_t at = 0;
        while (parts.size() < 2 && (at = line.find('"', at)) != std::string::npos) {
            const auto end = line.find('"', at + 1); if (end == std::string::npos) break;
            parts.push_back(line.substr(at + 1, end - at - 1)); at = end + 1;
        }
        if (parts.size() == 2 && parts[0] == key) out.push_back(parts[1]);
    }
    return out;
}
void Steam(std::vector<SearchApp>& out) {
    const auto root = lume::text::Wide(SteamDirectory()); if (root.empty()) return;
    std::set<std::wstring> seen; std::error_code error;
    for (const auto& app : out) seen.insert(lume::tools::Fold(app.name));
    std::vector<fs::path> libraries{root};
    for (auto path : Values(fs::path(root) / L"steamapps/libraryfolders.vdf", "path")) {
        for (auto at = path.find("\\\\"); at != std::string::npos; at = path.find("\\\\", at + 1)) path.erase(at, 1);
        if (const fs::path library = lume::text::Wide(path); !library.empty() && !fs::equivalent(library, root, error)) libraries.push_back(library);
    }
    for (const auto& library : libraries) for (const auto& entry : fs::directory_iterator(library / L"steamapps", error)) {
        const auto file = entry.path().filename().wstring();
        if (file.rfind(L"appmanifest_", 0) != 0 || entry.path().extension() != L".acf") continue;
        const auto id = Values(entry.path(), "appid"), name = Values(entry.path(), "name");
        if (id.empty() || name.empty() || id[0].empty() || id[0].find_first_not_of("0123456789") != std::string::npos) continue;
        const auto title = lume::text::Wide(name[0]);
        if (title.empty() || title.rfind(L"Steamworks", 0) == 0 || !seen.insert(lume::tools::Fold(title)).second) continue;
        out.push_back({L"steam:" + lume::text::Wide(id[0]), title, (fs::path(root) / L"steam.exe").wstring()});
    }
}
std::vector<SearchFile> Files(const std::wstring& query) {
    std::wstring filter;
    for (auto word : lume::tools::Words(query)) {
        word.erase(std::remove_if(word.begin(), word.end(), [](wchar_t c) { return wcschr(L"\"*():~=<>", c) != nullptr; }), word.end());
        if (!word.empty()) filter += (filter.empty() ? L"" : L" AND ") + (L"System.FileName:~=\"" + word + L"\"");
    }
    wchar_t home[MAX_PATH]{}; const DWORD size = GetEnvironmentVariableW(L"USERPROFILE", home, MAX_PATH);
    std::vector<SearchFile> out; if (filter.empty() || !size || size >= MAX_PATH) return out;
    try {
        using namespace winrt::Windows::Storage; using namespace winrt::Windows::Storage::Search;
        QueryOptions options; options.FolderDepth(FolderDepth::Deep); options.IndexerOption(IndexerOption::OnlyUseIndexer); options.UserSearchFilter(filter);
        options.SortOrder().Clear(); options.SortOrder().Append(SortEntry{L"System.DateModified", false});
        const auto folder = StorageFolder::GetFolderFromPathAsync(home).get();
        for (const auto& item : folder.CreateItemQueryWithOptions(options).GetItemsAsync(0, 24).get()) {
            const auto place = item.Path(), name = item.Name(); const std::wstring path(place.c_str(), place.size());
            // What programs keep for themselves, and shortcuts, which are found as programs.
            if (path.empty() || path.find(L"\\AppData\\") != std::wstring::npos || path.find(L"\\Start Menu\\") != std::wstring::npos) continue;
            out.push_back({path, std::wstring(name.c_str(), name.size()), item.IsOfType(StorageItemTypes::Folder)});
            if (out.size() >= 12) break;
        }
    } catch (...) {}
    return out;
}
bool OnTaskbar(HWND window) {
    if (!IsWindowVisible(window)) return false;
    const auto ex = static_cast<DWORD>(GetWindowLongPtrW(window, GWL_EXSTYLE));
    if ((ex & (WS_EX_TRANSPARENT | WS_EX_LAYERED)) == (WS_EX_TRANSPARENT | WS_EX_LAYERED)) return false;
    if (!(ex & WS_EX_APPWINDOW) && ((ex & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) || GetWindow(window, GW_OWNER))) return false;
    DWORD cloaked = 0; DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    if (cloaked || GetPropW(window, L"ITaskList_Deleted")) return false;   // Programs may ask the taskbar to leave a window out.
    wchar_t name[64]{}; GetClassNameW(window, name, 64);
    for (const auto* shell : {L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd"}) if (!wcscmp(name, shell)) return false;
    return true;
}
}
std::vector<SearchApp> InstalledApps() {
    std::vector<SearchApp> out;
    StartMenu(out);
    try { Steam(out); } catch (...) {}
    return out;
}
std::vector<OpenWindow> OpenWindows() {
    std::vector<HWND> all;
    EnumWindows([](HWND window, LPARAM list) -> BOOL { reinterpret_cast<std::vector<HWND>*>(list)->push_back(window); return TRUE; }, reinterpret_cast<LPARAM>(&all));
    std::vector<OpenWindow> out;
    for (const HWND window : all) {
        if (!OnTaskbar(window)) continue;
        wchar_t title[512]{}; const int length = GetWindowTextW(window, title, 512); if (length <= 0) continue;
        DWORD pid = 0; GetWindowThreadProcessId(window, &pid);
        wchar_t name[64]{}; GetClassNameW(window, name, 64);
        // An app from the Store lives in a frame that belongs to somebody else.
        if (!wcscmp(name, L"ApplicationFrameWindow")) if (const HWND core = FindWindowExW(window, nullptr, L"Windows.UI.Core.CoreWindow", nullptr)) GetWindowThreadProcessId(core, &pid);
        out.push_back({window, std::wstring(title, static_cast<std::size_t>(length)), ProcessPath(pid), IsIconic(window) != FALSE});
        if (out.size() >= 120) break;
    }
    return out;
}
bool BringForward(HWND window) {
    if (!IsWindow(window)) return false;
    EarnForeground();
    // Refused for programs that run as administrator, but switching to them is not.
    if (IsIconic(window) && !ShowWindowAsync(window, SW_RESTORE)) SwitchToThisWindow(window, TRUE);
    const HWND popup = GetLastActivePopup(window);
    return SetForegroundWindow(popup && IsWindowVisible(popup) ? popup : window) != FALSE;
}
struct SearchWorker::Impl {
    std::function<void()> ready; std::mutex mutex; std::condition_variable wake; std::thread thread;
    bool stop = false, apps = false; std::optional<std::wstring> query; Answer answer; ULONGLONG appsAt = 0;
    void Run() {
        try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (...) { return; }
        for (;;) {
            bool readApps = false; std::optional<std::wstring> ask;
            {
                std::unique_lock lock(mutex); wake.wait(lock, [&] { return stop || apps || query; });
                if (stop) break;
                readApps = std::exchange(apps, false); ask = std::exchange(query, {});
            }
            if (readApps && (!appsAt || GetTickCount64() - appsAt > 30000)) {
                auto list = std::make_shared<const std::vector<SearchApp>>(InstalledApps()); appsAt = GetTickCount64();
                { std::lock_guard lock(mutex); answer.apps = std::move(list); }
                ready();
            }
            if (ask) {
                // A pause between two letters is enough to look; a letter meanwhile makes it pointless.
                std::unique_lock lock(mutex);
                if (wake.wait_for(lock, std::chrono::milliseconds(120), [&] { return stop || query; })) continue;
                lock.unlock();
                auto files = Files(*ask);
                lock.lock(); if (stop) break;
                if (!query) { answer.query = std::move(*ask); answer.files = std::move(files); lock.unlock(); ready(); }
            }
        }
        winrt::uninit_apartment();
    }
};
SearchWorker::SearchWorker(std::function<void()> ready) : impl_(std::make_unique<Impl>()) {
    impl_->ready = std::move(ready); impl_->thread = std::thread([this] { impl_->Run(); });
}
SearchWorker::~SearchWorker() {
    { std::lock_guard lock(impl_->mutex); impl_->stop = true; }
    impl_->wake.notify_one(); impl_->thread.join();
}
void SearchWorker::ReadApps() { { std::lock_guard lock(impl_->mutex); impl_->apps = true; } impl_->wake.notify_one(); }
void SearchWorker::FindFiles(std::wstring query) { { std::lock_guard lock(impl_->mutex); impl_->query = std::move(query); } impl_->wake.notify_one(); }
SearchWorker::Answer SearchWorker::Take() { std::lock_guard lock(impl_->mutex); return impl_->answer; }
}
