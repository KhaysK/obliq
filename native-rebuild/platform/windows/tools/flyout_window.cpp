#include "platform/windows/tools/flyout_window.h"
#include "platform/windows/material/acrylic_background.h"
#include "platform/windows/rounded_window_surface.h"
#include "platform/windows/widget_ui/window_layer_policy.h"
#include "platform/windows/widget_ui/windows_theme.h"
#include <windowsx.h>
#include <algorithm>
#include <cmath>

namespace lume::platform::windows::tools {
namespace {
constexpr UINT_PTR ContactTimer = 0x7f01, GlassTimer = 0x7f02;
}
void EarnForeground() {
    INPUT nothing{}; nothing.type = INPUT_MOUSE;
    SendInput(1, &nothing, sizeof(nothing));
}
FlyoutWindow::FlyoutWindow(HINSTANCE instance, const wchar_t* className) : instance_(instance), class_(className) {}
FlyoutWindow::~FlyoutWindow() {
    shown_ = false;
    material_.Detach();
    if (const auto old = std::exchange(window_, nullptr)) {
        ForgetAcrylicWindow(old);
        SetWindowLongPtrW(old, GWLP_USERDATA, 0);
        DestroyWindow(old);
    }
}
unsigned FlyoutWindow::Dpi() const { return window_ ? GetDpiForWindow(window_) : GetDpiForSystem(); }
std::uint32_t FlyoutWindow::Accent() const {
    const auto own = style::Current().accent;
    return own ? own : WindowsTheme().accent;
}
RECT FlyoutWindow::Pixels(WidgetRect r) const {
    const float unit = static_cast<float>(Dpi()) / 96;
    const auto px = [unit](float v) { return static_cast<LONG>(std::lround(v * unit)); };
    return {px(r.x), px(r.y), px(r.x + r.width), px(r.y + r.height)};
}
void FlyoutWindow::Place() {
    MONITORINFO monitor{sizeof(monitor)};
    if (!GetMonitorInfoW(MonitorFromPoint(near_, MONITOR_DEFAULTTONEAREST), &monitor)) return;
    const auto& work = monitor.rcWork;
    // On the right screen first: its scale decides the size.
    if (MonitorFromWindow(window_, MONITOR_DEFAULTTONULL) != MonitorFromPoint(near_, MONITOR_DEFAULTTONEAREST))
        SetWindowPos(window_, HWND_TOPMOST, work.left, work.top, 1, 1, SWP_NOACTIVATE);
    const int dpi = static_cast<int>(Dpi());
    const LONG margin = MulDiv(16, dpi, 96);
    const SIZE room{MulDiv(work.right - work.left - 2 * margin, 96, dpi), MulDiv(work.bottom - work.top - 2 * margin, 96, dpi)};
    auto size = Measure(room);
    size.cx = MulDiv(std::clamp(size.cx, 1L, std::max(1L, room.cx)), dpi, 96);
    size.cy = MulDiv(std::clamp(size.cy, 1L, std::max(1L, room.cy)), dpi, 96);
    bool top = false; const float at = Anchor(top);
    LONG y = work.top + static_cast<LONG>(std::lround(static_cast<float>(work.bottom - work.top) * at)) - (top ? 0 : size.cy / 2);
    y = std::clamp(y, work.top + margin, std::max(work.top + margin, work.bottom - margin - size.cy));
    SetWindowPos(window_, HWND_TOPMOST, work.left + (work.right - work.left - size.cx) / 2, y, size.cx, size.cy, SWP_NOACTIVATE);
}
bool FlyoutWindow::Open(Look look, POINT point) {
    if (!window_) {
        WNDCLASSEXW wc{sizeof(wc)};
        wc.hInstance = instance_; wc.lpfnWndProc = Procedure; wc.lpszClassName = class_; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
        window_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED | (TakesFocus() ? 0 : WS_EX_NOACTIVATE), class_,
            Title().c_str(), WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance_, this);
        if (!window_) return false;
        window_layer::Register(window_, window_layer::Kind::ExplicitTool);
    }
    // Lists of words over whatever is open: clear glass lets the words below through,
    // so these windows are frosted wherever the rest is glass.
    look_ = style::Themed() ? Look::Acrylic : look == Look::Liquid ? Look::Frosted : look; near_ = point; fallback_ = false; hover_ = pressed_ = Nothing; shown_ = true;
    SetWindowTextW(window_, Title().c_str());
    ConfigureRoundedWindow(window_, style::Current().window * static_cast<float>(Dpi()) / 96.f, true);
    GetCursorPos(&pointer_);
    canvas_ = std::make_unique<WidgetCanvas>();
    Place();
    if (!Render()) { Close(); return false; }
    ShowWindow(window_, SW_SHOWNOACTIVATE);
    if (TakesFocus()) { EarnForeground(); SetForegroundWindow(window_); SetFocus(window_); }
    if (!shown_) return false;
    if (Glass()) { SetTimer(window_, ContactTimer, 33, nullptr); SetTimer(window_, GlassTimer, 1200, nullptr); CheckGlass(false); }
    Shown();
    return shown_;
}
void FlyoutWindow::Close() {
    if (!shown_) return;
    shown_ = false;
    ShowWindow(window_, SW_HIDE);
    KillTimer(window_, ContactTimer); KillTimer(window_, GlassTimer);
    if (GetCapture() == window_) ReleaseCapture();
    Closed();
    material_.Detach(); canvas_.reset(); surface_.Release(); hits_.clear(); mask_ = {};
}
void FlyoutWindow::Refresh() { if (shown_ && !drawing_) Render(); }
void FlyoutWindow::Resize() { if (shown_) { Place(); Render(); } }
bool FlyoutWindow::Render() {
    if (!window_ || !shown_ || !canvas_) return false;
    RECT client{}; GetClientRect(window_, &client);
    const auto dpi = Dpi();
    const float width = static_cast<float>(client.right) * 96 / static_cast<float>(dpi), height = static_cast<float>(client.bottom) * 96 / static_cast<float>(dpi);
    const auto& s = style::Current();
    drawing_ = true;
    struct Done { bool& flag; ~Done() { flag = false; } } done{drawing_};
    if (!canvas_->Begin(width, height, dpi)) return false;
    if (look_ == Look::Acrylic) PaintAcrylic(*canvas_, window_, glass_scope::Dock, {0, 0, width, height}, s.window);
    else canvas_->Rounded({0, 0, width, height}, s.window, s.panel, Glass() ? .78f : 1.f);
    hits_.clear();
    Draw(width, height);
    WidgetBitmap bitmap;
    if (!canvas_->Finish(bitmap)) return false;
    frame_ = std::move(bitmap);
    if (!Glass()) return surface_.Present(window_, frame_);
    // The material shows glass and controls in one frame; this window only
    // keeps an almost clear surface that takes the mouse.
    if (mask_.width != frame_.width || mask_.height != frame_.height) {
        mask_.width = frame_.width; mask_.height = frame_.height; mask_.pixels.resize(frame_.pixels.size());
        for (std::size_t i = 0; i < frame_.pixels.size(); ++i) mask_.pixels[i] = (frame_.pixels[i] >> 24) ? 0x01000000u : 0;
    }
    if (!surface_.Present(window_, mask_)) return false;
    if (++content_ == 0) ++content_;
    if (UpdateGlass()) return true;
    fallback_ = true; material_.Detach(); drawing_ = false;
    return Render();
}
bool FlyoutWindow::UpdateGlass() {
    if (!shown_ || !Glass() || frame_.pixels.empty()) return false;
    LumeMaterialParameters p{};
    p.size = sizeof(p); p.owner = window_;
    p.frosted = look_ == Look::Frosted; p.opticalProfile = look_ == Look::Frosted ? 1u : 3u;
    p.studioScope = glass_scope::Dock;
    p.opacityEnabled = 1; p.opacity = 1; p.lightForeground = 1; p.cornerRadius = style::Current().window;
    RECT rect{}; GetClientRect(window_, &rect);
    const float unit = 96.f / static_cast<float>(Dpi()), width = static_cast<float>(rect.right) * unit, height = static_cast<float>(rect.bottom) * unit;
    p.contentEnabled = 1; p.contentWidth = width; p.contentHeight = height;
    p.contentPixels = frame_.pixels.data(); p.contentPixelWidth = frame_.width; p.contentPixelHeight = frame_.height; p.contentGeneration = content_;
    MaterialContact(window_, width, height, Dpi(), p.contactX, p.contactY);
    BOOL animations = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animations, 0); p.reducedMotion = !animations;
    return material_.State() == WidgetMaterialState::Detached ? material_.Attach(p) : material_.Update(p);
}
void FlyoutWindow::CheckGlass(bool expired) {
    if (!shown_ || !Glass()) return;
    const auto status = material_.Status();
    const bool ready = status.frameReady && status.frames;
    if (status.failed || (expired && !ready)) {
        fallback_ = true; material_.Detach(); KillTimer(window_, ContactTimer); KillTimer(window_, GlassTimer); Render();
    } else if (ready) KillTimer(window_, GlassTimer);
}
int FlyoutWindow::At(LPARAM l) const {
    const float unit = 96.f / static_cast<float>(Dpi()), x = static_cast<float>(GET_X_LPARAM(l)) * unit, y = static_cast<float>(GET_Y_LPARAM(l)) * unit;
    for (auto hit = hits_.rbegin(); hit != hits_.rend(); ++hit)
        if (x >= hit->rect.x && y >= hit->rect.y && x < hit->rect.x + hit->rect.width && y < hit->rect.y + hit->rect.height) return hit->id;
    return Nothing;
}
std::wstring FlyoutWindow::Fit(const std::wstring& text, float width, float size, bool bold) {
    if (canvas_->MeasureText(text, size, bold) <= width) return text;
    std::size_t low = 0, high = text.size();
    while (low < high) {
        const auto middle = (low + high + 1) / 2;
        if (canvas_->MeasureText(text.substr(0, middle) + L"…", size, bold) <= width) low = middle; else high = middle - 1;
    }
    if (low && text[low - 1] >= 0xd800 && text[low - 1] <= 0xdbff) --low;
    return text.substr(0, low) + L"…";
}
void FlyoutWindow::Text(const std::wstring& text, WidgetRect rect, float size, float alpha, bool bold, WidgetTextAlign align) {
    const auto& s = style::Current();
    const auto shown = Fit(text, rect.width, size, bold);
    if (s.textShadow && Glass() && look_ == Look::Liquid) { auto below = rect; below.y += 1; canvas_->Text(shown, below, size, 0x000000, alpha * .5f, bold, align); }
    canvas_->Text(shown, rect, size, s.text, alpha, bold, align);
}
void FlyoutWindow::Row(WidgetRect rect, float radius, bool active, bool hover) {
    const auto& s = style::Current();
    if (active) canvas_->Rounded(rect, radius, Accent(), .85f);
    else if (Glass() && look_ == Look::Liquid) canvas_->Rounded(rect, radius, s.veil, hover ? s.veilAlpha + .14f : s.veilAlpha);
    else canvas_->Rounded(rect, radius, s.ink, hover ? s.rowHover : s.row);
}
void FlyoutWindow::Field(WidgetRect rect, const std::wstring& text, std::size_t caret, std::size_t from, std::size_t to, const std::wstring& hint, bool caretVisible) {
    const auto& s = style::Current();
    constexpr float size = 17;
    Row(rect, s.item, false, false);
    const float cy = rect.y + rect.height / 2;
    canvas_->AnnularSector(rect.x + 23, cy - 1.5f, 5.5f, 7.2f, 0, 360, s.text, .7f);
    canvas_->Line(rect.x + 28, cy + 3.5f, rect.x + 33, cy + 8.5f, s.text, .7f, 1.8f);
    const WidgetRect area{rect.x + 46, rect.y, rect.width - 60, rect.height};
    if (text.empty()) Text(hint, area, size, s.faint);
    const auto before = [&](std::size_t at) { return at ? canvas_->MeasureText(text.substr(0, at), size, false) : 0.f; };
    const float at = before(caret), shift = std::max(0.f, at - area.width + 4);
    if (!canvas_->PushClip(area)) return;
    if (from != to) canvas_->Rounded({area.x + before(from) - shift, cy - 12, before(to) - before(from), 24}, 3, Accent(), .55f);
    if (!text.empty()) canvas_->Text(text, {area.x - shift, area.y, before(text.size()) + 8, area.height}, size, s.text, 1, false);
    if (caretVisible) canvas_->Rounded({area.x + at - shift, cy - 11, 1.6f, 22}, .8f, s.text);
    canvas_->PopClip();
}
LRESULT CALLBACK FlyoutWindow::Procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    auto* self = reinterpret_cast<FlyoutWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        self = static_cast<FlyoutWindow*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        self->window_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    return self ? self->Handle(message, w, l) : DefWindowProcW(window, message, w, l);
}
LRESULT FlyoutWindow::Handle(UINT message, WPARAM w, LPARAM l) {
    if (const auto own = Message(message, w, l)) return *own;
    const HWND window = window_;
    switch (message) {
    case WM_PAINT: { PAINTSTRUCT paint{}; BeginPaint(window, &paint); EndPaint(window, &paint); Refresh(); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEACTIVATE: if (!TakesFocus()) return MA_NOACTIVATE; break;
    case WM_MOUSEMOVE: {
        // Appearing under a resting pointer is not pointing at something.
        POINT now{}; GetCursorPos(&now);
        if (now.x == pointer_.x && now.y == pointer_.y) return 0;
        const int id = At(l);
        TRACKMOUSEEVENT leave{sizeof(leave), TME_LEAVE, window, 0}; TrackMouseEvent(&leave);
        if (id != hover_) { hover_ = id; Hovered(id); Refresh(); }
        return 0;
    }
    case WM_MOUSELEAVE: if (hover_ != Nothing) { hover_ = Nothing; Refresh(); } return 0;
    case WM_LBUTTONDOWN: case WM_MBUTTONDOWN: pressed_ = At(l); return 0;
    case WM_LBUTTONUP: case WM_MBUTTONUP: {
        const int id = At(l);
        if (std::exchange(pressed_, Nothing) == id && id != Nothing && shown_) Clicked(id, message == WM_MBUTTONUP);
        return 0;
    }
    case WM_MOUSEWHEEL: Wheel(-GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (KeyDown(static_cast<UINT>(w))) return 0;
        if (w == VK_ESCAPE) { Close(); return 0; }
        break;
    case WM_CHAR: Character(static_cast<wchar_t>(w)); return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && shown_ && TakesFocus()) Close(); return 0;
    case WM_TIMER:
        if (w == ContactTimer) {
            POINT now{}; GetCursorPos(&now);
            static POINT last{};
            if (shown_ && (now.x != last.x || now.y != last.y)) { last = now; UpdateGlass(); }
        } else if (w == GlassTimer) CheckGlass(true);
        else Timer(w);
        return 0;
    case LumeAcrylicChangedMessage: if (look_ == Look::Acrylic) Refresh(); return 0;
    case LumeMaterialStatusChangedMessage: CheckGlass(false); return 0;
    case WM_DPICHANGED: if (shown_) Resize(); return 0;
    case WM_CLOSE: Close(); return 0;
    case WM_NCDESTROY: SetWindowLongPtrW(window, GWLP_USERDATA, 0); window_ = nullptr; shown_ = false; break;
    default: break;
    }
    return DefWindowProcW(window, message, w, l);
}
}  // namespace lume::platform::windows::tools
