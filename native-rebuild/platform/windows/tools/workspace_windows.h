#pragma once
#include "core/tools/workspaces.h"
#include "platform/windows/tools/watcher.h"
#include <windows.h>
#include <functional>

namespace lume::platform::windows::tools {
// The windows that are open now, with their places. Our own are left out.
std::vector<lume::tools::WorkspaceWindow> RememberWindows();
// Opens what is missing and puts every window in its place, away from the UI
// thread. `done` gets how many could not be opened, on that thread.
class WorkspaceOpener final {
public:
    void Open(lume::tools::Workspace, std::function<void(int missing)> done);
    void Stop() { watcher_.Stop(); }
private:
    Watcher watcher_;
};
}
