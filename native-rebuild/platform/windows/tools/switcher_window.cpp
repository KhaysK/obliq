#include "platform/windows/tools/switcher_window.h"
#include "core/tools/window_order.h"
#include "platform/windows/tools/program_name.h"
#include <algorithm>
#include <cmath>

namespace lume::platform::windows::tools {
namespace {
constexpr UINT Icons = WM_APP + 0x6e7;
constexpr UINT_PTR LookTimer = 12;
constexpr float Margin = 16, Top = 44, Gap = 12, CardHeight = 186, Caption = 34, Inset = 8;
}
SwitcherWindow::SwitcherWindow(HINSTANCE instance, std::function<bool()> english, std::function<void()> closed)
    : FlyoutWindow(instance, L"UyutSwitcher"), english_(std::move(english)), closed_(std::move(closed)) {}
SwitcherWindow::~SwitcherWindow() {
    for (auto& entry : entries_) if (entry.picture) DwmUnregisterThumbnail(entry.picture);
    icons_.Stop();
}
std::wstring SwitcherWindow::Title() const { return english_ && english_() ? L"Open windows" : L"Открытые окна"; }
void SwitcherWindow::Step(Look look, bool back) {
    if (IsOpen()) { Move(back ? -1 : 1); return; }
    entries_.clear(); query_.clear();
    for (auto& window : OpenWindows()) {
        auto name = names_.find(window.program);
        if (name == names_.end()) { if (names_.size() > 300) names_.clear(); name = names_.emplace(window.program, ProgramName(window.program)).first; }
        entries_.push_back({std::move(window), name->second});
    }
    if (entries_.empty()) { if (closed_) closed_(); return; }
    order_.clear(); for (std::size_t i = 0; i < entries_.size(); ++i) order_.push_back(i);
    // The one in front is where we come from, unless it is not on the list.
    const HWND front = GetAncestor(GetForegroundWindow(), GA_ROOTOWNER);
    const bool from = entries_[0].window.handle == front && entries_.size() > 1;
    selected_ = back ? entries_.size() - 1 : from ? 1 : 0;
    POINT at{}; GetCursorPos(&at);
    if (!Open(look, at)) { if (closed_) closed_(); return; }
    SetTimer(Handle(), LookTimer, 500, nullptr);
    Pictures();
}
SIZE SwitcherWindow::Measure(SIZE room) {
    const float width = static_cast<float>(room.cx) - 2 * Margin, height = static_cast<float>(room.cy) * .9f - Top - Margin;
    cardWidth_ = std::min(232.f, width);
    // The size stays the one for all windows while typing narrows them down.
    const auto grid = lume::tools::LayCards(entries_.size(), width, height, cardWidth_, CardHeight, Gap);
    columns_ = grid.columns; page_ = grid.Page();
    const float w = std::max(360.f, static_cast<float>(grid.columns) * (cardWidth_ + Gap) - Gap + 2 * Margin);
    return {static_cast<LONG>(std::ceil(w)), static_cast<LONG>(std::ceil(Top + static_cast<float>(grid.rows) * (CardHeight + Gap) - Gap + Margin))};
}
void SwitcherWindow::Draw(float width, float) {
    const auto& s = style::Current(); const bool english = english_ && english_();
    if (query_.empty()) Text(order_.size() < entries_.size() || entries_.size() > page_ ? (english ? L"Open windows" : L"Открытые окна") : (english ? L"Type to find a window" : L"Наберите название, чтобы найти окно"),
        {Margin + 2, 8, width - 2 * Margin, 30}, 13, s.secondary);
    else Text(query_, {Margin + 2, 8, width - 2 * Margin, 30}, 16, 1, true);
    shown_.clear();
    if (order_.empty()) { Text(english ? L"No such window" : L"Такого окна нет", {Margin, Top, width - 2 * Margin, CardHeight}, 14, s.secondary, false, WidgetTextAlign::Center); return; }
    const auto first = selected_ / page_ * page_;
    if (order_.size() > page_) Text(std::to_wstring(selected_ / page_ + 1) + L" / " + std::to_wstring((order_.size() + page_ - 1) / page_), {width - Margin - 80, 8, 78, 30}, 13, s.secondary, false, WidgetTextAlign::Right);
    std::vector<std::wstring> paths;
    for (std::size_t i = first; i < order_.size() && i < first + page_; ++i) if (const auto& path = entries_[order_[i]].window.program; !path.empty() && std::find(paths.begin(), paths.end(), path) == paths.end()) paths.push_back(path);
    const HWND target = Handle(); icons_.SetPaths(paths, [target] { PostMessageW(target, Icons, 0, 0); }, OrganizerIconPixelsForDpi(Dpi()));
    for (std::size_t i = first; i < order_.size() && i < first + page_; ++i) {
        const auto slot = i - first; auto& entry = entries_[order_[i]];
        const WidgetRect card{Margin + static_cast<float>(slot % columns_) * (cardWidth_ + Gap), Top + static_cast<float>(slot / columns_) * (CardHeight + Gap), cardWidth_, CardHeight};
        Row(card, s.item, i == selected_, static_cast<std::size_t>(HoverId()) == i);
        const auto icon = icons_.Find(entry.window.program);
        if (icon) Canvas().ImageBitmap(icon, {card.x + 10, card.y + 9, 18, 18});
        const float left = icon ? 36.f : 12.f;
        Text(entry.window.title, {card.x + left, card.y + 2, card.width - left - 10, Caption}, 13, i == selected_ ? 1 : .9f, i == selected_);
        const WidgetRect room{card.x + Inset, card.y + Caption + 2, card.width - 2 * Inset, card.height - Caption - Inset - 2};
        WidgetRect picture = room;
        if (entry.size.cx > 0 && entry.size.cy > 0) {
            const float fit = std::min(room.width / static_cast<float>(entry.size.cx), room.height / static_cast<float>(entry.size.cy));
            const float w = static_cast<float>(entry.size.cx) * fit, h = static_cast<float>(entry.size.cy) * fit;
            picture = {room.x + (room.width - w) / 2, room.y + (room.height - h) / 2, w, h};
        }
        if (!entry.picture) {
            // No picture to show; its program stands in.
            Canvas().Rounded(room, s.control, s.ink, s.row);
            if (icon) Canvas().ImageBitmap(icon, {room.x + room.width / 2 - 20, room.y + room.height / 2 - 20, 40, 40}, .9f);
        } else shown_.emplace_back(order_[i], picture);
        Add(card, static_cast<int>(i));
    }
}
// The pictures are drawn by Windows itself, over ours.
void SwitcherWindow::Pictures() {
    if (!IsOpen()) return;
    bool sizes = false;
    const auto first = selected_ / page_ * page_;
    for (std::size_t i = first; i < order_.size() && i < first + page_; ++i) {
        auto& entry = entries_[order_[i]];
        if (entry.picture || entry.none) continue;
        if (FAILED(DwmRegisterThumbnail(Handle(), entry.window.handle, &entry.picture))) { entry.picture = nullptr; continue; }
        sizes = true;
        // Windows keeps the last picture of a minimized window, as its own Alt+Tab shows.
        if (FAILED(DwmQueryThumbnailSourceSize(entry.picture, &entry.size)) || entry.size.cx <= 0 || entry.size.cy <= 0 || (entry.window.minimized && entry.size.cy < 60)) {
            DwmUnregisterThumbnail(entry.picture); entry.picture = nullptr; entry.size = {}; entry.none = true;
        }
    }
    if (sizes) Refresh();
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        auto& entry = entries_[i]; if (!entry.picture) continue;
        const auto at = std::find_if(shown_.begin(), shown_.end(), [i](const auto& item) { return item.first == i; });
        DWM_THUMBNAIL_PROPERTIES p{}; p.dwFlags = DWM_TNP_VISIBLE | DWM_TNP_RECTDESTINATION | DWM_TNP_OPACITY; p.opacity = 255; p.fVisible = at != shown_.end();
        if (p.fVisible) p.rcDestination = Pixels(at->second); else p.dwFlags = DWM_TNP_VISIBLE;
        DwmUpdateThumbnailProperties(entry.picture, &p);
    }
}
void SwitcherWindow::Filter() {
    std::vector<lume::tools::NamedWindow> names; for (const auto& entry : entries_) names.push_back({entry.window.title, entry.program});
    order_ = lume::tools::OrderWindows(names, query_); selected_ = 0;
    Refresh(); Pictures();
}
void SwitcherWindow::Move(std::ptrdiff_t by) {
    if (order_.empty()) return;
    const auto count = static_cast<std::ptrdiff_t>(order_.size());
    selected_ = static_cast<std::size_t>(((static_cast<std::ptrdiff_t>(selected_) + by) % count + count) % count);
    Refresh(); Pictures();
}
void SwitcherWindow::CloseSelected() {
    if (selected_ >= order_.size()) return;
    // Asked, not forced: a program with unsaved work gets to say so.
    PostMessageW(entries_[order_[selected_]].window.handle, WM_SYSCOMMAND, SC_CLOSE, 0);
}
void SwitcherWindow::Press(UINT key) {
    if (!IsOpen()) return;
    const auto columns = static_cast<std::ptrdiff_t>(columns_);
    switch (key) {
    case VK_LEFT: Move(-1); return;
    case VK_RIGHT: Move(1); return;
    case VK_UP: if (static_cast<std::ptrdiff_t>(selected_) >= columns) Move(-columns); return;
    case VK_DOWN: if (selected_ + columns_ < order_.size()) Move(columns); return;
    case VK_RETURN: Accept(); return;
    case VK_ESCAPE: Close(); return;
    case VK_DELETE: CloseSelected(); return;
    case VK_BACK: if (!query_.empty()) { query_.pop_back(); Filter(); } return;
    default: break;
    }
    // The letter on that key, in the layout of the program in front, as if Alt were not held.
    BYTE state[256]{}; if (GetAsyncKeyState(VK_SHIFT) < 0) state[VK_SHIFT] = 0x80;
    if (GetKeyState(VK_CAPITAL) & 1) state[VK_CAPITAL] = 1;
    const auto layout = GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr)); wchar_t text[8]{};
    const int count = ToUnicodeEx(key, MapVirtualKeyExW(key, MAPVK_VK_TO_VSC, layout), state, text, 8, 1 << 2 /* leave the keyboard's state alone */, layout);
    if (count == 1 && text[0] >= L' ' && query_.size() < 60 && !(text[0] == L' ' && query_.empty())) { query_ += text[0]; Filter(); }
}
void SwitcherWindow::Accept() {
    if (!IsOpen()) return;
    const HWND chosen = selected_ < order_.size() ? entries_[order_[selected_]].window.handle : nullptr;
    if (chosen) BringForward(chosen);
    Close();
}
void SwitcherWindow::Clicked(int id, bool middle) {
    if (id < 0 || static_cast<std::size_t>(id) >= order_.size()) return;
    selected_ = static_cast<std::size_t>(id);
    if (middle) CloseSelected(); else Accept();
}
void SwitcherWindow::Hovered(int id) { if (id >= 0 && static_cast<std::size_t>(id) < order_.size()) selected_ = static_cast<std::size_t>(id); }
void SwitcherWindow::Wheel(int lines) { Move(lines); }
void SwitcherWindow::Timer(UINT_PTR id) {
    if (id != LookTimer) return;
    // A window that was closed meanwhile leaves the list.
    bool gone = false;
    for (std::size_t i = 0; i < entries_.size();) {
        if (IsWindow(entries_[i].window.handle) && IsWindowVisible(entries_[i].window.handle)) { ++i; continue; }
        if (entries_[i].picture) DwmUnregisterThumbnail(entries_[i].picture);
        entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i)); gone = true;
    }
    if (!gone) return;
    if (entries_.empty()) { Close(); return; }
    const auto kept = selected_; shown_.clear(); Filter(); selected_ = std::min(kept, order_.empty() ? 0 : order_.size() - 1); Refresh(); Pictures();
}
std::optional<LRESULT> SwitcherWindow::Message(UINT message, WPARAM, LPARAM) {
    if (message == Icons) { Refresh(); return 0; }
    return {};
}
void SwitcherWindow::Closed() {
    KillTimer(Handle(), LookTimer);
    for (auto& entry : entries_) if (entry.picture) DwmUnregisterThumbnail(entry.picture);
    entries_.clear(); order_.clear(); shown_.clear(); icons_.Suspend();
    if (closed_) closed_();
}
}
