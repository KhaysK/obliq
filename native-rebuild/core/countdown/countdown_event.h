#pragma once
#include "core/localization/localization.h"
#include "core/calendar/calendar_date.h"
#include <optional>
#include <string>
#include <string_view>

// One day to count down to (or up from): a holiday that comes round by
// itself, or a title and a date of the user's own. Pure date arithmetic.
namespace lume::countdown {
// Custom is the user's own title and date; the others find their next date.
enum class Preset { Custom, NewYear, WomensDay, LabourDay, Easter, Halloween, Valentine, Christmas };
inline constexpr int kPresetCount = 8;
constexpr bool ValidPreset(int value) { return value >= 0 && value < kPresetCount; }
constexpr std::string_view PresetName(Preset preset) {
    switch (preset) {
        case Preset::Custom: return "custom";
        case Preset::NewYear: return "newYear";
        case Preset::WomensDay: return "womensDay";
        case Preset::LabourDay: return "labourDay";
        case Preset::Easter: return "easter";
        case Preset::Halloween: return "halloween";
        case Preset::Valentine: return "valentine";
        case Preset::Christmas: return "christmas";
    }
    return "custom";
}
constexpr std::optional<Preset> ParsePreset(std::string_view name) {
    for (int value = 0; value < kPresetCount; ++value)
        if (PresetName(static_cast<Preset>(value)) == name) return static_cast<Preset>(value);
    // Chinese holidays saved by the original app become New Year.
    if (name == "springFestival" || name == "dragonBoat" || name == "midAutumn" || name == "nationalDay") return Preset::NewYear;
    return std::nullopt;
}
inline const char* PresetTitle(Preset preset) {
    switch (preset) {
        case Preset::NewYear: return Tr(u8"Новый год");
        case Preset::WomensDay: return Tr(u8"8 Марта");
        case Preset::LabourDay: return Tr(u8"1 Мая");
        case Preset::Easter: return Tr(u8"Пасха");
        case Preset::Halloween: return Tr(u8"Хеллоуин");
        case Preset::Valentine: return Tr(u8"День святого Валентина");
        case Preset::Christmas: return Tr(u8"Рождество");
        case Preset::Custom: break;
    }
    return Tr(u8"Отсчёт дней");
}
struct Event {
    // The next New Year by default.
    Preset preset = Preset::NewYear;
    std::string title;   // Custom only; UTF-8, at most kTitleLimit bytes.
    int date = 0;        // Custom only: days since 1970-01-01, 0 when unset.
    bool yearly = false; // Custom only: the same month and day every year.
    // Custom only: count the days since the date instead (an anniversary,
    // "N days since"). The date is then taken as it is, never moved to next year.
    bool countUp = false;
};
inline constexpr std::size_t kTitleLimit = 120;
inline constexpr int kLatestDate = 2932896;  // 9999-12-31.
struct Reading {
    std::string title;
    calendar::Date target{};
    bool set = false;   // False: a custom event without a date yet.
    int days = 0;       // target - today: positive ahead, 0 today, negative past.
    // For the ring and bar styles: how far through the wait, 0..1. A holiday
    // or yearly event is measured over the year before it; a single date over
    // the 100 days before it.
    double progress = 0;
    // Counting up: the next round number of days (100, 200, ...) and how far
    // off it is; the ring and bar then show the way to it.
    bool countUp = false;
    int milestone = 0, toMilestone = 0;
};
namespace detail {
inline std::optional<calendar::Date> Fixed(calendar::Date today, int month, int day) {
    calendar::Date candidate{today.year, month, day};
    if (!calendar::IsValidDate(candidate)) candidate.day = calendar::DaysInMonth(candidate.year, month);
    if (candidate < today) {
        candidate = {today.year + 1, month, day};
        if (!calendar::IsValidDate(candidate)) candidate.day = calendar::DaysInMonth(candidate.year, month);
    }
    return calendar::IsValidDate(candidate) ? std::optional<calendar::Date>{candidate} : std::nullopt;
}
// Western Easter Sunday (the anonymous Gregorian algorithm).
inline std::optional<calendar::Date> Easter(calendar::Date today) {
    for (int year = today.year; year <= today.year + 1; ++year) {
        const int a = year % 19, b = year / 100, c = year % 100, d = b / 4, e = b % 4;
        const int f = (b + 8) / 25, g = (b - f + 1) / 3, h = (19 * a + b - d - g + 15) % 30;
        const int i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7, m = (a + 11 * h + 22 * l) / 451;
        const int n = h + l - 7 * m + 114;
        const calendar::Date date{year, n / 31, n % 31 + 1};
        if (!(date < today)) return date;
    }
    return std::nullopt;
}
}  // namespace detail
inline std::optional<calendar::Date> Target(const Event& event, calendar::Date today) {
    switch (event.preset) {
        case Preset::NewYear: return detail::Fixed(today, 1, 1);
        case Preset::WomensDay: return detail::Fixed(today, 3, 8);
        case Preset::LabourDay: return detail::Fixed(today, 5, 1);
        case Preset::Easter: return detail::Easter(today);
        case Preset::Halloween: return detail::Fixed(today, 10, 31);
        case Preset::Valentine: return detail::Fixed(today, 2, 14);
        case Preset::Christmas: return detail::Fixed(today, 12, 25);
        case Preset::Custom: break;
    }
    if (event.date <= 0 || event.date > kLatestDate) return std::nullopt;
    const auto chosen = calendar::AddDays({1970, 1, 1}, event.date);
    if (!chosen) return std::nullopt;
    return event.yearly && !event.countUp ? detail::Fixed(today, chosen->month, chosen->day) : chosen;
}
inline Reading Read(const Event& event, calendar::Date today) {
    Reading reading;
    reading.title = event.preset == Preset::Custom ? (event.title.empty() ? std::string(Tr(u8"Отсчёт дней")) : event.title) : PresetTitle(event.preset);
    const auto target = Target(event, today);
    if (!target || !calendar::IsValidDate(today)) return reading;
    reading.set = true;
    reading.target = *target;
    reading.days = calendar::DaysSinceUnixEpoch(*target) - calendar::DaysSinceUnixEpoch(today);
    if (event.preset == Preset::Custom && event.countUp && reading.days <= 0) {
        const int elapsed = -reading.days;
        reading.countUp = true;
        reading.milestone = (elapsed / 100 + 1) * 100;
        reading.toMilestone = reading.milestone - elapsed;
        reading.progress = (elapsed % 100) / 100.0;
        return reading;
    }
    const bool recurring = event.preset != Preset::Custom || event.yearly;
    const double span = recurring ? 365.0 : 100.0;
    reading.progress = reading.days <= 0 ? 1.0 : reading.days >= span ? 0.0 : 1.0 - reading.days / span;
    return reading;
}
inline bool Valid(const Event& event) {
    return ValidPreset(static_cast<int>(event.preset)) && event.title.size() <= kTitleLimit && event.date >= 0 && event.date <= kLatestDate;
}
}  // namespace lume::countdown
