#pragma once
#include "core/tools/line_edit.h"
#include "core/tools/search_results.h"
#include "platform/windows/organizer/organizer_icons.h"
#include "platform/windows/tools/flyout_window.h"
#include "platform/windows/tools/search_sources.h"
#include <functional>
#include <map>
#include <memory>

namespace lume::platform::windows::tools {
struct SearchPorts {
    std::function<bool()> english;
    std::function<lume::tools::Engine()> engine;
    // Carries out what was chosen. `other` is Ctrl+Enter: as administrator, or the folder of a file.
    std::function<void(const lume::tools::Found&, bool other)> choose;
};
class SearchWindow final : public FlyoutWindow {
public:
    SearchWindow(HINSTANCE, SearchPorts);
    ~SearchWindow() override;
    void SetTools(std::vector<lume::tools::SearchSet> sets, bool microphone, bool screenText) { sets_ = std::move(sets); microphone_ = microphone; screenText_ = screenText; }
    void SetUsed(const std::map<std::wstring, int>* used) { used_ = used; }
    void Show(Look);
    void Type(const std::wstring&);     // As if typed; for checks.
private:
    SIZE Measure(SIZE room) override;
    float Anchor(bool& top) const override { top = true; return .16f; }
    std::wstring Title() const override;
    void Draw(float, float) override;
    void Clicked(int, bool) override;
    void Hovered(int) override;
    bool KeyDown(UINT) override;
    void Character(wchar_t) override;
    void Wheel(int) override;
    void Timer(UINT_PTR) override;
    std::optional<LRESULT> Message(UINT, WPARAM, LPARAM) override;
    void Shown() override;
    void Closed() override;
    void Glyph(lume::tools::FoundIcon, float x, float y, float alpha);
    void Changed();
    void Fill(bool keep);
    void Choose(std::size_t, bool other);
    bool English() const { return ports_.english && ports_.english(); }
    SearchPorts ports_; std::unique_ptr<SearchWorker> worker_; OrganizerIconCache icons_{{}, true};
    lume::tools::LineEdit edit_; std::vector<lume::tools::Found> found_;
    std::vector<lume::tools::SearchWindow> windows_; const std::map<std::wstring, int>* used_ = nullptr;
    std::vector<lume::tools::SearchSet> sets_; bool microphone_ = false, screenText_ = false;
    std::size_t selected_ = 0, first_ = 0, visible_ = 8; bool caret_ = true;
};
}
