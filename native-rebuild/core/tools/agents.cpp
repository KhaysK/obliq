#include "core/tools/agents.h"
#include "vendor/nlohmann/json.hpp"
#include <algorithm>

namespace lume::tools {
namespace {
using Json = nlohmann::json;
constexpr std::int64_t Quiet = 20 * 60;       // Nothing written for so long: it is not working any more.
constexpr std::int64_t Recent = 10 * 60;      // A result is news for so long.
std::string Text(const Json& json, const char* key) {
    if (!json.is_object()) return {};
    const auto at = json.find(key); return at != json.end() && at->is_string() ? at->get<std::string>() : std::string{};
}
// The first line that says something, not cut inside a letter.
std::string Line(const std::string& text, std::size_t most = 200) {
    std::size_t from = 0;
    while (from < text.size()) {
        const auto end = std::min(text.find('\n', from), text.size());
        auto line = text.substr(from, end - from); from = end + 1;
        const auto a = line.find_first_not_of(" \t\r#*>-"); if (a == std::string::npos) continue;
        line = line.substr(a, line.find_last_not_of(" \t\r*") + 1 - a);
        std::string out; for (const char c : line) if (c != '`' && static_cast<unsigned char>(c) >= 32) out += c;
        for (std::size_t at; (at = out.find("**")) != std::string::npos;) out.erase(at, 2);
        if (out.empty()) continue;
        if (out.size() > most) { auto cut = most; while (cut && (static_cast<unsigned char>(out[cut]) & 0xc0) == 0x80) --cut; out.resize(cut); out += "\xe2\x80\xa6"; }
        return out;
    }
    return {};
}
std::string Folder(std::string path) {
    while (!path.empty() && (path.back() == '\\' || path.back() == '/')) path.pop_back();
    const auto slash = path.find_last_of("\\/"); return slash == std::string::npos ? path : path.substr(slash + 1);
}
constexpr const char* Names[]{"gone", "working", "waiting", "done"};
}
std::optional<AgentEvent> ReadAgentHook(std::string_view agent, std::string_view text, std::int64_t at) {
    const auto json = Json::parse(text.begin(), text.end(), nullptr, false);
    // A helper of the agent comes and goes without the person noticing.
    if (!json.is_object() || json.contains("agent_id")) return {};
    AgentEvent out; out.agent = agent; out.session = Text(json, "session_id"); out.at = at;
    if (out.session.empty() || out.session.size() > 128) return {};
    out.folder = Folder(Text(json, "cwd")); out.transcript = Text(json, "transcript_path");
    const auto name = Text(json, "hook_event_name");
    if (name == "UserPromptSubmit") out.state = AgentState::Working;
    else if (name == "Stop") { out.state = AgentState::Done; out.text = Line(Text(json, "last_assistant_message")); }
    else if (name == "SessionEnd" || name == "Interrupt") out.state = AgentState::Gone;
    else if (name == "PermissionRequest") {
        out.state = AgentState::Waiting; const auto input = json.find("tool_input");
        if (input != json.end()) { out.text = Line(Text(*input, "description")); if (out.text.empty()) out.text = Line(Text(*input, "command")); }
        if (out.text.empty()) out.text = Text(json, "tool_name");
    } else if (name == "Notification") {
        const auto kind = Text(json, "notification_type"), message = Text(json, "message");
        // Older versions send only the sentence.
        const bool asks = kind.empty() ? message.find("permission") != std::string::npos :
            kind == "permission_prompt" || kind == "elicitation_dialog" || kind == "elicitation_url_dialog" || kind == "agent_needs_input";
        if (!asks) return {};
        out.state = AgentState::Waiting; out.text = Line(message);
    } else return {};
    return out;
}
std::optional<AgentEvent> ReadCodexSession(std::string_view first, std::string_view end, std::int64_t at) {
    const auto head = Json::parse(first.begin(), first.end(), nullptr, false);
    if (Text(head, "type") != "session_meta" || !head.contains("payload")) return {};
    const auto& meta = head["payload"];
    // Codex starts sessions of its own for its helpers.
    if (!meta.is_object() || (meta.contains("source") && meta["source"].is_object())) return {};
    AgentEvent out; out.agent = "codex"; out.session = Text(meta, "id"); out.folder = Folder(Text(meta, "cwd")); out.at = at; out.file = true;
    if (out.session.empty()) return {};
    out.state = AgentState::Working;    // A turn so long that its start is out of sight.
    std::size_t to = end.size();
    while (to > 0) {
        const auto from = end.rfind('\n', to - 1); const auto start = from == std::string_view::npos ? 0 : from + 1;
        const auto line = end.substr(start, to - start); to = from == std::string_view::npos ? 0 : from;
        if (line.find("\"event_msg\"") == std::string_view::npos || (line.find("\"task_") == std::string_view::npos && line.find("\"turn_") == std::string_view::npos)) continue;
        const auto json = Json::parse(line.begin(), line.end(), nullptr, false);
        if (Text(json, "type") != "event_msg" || !json.contains("payload")) continue;
        const auto& event = json["payload"]; const auto kind = Text(event, "type");
        if (kind == "task_started" || kind == "turn_started") return out;
        if (kind == "task_complete" || kind == "turn_complete") { out.state = AgentState::Done; out.text = Line(Text(event, "last_agent_message")); return out; }
        if (kind == "turn_aborted" || kind == "task_aborted") { out.state = AgentState::Gone; return out; }
    }
    return out;
}
bool ClaudeInterrupted(std::string_view end) {
    const auto stop = end.rfind("[Request interrupted by user"); if (stop == std::string_view::npos) return false;
    // Anything the assistant wrote afterwards means it went on.
    return end.find("\"type\":\"assistant\"", stop) == std::string_view::npos;
}
std::string EncodeAgentEvent(const AgentEvent& e) {
    return Json{{"agent", e.agent}, {"session", e.session}, {"state", Names[static_cast<int>(e.state)]}, {"at", e.at}, {"folder", e.folder},
        {"text", e.text}, {"transcript", e.transcript}, {"window", e.window}}.dump(-1, ' ', false, Json::error_handler_t::replace);
}
std::optional<AgentEvent> DecodeAgentEvent(std::string_view text) {
    const auto json = Json::parse(text.begin(), text.end(), nullptr, false); if (!json.is_object()) return {};
    AgentEvent out; out.agent = Text(json, "agent"); out.session = Text(json, "session"); out.folder = Text(json, "folder"); out.text = Text(json, "text"); out.transcript = Text(json, "transcript");
    if ((out.agent != "claude" && out.agent != "codex") || out.session.empty()) return {};
    if (const auto at = json.find("at"); at != json.end() && at->is_number_integer()) out.at = at->get<std::int64_t>();
    if (const auto at = json.find("window"); at != json.end() && at->is_number_unsigned()) out.window = at->get<std::uint64_t>();
    const auto state = Text(json, "state");
    for (int i = 0; i < 4; ++i) if (state == Names[i]) { out.state = static_cast<AgentState>(i); return out; }
    return {};
}
std::optional<AgentEvent> AgentBoard::Take(AgentEvent next, bool known) {
    const auto key = std::make_pair(next.agent, next.session); const auto at = sessions_.find(key);
    if (at == sessions_.end()) {
        if (next.state == AgentState::Gone) return {};
        const bool tell = !known && (next.state == AgentState::Done || next.state == AgentState::Waiting);
        const auto out = next; sessions_.emplace(key, std::move(next)); return tell ? std::optional(out) : std::nullopt;
    }
    auto& now = at->second;
    if (next.at < now.at) return {};
    if (next.file && next.state == AgentState::Working) {
        // The file is a moment behind the hooks: it undoes neither a question nor a result just told.
        if (now.state == AgentState::Waiting && next.at <= now.at + 1) return {};
        if (now.state == AgentState::Done && next.at <= now.at + 5) return {};
    }
    if (next.state == AgentState::Gone) { sessions_.erase(at); return {}; }
    if (!next.window) next.window = now.window;
    if (next.transcript.empty()) next.transcript = now.transcript;
    if (next.folder.empty()) next.folder = now.folder;
    if (next.text.empty() && next.state == now.state) next.text = now.text;
    const bool tell = !known && next.state != now.state && (next.state == AgentState::Done || next.state == AgentState::Waiting);
    now = std::move(next); return tell ? std::optional(now) : std::nullopt;
}
void AgentBoard::Touched(const std::string& agent, const std::string& session, std::int64_t at) {
    const auto it = sessions_.find({agent, session}); if (it == sessions_.end()) return;
    auto& now = it->second;
    if (now.state == AgentState::Waiting && at > now.at + 1) { now.state = AgentState::Working; now.text.clear(); now.at = at; }
    else if (now.state == AgentState::Working) now.at = std::max(now.at, at);
}
bool AgentBoard::Tidy(std::int64_t now) {
    const auto before = sessions_.size();
    for (auto at = sessions_.begin(); at != sessions_.end();) {
        // A question can wait for the whole night.
        const auto most = at->second.state == AgentState::Waiting ? 12 * 3600 : at->second.state == AgentState::Working ? Quiet : Recent;
        at = now - at->second.at > most ? sessions_.erase(at) : std::next(at);
    }
    return sessions_.size() != before;
}
std::optional<AgentEvent> AgentBoard::Shown(std::string_view agent, std::int64_t now) const {
    const auto rank = [](AgentState s) { return s == AgentState::Waiting ? 2 : s == AgentState::Working ? 1 : 0; };
    const AgentEvent* best = nullptr;
    for (const auto& [key, event] : sessions_) {
        if (key.first != agent || (event.state == AgentState::Done && now - event.at > Recent)) continue;
        if (!best || rank(event.state) > rank(best->state) || (event.state == best->state && event.at > best->at)) best = &event;
    }
    return best ? std::optional(*best) : std::nullopt;
}
std::vector<AgentEvent> AgentBoard::All() const {
    std::vector<AgentEvent> out; for (const auto& [key, event] : sessions_) out.push_back(event);
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.at > b.at; }); return out;
}
}
