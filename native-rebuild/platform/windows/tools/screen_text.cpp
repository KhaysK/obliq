#include "platform/windows/tools/screen_text.h"
#include "core/tools/reading.h"
#include "platform/windows/diagnostics/runtime_log.h"
#include "platform/windows/tools/flyout_window.h"
#include "platform/windows/widget_ui/style.h"
#include "platform/windows/widget_ui/windows_theme.h"
#include <unknwn.h>
#include <windowsx.h>
#include <robuffer.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>
#include <algorithm>
#include <cstring>
#include <utility>

namespace lume::platform::windows::tools {
namespace {
constexpr wchar_t Class[] = L"UyutScreenText";
void Put(HDC to, const capture::Image& image) {
    BITMAPINFO info{}; info.bmiHeader = {sizeof(BITMAPINFOHEADER), image.width, -image.height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    StretchDIBits(to, 0, 0, image.width, image.height, 0, 0, image.width, image.height, image.pixels.data(), &info, DIB_RGB_COLORS, SRCCOPY);
}
// Small letters are read much better twice as large.
capture::Image Larger(const capture::Image& in, int times) {
    capture::Image out; out.width = in.width * times; out.height = in.height * times; out.pixels.resize(static_cast<std::size_t>(out.width) * static_cast<std::size_t>(out.height));
    for (int y = 0; y < out.height; ++y) for (int x = 0; x < out.width; ++x) {
        const float fx = std::max(0.f, (static_cast<float>(x) + .5f) / static_cast<float>(times) - .5f), fy = std::max(0.f, (static_cast<float>(y) + .5f) / static_cast<float>(times) - .5f);
        const int ax = static_cast<int>(fx), ay = static_cast<int>(fy), bx = std::min(ax + 1, in.width - 1), by = std::min(ay + 1, in.height - 1); const float u = fx - static_cast<float>(ax), v = fy - static_cast<float>(ay);
        const auto at = [&](int px, int py) { return in.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(in.width) + static_cast<std::size_t>(px)]; };
        std::uint32_t pixel = 0xff000000;
        for (const int shift : {0, 8, 16}) {
            const auto c = [&](int px, int py) { return static_cast<float>((at(px, py) >> shift) & 255); };
            pixel |= static_cast<std::uint32_t>((c(ax, ay) * (1 - u) + c(bx, ay) * u) * (1 - v) + (c(ax, by) * (1 - u) + c(bx, by) * u) * v + .5f) << shift;
        }
        out.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(out.width) + static_cast<std::size_t>(x)] = pixel;
    }
    return out;
}
}
bool RegionPicker::Start(std::wstring hint, Done done) {
    if (window_) return false;
    if (!capture::GrabDesktop(screen_, origin_)) return false;
    dim_ = screen_; for (auto& pixel : dim_.pixels) pixel = 0xff000000 | (((pixel >> 16 & 255) * 9 / 16) << 16) | (((pixel >> 8 & 255) * 9 / 16) << 8) | ((pixel & 255) * 9 / 16);
    WNDCLASSEXW wc{sizeof(wc)}; wc.hInstance = instance_; wc.lpfnWndProc = Procedure; wc.lpszClassName = Class; wc.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    before_ = GetForegroundWindow(); hint_ = std::move(hint); done_ = std::move(done); dragging_ = false;
    window_ = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, Class, hint_.c_str(), WS_POPUP, origin_.x, origin_.y, screen_.width, screen_.height, nullptr, nullptr, instance_, this);
    if (!window_) { Close(); return false; }
    ShowWindow(window_, SW_SHOW); EarnForeground(); SetForegroundWindow(window_); SetFocus(window_); return true;
}
void RegionPicker::Close() {
    if (const auto old = std::exchange(window_, nullptr)) {
        SetWindowLongPtrW(old, GWLP_USERDATA, 0); if (GetCapture() == old) ReleaseCapture();
        const bool front = GetForegroundWindow() == old; DestroyWindow(old);
        if (front && before_ && IsWindow(before_)) SetForegroundWindow(before_);
    }
    before_ = nullptr; done_ = {}; screen_ = {}; dim_ = {};
}
RECT RegionPicker::Selected() const { return {std::min(from_.x, to_.x), std::min(from_.y, to_.y), std::max(from_.x, to_.x), std::max(from_.y, to_.y)}; }
void RegionPicker::Paint() {
    PAINTSTRUCT paint{}; const HDC screen = BeginPaint(window_, &paint);
    const HDC memory = CreateCompatibleDC(screen); const HBITMAP bitmap = CreateCompatibleBitmap(screen, screen_.width, screen_.height); const auto old = SelectObject(memory, bitmap);
    Put(memory, dim_);
    const auto& s = style::Current(); const auto rgb = s.accent ? s.accent : WindowsTheme().accent; const COLORREF accent = RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255);
    if (dragging_) {
        const RECT part = Selected(); const HRGN clip = CreateRectRgnIndirect(&part); SelectClipRgn(memory, clip); Put(memory, screen_); SelectClipRgn(memory, nullptr); DeleteObject(clip);
        const HBRUSH brush = CreateSolidBrush(accent); RECT frame = part; for (int i = 0; i < 2; ++i) { InflateRect(&frame, 1, 1); FrameRect(memory, &frame, brush); } DeleteObject(brush);
    } else {
        // What to do, on the screen the mouse is on.
        POINT at{}; GetCursorPos(&at); MONITORINFO area{sizeof(area)}; GetMonitorInfoW(MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST), &area); const int dpi = static_cast<int>(GetDpiForWindow(window_));
        LOGFONTW look{}; look.lfHeight = -MulDiv(15, dpi, 96); look.lfQuality = CLEARTYPE_QUALITY; wcscpy_s(look.lfFaceName, L"Segoe UI"); const HFONT font = CreateFontIndirectW(&look); const auto oldFont = SelectObject(memory, font);
        SIZE size{}; GetTextExtentPoint32W(memory, hint_.c_str(), static_cast<int>(hint_.size()), &size); const int pad = MulDiv(16, dpi, 96), tall = size.cy + pad, wide = size.cx + pad * 2;
        const int x = (area.rcMonitor.left + area.rcMonitor.right - wide) / 2 - origin_.x, y = area.rcMonitor.top - origin_.y + MulDiv(64, dpi, 96);
        const HBRUSH back = CreateSolidBrush(RGB(s.panel >> 16 & 255, s.panel >> 8 & 255, s.panel & 255)); const auto oldBrush = SelectObject(memory, back); const auto oldPen = SelectObject(memory, GetStockObject(NULL_PEN));
        RoundRect(memory, x, y, x + wide, y + tall, tall, tall); SelectObject(memory, oldPen); SelectObject(memory, oldBrush); DeleteObject(back);
        SetBkMode(memory, TRANSPARENT); SetTextColor(memory, RGB(s.text >> 16 & 255, s.text >> 8 & 255, s.text & 255)); TextOutW(memory, x + pad, y + pad / 2, hint_.c_str(), static_cast<int>(hint_.size()));
        SelectObject(memory, oldFont); DeleteObject(font);
    }
    BitBlt(screen, 0, 0, screen_.width, screen_.height, memory, 0, 0, SRCCOPY);
    SelectObject(memory, old); DeleteObject(bitmap); DeleteDC(memory); EndPaint(window_, &paint);
}
LRESULT CALLBACK RegionPicker::Procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* self = reinterpret_cast<RegionPicker*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!self || self->window_ != window) return DefWindowProcW(window, message, w, l);
    const POINT at{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
    switch (message) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: self->Paint(); return 0;
    case WM_LBUTTONDOWN: SetCapture(window); self->from_ = self->to_ = at; self->dragging_ = true; InvalidateRect(window, nullptr, FALSE); return 0;
    case WM_MOUSEMOVE: if (self->dragging_) { self->to_ = at; InvalidateRect(window, nullptr, FALSE); } return 0;
    case WM_LBUTTONUP: {
        if (!self->dragging_) return 0;
        self->to_ = at; const RECT part = self->Selected();
        if (part.right - part.left < 6 || part.bottom - part.top < 6) { self->dragging_ = false; ReleaseCapture(); InvalidateRect(window, nullptr, FALSE); return 0; }
        capture::Image image; const RECT whole{0, 0, self->screen_.width, self->screen_.height}; RECT seen{};
        if (IntersectRect(&seen, &part, &whole)) {
            image.width = seen.right - seen.left; image.height = seen.bottom - seen.top; image.pixels.reserve(static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height));
            for (LONG y = seen.top; y < seen.bottom; ++y) { const auto row = self->screen_.pixels.begin() + static_cast<std::ptrdiff_t>(y) * self->screen_.width; image.pixels.insert(image.pixels.end(), row + seen.left, row + seen.right); }
        }
        const auto done = std::move(self->done_); self->Close(); if (done && image.Valid()) done(std::move(image)); return 0;
    }
    case WM_RBUTTONUP: case WM_CLOSE: self->Close(); return 0;
    case WM_KEYDOWN: if (w == VK_ESCAPE) self->Close(); return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE) PostMessageW(window, WM_CLOSE, 0, 0); return 0;
    default: return DefWindowProcW(window, message, w, l);
    }
}
std::optional<std::wstring> ReadPicture(const capture::Image& source) {
    using namespace winrt::Windows::Media::Ocr; using namespace winrt::Windows::Graphics::Imaging;
    if (!source.Valid()) return std::wstring{};
    bool entered = false; std::optional<std::wstring> out;
    try { winrt::init_apartment(winrt::apartment_type::multi_threaded); entered = true; } catch (...) {}
    try {
        const int most = static_cast<int>(OcrEngine::MaxImageDimension()); int times = 1; while (times < 3 && std::max(source.width, source.height) * (times + 1) <= std::min(most, 4000)) ++times;
        if (std::max(source.width, source.height) > most) return std::wstring{};
        auto picture = Larger(source, times);
        const auto bytes = static_cast<std::uint32_t>(picture.pixels.size() * 4); winrt::Windows::Storage::Streams::Buffer buffer(bytes); std::uint8_t* data = nullptr;
        winrt::check_hresult(buffer.as<::Windows::Storage::Streams::IBufferByteAccess>()->Buffer(&data)); std::memcpy(data, picture.pixels.data(), bytes); buffer.Length(bytes);
        const auto bitmap = SoftwareBitmap::CreateCopyFromBuffer(buffer, BitmapPixelFormat::Bgra8, picture.width, picture.height, BitmapAlphaMode::Premultiplied);
        std::vector<std::wstring> readings;
        for (const auto& language : OcrEngine::AvailableRecognizerLanguages()) {
            const auto engine = OcrEngine::TryCreateFromLanguage(language); if (!engine) continue;
            std::wstring text;
            for (const auto& line : engine.RecognizeAsync(bitmap).get().Lines()) { const auto part = line.Text(); text += (text.empty() ? L"" : L"\r\n") + std::wstring(part.c_str(), part.size()); }
            readings.push_back(std::move(text)); if (readings.size() == 6) break;
        }
        if (!readings.empty()) out = lume::tools::BestReading(readings);
    } catch (const winrt::hresult_error& error) { diag::Log("tools", "screen-text-failed code=" + std::to_string(static_cast<unsigned>(error.code()))); out = std::wstring{}; } catch (...) { out = std::wstring{}; }
    if (entered) winrt::uninit_apartment();
    return out;
}
}
