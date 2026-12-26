#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// How much of an AI plan is used, from what the tools themselves leave on this
// computer. No account, token or web request is involved.
struct LimitWindow {
    double used = 0;             // Per cent.
    std::int64_t resetsAt = 0;   // Unix seconds, 0 when unknown.
    std::int64_t length = 0;     // Seconds.
    // As of now: after the reset nothing is used.
    double Used(std::int64_t now) const { return resetsAt > 0 && now >= resetsAt ? 0 : used; }
    // In how many seconds it runs out at this pace, when that is before the reset.
    std::optional<std::int64_t> RunsOut(std::int64_t now) const;
};
struct AiPlan {
    std::string id, name;
    std::vector<LimitWindow> windows;
    std::int64_t seen = 0;       // When the numbers were written.
    const LimitWindow* Fullest(std::int64_t now) const;
};
// The JSON Claude Code hands to a status line command.
std::optional<AiPlan> ReadClaudeLimits(std::string_view json, std::int64_t seen);
// The newest limits in the end of a Codex session file (one JSON object a line).
std::optional<AiPlan> ReadCodexLimits(std::string_view lines, std::int64_t seen);
enum class LimitTurn { None, NearlyOut, Fresh };
LimitTurn LimitChange(double was, double now);
}
