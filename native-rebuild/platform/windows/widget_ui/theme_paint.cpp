#include "platform/windows/widget_ui/theme_paint.h"
#include <algorithm>
#include <cmath>
namespace lume::platform::windows::theme_paint {
namespace {
struct Exact {
    WidgetCanvas& c;
    explicit Exact(WidgetCanvas& canvas) : c(canvas) { c.Raw(true); }
    ~Exact() { c.Raw(false); }
};
// rbr-desktop, Rbr.qml: dark text on a light block, white on a dark one.
std::uint32_t InkOn(std::uint32_t rgb) {
    const float light = .2126f * ((rgb >> 16) & 255) + .7152f * ((rgb >> 8) & 255) + .0722f * (rgb & 255);
    return light > .52f * 255 ? 0x050a1e : 0xffffff;
}
// Elbow.qml of rbr-desktop: a side and a bar joined by corners cut at 45 degrees. sx, sy: -1 mirrors it.
void Elbow(WidgetCanvas& c, float x, float y, float width, float height, float side, float bar, float outer, float inner, float sx, float sy, std::uint32_t rgb) {
    const float w = width, h = height;
    const float shape[][2]{{0, h}, {0, outer}, {outer, 0}, {w, 0}, {w, bar}, {side + inner, bar}, {side, bar + inner}, {side, h}};
    std::vector<float> points;
    for (const auto& p : shape) { points.push_back(x + sx * p[0]); points.push_back(y + sy * p[1]); }
    c.Polygon(points, rgb);
}
void RaceFrame(WidgetCanvas& c, WidgetRect r) {
    const auto& s = style::Current();
    c.Rounded(r, 0, s.panel, s.panelAlpha);
    c.Frame(r, 0, s.accent, s.accent, .35f, 1);
    // The original is drawn on a wide screen; here its bars are as thin as the margins of our windows allow.
    const float bar = r.height < 60 ? 2.5f : 4.f, cut = r.height < 60 ? 6.f : 10.f;
    const float left = r.x, right = r.x + r.width, bottom = r.y + r.height, gap = 2;
    if (r.width < 90 || r.height < 30) { c.Rounded({left, r.y, r.width, bar}, 0, s.accent); return; }
    const float arm = std::clamp(r.width * .2f, 22.f, 70.f), leg = std::min(r.height * .34f, 70.f);
    Elbow(c, left, r.y, arm, leg, bar, bar, cut, 3, 1, 1, s.accent);
    const float block = std::clamp(r.width * .035f, 6.f, 14.f), end = right - 2 * (block + gap);
    c.Rounded({left + arm + gap, r.y, std::max(0.f, end - left - arm - gap), bar}, 0, s.extra[1]);
    c.Rounded({end + gap, r.y, block, bar}, 0, s.extra[4]);
    c.Rounded({right - block, r.y, block, bar}, 0, s.accent);
    if (r.height < 60) return;
    c.Rounded({left, r.y + leg + gap, bar, std::max(0.f, r.height - 2 * leg - 2 * gap)}, 0, s.extra[1]);
    Elbow(c, left, bottom, arm, leg, bar, bar, cut, 3, 1, -1, s.ink);
    const float red = std::min(40.f, r.width * .1f);
    c.Rounded({left + arm + gap, bottom - bar, red, bar}, 0, s.danger);
    c.Rounded({left + arm + red + 2 * gap, bottom - bar, std::max(0.f, r.width - arm - red - block - 3 * gap), bar}, 0, s.warning);
    c.Rounded({right - block, bottom - bar, block, bar}, 0, s.ink);
}
}
void Surface(WidgetCanvas& c, WidgetRect r, float radius, float innerRadius) {
    const Exact exact(c); const auto& s = style::Current();
    radius = std::clamp(radius, 0.f, std::min(r.width, r.height) / 2);
    if (innerRadius > 0) {
        const float x = r.x + r.width / 2, y = r.y + r.height / 2, outer = r.width / 2;
        c.AnnularSector(x, y, innerRadius, outer, 0, 360, s.panel, s.panelAlpha);
        const float line = std::max(1.f, s.frameWidth);
        if (s.panels != style::Panels::Plain) { c.AnnularSector(x, y, outer - line, outer, 0, 360, s.frame ? s.frame : s.accent); c.AnnularSector(x, y, innerRadius, innerRadius + line, 0, 360, s.frame ? s.frameEnd : s.extra[1]); }
        return;
    }
    if (s.panels == style::Panels::Race) { RaceFrame(c, r); return; }
    if (s.panels == style::Panels::Shadowed) {
        // The hard shadow of the original, inside the bounds of the window.
        const float drop = r.height < 60 ? 2.f : 4.f;
        c.Rounded({r.x + drop, r.y + drop, r.width - drop, r.height - drop}, radius, s.frame);
        r.width -= drop; r.height -= drop;
    }
    c.Rounded(r, radius, s.panel, s.panelAlpha);
    if (s.frameWidth > 0) c.Frame(r, radius, s.frame, s.frameEnd, 1, r.height < 60 ? std::min(2.f, s.frameWidth) : s.frameWidth);
}
void Slider(WidgetCanvas& c, WidgetRect at, float value, int index, float alpha) {
    const Exact exact(c); const auto& s = style::Current();
    value = std::clamp(value, 0.f, 1.f);
    const float middle = at.y + at.height / 2, split = at.x + at.width * value;
    if (s.meters == style::Meters::Segments) {
        // LSlider.qml: 28 blocks, the unlit ones at 18 percent.
        const std::uint32_t rgb = index == 0 ? s.accent : index == 1 ? s.extra[2] : s.extra[0];
        constexpr int blocks = 28; constexpr float gap = 2; const float width = (at.width - gap * (blocks - 1)) / blocks;
        const int lit = static_cast<int>(std::lround(value * blocks));
        for (int i = 0; i < blocks; ++i) c.Rounded({at.x + static_cast<float>(i) * (width + gap), middle - 7, width, 14}, 0, rgb, i < lit ? alpha : .18f * alpha);
        return;
    }
    if (s.meters == style::Meters::Material) {
        // StyledSlider.qml of end-4: an 18 high track, 6 round outside and 2 at the handle, which is 3 wide with 4 on each side.
        constexpr float half = 9, handle = 1.5f, margin = 4;
        const auto part = [&](float from, float to, bool first, std::uint32_t rgb) {
            const float width = to - from; if (width <= 1) return;
            const float round = std::min(6.f, width / 2);
            // The outer end is round, the one at the handle almost straight: two shapes, each inside its own clip.
            const float seam = first ? from + round : to - round;
            if (c.PushClip({from, middle - half, seam - from, 2 * half})) {
                c.Rounded({from, middle - half, width, 2 * half}, first ? round : std::min(2.f, width / 2), rgb, alpha); c.PopClip();
            }
            if (c.PushClip({seam, middle - half, to - seam, 2 * half})) {
                c.Rounded({from, middle - half, width, 2 * half}, first ? std::min(2.f, width / 2) : round, rgb, alpha); c.PopClip();
            }
        };
        part(at.x - margin, split - handle - margin, true, s.accent);
        part(split + handle + margin, at.x + at.width + margin, false, s.extra[0]);
        c.Rounded({split - handle, middle - 13, 2 * handle, 26}, handle, s.accent, alpha);
        if (split + 14 < at.x + at.width) c.Ellipse({at.x + at.width - 3, middle - 1.5f, 3, 3}, s.extra[1], alpha);
        return;
    }
    const float round = style::Corner(3, 6, 6);
    c.Rounded({at.x, middle - 3, at.width, 6}, round, s.ink, .16f * alpha);
    c.Rounded({at.x, middle - 3, at.width * value, 6}, round, s.accent, alpha);
    c.Rounded({split - 7, middle - 7, 14, 14}, s.pills ? 7.f : 0.f, s.accent, alpha);
    c.Rounded({split - 4, middle - 4, 8, 8}, s.pills ? 4.f : 0.f, s.panel, alpha);
}
TileInk Tile(WidgetCanvas& c, WidgetRect r, int index, bool on, bool available, float detail) {
    const Exact exact(c); const auto& s = style::Current(); const float alpha = available ? 1.f : .5f;
    if (s.tiles == style::Tiles::Blocks) {
        // LTile.qml: a filled block when on, 14 percent of its colour with a thin edge when off.
        const std::uint32_t colours[]{s.accent, s.extra[3], s.extra[0], s.extra[4]};
        const auto rgb = colours[static_cast<std::size_t>(index) % 4];
        const float gap = detail > 0 ? 2.f : 0.f, body = r.width - detail;
        c.Rounded({r.x, r.y, body, r.height}, 0, rgb, on ? 1.f : .14f * alpha);
        if (!on) c.Frame({r.x, r.y, body, r.height}, 0, rgb, rgb, .6f * alpha, 1);
        if (detail > 0) c.Rounded({r.x + body + gap, r.y, detail - gap, r.height}, 0, rgb, .45f * alpha);
        return on ? TileInk{InkOn(rgb), InkOn(rgb), InkOn(rgb)} : TileInk{rgb, rgb, s.ink};
    }
    if (s.tiles == style::Tiles::Material) {
        // AndroidQuickToggleButton.qml: a pill when off, a rounded box when on. One that opens a page keeps
        // its background and fills only the box of its icon.
        const bool page = detail > 0; const float radius = on ? s.window : r.height / 2;
        c.Rounded(r, radius, on && !page ? s.accent : s.raised, alpha);
        if (page) c.Rounded({r.x + 6, r.y + 10, r.height - 20, r.height - 20}, std::max(4.f, radius - 10), on ? s.accent : s.extra[2], alpha);
        return {on ? s.onAccent : s.ink, on && !page ? s.onAccent : s.ink, on && !page ? s.onAccent : s.extra[4]};
    }
    const float radius = std::min(s.tile, r.height / 2);
    c.Rounded(r, radius, on ? s.accent : s.raised, alpha);
    if (detail > 0) c.Line(r.x + r.width - detail, r.y + 12, r.x + r.width - detail, r.y + r.height - 12, on ? s.onAccent : s.ink, .25f, 1);
    return on ? TileInk{s.onAccent, s.onAccent, s.onAccent} : TileInk{s.accent, s.ink, s.ink};
}
}  // namespace lume::platform::windows::theme_paint
