#pragma once
#include "core/tools/ai_limits.h"
#include <filesystem>
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
// What Claude Code and Codex left on this computer about their limits.
std::vector<lume::tools::AiPlan> ReadAiLimits(const std::filesystem::path& claudeFile);
// Claude Code tells its status line command how much is used. Being that
// command is the documented way to know; the account is never touched.
enum class ClaudeLine { NoClaude, Off, On };
ClaudeLine ClaudeLineState();
// Only on the user's click. Keeps the status line they had, and a copy of the
// settings file from before.
bool ConnectClaudeLine(const std::wstring& program, const std::filesystem::path& data);
bool DisconnectClaudeLine(const std::filesystem::path& data);
inline constexpr wchar_t ClaudeLineArgument[] = L"--claude-statusline";
// The command itself: remembers the limits, then prints the user's own line.
int RunClaudeLine(const std::filesystem::path& data);
std::filesystem::path ClaudeLimitsFile(const std::filesystem::path& data);
}
