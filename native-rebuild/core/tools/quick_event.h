#pragma once
#include "core/calendar/calendar_date.h"
#include <optional>
#include <string>
#include <string_view>

namespace lume::tools {
// "Стоматолог завтра в 15:00" / "Dentist tomorrow 3 pm".
struct QuickEvent {
    std::wstring title;
    calendar::Date day;
    std::optional<int> minutes;   // After midnight.
    bool dated = false;           // A day or a time was named.
};
std::optional<QuickEvent> ReadEvent(std::wstring_view text, calendar::Date today);
// "25", "10 мин", "1 ч 30", "90s", "1:30" -> seconds, at most a day.
std::optional<int> ReadDuration(std::wstring_view text);
}
