#include "core/tools/activity.h"
#include "vendor/nlohmann/json.hpp"
#include <algorithm>
#include <unordered_map>

namespace lume::tools {
namespace {
using Json = nlohmann::json;
constexpr int DaySeconds = 86400;
constexpr std::size_t MostPrograms = 200, LongestName = 260;
std::string_view Attribute(std::string_view tag, std::string_view name) {
    const auto key = std::string(name) + "=\"";
    const auto at = tag.find(key);
    if (at == std::string_view::npos) return {};
    const auto rest = tag.substr(at + key.size());
    const auto end = rest.find('"');
    return end == std::string_view::npos ? std::string_view{} : rest.substr(0, end);
}
int Number(std::string_view text) {
    int value = 0; bool any = false;
    for (const char c : text) {
        if (c >= '0' && c <= '9') { any = true; value = std::min(value, 100000) * 10 + (c - '0'); }
        else if (c != ',') break;
    }
    return any ? value : 0;
}
int Day(std::string_view text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return 0;
    const calendar::Date date{Number(text.substr(0, 4)), Number(text.substr(5, 2)), Number(text.substr(8, 2))};
    return calendar::IsValidDate(date) ? static_cast<int>(calendar::DaysSinceUnixEpoch(date)) : 0;
}
}
void ScreenTime::Add(int day, const std::string& program, int seconds) {
    if (day <= 0 || program.empty() || program.size() > LongestName || seconds <= 0) return;
    auto& programs = days_[day];
    if (programs.size() >= MostPrograms && !programs.count(program)) return;
    auto& total = programs[program]; total = std::min(total + seconds, DaySeconds);
    while (!days_.empty() && days_.begin()->first <= days_.rbegin()->first - KeptDays) days_.erase(days_.begin());
}
int ScreenTime::Total(int day) const {
    const auto at = days_.find(day); int total = 0;
    if (at != days_.end()) for (const auto& [program, seconds] : at->second) total += seconds;
    return std::min(total, DaySeconds);
}
std::vector<ScreenTime::Row> ScreenTime::Top(int day, std::size_t count) const {
    std::vector<Row> rows;
    if (const auto at = days_.find(day); at != days_.end()) for (const auto& [program, seconds] : at->second) rows.push_back({program, seconds});
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.seconds != b.seconds ? a.seconds > b.seconds : a.program < b.program; });
    if (rows.size() > count) rows.resize(count);
    return rows;
}
std::string ScreenTime::Encode() const {
    Json days = Json::object();
    for (const auto& [day, programs] : days_) days[std::to_string(day)] = programs;
    return Json{{"version", 1}, {"days", days}}.dump(-1, ' ', false, Json::error_handler_t::replace);
}
ScreenTime ScreenTime::Decode(std::string_view text) {
    ScreenTime out;
    const auto json = Json::parse(text.begin(), text.end(), nullptr, false);
    const auto days = json.is_object() ? json.find("days") : json.end();
    if (!json.is_object() || days == json.end() || !days->is_object()) return out;
    for (const auto& [key, programs] : days->items()) {
        const int day = Number(key);
        if (!programs.is_object()) continue;
        for (const auto& [program, seconds] : programs.items())
            if (seconds.is_number_integer()) out.Add(day, program, static_cast<int>(std::clamp<std::int64_t>(seconds.get<std::int64_t>(), 0, DaySeconds)));
    }
    return out;
}
std::vector<Contribution> ReadContributions(std::string_view html) {
    std::unordered_map<std::string_view, int> counts;
    for (auto at = html.find("<tool-tip"); at != std::string_view::npos; at = html.find("<tool-tip", at + 1)) {
        const auto end = html.find('>', at);
        if (end == std::string_view::npos) break;
        auto text = html.substr(end + 1, 64);
        while (!text.empty() && (text[0] == ' ' || text[0] == '\n')) text.remove_prefix(1);
        if (const auto id = Attribute(html.substr(at, end - at), "for"); !id.empty()) counts[id] = Number(text);
    }
    std::vector<Contribution> out;
    for (auto at = html.find("<td"); at != std::string_view::npos; at = html.find("<td", at + 1)) {
        const auto end = html.find('>', at);
        if (end == std::string_view::npos) break;
        const auto tag = html.substr(at, end - at);
        const int day = Day(Attribute(tag, "data-date"));
        const auto level = Attribute(tag, "data-level");
        if (!day || level.size() != 1 || level[0] < '0' || level[0] > '4') continue;
        const auto count = counts.find(Attribute(tag, "id"));
        out.push_back({day, level[0] - '0', count == counts.end() ? 0 : count->second});
        if (out.size() >= 800) break;
    }
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.day < b.day; });
    return out;
}
int ContributionStreak(const std::vector<Contribution>& days, int today) {
    int streak = 0;
    for (auto at = days.rbegin(); at != days.rend(); ++at) {
        if (at->day > today) continue;
        // Today is not over: an empty one does not end anything yet.
        if (!at->level) { if (at->day == today) continue; break; }
        ++streak;
    }
    return streak;
}
bool ValidGitHubName(std::string_view name) {
    return !name.empty() && name.size() <= 39 && name.front() != '-' && name.back() != '-' &&
        std::all_of(name.begin(), name.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-'; });
}
}
