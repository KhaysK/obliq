#pragma once
#include "core/calendar/calendar_date.h"
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// Seconds in front of each program, by day. Kept for thirty days in one file on
// this computer.
class ScreenTime {
public:
    static constexpr int KeptDays = 30;
    struct Row { std::string program; int seconds; };
    void Add(int day, const std::string& program, int seconds);
    int Total(int day) const;
    std::vector<Row> Top(int day, std::size_t count) const;   // Longest first.
    std::string Encode() const;
    static ScreenTime Decode(std::string_view);
    void Clear() { days_.clear(); }
private:
    std::map<int, std::map<std::string, int>> days_;
};
// The public contributions calendar of a GitHub profile, oldest first.
struct Contribution { int day; int level; int count; };
std::vector<Contribution> ReadContributions(std::string_view html);
int ContributionStreak(const std::vector<Contribution>&, int today);
bool ValidGitHubName(std::string_view);
}
