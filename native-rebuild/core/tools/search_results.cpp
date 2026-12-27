#include "core/tools/search_results.h"
#include "core/tools/calculator.h"
#include "core/tools/words.h"
#include <algorithm>

namespace lume::tools {
namespace {
struct Page { const wchar_t *ru, *en, *address; };
constexpr Page Pages[]{
    {L"Экран", L"Display", L"ms-settings:display"}, {L"Звук", L"Sound", L"ms-settings:sound"},
    {L"Bluetooth и устройства", L"Bluetooth and devices", L"ms-settings:bluetooth"}, {L"Wi-Fi", L"Wi-Fi", L"ms-settings:network-wifi"},
    {L"Сеть и интернет", L"Network and internet", L"ms-settings:network"}, {L"VPN", L"VPN", L"ms-settings:network-vpn"},
    {L"Обои Windows", L"Windows wallpaper", L"ms-settings:personalization-background"}, {L"Цвета Windows", L"Windows colours", L"ms-settings:personalization-colors"},
    {L"Установленные программы", L"Installed apps", L"ms-settings:appsfeatures"}, {L"Программы по умолчанию", L"Default apps", L"ms-settings:defaultapps"},
    {L"Автозагрузка", L"Startup apps", L"ms-settings:startupapps"}, {L"Обновление Windows", L"Windows Update", L"ms-settings:windowsupdate"},
    {L"Питание и сон", L"Power and sleep", L"ms-settings:powersleep"}, {L"Память и место на диске", L"Storage", L"ms-settings:storagesense"},
    {L"Мышь", L"Mouse", L"ms-settings:mousetouchpad"}, {L"Клавиатура и язык", L"Keyboard and language", L"ms-settings:regionlanguage"},
    {L"Дата и время", L"Date and time", L"ms-settings:dateandtime"}, {L"Принтеры и сканеры", L"Printers and scanners", L"ms-settings:printers"},
    {L"Учётная запись", L"Accounts", L"ms-settings:yourinfo"}, {L"Конфиденциальность", L"Privacy", L"ms-settings:privacy"},
    {L"Безопасность Windows", L"Windows Security", L"windowsdefender:"}, {L"Ночной свет", L"Night light", L"ms-settings:nightlight"},
    {L"Панель задач", L"Taskbar", L"ms-settings:taskbar"}, {L"О компьютере", L"About this PC", L"ms-settings:about"}};
struct Order { const wchar_t *ru, *en, *id; FoundIcon glyph; };
constexpr Order Orders[]{
    {L"Заблокировать", L"Lock", L"lock", FoundIcon::Lock}, {L"Спящий режим", L"Sleep", L"sleep", FoundIcon::Sleep},
    {L"Перезагрузить", L"Restart", L"restart", FoundIcon::Restart}, {L"Выключить компьютер", L"Shut down", L"shutdown", FoundIcon::Power},
    {L"Выйти из учётной записи", L"Sign out", L"signout", FoundIcon::SignOut}, {L"Снимок экрана", L"Screenshot", L"screenshot", FoundIcon::Screenshot},
    {L"Цвет с экрана (пипетка)", L"Colour picker", L"color", FoundIcon::Color}, {L"Диспетчер задач", L"Task Manager", L"tasks", FoundIcon::Tasks},
    {L"Выключить или включить микрофон", L"Mute or unmute the microphone", L"microphone", FoundIcon::Microphone}, {L"Скопировать текст с экрана", L"Copy text from the screen", L"text", FoundIcon::Text},
    {L"Настройки Облика", L"Obliq settings", L"settings", FoundIcon::Settings}};
std::wstring AppIcon(const SearchApp& app) { return app.id.rfind(L"steam:", 0) == 0 ? app.target : L"shell:AppsFolder\\" + app.id; }
int Used(const SearchInput& in, const std::wstring& id) {
    if (!in.used) return 0;
    const auto at = in.used->find(id);
    return at == in.used->end() ? 0 : std::min(at->second * 8, 120);
}
Found AppRow(const SearchInput& in, const SearchApp& app, int score) {
    const bool game = app.id.rfind(L"steam:", 0) == 0;
    return {FoundKind::App, app.name, game ? (in.english ? L"Game" : L"Игра") : (in.english ? L"App" : L"Программа"), app.id, FoundIcon::None, AppIcon(app), score};
}
std::wstring Folder(const std::wstring& path) {
    const auto slash = path.find_last_of(L'\\');
    return slash == std::wstring::npos ? std::wstring{} : path.substr(0, slash);
}
}
std::wstring DurationText(int seconds, bool english) {
    std::wstring out; const auto add = [&](int value, const wchar_t* ru, const wchar_t* en) {
        if (value) out += (out.empty() ? L"" : L" ") + std::to_wstring(value) + L" " + (english ? en : ru); };
    add(seconds / 3600, L"ч", L"h"); add(seconds / 60 % 60, L"мин", L"min"); add(seconds % 60, L"с", L"s");
    return out;
}
std::wstring EventWhen(const QuickEvent& event, calendar::Date today, bool english) {
    constexpr const wchar_t* daysRu[]{L"вс", L"пн", L"вт", L"ср", L"чт", L"пт", L"сб"}; constexpr const wchar_t* daysEn[]{L"Sun", L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat"};
    constexpr const wchar_t* ru[]{L"января", L"февраля", L"марта", L"апреля", L"мая", L"июня", L"июля", L"августа", L"сентября", L"октября", L"ноября", L"декабря"};
    constexpr const wchar_t* en[]{L"January", L"February", L"March", L"April", L"May", L"June", L"July", L"August", L"September", L"October", L"November", L"December"};
    const int away = calendar::DaysSinceUnixEpoch(event.day) - calendar::DaysSinceUnixEpoch(today), weekday = calendar::Weekday(event.day);
    std::wstring out = away == 0 ? (english ? L"today" : L"сегодня") : away == 1 ? (english ? L"tomorrow" : L"завтра") :
        weekday < 0 ? std::wstring{} : std::wstring(english ? daysEn[weekday] : daysRu[weekday]) + L", " + std::to_wstring(event.day.day) + L" " + (english ? en : ru)[event.day.month - 1];
    if (event.minutes) { wchar_t time[]{L',', L' ', L'0', L'0', L':', L'0', L'0', 0}; const int h = *event.minutes / 60, m = *event.minutes % 60;
        time[2] = static_cast<wchar_t>(L'0' + h / 10); time[3] = static_cast<wchar_t>(L'0' + h % 10); time[5] = static_cast<wchar_t>(L'0' + m / 10); time[6] = static_cast<wchar_t>(L'0' + m % 10); out += time; }
    return out;
}
std::vector<Found> Search(const SearchInput& in, std::size_t most) {
    const auto words = Words(in.query); std::vector<Found> out;
    if (words.empty()) return out;
    std::wstring query; for (const auto& word : words) query += (query.empty() ? L"" : L" ") + word;
    const auto say = [&](const wchar_t* ru, const wchar_t* en) { return std::wstring(in.english ? en : ru); };
    // Typed with the other keyboard layout on, which happens all the time.
    const auto other = OtherLayout(query);
    const auto score = [&](const std::wstring& name) -> std::optional<int> {
        const auto plain = Score(query, name); if (plain) return plain;
        const auto swapped = Score(other, name); return swapped && *swapped > 300 ? std::optional<int>(*swapped - 60) : std::nullopt;
    };
    if (const auto value = Calculate(query)) { const auto text = NumberText(*value); out.push_back({FoundKind::Copy, text, say(L"Enter: скопировать", L"Enter to copy"), text, FoundIcon::Sum, {}, 3000}); }
    const auto first = Fold(words[0]);
    if (words.size() > 1 && (first == L"таймер" || first == L"timer")) {
        // The longest beginning that is a time; the rest is what it is for.
        for (std::size_t end = words.size(); end > 1; --end) {
            std::wstring time, label;
            for (std::size_t i = 1; i < end; ++i) time += words[i] + L" ";
            for (std::size_t i = end; i < words.size(); ++i) label += (label.empty() ? L"" : L" ") + words[i];
            if (const auto seconds = ReadDuration(time)) {
                out.push_back({FoundKind::Timer, say(L"Таймер на ", L"Timer for ") + DurationText(*seconds, in.english), label.empty() ? say(L"Остров скажет, когда время выйдет", L"The island tells you when it ends") : label,
                    label, FoundIcon::Timer, {}, 2900, static_cast<std::uint64_t>(*seconds)});
                break;
            }
        }
    }
    if (auto event = ReadEvent(query, in.today); event && event->dated) {
        Found row{FoundKind::Event, say(L"Добавить в календарь: ", L"Add to calendar: ") + event->title, EventWhen(*event, in.today, in.english), {}, FoundIcon::Calendar, {}, 2800};
        row.event = std::move(*event); out.push_back(std::move(row));
    }
    if (auto web = WebShortcut(query, in.english)) {
        std::wstring rest; for (std::size_t i = 1; i < words.size(); ++i) rest += (rest.empty() ? L"" : L" ") + words[i];
        out.push_back({FoundKind::Address, web->name + L": " + rest, say(L"Найти на сайте", L"Search the site"), web->address, FoundIcon::Web, {}, 2700});
    }
    if (auto address = WebAddress(query)) out.push_back({FoundKind::Address, query, say(L"Открыть в браузере", L"Open in the browser"), *address, FoundIcon::Web, {}, 2600});
    if (in.apps) for (const auto& app : *in.apps) if (const auto s = score(app.name)) out.push_back(AppRow(in, app, *s + Used(in, app.id)));
    if (in.windows && query.size() >= 2) for (const auto& window : *in.windows)
        if (const auto s = score(window.title); s && *s > 100) out.push_back({FoundKind::Window, window.title, say(L"Открытое окно", L"Open window"), {}, FoundIcon::File, window.program, *s - 70, window.handle});
    for (const auto& page : Pages) {
        const auto a = score(page.ru), b = Score(query, page.en);
        if (a || b) out.push_back({FoundKind::Settings, in.english ? page.en : page.ru, say(L"Параметры Windows", L"Windows settings"), page.address, FoundIcon::Settings, {}, std::max(a.value_or(0), b.value_or(0)) - 45});
    }
    // A set has the first word: its name was made up to be typed.
    if (in.sets) for (const auto& set : *in.sets) if (const auto s = score(set.name))
        out.push_back({FoundKind::Workspace, set.name, say(L"Рабочий набор: открыть программы по местам", L"Workspace: open its apps in place"), set.id, FoundIcon::Workspace, {}, *s + 130});
    for (const auto& order : Orders) {
        if ((order.glyph == FoundIcon::Microphone && !in.microphone) || (order.glyph == FoundIcon::Text && !in.screenText)) continue;
        const auto a = score(order.ru), b = Score(query, order.en);
        if (a || b) out.push_back({FoundKind::Command, in.english ? order.en : order.ru, say(L"Команда", L"Command"), order.id, order.glyph, {}, std::max(a.value_or(0), b.value_or(0)) - 30});
    }
    if (in.files) for (const auto& file : *in.files)
        out.push_back({FoundKind::File, file.name, Folder(file.path), file.path, file.folder ? FoundIcon::Folder : FoundIcon::File, file.path, std::min(score(file.name).value_or(100), 700) / 2 + Used(in, file.path)});
    std::stable_sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.score != b.score ? a.score > b.score : a.title.size() < b.title.size(); });
    if (out.size() > most) out.resize(most);
    const auto web = WebSearch(query, in.engine, in.english);
    out.push_back({FoundKind::Address, query, say(L"Искать в интернете: ", L"Search the web: ") + web.name, web.address, FoundIcon::Web, {}, 0});
    return out;
}
std::vector<Found> SearchStart(const SearchInput& in, std::size_t most) {
    std::vector<Found> out;
    if (!in.apps || !in.used) return out;
    for (const auto& app : *in.apps) if (const auto at = in.used->find(app.id); at != in.used->end() && at->second > 0) out.push_back(AppRow(in, app, at->second));
    std::stable_sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.score > b.score; });
    if (out.size() > most) out.resize(most);
    return out;
}
}
