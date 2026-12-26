#pragma once

#include "core/wallpaper/library.h"

#include <cstddef>
#include <string>
#include <vector>

namespace lume::wallpaper {

// Wallpapers that Steam has downloaded for Wallpaper Engine. They stay where
// Steam keeps them: nothing is copied, changed or removed here.
struct SteamWorkshop {
    enum class Status { NoSteam, NoEngine, Ready };
    Status status = Status::NoSteam;
    // The "steamapps" folder with Wallpaper Engine. It is there before the first
    // wallpaper is, which matters: a page that is already open does not see a
    // folder it was not given at the start.
    std::string folder;
    std::vector<LibraryEntry> items; // videos, scenes and web pages, newest first
    // Programs and the rest: only Wallpaper Engine itself can show them. We do
    // not start other people's programs.
    std::size_t other = 0;
};

inline constexpr const char* kSteamWallpaperApp = "431960";

// steamDirectory is where Steam is installed; games may be on other drives too.
// Without Wallpaper Engine the folder is the one where Steam would put it.
std::string SteamGamesFolder(const std::string& steamDirectory) noexcept;
SteamWorkshop ReadSteamWorkshop(const std::string& steamDirectory) noexcept;
// "Моё видео.mp4" -> "%D0%9C...%20....mp4", for an address.
std::string UrlPath(const std::string& relative);

} // namespace lume::wallpaper
