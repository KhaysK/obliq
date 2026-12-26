#pragma once
#include "platform/windows/material/widget_material_runtime.h"
#include "platform/windows/widget_ui/layered_surface.h"
#include "platform/windows/widget_ui/style.h"
#include "platform/windows/widget_ui/widget_canvas.h"
#include <windows.h>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
enum class Look { Liquid, Frosted, Solid, Acrylic };
// A panel of ours in the middle of the screen: glass like the Dock's, rows to
// click, the keyboard. What it shows and does is up to who derives from it.
// UI thread only.
class FlyoutWindow {
public:
    FlyoutWindow(HINSTANCE, const wchar_t* className);
    virtual ~FlyoutWindow();
    FlyoutWindow(const FlyoutWindow&) = delete;
    FlyoutWindow& operator=(const FlyoutWindow&) = delete;
    bool Open(Look, POINT point);
    void Close();
    bool IsOpen() const { return shown_; }
    HWND Handle() const { return window_; }
    // A copy of what is on the screen, for checks.
    const WidgetBitmap& Frame() const { return frame_; }
protected:
    struct Hit { WidgetRect rect; int id; };
    static constexpr int Nothing = -1;
    // DIPs; the screen has room for at most this much.
    virtual SIZE Measure(SIZE room) = 0;
    // The middle of the panel, or its top edge when `top` is set (0..1 of the work area).
    virtual float Anchor(bool& top) const { top = false; return .5f; }
    // Whether it takes the keyboard from the program in front.
    virtual bool TakesFocus() const { return true; }
    virtual void Draw(float width, float height) = 0;
    virtual void Clicked(int, bool /*middle*/) {}
    virtual void Hovered(int) {}
    virtual bool KeyDown(UINT /*key*/) { return false; }
    virtual void Character(wchar_t) {}
    virtual void Wheel(int /*lines*/) {}
    virtual void Timer(UINT_PTR) {}
    virtual std::optional<LRESULT> Message(UINT, WPARAM, LPARAM) { return {}; }
    virtual void Shown() {}
    virtual void Closed() {}
    virtual std::wstring Title() const = 0;

    void Refresh();                 // Draws at once.
    void Resize();                  // Measures, places and draws again.
    unsigned Dpi() const;
    int HoverId() const { return hover_; }
    std::uint32_t Accent() const;
    void Add(WidgetRect rect, int id) { hits_.push_back({rect, id}); }
    void Text(const std::wstring&, WidgetRect, float size = 13, float alpha = 1, bool bold = false, WidgetTextAlign = WidgetTextAlign::Left);
    std::wstring Fit(const std::wstring&, float width, float size, bool bold);
    void Row(WidgetRect, float radius, bool active, bool hover);
    // The field at the top: a magnifier, what was typed, the caret.
    void Field(WidgetRect, const std::wstring& text, std::size_t caret, std::size_t from, std::size_t to, const std::wstring& hint, bool caretVisible);
    WidgetCanvas& Canvas() { return *canvas_; }
    RECT Pixels(WidgetRect) const;
private:
    static LRESULT CALLBACK Procedure(HWND, UINT, WPARAM, LPARAM);
    LRESULT Handle(UINT, WPARAM, LPARAM);
    bool Render();
    bool Glass() const { return (look_ == Look::Liquid || look_ == Look::Frosted) && !fallback_; }
    bool UpdateGlass();
    void CheckGlass(bool expired);
    int At(LPARAM) const;
    void Place();
    HINSTANCE instance_; const wchar_t* class_;
    HWND window_ = nullptr;
    std::unique_ptr<WidgetCanvas> canvas_;
    LayeredSurface surface_; WidgetMaterialRuntime material_;
    WidgetBitmap frame_, mask_;
    std::vector<Hit> hits_;
    Look look_ = Look::Solid;
    POINT near_{}, pointer_{};
    std::uint32_t content_ = 0;
    int hover_ = Nothing, pressed_ = Nothing;
    bool shown_ = false, fallback_ = false, drawing_ = false;
};
// Windows gives the front only to whoever had the last input. An empty mouse
// movement of ours counts as one.
void EarnForeground();
}  // namespace lume::platform::windows::tools
