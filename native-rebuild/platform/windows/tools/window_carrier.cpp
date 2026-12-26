#include "platform/windows/tools/window_carrier.h"
#include "core/tools/landing.h"
#include "platform/windows/tools/flyout_window.h"
#include "platform/windows/widget_ui/style.h"
#include "platform/windows/widget_ui/windows_theme.h"
#include <shellscalingapi.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace lume::platform::windows::tools {
namespace {
constexpr wchar_t Class[] = L"UyutWindowCarrier";
int DpiOf(HMONITOR monitor) { UINT x = 96, y = 96; GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &x, &y); return static_cast<int>(x ? x : 96); }
}
WindowCarrier::~WindowCarrier() { End(false); }
bool WindowCarrier::Start(HWND source, std::function<bool(POINT)> stay) {
    if (Active() || !IsWindow(source)) return false;
    WNDCLASSEXW wc{sizeof(wc)}; wc.hInstance = instance_; wc.lpfnWndProc = Procedure; wc.lpszClassName = Class; wc.hCursor = LoadCursorW(nullptr, IDC_SIZEALL);
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    constexpr DWORD ex = WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    frame_ = CreateWindowExW(ex | WS_EX_TRANSPARENT, Class, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance_, nullptr);
    picture_ = CreateWindowExW(ex, Class, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance_, this);
    source_ = source; stay_ = std::move(stay); canvas_ = std::make_unique<WidgetCanvas>(); landing_.reset(); drawn_ = {};
    if (!picture_ || !frame_) { End(false); return false; }
    SIZE full{}; 
    if (SUCCEEDED(DwmRegisterThumbnail(picture_, source_, &thumbnail_))) DwmQueryThumbnailSourceSize(thumbnail_, &full); else thumbnail_ = nullptr;
    if (full.cx <= 0 || full.cy <= 0 || IsIconic(source_)) full = {16, 10};
    const double fit = std::min(240. / full.cx, 170. / full.cy);
    size_ = {static_cast<LONG>(std::max(60., full.cx * fit)), static_cast<LONG>(std::max(40., full.cy * fit))};
    SetCapture(picture_);
    Follow();
    ShowWindow(picture_, SW_SHOWNOACTIVATE);
    return GetCapture() == picture_;
}
// A maximized window stays maximized and a full-screen one full-screen, so on
// the screen they are on they go nowhere. Others keep their size.
std::optional<WindowCarrier::Landing> WindowCarrier::At(POINT at) const {
    WINDOWPLACEMENT p{sizeof(p)}; if (!GetWindowPlacement(source_, &p)) return {};
    const HMONITOR was = MonitorFromWindow(source_, MONITOR_DEFAULTTONEAREST), to = MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST);
    MONITORINFO old{sizeof(old)}, next{sizeof(next)}; if (!GetMonitorInfoW(was, &old) || !GetMonitorInfoW(to, &next)) return {};
    const bool hidden = IsIconic(source_) != FALSE, maximized = IsZoomed(source_) || (hidden && (p.flags & WPF_RESTORETOMAXIMIZED));
    if (maximized && !hidden && was == to) return {};
    RECT place = p.rcNormalPosition; LONG edge[4]{};
    if (!hidden && !maximized) {
        if (!GetWindowRect(source_, &place)) return {};
        if (EqualRect(&place, &old.rcMonitor)) return was == to ? std::nullopt : std::optional<Landing>({next.rcMonitor, next.rcMonitor, false});
        // The invisible edges that are there to be grabbed.
        RECT seen{};
        if (SUCCEEDED(DwmGetWindowAttribute(source_, DWMWA_EXTENDED_FRAME_BOUNDS, &seen, sizeof(seen)))) {
            const LONG found[]{seen.left - place.left, seen.top - place.top, place.right - seen.right, place.bottom - seen.bottom};
            for (int i = 0; i < 4; ++i) edge[i] = std::max(0L, found[i]);
        }
    }
    const int a = DpiOf(to), b = DpiOf(was); for (auto& value : edge) value = MulDiv(value, a, b);
    const int width = MulDiv(place.right - place.left, a, b) - edge[0] - edge[2], height = MulDiv(place.bottom - place.top, a, b) - edge[1] - edge[3];
    const auto land = lume::tools::Land(width, height, at.x, at.y, {next.rcWork.left, next.rcWork.top, next.rcWork.right, next.rcWork.bottom});
    Landing out; out.maximized = maximized; out.seen = maximized ? next.rcWork : RECT{land.left, land.top, land.right, land.bottom};
    out.place = {land.left - edge[0], land.top - edge[1], land.right + edge[2], land.bottom + edge[3]};
    return out;
}
void WindowCarrier::Follow() {
    POINT at{}; if (!picture_ || !GetCursorPos(&at)) return;
    const HMONITOR monitor = MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST); const int dpi = DpiOf(monitor); const auto& s = style::Current();
    const float width = static_cast<float>(size_.cx) + 12, height = static_cast<float>(size_.cy) + 12;
    const SIZE pixels{MulDiv(static_cast<int>(width), dpi, 96), MulDiv(static_cast<int>(height), dpi, 96)};
    POINT corner{at.x - pixels.cx / 2, at.y - pixels.cy / 2};
    if (drawn_.cx != pixels.cx || drawn_.cy != pixels.cy) {
        WidgetBitmap bitmap;
        if (canvas_->Begin(width, height, static_cast<unsigned>(dpi))) {
            canvas_->Rounded({0, 0, width, height}, s.item, s.panel, .92f);
            if (canvas_->Finish(bitmap) && pictureSurface_.Present(picture_, bitmap, &corner)) drawn_ = pixels;
        }
        if (thumbnail_) {
            DWM_THUMBNAIL_PROPERTIES p{}; p.dwFlags = DWM_TNP_VISIBLE | DWM_TNP_RECTDESTINATION | DWM_TNP_OPACITY; p.fVisible = TRUE; p.opacity = 235;
            const int inset = MulDiv(6, dpi, 96); p.rcDestination = {inset, inset, pixels.cx - inset, pixels.cy - inset}; DwmUpdateThumbnailProperties(thumbnail_, &p);
        }
    } else SetWindowPos(picture_, HWND_TOPMOST, corner.x, corner.y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
    const bool home = stay_ && stay_(at);
    landing_ = home ? std::nullopt : At(at);
    if (!landing_) { ShowWindow(frame_, SW_HIDE); return; }
    const auto& r = landing_->seen; const float unit = 96.f / static_cast<float>(dpi), w = static_cast<float>(r.right - r.left) * unit, h = static_cast<float>(r.bottom - r.top) * unit;
    // Its size changes only with the monitor; usually it just moves.
    if (static_cast<LONG>(frameSurface_.Width()) != r.right - r.left || static_cast<LONG>(frameSurface_.Height()) != r.bottom - r.top || !IsWindowVisible(frame_)) {
        const auto accent = s.accent ? s.accent : WindowsTheme().accent; WidgetBitmap bitmap;
        if (canvas_->Begin(w, h, static_cast<unsigned>(dpi))) {
            canvas_->Rounded({0, 0, w, h}, 10, accent, .22f);
            for (const auto& line : {std::array{5.f, 1.f, w - 5, 1.f}, std::array{5.f, h - 1, w - 5, h - 1}, std::array{1.f, 5.f, 1.f, h - 5}, std::array{w - 1, 5.f, w - 1, h - 5}}) canvas_->Line(line[0], line[1], line[2], line[3], accent, .9f, 2);
            POINT to{r.left, r.top}; if (canvas_->Finish(bitmap)) frameSurface_.Present(frame_, bitmap, &to);
        }
    }
    SetWindowPos(frame_, picture_, r.left, r.top, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
bool WindowCarrier::Put(HWND window, const Landing& to) {
    const auto& r = to.place;
    if (IsIconic(window) || IsZoomed(window)) {
        WINDOWPLACEMENT p{sizeof(p)}; p.flags = WPF_ASYNCWINDOWPLACEMENT; p.showCmd = SW_SHOWNOACTIVATE; p.rcNormalPosition = r;
        if (!SetWindowPlacement(window, &p)) return false;
    }
    // On a screen with another scale it changes its size by itself, so it is told twice.
    for (int i = 0; i < 2; ++i) if (!SetWindowPos(window, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS)) return false;
    if (to.maximized) ShowWindowAsync(window, SW_MAXIMIZE);
    return true;
}
void WindowCarrier::End(bool drop) {
    const HWND source = std::exchange(source_, nullptr); const auto landing = std::exchange(landing_, {});
    if (thumbnail_) DwmUnregisterThumbnail(std::exchange(thumbnail_, nullptr));
    if (const auto old = std::exchange(picture_, nullptr)) { SetWindowLongPtrW(old, GWLP_USERDATA, 0); if (GetCapture() == old) ReleaseCapture(); DestroyWindow(old); }
    if (const auto old = std::exchange(frame_, nullptr)) DestroyWindow(old);
    pictureSurface_.Release(); frameSurface_.Release(); canvas_.reset(); stay_ = {};
    if (!drop || !landing || !IsWindow(source)) return;
    if (Put(source, *landing)) { EarnForeground(); SetForegroundWindow(source); }
}
LRESULT CALLBACK WindowCarrier::Procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* self = reinterpret_cast<WindowCarrier*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (self) switch (message) {
    case WM_MOUSEMOVE: if (w & MK_LBUTTON) self->Follow(); else self->End(false); return 0;
    case WM_LBUTTONUP: self->Follow(); self->End(true); return 0;
    case WM_RBUTTONDOWN: case WM_CANCELMODE: self->End(false); return 0;
    case WM_CAPTURECHANGED: if (reinterpret_cast<HWND>(l) != window) self->End(false); return 0;
    default: break;
    }
    return DefWindowProcW(window, message, w, l);
}
}
