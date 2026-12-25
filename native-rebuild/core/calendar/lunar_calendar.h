#pragma once

#include "core/calendar/calendar_date.h"

#include <optional>
#include <string_view>
#include <vector>

namespace lume::calendar {
// Notes that a calendar draws under a day. The original program filled them
// with Chinese lunar dates and festivals; this edition leaves them empty.
struct LunarHoliday {
    std::string_view name;
    bool work = false;
};
struct LunarDetails {
    std::string_view label;
    std::string_view lunarDate;
    std::vector<std::string_view> festivals;
    std::string_view solarTerm;
    std::optional<LunarHoliday> holiday;
};
inline LunarDetails DisplayLunar(Date) { return {}; }
}  // namespace lume::calendar
