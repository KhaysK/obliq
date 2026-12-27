#pragma once
#include <memory>
#include <windows.h>
namespace lume::platform::windows {
// The thin frame with round inner corners that the Caelestia theme draws around
// every screen: on the desktop, under widgets and windows, never in the way of
// the mouse. UI thread only.
class ScreenFrame final {
public:
    explicit ScreenFrame(HINSTANCE);
    ~ScreenFrame();
    ScreenFrame(const ScreenFrame&) = delete;
    ScreenFrame& operator=(const ScreenFrame&) = delete;
    // Follows the theme that is on: shows, repaints or removes the frame.
    void Sync();
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
