#include "platform/windows/tools/search_window.h"
#include "platform/windows/shell_location.h"
#include <algorithm>

namespace lume::platform::windows::tools {
namespace {
using lume::tools::Found;
using lume::tools::FoundIcon;
using lume::tools::FoundKind;
constexpr UINT Ready = WM_APP + 0x6e5, Icons = WM_APP + 0x6e6;
constexpr UINT_PTR CaretTimer = 11;
constexpr float Width = 640, FieldTop = 14, FieldHeight = 48, ListTop = 72, RowHeight = 48, Footer = 34;
bool Held(int key) { return GetKeyState(key) < 0; }
std::wstring Clipboard(HWND owner) {
    std::wstring out; if (!OpenClipboard(owner)) return out;
    if (const HANDLE data = GetClipboardData(CF_UNICODETEXT)) if (const auto* text = static_cast<const wchar_t*>(GlobalLock(data))) {
        out.assign(text, wcsnlen(text, std::min<std::size_t>(GlobalSize(data) / sizeof(wchar_t), 1024))); GlobalUnlock(data); }
    CloseClipboard(); return out;
}
void Copy(HWND owner, const std::wstring& text) {
    if (text.empty() || !OpenClipboard(owner)) return;
    EmptyClipboard(); const auto bytes = (text.size() + 1) * sizeof(wchar_t);
    if (const HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void* at = GlobalLock(data)) { memcpy(at, text.c_str(), bytes); GlobalUnlock(data); }
        if (!SetClipboardData(CF_UNICODETEXT, data)) GlobalFree(data);
    }
    CloseClipboard();
}
}
SearchWindow::SearchWindow(HINSTANCE instance, SearchPorts ports) : FlyoutWindow(instance, L"UyutSearch"), ports_(std::move(ports)) {}
SearchWindow::~SearchWindow() { worker_.reset(); icons_.Stop(); }
std::wstring SearchWindow::Title() const { return English() ? L"Obliq search" : L"Поиск Облика"; }
SIZE SearchWindow::Measure(SIZE room) {
    const float height = std::min(ListTop + 8 * RowHeight + Footer, static_cast<float>(room.cy));
    visible_ = static_cast<std::size_t>(std::max(1.f, (height - ListTop - Footer) / RowHeight));
    return {static_cast<LONG>(Width), static_cast<LONG>(height)};
}
void SearchWindow::Show(Look look) {
    if (IsOpen()) { Close(); return; }
    edit_.Set({}); selected_ = first_ = 0; caret_ = true; windows_.clear();
    for (auto& window : OpenWindows()) windows_.push_back({reinterpret_cast<std::uint64_t>(window.handle), std::move(window.title), std::move(window.program)});
    Fill(false);
    POINT at{}; GetCursorPos(&at); Open(look, at);
}
void SearchWindow::Shown() {
    SetTimer(Handle(), CaretTimer, std::max(200u, GetCaretBlinkTime() == INFINITE ? 60000u : GetCaretBlinkTime()), nullptr);
    if (!worker_) { const HWND target = Handle(); worker_ = std::make_unique<SearchWorker>([target] { PostMessageW(target, Ready, 0, 0); }); }
    worker_->ReadApps();
}
void SearchWindow::Closed() { KillTimer(Handle(), CaretTimer); icons_.Suspend(); }
void SearchWindow::Type(const std::wstring& text) { edit_.Set(text); Changed(); }
void SearchWindow::Changed() {
    selected_ = first_ = 0; caret_ = true;
    if (worker_ && edit_.Text().size() >= 2) worker_->FindFiles(edit_.Text());
    Fill(false); Refresh();
}
void SearchWindow::Fill(bool keep) {
    const auto before = keep && selected_ < found_.size() ? found_[selected_].value + found_[selected_].title : std::wstring{};
    const auto answer = worker_ ? worker_->Take() : SearchWorker::Answer{};
    SYSTEMTIME now{}; GetLocalTime(&now);
    lume::tools::SearchInput in; in.query = edit_.Text(); in.english = English(); in.engine = ports_.engine ? ports_.engine() : lume::tools::Engine::Yandex;
    in.today = {now.wYear, now.wMonth, now.wDay}; in.apps = answer.apps.get(); in.windows = &windows_; in.used = used_;
    in.sets = &sets_; in.microphone = microphone_; in.screenText = screenText_;
    if (answer.query == in.query) in.files = &answer.files;
    found_ = lume::tools::Words(in.query).empty() ? lume::tools::SearchStart(in, visible_) : lume::tools::Search(in);
    if (!before.empty()) for (std::size_t i = 0; i < found_.size(); ++i) if (found_[i].value + found_[i].title == before) { selected_ = i; break; }
    selected_ = found_.empty() ? 0 : std::min(selected_, found_.size() - 1);
    std::vector<std::wstring> paths;
    // One address the loader does not take would hold back all the others.
    const auto readable = [](const std::wstring& path) { return IsInstalledApp(path) || (path.size() > 3 && path[1] == L':' && path[2] == L'\\'); };
    for (const auto& row : found_) if (readable(row.icon) && std::find(paths.begin(), paths.end(), row.icon) == paths.end()) paths.push_back(row.icon);
    if (const HWND target = Handle()) icons_.SetPaths(paths, [target] { PostMessageW(target, Icons, 0, 0); }, OrganizerIconPixelsForDpi(Dpi()));
}
std::optional<LRESULT> SearchWindow::Message(UINT message, WPARAM, LPARAM) {
    if (message == Ready) { if (IsOpen()) { Fill(true); Refresh(); } return 0; }
    if (message == Icons) { Refresh(); return 0; }
    return {};
}
void SearchWindow::Timer(UINT_PTR id) { if (id == CaretTimer) { caret_ = !caret_; Refresh(); } }
void SearchWindow::Character(wchar_t c) { if (c >= L' ' && c != 0x7f) { edit_.Insert(std::wstring_view(&c, 1)); Changed(); } }
void SearchWindow::Wheel(int lines) {
    if (found_.size() <= visible_) return;
    first_ = static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(static_cast<std::ptrdiff_t>(first_) + lines, 0, static_cast<std::ptrdiff_t>(found_.size() - visible_)));
    selected_ = std::clamp(selected_, first_, first_ + visible_ - 1); Refresh();
}
bool SearchWindow::KeyDown(UINT key) {
    const bool ctrl = Held(VK_CONTROL), shift = Held(VK_SHIFT);
    const auto before = edit_.Text(); bool moved = true;
    const auto select = [&](std::ptrdiff_t to) {
        if (found_.empty()) return;
        selected_ = static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(to, 0, static_cast<std::ptrdiff_t>(found_.size()) - 1));
        first_ = selected_ < first_ ? selected_ : selected_ >= first_ + visible_ ? selected_ + 1 - visible_ : first_;
    };
    switch (key) {
    case VK_DOWN: case VK_TAB: select(static_cast<std::ptrdiff_t>(selected_) + (key == VK_TAB && shift ? -1 : 1)); break;
    case VK_UP: select(static_cast<std::ptrdiff_t>(selected_) - 1); break;
    case VK_NEXT: select(static_cast<std::ptrdiff_t>(selected_ + visible_)); break;
    case VK_PRIOR: select(static_cast<std::ptrdiff_t>(selected_) - static_cast<std::ptrdiff_t>(visible_)); break;
    case VK_RETURN: Choose(selected_, ctrl); return true;
    case VK_ESCAPE: if (edit_.Text().empty()) { Close(); return true; } edit_.Set({}); break;
    case VK_BACK: edit_.Back(ctrl); break;
    case VK_DELETE: edit_.Forward(ctrl); break;
    case VK_LEFT: edit_.Move(-1, shift, ctrl); break;
    case VK_RIGHT: edit_.Move(1, shift, ctrl); break;
    case VK_HOME: edit_.Home(shift); break;
    case VK_END: edit_.End(shift); break;
    case 'A': if (!ctrl) return false; edit_.SelectAll(); break;
    case 'C': case 'X': if (!ctrl) return false; Copy(Handle(), edit_.Selection()); if (key == 'X') edit_.Remove(); break;
    case 'V': if (!ctrl) return false; edit_.Insert(Clipboard(Handle())); break;
    default: moved = false; break;
    }
    if (!moved) return false;
    caret_ = true;
    if (edit_.Text() != before) Changed(); else Refresh();
    return true;
}
void SearchWindow::Clicked(int id, bool) { Choose(static_cast<std::size_t>(id), Held(VK_CONTROL)); }
void SearchWindow::Hovered(int id) { if (id >= 0 && static_cast<std::size_t>(id) < found_.size()) selected_ = static_cast<std::size_t>(id); }
void SearchWindow::Choose(std::size_t index, bool other) {
    if (index >= found_.size()) return;
    const auto row = found_[index];
    // First out of the way: what opens next should end up in front.
    if (ports_.choose) ports_.choose(row, other);
    Close();
}
void SearchWindow::Glyph(FoundIcon icon, float x, float y, float alpha) {
    auto& c = Canvas(); const auto ink = style::Current().text;
    const auto line = [&](float a, float b, float d, float e, float thickness = 1.6f) { c.Line(x + a, y + b, x + d, y + e, ink, alpha, thickness); };
    const auto ring = [&](float inner, float outer, float from = 0, float sweep = 360) { c.AnnularSector(x + 12, y + 12, inner, outer, from, sweep, ink, alpha); };
    const auto frame = [&](float a, float b, float d, float e) { line(a, b, d, b); line(d, b, d, e); line(d, e, a, e); line(a, e, a, b); };
    switch (icon) {
    case FoundIcon::Sum: line(6, 9, 18, 9); line(6, 15, 18, 15); break;
    case FoundIcon::Timer: ring(7, 8.6f); line(12, 12, 12, 7.5f); line(12, 12, 15, 13.5f); line(10, 1.5f, 14, 1.5f); break;
    case FoundIcon::Calendar: frame(4, 6, 20, 20); line(4, 10.5f, 20, 10.5f); line(8.5f, 3, 8.5f, 7); line(15.5f, 3, 15.5f, 7); break;
    case FoundIcon::Web: ring(8, 9.5f); line(3, 12, 21, 12, 1.2f); line(12, 3, 12, 21, 1.2f); break;
    case FoundIcon::Settings: ring(3, 4.6f); ring(7.2f, 9); break;
    case FoundIcon::Lock: c.Rounded({x + 5, y + 11, 14, 10}, 2.5f, ink, alpha); c.AnnularSector(x + 12, y + 11, 3.6f, 5.2f, -90, 180, ink, alpha); break;
    case FoundIcon::Sleep: ring(7, 8.6f, 20, 290); break;
    case FoundIcon::Restart: ring(7, 8.6f, 40, 290); line(17.5f, 3.5f, 17.5f, 8); line(17.5f, 8, 13, 8); break;
    case FoundIcon::Power: ring(7, 8.6f, 35, 290); line(12, 3, 12, 11); break;
    case FoundIcon::SignOut: line(4, 4, 4, 20); line(4, 4, 11, 4); line(4, 20, 11, 20); line(9, 12, 20, 12); line(16, 8, 20, 12); line(16, 16, 20, 12); break;
    case FoundIcon::Screenshot: line(3, 8, 3, 4); line(3, 4, 7, 4); line(17, 4, 21, 4); line(21, 4, 21, 8); line(21, 16, 21, 20); line(21, 20, 17, 20); line(7, 20, 3, 20); line(3, 20, 3, 16); ring(2.6f, 4.2f); break;
    case FoundIcon::Color: line(5, 19, 14, 10, 3); line(12, 7, 17, 12, 2.4f); c.Ellipse({x + 14, y + 4, 6, 6}, ink, alpha); break;
    case FoundIcon::Tasks: frame(3, 5, 21, 19); line(6, 14, 9.5f, 10); line(9.5f, 10, 13, 15); line(13, 15, 18, 9); break;
    case FoundIcon::Workspace: c.Rounded({x + 4, y + 5, 7, 14}, 2, ink, alpha); c.Rounded({x + 13, y + 5, 7, 6}, 2, ink, alpha); c.Rounded({x + 13, y + 13, 7, 6}, 2, ink, alpha); break;
    case FoundIcon::Microphone: c.Rounded({x + 9, y + 3, 6, 11}, 3, ink, alpha); c.AnnularSector(x + 12, y + 11, 5, 6.6f, 90, 180, ink, alpha); line(12, 17.5f, 12, 21); line(9, 21, 15, 21); break;
    case FoundIcon::Text: line(3, 8, 3, 4); line(3, 4, 7, 4); line(17, 4, 21, 4); line(21, 4, 21, 8); line(21, 16, 21, 20); line(21, 20, 17, 20); line(7, 20, 3, 20); line(3, 20, 3, 16); line(8, 8.5f, 16, 8.5f); line(12, 8.5f, 12, 16.5f); break;
    case FoundIcon::Folder: line(3, 6, 10, 6); line(10, 6, 12, 8.5f); line(12, 8.5f, 21, 8.5f); line(21, 8.5f, 21, 19); line(21, 19, 3, 19); line(3, 19, 3, 6); break;
    default: frame(5, 3, 19, 21); line(8.5f, 9, 15.5f, 9); line(8.5f, 13, 15.5f, 13); break;
    }
}
void SearchWindow::Draw(float width, float height) {
    const auto& s = style::Current(); const bool english = English();
    Field({14, FieldTop, width - 28, FieldHeight}, edit_.Text(), edit_.Caret(), edit_.From(), edit_.To(),
        english ? L"Apps, files, sums, “dentist tomorrow 3 pm”" : L"Программы, файлы, расчёты, «стоматолог завтра в 15:00»", caret_);
    if (found_.empty()) {
        const std::pair<const wchar_t*, const wchar_t*> tips[]{
            {english ? L"15% of 8400" : L"15% от 8400", english ? L"a sum" : L"посчитает"},
            {english ? L"timer 10 tea" : L"таймер 10 чай", english ? L"the island tells you when it ends" : L"остров скажет, когда время выйдет"},
            {english ? L"dentist tomorrow 3 pm" : L"стоматолог завтра в 15:00", english ? L"goes to the calendar" : L"встанет в календарь"},
            {english ? L"yt music for work" : L"ютуб музыка для работы", english ? L"also wiki, maps, gh" : L"а ещё вики, карты, gh"},
            {english ? L"sleep" : L"спящий режим", english ? L"lock, restart, screenshot, colour picker" : L"заблокировать, перезагрузить, снимок, пипетка"}};
        float y = ListTop + 6;
        for (const auto& [example, what] : tips) { Text(example, {28, y, 240, 34}, 14, .92f, true); Text(what, {276, y, width - 304, 34}, 13, s.secondary); y += 38; }
    }
    for (std::size_t i = first_; i < found_.size() && i < first_ + visible_; ++i) {
        const auto& row = found_[i]; const bool active = i == selected_;
        const WidgetRect at{14, ListTop + static_cast<float>(i - first_) * RowHeight, width - 28, RowHeight - 4};
        if (active) Row(at, s.item, true, false);
        const auto icon = row.icon.empty() ? nullptr : icons_.Find(row.icon);
        if (icon) Canvas().ImageBitmap(icon, {at.x + 10, at.y + 8, 28, 28}); else Glyph(row.glyph, at.x + 12, at.y + 10, .9f);
        const float textWidth = at.width - 62;
        if (row.detail.empty()) Text(row.title, {at.x + 50, at.y, textWidth, at.height}, 14.5f, 1, true);
        else { Text(row.title, {at.x + 50, at.y + 3, textWidth, 21}, 14.5f, 1, true); Text(row.detail, {at.x + 50, at.y + 23, textWidth, 17}, 12, active ? .85f : s.secondary); }
        Add(at, static_cast<int>(i));
    }
    const bool file = selected_ < found_.size() && found_[selected_].kind == FoundKind::File, app = selected_ < found_.size() && found_[selected_].kind == FoundKind::App;
    std::wstring help = english ? L"Enter to open" : L"Enter — открыть";
    if (file) help += english ? L"  ·  Ctrl+Enter to show in its folder" : L"  ·  Ctrl+Enter — показать в папке";
    if (app) help += english ? L"  ·  Ctrl+Enter as administrator" : L"  ·  Ctrl+Enter — от имени администратора";
    if (!found_.empty()) Text(help, {28, height - Footer, width - 56, Footer - 6}, 12, s.faint);
}
}
