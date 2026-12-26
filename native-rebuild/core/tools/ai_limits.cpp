#include "core/tools/ai_limits.h"
#include "vendor/nlohmann/json.hpp"
#include <algorithm>
#include <cmath>

namespace lume::tools {
namespace {
using Json = nlohmann::json;
constexpr std::int64_t Hours5 = 5 * 3600, Days7 = 7 * 86400;
std::optional<double> Number(const Json& object, std::initializer_list<const char*> keys) {
    for (const auto* key : keys)
        if (const auto at = object.find(key); at != object.end() && at->is_number()) {
            const double value = at->get<double>();
            if (std::isfinite(value)) return value;
        }
    return {};
}
std::int64_t Seconds(double value) { return static_cast<std::int64_t>(std::clamp(value, 0., 1e11)); }
}
std::optional<std::int64_t> LimitWindow::RunsOut(std::int64_t now) const {
    const auto left = resetsAt - now, gone = length - left;
    // The first moments of a window say little about the rest.
    if (left <= 0 || length <= 0 || gone <= length / 20 || used <= 1 || used >= 100) return {};
    const auto empty = static_cast<std::int64_t>((100 - used) * static_cast<double>(gone) / used);
    return empty < left ? std::optional<std::int64_t>(empty) : std::nullopt;
}
const LimitWindow* AiPlan::Fullest(std::int64_t now) const {
    const auto at = std::max_element(windows.begin(), windows.end(), [now](const auto& a, const auto& b) { return a.Used(now) < b.Used(now); });
    return at == windows.end() ? nullptr : &*at;
}
std::optional<AiPlan> ReadClaudeLimits(std::string_view text, std::int64_t seen) {
    const auto json = Json::parse(text.begin(), text.end(), nullptr, false);
    if (!json.is_object()) return {};
    const auto limits = json.find("rate_limits");
    if (limits == json.end() || !limits->is_object()) return {};
    AiPlan plan{"claude", "Claude Code", {}, seen};
    for (const auto& [key, length] : {std::pair{"five_hour", Hours5}, std::pair{"seven_day", Days7}}) {
        const auto window = limits->find(key);
        if (window == limits->end() || !window->is_object()) continue;
        const auto used = Number(*window, {"used_percentage"}), resets = Number(*window, {"resets_at"});
        if (used && resets) plan.windows.push_back({std::clamp(*used, 0., 100.), Seconds(*resets), length});
    }
    return plan.windows.empty() ? std::nullopt : std::optional<AiPlan>(std::move(plan));
}
std::optional<AiPlan> ReadCodexLimits(std::string_view text, std::int64_t seen) {
    while (!text.empty()) {
        const auto end = text.find_last_not_of("\r\n");
        if (end == std::string_view::npos) return {};
        text = text.substr(0, end + 1);
        const auto from = text.rfind('\n');
        const auto line = from == std::string_view::npos ? text : text.substr(from + 1);
        text = from == std::string_view::npos ? std::string_view{} : text.substr(0, from);
        if (line.find("rate_limits") == std::string_view::npos) continue;
        const auto json = Json::parse(line.begin(), line.end(), nullptr, false);
        if (!json.is_object()) continue;
        const auto payload = json.find("payload");
        const Json& holder = payload != json.end() && payload->is_object() ? *payload : json;
        const auto limits = holder.find("rate_limits");
        if (limits == holder.end() || !limits->is_object()) continue;
        AiPlan plan{"codex", "Codex", {}, seen};
        for (const auto* key : {"primary", "secondary"}) {
            const auto window = limits->find(key);
            if (window == limits->end() || !window->is_object()) continue;
            const auto used = Number(*window, {"used_percent"}), minutes = Number(*window, {"window_minutes"});
            const auto resets = Number(*window, {"resets_at"}), later = Number(*window, {"resets_in_seconds"});
            if (!used || (!resets && !later)) continue;
            plan.windows.push_back({std::clamp(*used, 0., 100.), resets ? Seconds(*resets) : seen + Seconds(*later),
                minutes ? Seconds(*minutes * 60) : std::string_view(key) == "primary" ? Hours5 : Days7});
        }
        if (!plan.windows.empty()) return plan;
    }
    return {};
}
LimitTurn LimitChange(double was, double now) {
    constexpr double Nearly = 90;
    if (was < Nearly && now >= Nearly) return LimitTurn::NearlyOut;
    return was >= Nearly && now < was / 2 ? LimitTurn::Fresh : LimitTurn::None;
}
}
