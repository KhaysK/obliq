#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// What Claude Code and Codex are busy with, from what they tell on this
// computer: a hook of theirs, or the session file Codex keeps.
enum class AgentState { Gone, Working, Waiting, Done };
struct AgentEvent {
    std::string agent;              // "claude" or "codex".
    std::string session;
    AgentState state = AgentState::Gone;
    std::int64_t at = 0;            // Unix seconds.
    std::string folder;             // The last part of the project's path.
    std::string text;               // One line: what was said last, or what is asked.
    std::string transcript;         // The file the session writes to.
    std::uint64_t window = 0;       // Where it runs, when that is known.
    bool file = false;              // Read from a session file, not told by a hook.
};
// The JSON a hook gets on its input. Nothing for events that change nothing.
std::optional<AgentEvent> ReadAgentHook(std::string_view agent, std::string_view json, std::int64_t at);
// A session of Codex: the first line of its file and its end. `at` is when it was written.
std::optional<AgentEvent> ReadCodexSession(std::string_view first, std::string_view end, std::int64_t at);
// Esc in Claude Code calls no hook; the transcript says it.
bool ClaudeInterrupted(std::string_view endOfTranscript);
std::string EncodeAgentEvent(const AgentEvent&);
std::optional<AgentEvent> DecodeAgentEvent(std::string_view);

// All sessions. An answer of Take says what is worth announcing.
class AgentBoard {
public:
    // `known` is a session as it was before we looked: shown, not announced.
    std::optional<AgentEvent> Take(AgentEvent, bool known = false);
    // The transcript was written at that time, so a question has been answered.
    void Touched(const std::string& agent, const std::string& session, std::int64_t at);
    // Forgets what has been quiet for too long. True when something went.
    bool Tidy(std::int64_t now);
    // The one to show for that agent: a question first, then work, then the newest result.
    std::optional<AgentEvent> Shown(std::string_view agent, std::int64_t now) const;
    std::vector<AgentEvent> All() const;
    void Clear() { sessions_.clear(); }
private:
    std::map<std::pair<std::string, std::string>, AgentEvent> sessions_;
};
}
