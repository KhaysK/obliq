#pragma once
#include <atomic>
#include <cstdint>
#include <utility>

// The look of our own panels, in one place. Windows drawn by hand take every
// colour, radius and weight from here, so another style is another set of these
// values. The values below are the look Obliq has always had, and with it
// (themed is false) nothing here changes what the windows draw.
namespace lume::platform::windows::style {
enum class Panels : std::uint8_t { Plain, Framed, Race, Shadowed };
enum class Meters : std::uint8_t { Plain, Material, Segments };
enum class Tiles : std::uint8_t { Plain, Material, Blocks };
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

    // Whole themes (themes.cpp). From here on nothing applies while themed is false.
    bool themed = false;
    std::uint32_t onAccent = 0xffffff;
    // What lies on a panel: cards, buttons, tiles that are off.
    std::uint32_t raised = 0x2a2a30;
    float panelAlpha = 1;
    Panels panels = Panels::Plain;
    Meters meters = Meters::Plain;
    Tiles tiles = Tiles::Plain;
    // The frame of a panel runs from one colour to the other.
    std::uint32_t frame = 0, frameEnd = 0;
    float frameWidth = 0;
    // Round ends of buttons and meters stay round.
    bool pills = true;
    bool capitals = false;
    float fontScale = 1;
    // A racing face is for headings; words smaller than this take the plain one.
    const wchar_t* smallFont = nullptr;
    float smallBelow = 0;
    // A frame around every screen, this wide; the island then grows out of it.
    float screenEdge = 0;
    // Further colours of the theme, for tiles and stripes.
    std::uint32_t extra[6]{};
};
namespace detail {
// A style never changes once it is in use and is never freed: other threads draw with it too.
inline std::atomic<const Style*>& Slot() { static const Style own; static std::atomic<const Style*> value{&own}; return value; }
inline std::atomic<std::uint32_t>& Count() { static std::atomic<std::uint32_t> value{1}; return value; }
}
inline const Style& Current() { return *detail::Slot().load(std::memory_order_acquire); }
inline bool Themed() { return Current().themed; }
inline bool Small(float size) { const auto& s = Current(); return s.themed && s.smallFont && size < s.smallBelow; }
inline float FontScale(float size) { return Small(size) ? 1.f : Current().fontScale; }
inline bool Capitals(float size) { return Current().capitals && !Small(size); }
// Dark words on a light panel.
inline bool Light() { const auto c = Current().panel; return ((c >> 16) & 255) * 299 + ((c >> 8) & 255) * 587 + (c & 255) * 114 > 128000; }
// Changes with every new style: windows that keep a drawing compare it.
inline std::uint32_t Generation() { return detail::Count().load(std::memory_order_acquire); }
inline void Use(Style value) { detail::Slot().store(new Style(std::move(value)), std::memory_order_release); ++detail::Count(); }

// What a colour written for the usual look becomes under a theme.
inline std::uint32_t Tone(std::uint32_t rgb) {
    const auto& s = Current();
    if (!s.themed) return rgb;
    switch (rgb) {
    case 0xffffff: case 0xfafafa: case 0xf6faff: case 0xf4f7fb: case 0xf2f2f7: case 0xe5e5ea: case 0xc7c7cc: return s.ink;
    case 0x0a84ff: case 0x8bc8ff: case 0x58b3ff: case 0x75b9ff: case 0x8bcaff: case 0x5472ed: case 0x5b7bea: case 0x546ff9:
    case 0xff453b:  // The second hand.
    case 0x8ea5ff: case 0xaebfff: case 0x409cff: case 0x64d2ff: case 0xa9dfff: return s.accent;
    case 0x30d158: case 0x79e6b3: case 0x7be0a2: case 0x83e6c5: case 0x9be5cb: case 0x7cdbd1: return s.good;
    case 0xff453a: case 0xff6961: case 0xff8f9c: case 0xe83332: case 0xc04d53: return s.danger;
    case 0xff9f0a: case 0xffcf66: case 0xffb562: case 0xffd36e: case 0xffc83c: case 0xffb875: case 0xffb488: case 0xffd60a: return s.warning;
    case 0x1c1c1e: case 0x1b1c20: case 0x2a2a2e: return s.panel;
    case 0x2c2c2e: case 0x2c2c30: case 0x353535: return s.raised;
    default: return rgb;
    }
}
// The same for a corner of a shape of this size.
inline float Corner(float radius, float width, float height) {
    const auto& s = Current();
    if (!s.themed || radius <= 0) return radius;
    const float half = (width < height ? width : height) / 2;
    if (radius >= half - .6f) return s.pills ? radius : (s.control < half ? s.control : half);
    const float own = radius >= 20 ? s.window : radius >= 15 ? s.tile : radius >= 11 ? s.item : radius * s.control / 10;
    return own < half ? own : half;
}
}  // namespace lume::platform::windows::style
