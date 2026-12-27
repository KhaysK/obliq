#pragma once
#include "core/tools/agents.h"
#include "platform/windows/tools/watcher.h"
#include "vendor/nlohmann/json.hpp"
#include <windows.h>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
// Claude Code and Codex call a command of ours when they start, finish or have
// a question: their documented hooks. Only names of files, the last answer's
// first line and the window are written down, on this computer.
inline constexpr wchar_t AgentHookArgument[] = L"--agent-event";
bool HasAgentHooks(const nlohmann::ordered_json& settings);
void AddAgentHooks(nlohmann::ordered_json& settings, const std::string& program, const std::string& agent);
bool RemoveAgentHooks(nlohmann::ordered_json& settings);   // True when there were some.
enum class CodexHooks { NoCodex, Off, On };
CodexHooks CodexHooksState();
// Only on the user's click. Codex asks them to trust the hooks once more.
bool ConnectCodex(const std::wstring& program);
bool DisconnectCodex();
// The command itself. Prints nothing: Claude Code would read it as a message.
int RunAgentHook(const std::wstring& commandLine, const std::filesystem::path& data);

// Reads what the hooks wrote and the sessions of Codex, away from the UI
// thread. `changed` gets everything new; the first call is what was there before.
class AgentWatch final {
public:
    struct News { std::vector<lume::tools::AgentEvent> events; std::vector<lume::tools::AgentEvent> touched; bool first = false; };
    void Start(std::filesystem::path data, std::function<void(News)> changed);
    void Stop() { watcher_.Stop(); }
    bool Running() const { return watcher_.Running(); }
private:
    Watcher watcher_;
};
// The window that session runs in, or the best guess by its title.
HWND AgentWindow(const lume::tools::AgentEvent&);
}
