#pragma once
#include "platform/windows/widget_ui/layered_surface.h"
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <thread>

namespace lume::platform::windows::tools {
// A magnifier at the pointer. A click takes the colour under it, Esc or the
// right button gives up. The click reaches nobody else. UI thread.
class ColorPicker final {
public:
    using Done = std::function<void(std::optional<std::uint32_t>)>;
    explicit ColorPicker(HINSTANCE);
    ~ColorPicker();
    ColorPicker(const ColorPicker&) = delete;
    ColorPicker& operator=(const ColorPicker&) = delete;
    bool Start(bool english, Done);
    bool Active() const { return window_ != nullptr; }
    void Cancel() { Finish({}); }
private:
    enum State : int { Looking, Taken, Dropped };
    static LRESULT CALLBACK Procedure(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK Mouse(int, WPARAM, LPARAM);
    static LRESULT CALLBACK Keys(int, WPARAM, LPARAM);
    void Follow();
    void Finish(std::optional<std::uint32_t>);
    HINSTANCE instance_; HWND window_ = nullptr; Done done_; bool english_ = false;
    std::unique_ptr<WidgetCanvas> canvas_; LayeredSurface surface_;
    std::thread hooks_; std::uint32_t color_ = 0; POINT last_{LONG_MIN, LONG_MIN};
    inline static std::atomic<int> state_{Dropped};
    inline static std::atomic<HWND> target_{nullptr};
    inline static std::atomic<DWORD> thread_{0};
};
}
