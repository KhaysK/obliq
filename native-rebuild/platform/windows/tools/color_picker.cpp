#include "platform/windows/tools/color_picker.h"
#include "platform/windows/widget_ui/style.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <utility>

namespace lume::platform::windows::tools {
namespace {
constexpr wchar_t Class[] = L"UyutColorPicker";
constexpr UINT Changed = WM_APP + 0x6e1;
constexpr int Cells = 11, Cell = 11;              // An odd number, so that one is in the middle.
constexpr float Side = Cells * Cell, Margin = 10, Width = Side + 2 * Margin, Height = Side + 2 * Margin + 26;
}
ColorPicker::ColorPicker(HINSTANCE instance) : instance_(instance) {}
ColorPicker::~ColorPicker() { done_ = {}; Finish({}); }
// Reading a pixel can take a whole frame, and every movement of the mouse waits
// for a hook. So the hooks only decide and tell; the window looks.
LRESULT CALLBACK ColorPicker::Mouse(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION && state_ == Looking) {
        // Press and release are both ours, so nothing under the pointer is clicked.
        if (w == WM_LBUTTONDOWN || w == WM_RBUTTONDOWN) return 1;
        if (w == WM_LBUTTONUP || w == WM_RBUTTONUP) { state_ = w == WM_LBUTTONUP ? Taken : Dropped; PostMessageW(target_, Changed, 0, 0); return 1; }
    }
    return CallNextHookEx(nullptr, code, w, l);
}
LRESULT CALLBACK ColorPicker::Keys(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION && state_ == Looking && reinterpret_cast<const KBDLLHOOKSTRUCT*>(l)->vkCode == VK_ESCAPE) {
        state_ = Dropped; PostMessageW(target_, Changed, 0, 0); return 1;
    }
    return CallNextHookEx(nullptr, code, w, l);
}
bool ColorPicker::Start(bool english, Done done) {
    if (window_ || thread_) return false;
    WNDCLASSEXW wc{sizeof(wc)}; wc.hInstance = instance_; wc.lpfnWndProc = Procedure; wc.lpszClassName = Class;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    window_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, Class, L"",
        WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance_, this);
    if (!window_) return false;
    done_ = std::move(done); english_ = english; canvas_ = std::make_unique<WidgetCanvas>(); last_ = {LONG_MIN, LONG_MIN};
    target_ = window_; state_ = Looking;
    const HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    hooks_ = std::thread([ready] {
        MSG queue{}; PeekMessageW(&queue, nullptr, WM_USER, WM_USER, PM_NOREMOVE); thread_ = GetCurrentThreadId();
        const auto mouse = SetWindowsHookExW(WH_MOUSE_LL, Mouse, GetModuleHandleW(nullptr), 0), keys = SetWindowsHookExW(WH_KEYBOARD_LL, Keys, GetModuleHandleW(nullptr), 0);
        if (!mouse) { state_ = Dropped; PostMessageW(target_, Changed, 0, 0); }
        if (ready) SetEvent(ready);
        while (GetMessageW(&queue, nullptr, 0, 0) > 0) {}
        if (mouse) UnhookWindowsHookEx(mouse);
        if (keys) UnhookWindowsHookEx(keys);
        thread_ = 0;
    });
    if (ready) { WaitForSingleObject(ready, 2000); CloseHandle(ready); }
    Follow();
    ShowWindow(window_, SW_SHOWNOACTIVATE);
    SetTimer(window_, 1, 15, nullptr);
    return true;
}
void ColorPicker::Follow() {
    POINT at{}; if (!window_ || !canvas_ || !GetCursorPos(&at)) return;
    std::array<std::uint32_t, Cells * Cells> pixels{};
    BITMAPINFO info{}; info.bmiHeader = {sizeof(BITMAPINFOHEADER), Cells, -Cells, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr; const HDC screen = GetDC(nullptr), memory = CreateCompatibleDC(screen);
    const HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bitmap && bits) {
        const auto old = SelectObject(memory, bitmap);
        BitBlt(memory, 0, 0, Cells, Cells, screen, at.x - Cells / 2, at.y - Cells / 2, SRCCOPY); GdiFlush();
        std::copy_n(static_cast<const std::uint32_t*>(bits), pixels.size(), pixels.begin());
        SelectObject(memory, old);
    }
    if (bitmap) DeleteObject(bitmap);
    DeleteDC(memory); ReleaseDC(nullptr, screen);
    color_ = pixels[pixels.size() / 2] & 0xffffff;
    const HMONITOR monitor = MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST); MONITORINFO area{sizeof(area)}; GetMonitorInfoW(monitor, &area);
    if (MonitorFromWindow(window_, MONITOR_DEFAULTTONULL) != monitor) SetWindowPos(window_, HWND_TOPMOST, at.x, at.y, 1, 1, SWP_NOACTIVATE);
    const unsigned dpi = GetDpiForWindow(window_);
    auto& c = *canvas_; const auto& s = style::Current();
    if (!c.Begin(Width, Height, dpi)) return;
    c.Rounded({0, 0, Width, Height}, s.item, s.panel, .98f);
    c.Raw(true);  // From here on true colours, whatever theme is on.
    for (int y = 0; y < Cells; ++y) for (int x = 0; x < Cells; ++x)
        c.Rounded({Margin + static_cast<float>(x * Cell), Margin + static_cast<float>(y * Cell), Cell + .5f, Cell + .5f}, 0, pixels[static_cast<std::size_t>(y * Cells + x)] & 0xffffff);
    const float mid = Margin + static_cast<float>(Cells / 2 * Cell);
    // A frame that shows on every colour.
    for (const auto& [grow, rgb] : {std::pair{1.5f, 0x000000u}, std::pair{0.f, 0xffffffu}}) {
        const float a = mid - grow, b = mid + Cell + grow;
        c.Line(a, a, b, a, rgb, 1, 1.5f); c.Line(b, a, b, b, rgb, 1, 1.5f); c.Line(b, b, a, b, rgb, 1, 1.5f); c.Line(a, b, a, a, rgb, 1, 1.5f);
    }
    wchar_t text[16]{}; swprintf(text, 16, L"#%06X", color_);
    c.Rounded({Margin, Side + Margin + 9, 18, 18}, 5, color_);
    c.Raw(false);
    c.Text(text, {Margin + 26, Side + Margin + 6, Side - 26, 24}, 14, s.text, 1, true);
    WidgetBitmap frame; if (!c.Finish(frame)) return;
    const LONG gap = MulDiv(22, static_cast<int>(dpi), 96), w = static_cast<LONG>(frame.width), h = static_cast<LONG>(frame.height);
    POINT place{at.x + gap, at.y + gap};
    if (place.x + w > area.rcMonitor.right) place.x = at.x - gap - w;
    if (place.y + h > area.rcMonitor.bottom) place.y = at.y - gap - h;
    surface_.Present(window_, frame, &place);
}
void ColorPicker::Finish(std::optional<std::uint32_t> color) {
    state_ = Dropped;
    if (hooks_.joinable()) { if (const DWORD id = thread_) PostThreadMessageW(id, WM_QUIT, 0, 0); hooks_.join(); }
    if (const auto old = std::exchange(window_, nullptr)) { SetWindowLongPtrW(old, GWLP_USERDATA, 0); DestroyWindow(old); }
    target_ = nullptr; canvas_.reset(); surface_.Release();
    if (const auto done = std::exchange(done_, {})) done(color);
}
LRESULT CALLBACK ColorPicker::Procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* self = reinterpret_cast<ColorPicker*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (self && message == WM_TIMER) { self->Follow(); return 0; }
    if (self && message == Changed) { self->Follow(); self->Finish(state_ == Taken ? std::optional(self->color_) : std::nullopt); return 0; }
    return DefWindowProcW(window, message, w, l);
}
}
