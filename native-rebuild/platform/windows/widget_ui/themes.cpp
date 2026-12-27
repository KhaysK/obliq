#include "platform/windows/widget_ui/themes.h"
#include "core/theme/tonal.h"
#include "platform/windows/widget_ui/widget_corner.h"
#include <algorithm>
// The colours and shapes of these themes come from their own source files; the authors are named in THIRD-PARTY.md.
namespace lume::platform::windows::themes {
namespace {
using style::Style;
constexpr wchar_t kRace[] = L"Obliq Race", kMaterial[] = L"Obliq Material", kMono[] = L"Obliq Mono";
// end-4/dots-hyprland, Appearance.qml: its colours without a wallpaper.
constexpr lume::theme::Scheme kPlainMaterial{0x141313, 0x1c1b1c, 0x201f20, 0x2b2a2a, 0x363435, 0xe6e1e1, 0xcbc5ca, 0x948f94, 0x49464a,
    0xcbc4cb, 0x322f34, 0x2d2a2f, 0x4d4b4d, 0xece6e9, 0xd1c3c6, 0xffb4ab};
Style Base(const char* id, const wchar_t* font) {
    Style s; s.id = id; s.font = font; s.themed = true; s.textShadow = false; return s;
}
Style Tonal(const char* id, std::uint32_t wallpaper, bool caelestia) {
    const auto c = wallpaper ? lume::theme::DarkScheme(wallpaper) : caelestia ? lume::theme::DarkScheme(0x7b8fd6) : kPlainMaterial;
    auto s = Base(id, kMaterial);
    s.panel = c.background; s.popup = c.container; s.raised = caelestia ? c.container : lume::theme::Mix(c.low, c.container, .35);
    s.text = s.ink = c.text; s.accent = s.focus = c.primary; s.onAccent = c.onPrimary;
    s.good = s.camera = 0xb5ccba; s.danger = c.error; s.warning = s.microphone = 0xe9c46a;
    s.meters = style::Meters::Material; s.tiles = style::Tiles::Material;
    if (!caelestia) { s.panels = style::Panels::Framed; s.frame = s.frameEnd = lume::theme::Mix(c.outlineVariant, c.background, .4); s.frameWidth = 1; }
    // Appearance.qml: rounding large 23, normal 17, small 12. Caelestia: border 25, tokens 20, 16, 12.
    // Caelestia, borderconfig: a frame 10 wide around the screen.
    if (caelestia) s.screenEdge = 10;
    s.window = caelestia ? 25.f : 23.f; s.tile = caelestia ? 20.f : 17.f; s.item = caelestia ? 16.f : 17.f; s.control = 12;
    s.extra[0] = c.secondaryContainer; s.extra[1] = c.onSecondaryContainer; s.extra[2] = c.high; s.extra[3] = c.tertiary; s.extra[4] = c.textVariant; s.extra[5] = c.outlineVariant;
    return s;
}
Style Race() {
    auto s = Base("race", kRace);
    s.panel = 0x050a1e; s.popup = 0x0b1433; s.raised = 0x0e1634; s.panelAlpha = .95f;
    s.text = s.ink = 0xe8edf7; s.accent = s.focus = 0xdb0a40; s.onAccent = 0xffffff;
    s.good = s.camera = 0x5fd08a; s.danger = 0xff5a5f; s.warning = s.microphone = 0xffc906;
    s.secondary = .8f; s.faint = .6f;
    s.window = s.tile = s.item = s.control = 0; s.pills = false; s.capitals = true; s.fontScale = 1.14f;
    s.panels = style::Panels::Race; s.meters = style::Meters::Segments; s.tiles = style::Tiles::Blocks;
    const std::uint32_t extra[6]{0xffc906, 0x3671c6, 0x8faef5, 0xc6d6f7, 0xa9b4cc, 0xff5a5f};
    std::copy(extra, extra + 6, s.extra);
    return s;
}
// One row of the HyDE themes: the menu colours of rofi.theme, the frame and rounding of hypr.theme, the rest from kitty.theme.
struct Hyde { const char* id; std::uint32_t panel, text, accent, onAccent, frame, frameEnd; float width, rounding; std::uint32_t good, danger, warning, other; };
constexpr Hyde kHyde[]{
    {"tokyo-night", 0x24283b, 0xc0caf5, 0x7aa2f7, 0x24283b, 0xbb9af7, 0xb4f9f8, 2, 10, 0x73daca, 0xf7768e, 0xe0af68, 0xbb9af7},
    {"edge-runner", 0x000000, 0xffffff, 0xfada16, 0x000000, 0xfada16, 0x4dbd4f, 4, 0, 0x2cf6b3, 0xec0101, 0xffa6c2, 0x37ebf3},
    {"gruvbox", 0x282828, 0xebdbb2, 0xb5cc97, 0x282828, 0x90ceaa, 0xecd3a0, 2, 3, 0xb8ba25, 0xfb4833, 0xfabc2e, 0x83a597},
    {"mocha", 0x11111b, 0xcdd6f4, 0xb4befe, 0x11111b, 0xca9ee6, 0xf2d5cf, 2, 10, 0xa6e3a1, 0xf38ba8, 0xf9e2af, 0xf5c2e7},
    {"decay-green", 0x151720, 0xcbced3, 0x90ceaa, 0x151720, 0x90ceaa, 0xecd3a0, 2, 10, 0x90ceaa, 0xe26c7c, 0xf1d8a5, 0x98d3ee},
    {"synth-wave", 0x262335, 0xff7edb, 0x03edf9, 0x262335, 0x03edf9, 0x72f1b8, 2, 2, 0x72f1b8, 0xfe4450, 0xfede5d, 0xf97e72},
    {"graphite", 0x262626, 0xd9d9d9, 0xa6a6a6, 0x262626, 0xd9d9d9, 0xa6a6a6, 3, 0, 0xd9d9d9, 0xd9d9d9, 0xa6a6a6, 0x595959},
    {"sakura", 0xfaf4ed, 0x575279, 0xd7827e, 0xfffaf3, 0xb4637a, 0xd7827e, 4, 12, 0x286983, 0xb4637a, 0xea9d34, 0x907aa9},
};
Style FromHyde(const Hyde& h) {
    auto s = Base(h.id, kMono);
    s.panel = h.panel; s.popup = h.panel; s.panelAlpha = .96f; s.text = s.ink = h.text; s.accent = s.focus = h.accent; s.onAccent = h.onAccent;
    s.raised = lume::theme::Mix(h.panel, h.text, .9);
    s.good = s.camera = h.good; s.danger = h.danger; s.warning = s.microphone = h.warning;
    s.panels = style::Panels::Framed; s.frame = h.frame; s.frameEnd = h.frameEnd; s.frameWidth = h.width; s.fontScale = .92f;
    // rofilaunch.sh: a menu has three times the rounding of a window, its rows twice; without any the rows keep 10.
    s.window = std::min(24.f, h.rounding * 3); s.tile = s.item = h.rounding > 0 ? std::min(18.f, h.rounding * 2) : 10; s.control = h.rounding > 0 ? std::min(12.f, h.rounding * 2) : 6;
    for (auto& extra : s.extra) extra = h.other;
    return s;
}
// gh0stzk/dotfiles, theme-config.bash of each rice.
Style Rice(const char* id, std::uint32_t bg, std::uint32_t card, std::uint32_t text, std::uint32_t accent, std::uint32_t onAccent,
           std::uint32_t good, std::uint32_t danger, std::uint32_t warning, std::uint32_t other, float corner) {
    auto s = Base(id, kMono);
    s.panel = bg; s.popup = card; s.raised = card; s.text = s.ink = text; s.accent = s.focus = accent; s.onAccent = onAccent;
    s.good = s.camera = good; s.danger = danger; s.warning = s.microphone = warning; s.fontScale = .92f; s.pills = corner > 0;
    s.window = corner * 1.6f; s.tile = s.item = corner; s.control = corner;
    for (auto& extra : s.extra) extra = other;
    return s;
}
Style Andrea() {
    auto s = Rice("andrea", 0xf5eee6, 0xe5ded6, 0x151515, 0x67d4f1, 0x151515, 0x1eb980, 0xda103f, 0xf0813f, 0xb0a5ed, 8);
    s.panels = style::Panels::Shadowed; s.frame = s.frameEnd = 0x151515; s.frameWidth = 1.5f; return s;
}
Style Jan() {
    auto s = Rice("jan", 0x070219, 0x140a33, 0x27fbfe, 0xfb007a, 0xffffff, 0xa6e22e, 0xfb007a, 0xf3e430, 0xb026ff, 0);
    s.panels = style::Panels::Framed; s.frame = 0x6800d2; s.frameEnd = 0xfb007a; s.frameWidth = 2; s.panelAlpha = .92f; return s;
}
Style Hacker() {
    // The blue text of this rice is not readable in small print; its green carries the text here.
    auto s = Rice("h4ck3r", 0x0c1018, 0x1b2333, 0x00fa5c, 0x76ea00, 0x0c1018, 0x00fa5c, 0xff0677, 0xfbc02d, 0x7eb3f7, 0);
    s.panels = style::Panels::Framed; s.frame = s.frameEnd = 0x76ea00; s.frameWidth = 2; return s;
}
}
bool FromWallpaper(std::string_view name) { return name == "material" || name == "caelestia"; }
Style Make(std::string_view name, std::uint32_t wallpaper) {
    if (name == "material") return Tonal("material", wallpaper, false);
    if (name == "caelestia") return Tonal("caelestia", wallpaper, true);
    if (name == "race") return Race();
    if (name == "andrea") return Andrea();
    if (name == "jan") return Jan();
    if (name == "h4ck3r") return Hacker();
    if (name == "z0mbi3") return Rice("z0mbi3", 0x0d0f18, 0x131621, 0xa5b6cf, 0xc296eb, 0x0d0f18, 0x90ceaa, 0xdd6777, 0xecd3a0, 0x93cee9, 6);
    for (const auto& row : kHyde) if (name == row.id) return FromHyde(row);
    return {};
}
void Use(std::string_view name, std::uint32_t wallpaper) {
    style::Use(Make(name, wallpaper));
    EnumThreadWindows(GetCurrentThreadId(), [](HWND window, LPARAM) -> BOOL { PostMessageW(window, widget_corner::Message(), 0, 0); return TRUE; }, 0);
}
}  // namespace lume::platform::windows::themes
