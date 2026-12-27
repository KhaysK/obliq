#include "platform/windows/widget_ui/screen_frame.h"
#include "platform/windows/display_monitors.h"
#include "platform/windows/lume_window_ids.h"
#include "platform/windows/widget_ui/desktop_level.h"
#include "platform/windows/widget_ui/layered_surface.h"
#include "platform/windows/widget_ui/style.h"
#include "platform/windows/widget_ui/widget_corner.h"
#include "platform/windows/widget_ui/window_layer_policy.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>
namespace lume::platform::windows {
namespace {
constexpr wchar_t kClass[] = L"ObliqScreenFrame";
constexpr UINT kRebuild = WM_APP + 0x641;
}
struct ScreenFrame::State {
    HINSTANCE instance;
    std::vector<HWND> strips;
    std::uint32_t shown = 0;
    bool rebuilding = false;
    explicit State(HINSTANCE value) : instance(value) {}
    void Clear() {
        for (const auto strip : std::exchange(strips, {})) { SetWindowLongPtrW(strip, GWLP_USERDATA, 0); DestroyWindow(strip); }
    }
    // Four strips instead of one picture as large as the screen.
    void Strip(const RECT& area, const RECT& part, float edge, float corner, std::uint32_t rgb) {
        if (part.right <= part.left || part.bottom <= part.top) return;
        const HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"", WS_POPUP,
            part.left, part.top, 1, 1, nullptr, nullptr, instance, this);
        if (!window) return;
        strips.push_back(window);
        window_layer::Register(window, window_layer::Kind::Desktop);
        SetPropW(window, lume::window_ids::DesktopWidgetProp, reinterpret_cast<HANDLE>(1));
        SetPropW(window, lume::window_ids::DesktopBottomProp, reinterpret_cast<HANDLE>(1));
        WidgetBitmap bitmap;
        bitmap.width = static_cast<unsigned>(part.right - part.left); bitmap.height = static_cast<unsigned>(part.bottom - part.top);
        bitmap.pixels.resize(static_cast<std::size_t>(bitmap.width) * bitmap.height);
        const float left = static_cast<float>(area.left) + edge + corner, right = static_cast<float>(area.right) - edge - corner,
                    top = static_cast<float>(area.top) + edge + corner, bottom = static_cast<float>(area.bottom) - edge - corner;
        for (unsigned y = 0; y < bitmap.height; ++y) for (unsigned x = 0; x < bitmap.width; ++x) {
            const float px = static_cast<float>(part.left) + static_cast<float>(x) + .5f, py = static_cast<float>(part.top) + static_cast<float>(y) + .5f;
            // The distance outside the round opening, softened over one pixel.
            const float dx = std::max({left - px, px - right, 0.f}), dy = std::max({top - py, py - bottom, 0.f});
            const float cover = std::clamp(std::sqrt(dx * dx + dy * dy) - corner + .5f, 0.f, 1.f);
            const auto alpha = static_cast<std::uint32_t>(std::lround(cover * 255));
            const auto part8 = [&](int shift) { return (((rgb >> shift) & 255) * alpha + 127) / 255 << shift; };
            bitmap.pixels[static_cast<std::size_t>(y) * bitmap.width + x] = alpha << 24 | part8(16) | part8(8) | part8(0);
        }
        LayeredSurface surface; const POINT at{part.left, part.top};
        if (!surface.Present(window, bitmap, &at)) return;
        ShowWindow(window, SW_SHOWNOACTIVATE);
        desktop_level::Place(window, true);
    }
    void Build() {
        rebuilding = false; Clear();
        const auto& s = style::Current(); shown = style::Generation();
        if (!s.themed || s.screenEdge <= 0) return;
        WNDCLASSEXW wc{sizeof(wc)}; wc.hInstance = instance; wc.lpfnWndProc = Procedure; wc.lpszClassName = kClass; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
        for (const auto& monitor : ConnectedDisplayMonitors()) {
            // Inside the work area: the taskbar stays outside the frame.
            const RECT& area = monitor.work;
            const POINT middle{(area.left + area.right) / 2, (area.top + area.bottom) / 2};
            const float scale = static_cast<float>(MonitorDpi(middle)) / 96;
            const float edge = std::round(s.screenEdge * scale), corner = std::round(s.window * scale);
            const LONG deep = static_cast<LONG>(edge + corner) + 1, thin = static_cast<LONG>(edge);
            if (area.right - area.left <= 2 * deep || area.bottom - area.top <= 2 * deep) continue;
            Strip(area, {area.left, area.top, area.right, area.top + deep}, edge, corner, s.panel);
            Strip(area, {area.left, area.bottom - deep, area.right, area.bottom}, edge, corner, s.panel);
            Strip(area, {area.left, area.top + deep, area.left + thin, area.bottom - deep}, edge, corner, s.panel);
            Strip(area, {area.right - thin, area.top + deep, area.right, area.bottom - deep}, edge, corner, s.panel);
        }
    }
    // A hidden probe has the scale of the screen it stands on.
    unsigned MonitorDpi(POINT at) const {
        const HWND probe = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"", WS_POPUP, at.x, at.y, 1, 1, nullptr, nullptr, instance, nullptr);
        const unsigned dpi = probe ? GetDpiForWindow(probe) : 0;
        if (probe) DestroyWindow(probe);
        return dpi ? dpi : 96;
    }
    static LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
        if (message == WM_NCCREATE) SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto* self = reinterpret_cast<State*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (message == WM_NCHITTEST) return HTTRANSPARENT;
        if (message == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        if (message == WM_NCDESTROY) desktop_level::Forget(window);
        if (!self) return DefWindowProcW(window, message, w, l);
        if (message == desktop_level::Message()) { desktop_level::Place(window, false); return 0; }
        if (message == WM_WINDOWPOSCHANGING) desktop_level::Changing(l);
        const bool changed = message == WM_DISPLAYCHANGE || message == WM_DPICHANGED || (message == WM_SETTINGCHANGE && w == SPI_SETWORKAREA);
        // Every strip hears of it; the first one asks for new strips.
        if (changed && !self->rebuilding) self->rebuilding = PostMessageW(window, kRebuild, 0, 0) != FALSE;
        if (message == kRebuild) { self->Build(); return 0; }
        return DefWindowProcW(window, message, w, l);
    }
};
ScreenFrame::ScreenFrame(HINSTANCE instance) : state_(std::make_unique<State>(instance)) {}
ScreenFrame::~ScreenFrame() { state_->Clear(); }
void ScreenFrame::Sync() { if (state_->shown != style::Generation()) state_->Build(); }
}  // namespace lume::platform::windows
