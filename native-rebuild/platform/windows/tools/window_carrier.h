#pragma once
#include "platform/windows/widget_ui/layered_surface.h"
#include <dwmapi.h>
#include <windows.h>
#include <functional>
#include <memory>
#include <optional>

namespace lume::platform::windows::tools {
// Carries the picture of a window with the pointer and puts the window where it
// is let go, on another monitor too. Started while the left button is down; the
// frame shows where the window will be. UI thread.
class WindowCarrier final {
public:
    explicit WindowCarrier(HINSTANCE instance) : instance_(instance) {}
    ~WindowCarrier();
    WindowCarrier(const WindowCarrier&) = delete;
    WindowCarrier& operator=(const WindowCarrier&) = delete;
    // `stay` tells whether a point is still home: dropped there nothing happens.
    bool Start(HWND source, std::function<bool(POINT)> stay);
    bool Active() const { return picture_ != nullptr; }
private:
    struct Landing { RECT seen{}, place{}; bool maximized = false; };
    static LRESULT CALLBACK Procedure(HWND, UINT, WPARAM, LPARAM);
    std::optional<Landing> At(POINT) const;
    void Follow();
    void End(bool drop);
    static bool Put(HWND, const Landing&);
    HINSTANCE instance_; HWND source_ = nullptr, picture_ = nullptr, frame_ = nullptr;
    HTHUMBNAIL thumbnail_ = nullptr; std::function<bool(POINT)> stay_; std::optional<Landing> landing_;
    std::unique_ptr<WidgetCanvas> canvas_; LayeredSurface pictureSurface_, frameSurface_; SIZE size_{}, drawn_{};
};
}
