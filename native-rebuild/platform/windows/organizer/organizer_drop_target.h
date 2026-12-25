#pragma once
#include <windows.h>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace lume::platform::windows {
struct OrganizerDropFeedback {
    enum class Phase { Enter, Over, Leave };
    Phase phase;
    POINT point;
    std::size_t count;
    bool supported;
    bool hasShellLocations = false;
};

// Attach, Detach and the destructor run on the thread of the HWND, as do callbacks.
// point is in client pixels, paths are UTF-8; this only imports references.
class OrganizerDropTarget final {
public:
    using Feedback = std::function<void(const OrganizerDropFeedback&)>;
    using Drop = std::function<bool(const std::vector<std::string>&, POINT)>;
    OrganizerDropTarget();
    ~OrganizerDropTarget();
    OrganizerDropTarget(const OrganizerDropTarget&) = delete;
    OrganizerDropTarget& operator=(const OrganizerDropTarget&) = delete;
    // shellLocations: virtual shell items without a file (Recycle Bin, This PC, Control Panel)
    // are accepted as shortcuts from ShellLocationShortcut; otherwise skipped.
    bool Attach(HWND, Feedback, Drop, bool shellLocations = false);
    void Detach();
    // Connect a captured drag from another Lume component to the same import
    // callback used by OLE. Only Organizer targets on this thread qualify.
    static HWND ShelfAt(POINT screen);
    static bool DropOnShelf(HWND shelf, POINT screen, const std::vector<std::string>& paths);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
// Creates or refreshes %LOCALAPPDATA%\Lume\shell-items\<name>.lnk pointing at a
// shell location given by parsing name (for example "::{645FF040-...}" for the
// Recycle Bin). The shortcut opens and draws like the location itself, so it
// can be pinned like any file. Returns its normalized UTF-8 path. Needs COM.
std::optional<std::string> ShellLocationShortcut(const std::wstring& parsingName);
// These app-owned links represent system locations; never offer file actions
// that would move, recycle, or reveal the shared backing link.
bool IsManagedShellLocationShortcut(const std::string& path);
}
