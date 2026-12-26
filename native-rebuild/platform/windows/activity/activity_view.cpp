#include "platform/windows/activity/activity_view.h"
#include "core/tools/search_results.h"
#include "platform/windows/widget_ui/style.h"
#include "platform/windows/widget_ui/text_fit.h"
#include <algorithm>

namespace lume::platform::windows {
namespace {
constexpr float DesignWidth = 400, DesignHeight = 190;
// Drawn in one size and scaled, so that it looks the same at every size.
struct Scaled {
    WidgetCanvas& c;
    Scaled(WidgetCanvas& canvas, float width, float height) : c(canvas) {
        const float k = std::clamp(std::min(width / DesignWidth, height / DesignHeight), .35f, 4.f);
        c.Offset((width - DesignWidth * k) / 2, (height - DesignHeight * k) / 2); c.Scale(k);
    }
    ~Scaled() { c.Scale(1); c.Offset(0, 0); }
};
void Say(WidgetCanvas& c, const std::wstring& text, WidgetRect at, float size, float alpha, WidgetTextWeight weight = WidgetTextWeight::Normal, WidgetTextAlign align = WidgetTextAlign::Left) {
    c.Text(FitWeightedText(c, text, at.width, size, weight), at, size, style::Current().text, alpha, weight, align);
}
std::wstring Spent(int seconds, bool english) {
    if (seconds < 60) return english ? L"0 min" : L"0 мин";
    return lume::tools::DurationText(seconds / 60 * 60, english);
}
}
void DrawScreenTime(WidgetCanvas& c, float width, float height, const ScreenTimeReading& r, bool english) {
    const Scaled scale(c, width, height); const auto& s = style::Current();
    Say(c, english ? L"Screen time" : L"Экранное время", {22, 16, 160, 20}, 13, s.secondary + .1f);
    Say(c, Spent(r.today, english), {22, 36, 166, 36}, 26, 1, WidgetTextWeight::Semibold);
    Say(c, (english ? L"yesterday " : L"вчера ") + Spent(r.yesterday, english), {22, 71, 160, 18}, 12, s.secondary);
    const int most = std::max(3600, r.week.empty() ? 0 : *std::max_element(r.week.begin(), r.week.end()));
    for (std::size_t i = 0; i < r.week.size() && i < 7; ++i) {
        const float x = 22 + static_cast<float>(i) * 22, tall = std::max(3.f, 48.f * static_cast<float>(r.week[i]) / static_cast<float>(most)); const bool last = i + 1 == r.week.size();
        c.Rounded({x, 153 - tall, 13, tall}, 3.5f, last ? s.focus : s.ink, last ? 1 : .28f);
        if (i < r.weekdays.size()) Say(c, std::wstring(1, r.weekdays[i]), {x - 4, 156, 21, 16}, 10.5f, last ? .95f : s.faint, WidgetTextWeight::Normal, WidgetTextAlign::Center);
    }
    c.Line(196, 22, 196, 168, s.ink, s.divider);
    if (r.programs.empty()) Say(c, english ? L"Counting starts now" : L"Считаем с этой минуты", {212, 70, 170, 40}, 13, s.secondary, WidgetTextWeight::Normal, WidgetTextAlign::Center);
    const int first = r.programs.empty() ? 1 : std::max(1, r.programs[0].seconds);
    for (std::size_t i = 0; i < r.programs.size() && i < 4; ++i) {
        const auto& row = r.programs[i]; const float y = 18 + static_cast<float>(i) * 39;
        Say(c, row.name, {212, y, 104, 18}, 12.5f, .95f, WidgetTextWeight::Medium);
        Say(c, Spent(row.seconds, english), {312, y, 68, 18}, 11.5f, s.secondary, WidgetTextWeight::Normal, WidgetTextAlign::Right);
        c.Rounded({212, y + 22, 168, 5}, 2.5f, s.ink, s.track);
        c.Rounded({212, y + 22, std::max(5.f, 168.f * static_cast<float>(row.seconds) / static_cast<float>(first)), 5}, 2.5f, s.focus, .95f);
    }
}
void DrawGitHub(WidgetCanvas& c, float width, float height, const GitHubReading& r, bool english) {
    const Scaled scale(c, width, height); const auto& s = style::Current();
    if (r.status != GitHubStatus::Ready || r.days.empty()) {
        Say(c, L"GitHub", {22, 16, 200, 20}, 13, s.secondary + .1f);
        const auto text = r.status == GitHubStatus::NoName ? (english ? L"Enter your name in the settings, on the page “Tools”" : L"Впишите своё имя в настройках, раздел «Инструменты»") :
            r.status == GitHubStatus::NotFound ? (english ? L"There is no such name on GitHub" : L"Такого имени на GitHub нет") :
            r.status == GitHubStatus::Offline ? (english ? L"GitHub does not answer. Trying again soon" : L"GitHub не отвечает. Скоро попробуем снова") : (english ? L"Loading…" : L"Загружаем…");
        c.WrappedText(text, {40, 74, 320, 60}, 14, s.text, .85f, WidgetTextWeight::Normal, WidgetTextAlign::Center); return;
    }
    int year = 0; for (const auto& day : r.days) year += day.count;
    const int streak = lume::tools::ContributionStreak(r.days, r.today); const auto now = std::find_if(r.days.begin(), r.days.end(), [&](const auto& day) { return day.day == r.today; });
    Say(c, r.name, {22, 15, 200, 22}, 15, 1, WidgetTextWeight::Semibold);
    Say(c, (english ? L"today " : L"сегодня ") + std::to_wstring(now == r.days.end() ? 0 : now->count), {222, 15, 156, 22}, 12.5f, s.secondary, WidgetTextWeight::Normal, WidgetTextAlign::Right);
    // Weeks in columns, Sunday on top like on the site, the newest at the right.
    constexpr float Cell = 11, Step = 13.8f, Top = 45; constexpr int Columns = 26;
    const int last = r.days.back().day, lastWeekday = (last + 4) % 7;   // 1970-01-01 was a Thursday.
    for (auto day = r.days.rbegin(); day != r.days.rend(); ++day) {
        const int weekday = (day->day + 4) % 7, column = Columns - 1 - (last - lastWeekday - (day->day - weekday)) / 7;
        if (column < 0) break;
        const WidgetRect at{22 + static_cast<float>(column) * Step, Top + static_cast<float>(weekday) * Step, Cell, Cell};
        constexpr float strength[]{0, .38f, .58f, .8f, 1};
        if (day->level > 0) c.Rounded(at, 2.8f, s.good, strength[std::min(day->level, 4)]); else c.Rounded(at, 2.8f, s.ink, .1f);
    }
    Say(c, (english ? L"in a year: " : L"за год: ") + std::to_wstring(year), {22, 150, 170, 20}, 12.5f, s.secondary);
    Say(c, (english ? L"days in a row: " : L"дней подряд: ") + std::to_wstring(streak), {200, 150, 178, 20}, 12.5f, streak ? .95f : s.secondary, WidgetTextWeight::Normal, WidgetTextAlign::Right);
}
}
