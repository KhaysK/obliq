#include "core/weather/weather.h"
#include "core/localization/localization.h"
#include "core/calendar/calendar_date.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <map>
namespace lume::weather {
namespace {
struct SearchCity {
    std::uint32_t id;
    double latitude, longitude;
    const char* russian;
    const char* english;
    const char* timezone;
};
constexpr SearchCity searchCities[] = {
#include "core/weather/world_cities.inc"
};
static_assert(std::size(searchCities) <= SearchCityCapacity);
constexpr bool SortedSearchCities() {
    for (std::size_t index = 1; index < std::size(searchCities); ++index)
        if (searchCities[index - 1].id >= searchCities[index].id) return false;
    return true;
}
static_assert(SortedSearchCities());

bool Text(std::string_view text, std::size_t max) {
    return !text.empty() && text.size() <= max &&
        std::none_of(text.begin(), text.end(), [](unsigned char c) { return c < 32 || c == 127; });
}
bool Number(double value, double min, double max) {
    return std::isfinite(value) && value >= min && value <= max;
}
bool Instant(Millis value) { return value >= 0 && value <= 253402300799999LL; }
int Digits(std::string_view value, std::size_t start, std::size_t length) {
    if (start + length > value.size()) return -1;
    int result = 0;
    for (std::size_t i = start; i < start + length; ++i) {
        if (value[i] < '0' || value[i] > '9') return -1;
        result = result * 10 + value[i] - '0';
    }
    return result;
}
int BeforeYear(int year) {
    const int previous = year - 1;
    return 365 * previous + previous / 4 - previous / 100 + previous / 400;
}
bool SourceUrl(const Snapshot& value) {
    if (value.sourceUrl.empty()) return true;
    if (value.source == Source::MetNorway)
        return value.sourceUrl == "https://api.met.no/weatherapi/locationforecast/2.0/compact";
    return false;
}
}
std::optional<std::size_t> SearchCityIndex(std::string_view id) noexcept {
    constexpr std::string_view prefix = "geo-";
    if (id.size() <= prefix.size() || id.size() > prefix.size() + 10 ||
        id.substr(0, prefix.size()) != prefix) return {};
    id.remove_prefix(prefix.size());
    if (id.front() == '0') return {};
    std::uint32_t number = 0;
    const auto* end = id.data() + id.size();
    const auto parsed = std::from_chars(id.data(), end, number);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return {};
    const auto* entry = std::lower_bound(std::begin(searchCities), std::end(searchCities), number,
        [](const SearchCity& city, std::uint32_t expected) { return city.id < expected; });
    if (entry == std::end(searchCities) || entry->id != number) return {};
    return static_cast<std::size_t>(entry - std::begin(searchCities));
}
std::optional<std::string> SearchCityId(std::size_t index) {
    if (index >= std::size(searchCities)) return {};
    return "geo-" + std::to_string(searchCities[index].id);
}
bool ValidCity(std::string_view id) {
    return id == "auto" || SearchCityIndex(id).has_value();
}
std::optional<Location> NamedLocation(std::string_view id) {
    if (const auto index = SearchCityIndex(id)) {
        const auto& city = searchCities[*index];
        return Location{city.latitude, city.longitude,
            localization::English() ? city.english : city.russian, city.timezone};
    }
    return {};
}
bool ValidLocation(const Location& value) {
    return Number(value.latitude, -90, 90) && Number(value.longitude, -180, 180) &&
        (value.name.empty() || Text(value.name, 240)) &&
        (value.timezone.empty() || Text(value.timezone, 128));
}
std::optional<Millis> ParseLocalMinute(std::string_view text, int offsetMinutes) {
    if (text.size() != 16 || text[4] != '-' || text[7] != '-' ||
        text[10] != 'T' || text[13] != ':' || offsetMinutes < -1440 || offsetMinutes > 1440) return {};
    calendar::Date date{Digits(text, 0, 4), Digits(text, 5, 2), Digits(text, 8, 2)};
    const int hour = Digits(text, 11, 2), minute = Digits(text, 14, 2);
    if (!calendar::IsValidDate(date) || hour < 0 || hour > 23 || minute < 0 || minute > 59) return {};
    const auto days = BeforeYear(date.year) + calendar::DayOfYear(date) - 1 - BeforeYear(1970);
    return days * Day + hour * Hour + (minute - offsetMinutes) * 60000LL;
}
std::optional<Millis> ParseUtc(std::string_view text) {
    if (text.size() < 20 || text.size() > 30 || text.back() != 'Z' || text[16] != ':') return {};
    const auto minute = ParseLocalMinute(text.substr(0, 16), 0);
    const int second = Digits(text, 17, 2);
    if (!minute || second < 0 || second > 59) return {};
    int fractional = 0;
    if (text.size() != 20) {
        if (text[19] != '.' || text.size() < 22) return {};
        for (std::size_t i = 20; i < text.size() - 1; ++i) {
            if (text[i] < '0' || text[i] > '9') return {};
            if (i < 23) fractional += (text[i] - '0') * (i == 20 ? 100 : i == 21 ? 10 : 1);
        }
    }
    return *minute + second * 1000 + fractional;
}
std::optional<std::string> FormatOffset(Millis time, int offsetMinutes) {
    // Leave a day on either side for explicit offset conversion; arithmetic stays bounded.
    if (time < -62135683200000LL || time > 253402387199999LL ||
        offsetMinutes < -1440 || offsetMinutes > 1440) return {};
    const auto local = time + offsetMinutes * 60000LL;
    auto days = local / Day;
    auto remaining = local % Day;
    if (remaining < 0) { --days; remaining += Day; }
    const auto date = calendar::AddDays({1970, 1, 1}, static_cast<int>(days));
    if (!date) return {};
    char text[24]{};
    std::snprintf(text, sizeof(text), "%04d-%02d-%02dT%02d:%02d", date->year, date->month,
        date->day, static_cast<int>(remaining / Hour), static_cast<int>((remaining % Hour) / 60000));
    return std::string(text);
}
std::string ConditionLabel(int code) {
    static const std::map<int, const char*> labels{
        {0,Tr(u8"Ясно")},{1,Tr(u8"Переменная облачность")},{2,Tr(u8"Облачно")},{3,Tr(u8"Пасмурно")},{45,Tr(u8"Туман")},{48,Tr(u8"Изморозь")},
        {51,Tr(u8"Слабая морось")},{53,Tr(u8"Морось")},{55,Tr(u8"Сильная морось")},{56,Tr(u8"Слабая ледяная морось")},{57,Tr(u8"Ледяная морось")},
        {61,Tr(u8"Небольшой дождь")},{63,Tr(u8"Дождь")},{65,Tr(u8"Сильный дождь")},{66,Tr(u8"Слабый ледяной дождь")},{67,Tr(u8"Ледяной дождь")},
        {71,Tr(u8"Небольшой снег")},{73,Tr(u8"Снег")},{75,Tr(u8"Сильный снег")},{77,Tr(u8"Снежные зёрна")},{80,Tr(u8"Небольшой ливень")},
        {81,Tr(u8"Ливень")},{82,Tr(u8"Сильный ливень")},{85,Tr(u8"Небольшой снегопад")},{86,Tr(u8"Сильный снегопад")},
        {95,Tr(u8"Гроза")},{96,Tr(u8"Гроза с градом")},{99,Tr(u8"Сильная гроза с градом")}
    };
    const auto found = labels.find(code);
    return found == labels.end() ? Tr(u8"Нет данных") : found->second;
}
bool ValidSnapshot(const Snapshot& value) {
    if(value.approximateLocation&&value.cityId!="auto")return false;
    const auto clock=[](const std::string& s){return s.empty()||(s.size()==5&&s[2]==':'&&
        s[0]>='0'&&s[0]<='2'&&s[1]>='0'&&s[1]<='9'&&s.substr(0,2)<="23"&&s[3]>='0'&&s[3]<='5'&&s[4]>='0'&&s[4]<='9');};
    if((value.windDirection&&!Number(*value.windDirection,0,360))||
       (value.pressure&&!Number(*value.pressure,300,1200))||(value.visibility&&!Number(*value.visibility,0,200))||
       (value.uv&&!Number(*value.uv,0,30))||(value.precipitation&&!Number(*value.precipitation,0,100))||
       !clock(value.sunrise)||!clock(value.sunset))return false;
    const auto code = [](int c) { return c >= 0 && c <= 999; };
    if (!ValidCity(value.cityId) || !ValidLocation(value.location) || !Text(value.cityName, 240) ||
        !Text(value.timezone, 128) || !Instant(value.updatedAt) || !Instant(value.sourceUpdatedAt) ||
        !Instant(value.validAt) || !Number(value.temperature, -100, 70) || !Number(value.humidity, 0, 100) ||
        (value.apparentTemperature && !Number(*value.apparentTemperature, -120, 100)) ||
        (value.windSpeed && !Number(*value.windSpeed, 0, 540)) || !code(value.weatherCode) ||
        !Text(value.condition, 160) || !SourceUrl(value) ||
        value.hourly.size() > 6 || value.forecast.empty() || value.forecast.size() > 3 ||
        (value.source != Source::Qweather && value.source != Source::MetNorway) ||
        (value.source == Source::Qweather && (value.remainingDay || value.timezone != "Asia/Shanghai"))) return false;
    for (const auto& hour : value.hourly)
        if (!ParseLocalMinute(hour.time, 0) || !Number(hour.temperature, -100, 70) ||
            !code(hour.weatherCode) || !Text(hour.condition, 160)) return false;
    for (std::size_t i = 0; i < value.forecast.size(); ++i) {
        const auto& day = value.forecast[i];
        if (day.date.size() != 10 || !ParseLocalMinute(day.date + "T00:00", 0) ||
            !Number(day.high, -100, 70) || !Number(day.low, -100, day.high) ||
            !code(day.weatherCode) || !Text(day.condition, 160) ||
            (i && day.date <= value.forecast[i - 1].date)) return false;
    }
    return true;
}
}
