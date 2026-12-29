#pragma once
#include <atomic>
#include <filesystem>

namespace lume::platform::windows::wallpaper {
// One frame of a video as a small JPEG, taken by the player that comes with the
// program: it opens everything it can play, whatever codecs Windows has.
// Takes up to a few seconds, so not for the UI thread. The target appears whole
// or not at all.
bool MakeVideoPreview(const std::filesystem::path& player, const std::filesystem::path& video,
                      const std::filesystem::path& target, const std::atomic<bool>& stop);
}
