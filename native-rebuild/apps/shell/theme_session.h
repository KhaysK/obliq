#pragma once
#include <string>
#include <windows.h>
#include "platform/windows/widget_ui/screen_frame.h"
namespace lume::shell {
// Puts the chosen whole theme on every window, and keeps the themes that take
// their colours from the wallpaper in step with it. UI thread only.
class ThemeSession final {
public:
    explicit ThemeSession(HINSTANCE instance) : frame_(instance) {}
    ~ThemeSession() { Stop(); }
    ThemeSession(const ThemeSession&) = delete;
    ThemeSession& operator=(const ThemeSession&) = delete;
    // True when the look of the windows changed.
    bool Apply(const std::string& name);
    void Stop();
private:
    static void CALLBACK Check(HWND, UINT, UINT_PTR, DWORD);
    std::string name_;
    std::wstring wallpaper_;
    UINT_PTR timer_ = 0;
    lume::platform::windows::ScreenFrame frame_;
    static ThemeSession* live_;
};
}
