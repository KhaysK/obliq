#pragma once
#include "platform/windows/widget_ui/widget_canvas.h"
#include <windows.h>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
struct SavedShot {
    std::wstring path;                              // Empty when it could not be saved.
    std::shared_ptr<const WidgetBitmap> picture;    // A small copy for the island.
    unsigned width = 0, height = 0;
};
// Turns a picture from the clipboard (a PNG file or a DIB) into a PNG in
// `folder` and keeps the newest `keep` there. Blocks; not for the UI thread.
SavedShot SaveShot(const std::vector<unsigned char>& data, bool png, const std::filesystem::path& folder, std::size_t keep = 30);
// The clipboard was filled by a program that takes pictures of the screen.
bool FromScreenshotProgram();
}
