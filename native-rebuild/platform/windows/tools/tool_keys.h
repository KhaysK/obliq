#pragma once
#include "core/tools/key_machine.h"
#include <windows.h>
#include <memory>

namespace lume::platform::windows::tools {
// Win+S and Alt+Tab, answered here instead of by Windows. The keyboard hook has
// a thread to itself: whatever the rest of the program does, typing stays
// immediate. Every other key passes untouched, the Windows key included.
class ToolKeys final {
public:
    // `target` gets `message` with a ToolKey and, for SwitchKey, the virtual key.
    ToolKeys(HWND target, UINT message);
    ~ToolKeys();
    ToolKeys(const ToolKeys&) = delete;
    ToolKeys& operator=(const ToolKeys&) = delete;
    // Nothing wanted removes the hook altogether.
    void Want(bool search, bool switcher, bool screenshots);
    // The switcher is open: every key goes to it until Alt is let go.
    void Switching(bool);
    bool Running() const;
    // Seconds since Print Screen or Win+Shift+S; a day when never.
    unsigned SinceScreenshotKeys() const;
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
