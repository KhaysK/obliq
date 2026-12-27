#pragma once
#include "platform/windows/widget_ui/style.h"
#include "platform/windows/widget_ui/widget_canvas.h"
// The shapes of the whole themes. Called only while style::Themed().
namespace lume::platform::windows::theme_paint {
// The body of a window, in place of glass. innerRadius cuts a hole (the ring menu).
void Surface(WidgetCanvas&, WidgetRect, float radius, float innerRadius = 0);
// A slider: at is its track. index picks among the colours of the theme.
void Slider(WidgetCanvas&, WidgetRect at, float value, int index, float alpha = 1);
// A quick setting. Returns the colours its content is drawn in.
struct TileInk { std::uint32_t icon, title, text; };
TileInk Tile(WidgetCanvas&, WidgetRect, int index, bool on, bool available, float detail);
}
