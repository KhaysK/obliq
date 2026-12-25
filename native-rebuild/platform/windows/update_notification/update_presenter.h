#pragma once
#include <windows.h>
#include <functional>
#include <memory>
#include <string>

namespace lume::platform::windows {
struct UpdateNotice {
    // manual with an empty version is the result of a check; the shell supplies the localized detail.
    std::wstring version, detail;
    bool manual = false;
};

// Call everything on the thread that created it. The shell owns schedule, language and storage.
// Show succeeds once the content is drawn and visible; a readable solid colour covers a missing glass frame.
// An automatic check never creates or changes the window; only manual results are shown.
// Showing again updates the same window and restarts the ten seconds. Shutdown is final.
class UpdatePresenter final {
public:
    UpdatePresenter(HINSTANCE, std::function<void()> openWebsite);
    ~UpdatePresenter();
    UpdatePresenter(const UpdatePresenter&) = delete;
    UpdatePresenter& operator=(const UpdatePresenter&) = delete;
    bool Show(const UpdateNotice&);
    void Shutdown();
    bool HasVisible() const;
    HWND Handle() const;
    void SetLanguage(bool english);
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
    friend struct UpdatePresenterTestAccess;
};

// For isolated tests only.
struct UpdatePresenterTestAccess {
    static bool Environment(UpdatePresenter&, RECT workArea, UINT dpi,
                            UINT lifetimeMs = 10000, UINT materialTimeoutMs = 3000);
    // 1 = site, 2 = later, 3 = close, 4 = scroll bar; returns client pixels.
    static RECT ActionRect(const UpdatePresenter&, unsigned action);
    static bool CanScroll(const UpdatePresenter&);
    static float ScrollOffset(const UpdatePresenter&);
    static UINT_PTR DismissTimer(const UpdatePresenter&);
    static BYTE PixelAlpha(const UpdatePresenter&, int x, int y);
};
}
