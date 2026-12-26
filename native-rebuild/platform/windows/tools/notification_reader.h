#pragma once
#include "platform/windows/tools/watcher.h"
#include <atomic>
#include <string>

namespace lume::platform::windows::tools {
struct WindowsNote { std::wstring app, text; };
enum class NotesAccess { Unknown, Allowed, Denied };
// The notifications other programs show, as they arrive. Read on this computer
// and forgotten at once; the caller only looks for a sign-in code in them.
class NotificationReader final {
public:
    // Called on the reader's thread for each new one.
    void Start(std::function<void(WindowsNote)> arrived, std::function<void()> accessChanged);
    void Stop() { watcher_.Stop(); }
    bool Running() const { return watcher_.Running(); }
    // Windows has its own switch: Settings, Privacy, Notifications.
    NotesAccess Access() const { return access_; }
private:
    Watcher watcher_; std::atomic<NotesAccess> access_{NotesAccess::Unknown};
};
}
