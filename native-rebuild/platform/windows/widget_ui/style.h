#pragma once
#include <cstdint>
#include <utility>

// The look of our own panels, in one place. Windows drawn by hand (the control
// center, search, the window switcher, tool widgets) take every colour, radius
// and weight from here, so another style is another set of these values and
// nothing else. The values below are the look Obliq has always had.
namespace lume::platform::windows::style {
struct Style {
    const char* id = "uyut";
    const wchar_t* font = L"Segoe UI";     // Resolved by ui_font::Family().
    // Surfaces without glass.
    std::uint32_t panel = 0x1e1e22, popup = 0x2a2a30;
    // Text and the tint of rows, buttons and tracks.
    std::uint32_t text = 0xffffff, ink = 0xffffff;
    float secondary = .65f, faint = .45f;
    float row = .075f, rowHover = .12f, track = .18f, divider = .1f;
    // On clear glass a dark veil keeps text readable.
    std::uint32_t veil = 0x121418;
    float veilAlpha = .34f;
    bool textShadow = true;
    std::uint32_t focus = 0x8ea5ff, warning = 0xff9f0a, danger = 0xff453a, good = 0x30d158;
    std::uint32_t microphone = 0xff9f0a, camera = 0x30d158;
    // Zero follows the accent colour of Windows.
    std::uint32_t accent = 0;
    // Corners.
    float window = 22, tile = 18, item = 14, control = 10;
};
namespace detail {
inline Style& Slot() { static Style value; return value; }
inline std::uint32_t& Count() { static std::uint32_t value = 1; return value; }
}
// UI thread only.
inline const Style& Current() { return detail::Slot(); }
// Changes with every new style: windows that keep a drawing compare it.
inline std::uint32_t Generation() { return detail::Count(); }
inline void Use(Style value) { detail::Slot() = std::move(value); ++detail::Count(); }
}  // namespace lume::platform::windows::style
