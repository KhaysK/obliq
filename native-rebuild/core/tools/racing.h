#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// Formula 1 as the open service api.jolpi.ca tells it. Times are Unix seconds.
struct Race {
    int round = 0; std::string name, city; std::int64_t start = 0;
    bool timed = false;             // Without an hour only the day is known.
    std::int64_t qualifying = 0, sprint = 0;
};
struct Driver { int place = 0; std::string id, family, team; double points = 0; };
struct Season { int year = 0; std::vector<Race> races; };
struct Standings { int year = 0, round = 0; std::vector<Driver> drivers; };
Season ReadSeason(std::string_view json);
Standings ReadStandings(std::string_view json);
// The race that is on or comes next.
const Race* NextRace(const Season&, std::int64_t now);
std::wstring RaceName(const Race&, bool english);
std::wstring DriverName(const Driver&, bool english);
// "3 дня 4 ч", "2 ч 10 мин"; "идёт сейчас" for a race that has started.
std::wstring TimeUntil(std::int64_t start, std::int64_t now, bool english);
std::wstring PointsText(double);
// "2026-03-08" and "04:00:00Z"; zero when it cannot be read.
std::int64_t RaceTime(const std::string& date, const std::string& time);
}
