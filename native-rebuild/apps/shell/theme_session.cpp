#include "apps/shell/theme_session.h"
#include "core/theme/names.h"
#include "platform/windows/material/acrylic_background.h"
#include "platform/windows/widget_ui/themes.h"
namespace lume::shell {
namespace pw = lume::platform::windows;
ThemeSession* ThemeSession::live_ = nullptr;
bool ThemeSession::Apply(const std::string& name) {
    const std::string next = lume::theme::Whole(name) ? name : std::string{};
    if (next == name_) return false;
    name_ = next; live_ = this;
    if (timer_) { KillTimer(nullptr, timer_); timer_ = 0; }
    wallpaper_.clear();
    const bool follows = pw::themes::FromWallpaper(name_);
    if (follows) { wallpaper_ = pw::WallpaperPath(); timer_ = SetTimer(nullptr, 0, 4000, Check); }
    pw::themes::Use(name_, follows ? pw::WallpaperColour(wallpaper_) : 0);
    frame_.Sync();
    return true;
}
void CALLBACK ThemeSession::Check(HWND, UINT, UINT_PTR, DWORD) {
    if (!live_ || !live_->timer_) return;
    const auto path = pw::WallpaperPath();
    if (path.empty() || path == live_->wallpaper_) return;
    live_->wallpaper_ = path;
    if (const auto colour = pw::WallpaperColour(path)) { pw::themes::Use(live_->name_, colour); live_->frame_.Sync(); }
}
void ThemeSession::Stop() {
    if (timer_) KillTimer(nullptr, timer_);
    timer_ = 0;
    if (live_ == this) live_ = nullptr;
}
}
