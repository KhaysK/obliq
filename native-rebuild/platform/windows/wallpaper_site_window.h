#pragma once
#include <windows.h>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>

namespace lume::platform::windows {
// A window with someone else's wallpaper site. The user looks around and
// presses the site's own download button; the file goes to "My wallpapers"
// instead of the Downloads folder. The site cannot talk to the program.
class WallpaperSiteWindow final {
public:
    struct Options {
        std::wstring title;     // "MotionBGS"
        std::wstring address;   // https://...
        std::wstring site;      // "motionbgs.com": the window stays on it
        std::wstring hint;      // what to press, shown above the page
        std::filesystem::path downloads;
        std::function<void(std::wstring path)> downloaded; // UI thread
        std::function<void()> openLibrary; // UI thread
    };
    WallpaperSiteWindow();
    ~WallpaperSiteWindow();
    WallpaperSiteWindow(const WallpaperSiteWindow&)=delete;
    WallpaperSiteWindow& operator=(const WallpaperSiteWindow&)=delete;
    // Opens the window, or shows the open one with this site.
    bool Open(HINSTANCE instance,Options options);
    void Close();
private:
    struct State;
    std::shared_ptr<State> state_;
};
}
