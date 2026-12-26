#pragma once
#include "platform/windows/screenshot/screenshot_image.h"
#include <windows.h>
#include <functional>
#include <optional>
#include <string>

namespace lume::platform::windows::tools {
// The whole screen stands still, a rectangle is drawn over it with the mouse.
// Esc or the right button gives up. UI thread.
class RegionPicker final {
public:
    using Done = std::function<void(capture::Image)>;   // Not called when given up.
    explicit RegionPicker(HINSTANCE instance) : instance_(instance) {}
    ~RegionPicker() { Close(); }
    RegionPicker(const RegionPicker&) = delete;
    RegionPicker& operator=(const RegionPicker&) = delete;
    bool Start(std::wstring hint, Done);
    void Close();
    bool Active() const { return window_ != nullptr; }
private:
    static LRESULT CALLBACK Procedure(HWND, UINT, WPARAM, LPARAM);
    void Paint();
    RECT Selected() const;
    HINSTANCE instance_; HWND window_ = nullptr; HWND before_ = nullptr; Done done_; std::wstring hint_;
    capture::Image screen_, dim_; POINT origin_{}, from_{}, to_{}; bool dragging_ = false;
};
// Windows' own recognition, on this computer, in the languages it has. Blocks;
// not for the UI thread. Nothing when Windows has no language for it.
std::optional<std::wstring> ReadPicture(const capture::Image&);
}
