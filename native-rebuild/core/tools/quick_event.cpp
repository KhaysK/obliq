#include "core/tools/quick_event.h"
#include "core/tools/words.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace lume::tools {
namespace {
constexpr int DaySeconds = 86400;
bool Among(const std::wstring& word, std::initializer_list<const wchar_t*> list) {
    return std::any_of(list.begin(), list.end(), [&](const wchar_t* item) { return word == item; });
}
std::optional<int> Number(std::wstring_view text, int most) {
    if (text.empty() || text.size() > 6 || !std::all_of(text.begin(), text.end(), Digit)) return {};
    int value = 0;
    for (const auto c : text) value = value * 10 + (c - L'0');
    return value <= most ? std::optional<int>(value) : std::nullopt;
}
// 0 is Monday.
int DayOfWeek(const std::wstring& word) {
    const std::array<std::initializer_list<const wchar_t*>, 7> days{{
        {L"понедельник", L"пн", L"monday", L"mon"}, {L"вторник", L"вт", L"tuesday", L"tue"},
        {L"среда", L"среду", L"ср", L"wednesday", L"wed"}, {L"четверг", L"чт", L"thursday", L"thu"},
        {L"пятница", L"пятницу", L"пт", L"friday", L"fri"}, {L"суббота", L"субботу", L"сб", L"saturday", L"sat"},
        {L"воскресенье", L"вс", L"sunday", L"sun"}}};
    for (std::size_t i = 0; i < days.size(); ++i) if (Among(word, days[i])) return static_cast<int>(i);
    return -1;
}
int Month(const std::wstring& word) {
    constexpr const wchar_t* ru[]{L"январ", L"феврал", L"март", L"апрел", L"ма", L"июн", L"июл", L"август", L"сентябр", L"октябр", L"ноябр", L"декабр"};
    constexpr const wchar_t* en[]{L"january", L"february", L"march", L"april", L"may", L"june", L"july", L"august", L"september", L"october", L"november", L"december"};
    for (int i = 0; i < 12; ++i) {
        const std::wstring stem = ru[i];
        if (i == 4 ? Among(word, {L"мая", L"май"}) : word.size() >= stem.size() && word.size() <= stem.size() + 1 && word.compare(0, stem.size(), stem) == 0) return i + 1;
        if (word == en[i] || (word.size() == 3 && std::wstring(en[i]).compare(0, 3, word) == 0)) return i + 1;
    }
    return 0;
}
std::optional<int> Clock(std::wstring word) {
    std::optional<bool> afternoon;
    if (word.size() > 2 && (word.compare(word.size() - 2, 2, L"pm") == 0 || word.compare(word.size() - 2, 2, L"am") == 0)) {
        afternoon = word[word.size() - 2] == L'p'; word.resize(word.size() - 2);
    }
    const auto colon = word.find_first_of(L":.");
    std::optional<int> hours, minutes = 0;
    if (colon != std::wstring::npos) {
        if (word.size() - colon != 3) return {};
        hours = Number(std::wstring_view(word).substr(0, colon), 23); minutes = Number(std::wstring_view(word).substr(colon + 1), 59);
    } else if (afternoon) hours = Number(word, 12);
    if (!hours || !minutes) return {};
    if (afternoon) { if (*hours < 1 || *hours > 12) return {}; hours = *hours % 12 + (*afternoon ? 12 : 0); }
    return *hours * 60 + *minutes;
}
bool Joiner(const std::wstring& word) {
    return Among(word, {L"в", L"во", L"на", L"к", L"at", L"on", L"@"});
}
void DropJoiner(std::vector<std::wstring>& words) { if (!words.empty() && Joiner(Fold(words.back()))) words.pop_back(); }
}
std::optional<QuickEvent> ReadEvent(std::wstring_view text, calendar::Date today) {
    const auto words = Words(text);
    QuickEvent out{{}, today, {}, false};
    std::vector<std::wstring> title;
    bool day = false;
    const auto fold = [&](std::size_t i) {
        auto word = i < words.size() ? Fold(words[i]) : std::wstring{};
        while (!word.empty() && (word.back() == L',' || word.back() == L';')) word.pop_back();
        return word;
    };
    for (std::size_t i = 0; i < words.size(); ++i) {
        const auto word = fold(i), next = fold(i + 1);
        if (!out.minutes) {
            if (const bool half = next == L"pm" || next == L"am"; half) {
                if (const auto at = Clock(word + next)) { out.minutes = at; ++i; DropJoiner(title); continue; }
            }
            // "15.30" is a time, "15.12" after a day of the week still is; a bare date is read below.
            if (const auto at = Clock(word)) { out.minutes = at; DropJoiner(title); continue; }
            // "в 15" and "в 15 часов"
            if (!title.empty() && Among(Fold(title.back()), {L"в", L"at"}))
                if (const auto at = Number(word, 23)) {
                    if (Among(next, {L"ч", L"час", L"часа", L"часов"})) ++i;
                    if (Month(next) == 0) { out.minutes = *at * 60; DropJoiner(title); continue; }
                }
        }
        if (!day) {
            std::optional<calendar::Date> found;
            if (Among(word, {L"сегодня", L"today"})) found = today;
            else if (Among(word, {L"завтра", L"tomorrow"})) found = calendar::AddDays(today, 1);
            else if (word == L"послезавтра") found = calendar::AddDays(today, 2);
            else if (const int name = DayOfWeek(word); name >= 0) {
                const int now = (calendar::Weekday(today) + 6) % 7, ahead = (name - now + 7) % 7;
                found = calendar::AddDays(today, ahead == 0 ? 7 : ahead);
            } else if (const auto number = Number(word, 31); number && *number > 0 && Month(next)) {
                // "5 января": this year, or the next one if that day is over.
                calendar::Date date{today.year, Month(next), *number};
                if (*number <= calendar::DaysInMonth(date.year, date.month)) {
                    if (calendar::DaysSinceUnixEpoch(date) < calendar::DaysSinceUnixEpoch(today)) ++date.year;
                    if (*number <= calendar::DaysInMonth(date.year, date.month)) { found = date; ++i; }
                }
            }
            if (found) { out.day = *found; day = true; DropJoiner(title); continue; }
        }
        title.push_back(words[i]);
    }
    for (const auto& word : title) out.title += (out.title.empty() ? L"" : L" ") + word;
    while (!out.title.empty() && (out.title.back() == L',' || out.title.back() == L' ')) out.title.pop_back();
    out.dated = day || out.minutes;
    return out.title.empty() ? std::nullopt : std::optional<QuickEvent>(out);
}
std::optional<int> ReadDuration(std::wstring_view source) {
    std::wstring text;
    for (const auto& word : Words(Fold(source))) text += word + L' ';
    while (!text.empty() && text.back() == L' ') text.pop_back();
    if (text.empty() || text.size() > 40) return {};
    if (const auto minutes = Number(text, 1440)) return *minutes ? std::optional<int>(*minutes * 60) : std::nullopt;
    if (const auto colon = text.find(L':'); colon != std::wstring::npos) {
        const auto minutes = Number(std::wstring_view(text).substr(0, colon), 1440), seconds = Number(std::wstring_view(text).substr(colon + 1), 59);
        if (!minutes || !seconds) return {};
        const int total = *minutes * 60 + *seconds;
        return total > 0 && total <= DaySeconds ? std::optional<int>(total) : std::nullopt;
    }
    double total = 0; int last = 0;
    std::wstring number, unit;
    const auto flush = [&] {
        if (number.empty() && unit.empty()) return true;
        if (number.empty()) return false;
        int size = 0;
        if (Among(unit, {L"ч", L"час", L"часа", L"часов", L"h", L"hr", L"hour", L"hours"})) size = 3600;
        else if (Among(unit, {L"м", L"мин", L"минута", L"минуту", L"минуты", L"минут", L"m", L"min", L"mins", L"minute", L"minutes"})) size = 60;
        else if (Among(unit, {L"с", L"сек", L"секунда", L"секунду", L"секунды", L"секунд", L"s", L"sec", L"secs", L"seconds"})) size = 1;
        else if (unit.empty() && last == 3600) size = 60;   // "1 ч 30"
        else return false;
        double value = 0, step = 1; bool point = false;
        for (const auto c : number) {
            if (c == L'.') { if (point) return false; point = true; }
            else if (point) value += (c - L'0') * (step /= 10);
            else value = value * 10 + (c - L'0');
        }
        total += value * size; last = size; number.clear(); unit.clear();
        return total <= DaySeconds;
    };
    for (const auto c : text) {
        if (Digit(c)) { if (!unit.empty() && !flush()) return {}; number += c; }
        else if ((c == L'.' || c == L',') && !number.empty() && unit.empty()) number += L'.';
        else if (Letter(c)) unit += c;
        else if (c != L' ' && c != L'.') return {};
    }
    if (!flush()) return {};
    const int seconds = static_cast<int>(std::lround(total));
    return seconds > 0 ? std::optional<int>(seconds) : std::nullopt;
}
}
