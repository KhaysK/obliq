#pragma once
#include "core/tools/search_results.h"
#include <windows.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
// Programs of the Start menu and games of Steam. Blocks for a moment.
std::vector<lume::tools::SearchApp> InstalledApps();
// Windows the taskbar would show, front to back, ours left out.
struct OpenWindow { HWND handle; std::wstring title, program; bool minimized; };
std::vector<OpenWindow> OpenWindows();
// Restores it if needed and gives it the keyboard.
bool BringForward(HWND);

// Reads the list of programs and asks the search index of Windows for files,
// away from the UI thread. Only the newest question is answered.
class SearchWorker final {
public:
    struct Answer { std::shared_ptr<const std::vector<lume::tools::SearchApp>> apps; std::wstring query; std::vector<lume::tools::SearchFile> files; };
    // `ready` runs on the worker and may only post a message.
    explicit SearchWorker(std::function<void()> ready);
    ~SearchWorker();
    SearchWorker(const SearchWorker&) = delete;
    SearchWorker& operator=(const SearchWorker&) = delete;
    void ReadApps();
    void FindFiles(std::wstring query);
    Answer Take();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
