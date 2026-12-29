#pragma once
#include "platform/windows/organizer/organizer_icons.h"
#include "platform/windows/tools/flyout_window.h"
#include "platform/windows/tools/search_sources.h"
#include <dwmapi.h>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
// Alt+Tab: live pictures of the windows, and a search as soon as something is
// typed. It never takes the keyboard; ToolKeys hands the keys over.
class SwitcherWindow final : public FlyoutWindow {
public:
    SwitcherWindow(HINSTANCE, std::function<bool()> english, std::function<void()> closed);
    ~SwitcherWindow() override;
    void Step(Look, bool back);     // Tab: opens it, or moves on.
    void Press(UINT key);           // Any other key while it is open.
    void Accept();                  // Alt was let go.
private:
    struct Entry { OpenWindow window; std::wstring program; HTHUMBNAIL picture = nullptr; SIZE size{}; bool none = false; };
    SIZE Measure(SIZE room) override;
    bool TakesFocus() const override { return false; }
    std::wstring Title() const override;
    void Draw(float, float) override;
    void Clicked(int, bool) override;
    void Hovered(int) override;
    void Timer(UINT_PTR) override;
    void Wheel(int) override;
    std::optional<LRESULT> Message(UINT, WPARAM, LPARAM) override;
    void Closed() override;
    void Filter();
    void Pictures();
    void Move(std::ptrdiff_t);
    void CloseSelected();
    std::function<bool()> english_; std::function<void()> closed_;
    std::vector<Entry> entries_; std::vector<std::size_t> order_; std::vector<std::pair<std::size_t, WidgetRect>> shown_;
    std::map<std::wstring, std::wstring> names_; OrganizerIconCache icons_;
    std::wstring query_; std::size_t selected_ = 0, page_ = 1, columns_ = 1; float cardWidth_ = 232;
};
}
