#include "core/tools/racing.h"
#include "core/calendar/calendar_date.h"
#include "core/tools/utf.h"
#include "vendor/nlohmann/json.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace lume::tools {
namespace {
using Json = nlohmann::json;
const Json& At(const Json& json, const char* key) { static const Json none; if (!json.is_object()) return none; const auto at = json.find(key); return at == json.end() ? none : *at; }
std::string Text(const Json& json, const char* key) { const auto& at = At(json, key); return at.is_string() ? at.get<std::string>() : std::string{}; }
int Number(const Json& json, const char* key) { return std::atoi(Text(json, key).c_str()); }
struct Pair { const char* key; const wchar_t* name; };
constexpr Pair Races[]{{"Australian Grand Prix", L"Гран-при Австралии"}, {"Chinese Grand Prix", L"Гран-при Китая"}, {"Japanese Grand Prix", L"Гран-при Японии"},
    {"Bahrain Grand Prix", L"Гран-при Бахрейна"}, {"Saudi Arabian Grand Prix", L"Гран-при Саудовской Аравии"}, {"Miami Grand Prix", L"Гран-при Майами"},
    {"Emilia Romagna Grand Prix", L"Гран-при Эмилии-Романьи"}, {"Monaco Grand Prix", L"Гран-при Монако"}, {"Spanish Grand Prix", L"Гран-при Испании"},
    {"Barcelona Grand Prix", L"Гран-при Барселоны"}, {"Canadian Grand Prix", L"Гран-при Канады"}, {"Austrian Grand Prix", L"Гран-при Австрии"},
    {"British Grand Prix", L"Гран-при Великобритании"}, {"Belgian Grand Prix", L"Гран-при Бельгии"}, {"Hungarian Grand Prix", L"Гран-при Венгрии"},
    {"Dutch Grand Prix", L"Гран-при Нидерландов"}, {"Italian Grand Prix", L"Гран-при Италии"}, {"Azerbaijan Grand Prix", L"Гран-при Азербайджана"},
    {"Singapore Grand Prix", L"Гран-при Сингапура"}, {"United States Grand Prix", L"Гран-при США"}, {"Mexico City Grand Prix", L"Гран-при Мехико"},
    {"S\xc3\xa3o Paulo Grand Prix", L"Гран-при Сан-Паулу"}, {"Brazilian Grand Prix", L"Гран-при Бразилии"}, {"Las Vegas Grand Prix", L"Гран-при Лас-Вегаса"},
    {"Qatar Grand Prix", L"Гран-при Катара"}, {"Abu Dhabi Grand Prix", L"Гран-при Абу-Даби"}, {"Portuguese Grand Prix", L"Гран-при Португалии"}, {"Turkish Grand Prix", L"Гран-при Турции"}};
constexpr Pair Drivers[]{{"antonelli", L"Антонелли"}, {"max_verstappen", L"Ферстаппен"}, {"russell", L"Расселл"}, {"norris", L"Норрис"}, {"hamilton", L"Хэмилтон"},
    {"leclerc", L"Леклер"}, {"piastri", L"Пиастри"}, {"alonso", L"Алонсо"}, {"stroll", L"Стролл"}, {"sainz", L"Сайнс"}, {"albon", L"Албон"}, {"gasly", L"Гасли"},
    {"ocon", L"Окон"}, {"bearman", L"Берман"}, {"hulkenberg", L"Хюлькенберг"}, {"bortoleto", L"Бортолето"}, {"lawson", L"Лоусон"}, {"hadjar", L"Хаджар"},
    {"tsunoda", L"Цунода"}, {"colapinto", L"Колапинто"}, {"perez", L"Перес"}, {"bottas", L"Боттас"}, {"arvid_lindblad", L"Линдблад"}, {"lindblad", L"Линдблад"}, {"doohan", L"Дуэн"}};
}
std::int64_t RaceTime(const std::string& date, const std::string& time) {
    int y = 0, m = 0, d = 0, h = 0, min = 0;
    if (date.size() != 10 || std::sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d) != 3 || !calendar::IsValidDate({y, m, d})) return 0;
    if (time.size() >= 5 && std::sscanf(time.c_str(), "%d:%d", &h, &min) == 2 && (h < 0 || h > 23 || min < 0 || min > 59)) return 0;
    return static_cast<std::int64_t>(calendar::DaysSinceUnixEpoch({y, m, d})) * 86400 + h * 3600 + min * 60;
}
Season ReadSeason(std::string_view text) {
    Season out; const auto json = Json::parse(text.begin(), text.end(), nullptr, false);
    const auto& table = At(At(json, "MRData"), "RaceTable"); out.year = Number(table, "season");
    const auto& races = At(table, "Races"); if (!races.is_array()) return out;
    const auto moment = [](const Json& row, const char* key) { const auto& at = At(row, key); return at.is_object() ? RaceTime(Text(at, "date"), Text(at, "time")) : 0; };
    for (const auto& row : races) {
        Race race; race.round = Number(row, "round"); race.name = Text(row, "raceName"); race.city = Text(At(At(row, "Circuit"), "Location"), "locality");
        race.timed = !Text(row, "time").empty(); race.start = RaceTime(Text(row, "date"), Text(row, "time"));
        race.qualifying = moment(row, "Qualifying"); race.sprint = moment(row, "Sprint");
        if (race.start && !race.name.empty()) out.races.push_back(std::move(race));
    }
    std::sort(out.races.begin(), out.races.end(), [](const Race& a, const Race& b) { return a.start < b.start; });
    return out;
}
Standings ReadStandings(std::string_view text) {
    Standings out; const auto json = Json::parse(text.begin(), text.end(), nullptr, false);
    const auto& lists = At(At(At(json, "MRData"), "StandingsTable"), "StandingsLists");
    if (!lists.is_array() || lists.empty()) return out;
    const auto& list = lists[0]; out.year = Number(list, "season"); out.round = Number(list, "round");
    const auto& rows = At(list, "DriverStandings"); if (!rows.is_array()) return out;
    for (const auto& row : rows) {
        const auto& who = At(row, "Driver"); const auto& teams = At(row, "Constructors");
        Driver driver; driver.place = Number(row, "position"); driver.id = Text(who, "driverId"); driver.family = Text(who, "familyName"); driver.points = std::atof(Text(row, "points").c_str());
        if (teams.is_array() && !teams.empty()) driver.team = Text(teams.back(), "name");
        if (!driver.place) driver.place = static_cast<int>(out.drivers.size()) + 1;
        if (!driver.family.empty()) out.drivers.push_back(std::move(driver));
    }
    return out;
}
const Race* NextRace(const Season& season, std::int64_t now) {
    // A race takes about two hours; one without an hour lasts the whole day.
    for (const auto& race : season.races) if (race.start + (race.timed ? 2 * 3600 : 86400) > now) return &race;
    return nullptr;
}
std::wstring RaceName(const Race& race, bool english) {
    if (!english) for (const auto& pair : Races) if (race.name == pair.key) return pair.name;
    return utf::Wide(race.name);
}
std::wstring DriverName(const Driver& driver, bool english) {
    if (!english) for (const auto& pair : Drivers) if (driver.id == pair.key) return pair.name;
    return utf::Wide(driver.family);
}
std::wstring TimeUntil(std::int64_t start, std::int64_t now, bool english) {
    const auto left = start - now;
    if (left <= 0) return english ? L"on now" : L"идёт сейчас";
    const auto minutes = std::max<std::int64_t>(1, (left + 59) / 60), days = minutes / 1440, hours = minutes / 60 % 24, rest = minutes % 60;
    const auto n = [](std::int64_t v) { return std::to_wstring(v); };
    if (days) {
        const auto tens = days % 100, ones = days % 10;
        const std::wstring word = english ? (days == 1 ? L" day" : L" days") : tens >= 11 && tens <= 14 ? L" дней" : ones == 1 ? L" день" : ones >= 2 && ones <= 4 ? L" дня" : L" дней";
        return n(days) + word + (days < 10 && hours ? L" " + n(hours) + (english ? L" h" : L" ч") : L"");
    }
    return (hours ? n(hours) + (english ? L" h " : L" ч ") : L"") + n(rest) + (english ? L" min" : L" мин");
}
std::wstring PointsText(double points) {
    const auto whole = static_cast<long long>(std::floor(points)); const int part = static_cast<int>(std::lround((points - static_cast<double>(whole)) * 10));
    return std::to_wstring(whole) + (part ? L"." + std::to_wstring(part) : L"");
}
}
