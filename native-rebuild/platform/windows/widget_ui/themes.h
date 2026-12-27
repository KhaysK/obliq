#pragma once
#include "platform/windows/widget_ui/style.h"
#include <string_view>
namespace lume::platform::windows::themes {
// The names are in core/theme/names.h. Anything else gives the usual look.
// wallpaper: the main colour of the wallpaper, for themes that take their colours from it; zero when unknown.
style::Style Make(std::string_view name, std::uint32_t wallpaper = 0);
bool FromWallpaper(std::string_view name);
// Puts it on and repaints every window of the calling thread.
void Use(std::string_view name, std::uint32_t wallpaper = 0);
}
