#pragma once

#include <string>

namespace lume::wallpaper {
// The name for a file downloaded from a wallpaper site. It becomes the title:
// "warrior-in-the-rain.3840x2160.mp4" -> "Warrior in the rain.mp4".
// Empty when the file is not a wallpaper.
std::wstring SiteFileName(const std::wstring& suggested);
}
