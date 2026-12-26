#include "platform/windows/tools/ai_limits_files.h"
#include "platform/windows/text_util.h"
#include "vendor/nlohmann/json.hpp"
#include <windows.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <optional>

namespace lume::platform::windows::tools {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::ordered_json;    // The user's file keeps its order.
constexpr char Flag[] = "--claude-statusline";
std::wstring Environment(const wchar_t* name) {
    std::wstring out(32768, L'\0'); const DWORD size = GetEnvironmentVariableW(name, out.data(), static_cast<DWORD>(out.size()));
    out.resize(size < out.size() ? size : 0); return out;
}
fs::path ClaudeFolder() {
    const auto own = Environment(L"CLAUDE_CONFIG_DIR"), home = Environment(L"USERPROFILE");
    return !own.empty() ? fs::path(own) : home.empty() ? fs::path{} : fs::path(home) / L".claude";
}
std::optional<std::string> ReadFile(const fs::path& path, std::uintmax_t most = 1024 * 1024) {
    std::error_code error; const auto size = fs::file_size(path, error);
    if (error || size > most) return {};
    std::ifstream in(path, std::ios::binary); std::string text(static_cast<std::size_t>(size), '\0');
    in.read(text.data(), static_cast<std::streamsize>(size)); text.resize(static_cast<std::size_t>(in.gcount()));
    return in.bad() || !in.is_open() ? std::nullopt : std::optional(std::move(text));
}
bool WriteFile(const fs::path& path, const std::string& text) {
    const auto pending = fs::path(path.wstring() + L".uyut-new");
    { std::ofstream out(pending, std::ios::binary | std::ios::trunc); out << text; out.flush(); if (!out) return false; }
    if (MoveFileExW(pending.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    std::error_code error; fs::remove(pending, error); return false;
}
// Nothing when it cannot be understood: better not to touch it then.
std::optional<Json> Settings() {
    const auto path = ClaudeFolder() / L"settings.json"; std::error_code error;
    if (!fs::exists(path, error)) return error ? std::nullopt : std::optional<Json>(Json::object());
    auto text = ReadFile(path); if (!text) return {};
    if (text->rfind("\xef\xbb\xbf", 0) == 0) text->erase(0, 3);
    if (text->find_first_not_of(" \t\r\n") == std::string::npos) return Json::object();
    auto json = Json::parse(*text, nullptr, false);
    return json.is_object() ? std::optional<Json>(std::move(json)) : std::nullopt;
}
std::string Command(const Json& settings) {
    const auto line = settings.find("statusLine");
    if (line == settings.end() || !line->is_object()) return {};
    const auto command = line->find("command");
    return command != line->end() && command->is_string() ? command->get<std::string>() : std::string{};
}
fs::path EarlierLine(const fs::path& data) { return data / L"claude-line.txt"; }
bool Save(const Json& settings) {
    return WriteFile(ClaudeFolder() / L"settings.json", settings.dump(2, ' ', false, Json::error_handler_t::replace) + "\n");
}
std::int64_t Written(const fs::path& path) {
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info)) return 0;
    const auto ticks = (static_cast<std::int64_t>(info.ftLastWriteTime.dwHighDateTime) << 32) | info.ftLastWriteTime.dwLowDateTime;
    return ticks / 10000000 - 11644473600;
}
std::optional<lume::tools::AiPlan> Codex() {
    const auto own = Environment(L"CODEX_HOME"), home = Environment(L"USERPROFILE");
    if (own.empty() && home.empty()) return {};
    auto folder = (own.empty() ? fs::path(home) / L".codex" : fs::path(own)) / L"sessions";
    // sessions/2026/12/26/rollout-….jsonl: the newest day, or the ones before it.
    std::vector<fs::path> days; std::error_code error;
    const auto newest = [&](const fs::path& at) {
        std::vector<fs::path> out;
        for (const auto& entry : fs::directory_iterator(at, error)) if (entry.is_directory(error)) out.push_back(entry.path());
        std::sort(out.rbegin(), out.rend()); return out;
    };
    for (const auto& year : newest(folder)) { for (const auto& month : newest(year)) { for (const auto& day : newest(month)) { days.push_back(day); if (days.size() >= 7) break; } if (days.size() >= 7) break; } if (days.size() >= 7) break; }
    int tried = 0;
    for (const auto& day : days) {
        std::vector<std::pair<std::int64_t, fs::path>> files;
        for (const auto& entry : fs::directory_iterator(day, error)) if (entry.path().extension() == L".jsonl") files.emplace_back(Written(entry.path()), entry.path());
        std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        for (const auto& [seen, path] : files) {
            if (++tried > 8) return {};
            // The limits are repeated all the time: the end is enough.
            std::ifstream in(path, std::ios::binary | std::ios::ate); if (!in) continue;
            const auto size = static_cast<std::int64_t>(in.tellg()), from = std::max<std::int64_t>(0, size - 512 * 1024);
            std::string text(static_cast<std::size_t>(size - from), '\0'); in.seekg(from); in.read(text.data(), size - from);
            text.resize(static_cast<std::size_t>(in.gcount()));
            if (const auto plan = lume::tools::ReadCodexLimits(text, seen)) return plan;
        }
    }
    return {};
}
void Print(std::string_view text) {
    DWORD done = 0; const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out && out != INVALID_HANDLE_VALUE) ::WriteFile(out, text.data(), static_cast<DWORD>(text.size()), &done, nullptr);
}
std::wstring GitBash() {
    if (const auto told = Environment(L"CLAUDE_CODE_GIT_BASH_PATH"); !told.empty() && GetFileAttributesW(told.c_str()) != INVALID_FILE_ATTRIBUTES) return told;
    // Windows would find the bash of its Linux subsystem first.
    auto paths = Environment(L"PATH") + L";"; auto system = Environment(L"SystemRoot");
    CharLowerW(system.data());
    for (std::size_t from = 0, to; (to = paths.find(L';', from)) != std::wstring::npos; from = to + 1) {
        auto folder = paths.substr(from, to - from), low = folder; CharLowerW(low.data());
        if (folder.empty() || (!system.empty() && low.rfind(system, 0) == 0) || low.find(L"windowsapps") != std::wstring::npos) continue;
        const auto file = fs::path(folder) / L"bash.exe";
        if (GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES) return file.wstring();
    }
    return {};
}
std::wstring Quoted(const std::wstring& text) {
    std::wstring out = L"\""; std::size_t slashes = 0;
    for (const wchar_t c : text) {
        if (c == L'\\') { ++slashes; out += c; continue; }
        if (c == L'"') out.append(slashes + 1, L'\\');
        slashes = 0; out += c;
    }
    out.append(slashes, L'\\'); return out + L"\"";
}
// The status line the user had before goes on working.
bool RunEarlier(const std::string& line, const std::string& input) {
    const bool unix = !Environment(L"MSYSTEM").empty() || !Environment(L"SHELL").empty();
    const auto bash = unix ? GitBash() : std::wstring{};
    auto command = bash.empty() ? L"powershell.exe -NoProfile -Command " + Quoted(lume::text::Wide(line)) : Quoted(bash) + L" -c " + Quoted(lume::text::Wide(line));
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE}; HANDLE read = nullptr, write = nullptr;
    if (!CreatePipe(&read, &write, &inherit, 0)) return false;
    SetHandleInformation(write, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW startup{}; startup.cb = sizeof(startup); startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = read; startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE); startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION made{};
    const bool ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &made) != FALSE;
    CloseHandle(read);
    if (ok) {
        DWORD done = 0; ::WriteFile(write, input.data(), static_cast<DWORD>(input.size()), &done, nullptr); CloseHandle(write); write = nullptr;
        WaitForSingleObject(made.hProcess, 10000); CloseHandle(made.hThread); CloseHandle(made.hProcess);
    }
    if (write) CloseHandle(write);
    return ok;
}
}
fs::path ClaudeLimitsFile(const fs::path& data) { return data / L"claude-limits.json"; }
std::vector<lume::tools::AiPlan> ReadAiLimits(const fs::path& claudeFile) {
    std::vector<lume::tools::AiPlan> out;
    try {
        if (const auto text = ReadFile(claudeFile)) if (auto plan = lume::tools::ReadClaudeLimits(*text, Written(claudeFile))) out.push_back(std::move(*plan));
        if (auto plan = Codex()) out.push_back(std::move(*plan));
    } catch (...) {}
    return out;
}
ClaudeLine ClaudeLineState() {
    std::error_code error; const auto folder = ClaudeFolder();
    if (folder.empty() || !fs::is_directory(folder, error)) return ClaudeLine::NoClaude;
    const auto settings = Settings();
    return settings && Command(*settings).find(Flag) != std::string::npos ? ClaudeLine::On : ClaudeLine::Off;
}
bool ConnectClaudeLine(const std::wstring& program, const fs::path& data) {
    try {
        if (ClaudeLineState() == ClaudeLine::NoClaude) return false;
        auto settings = Settings(); if (!settings) return false;
        const auto path = ClaudeFolder() / L"settings.json", copy = fs::path(path.wstring() + L".before-uyut"); std::error_code error;
        fs::create_directories(data, error);
        const auto now = Command(*settings);
        if (now.empty()) fs::remove(EarlierLine(data), error);
        else if (now.find(Flag) == std::string::npos && !WriteFile(EarlierLine(data), now)) return false;
        if (fs::exists(path, error) && !fs::exists(copy, error) && !fs::copy_file(path, copy, error)) return false;
        // It runs in whatever shell Claude Code uses: a short name has no
        // spaces to quote, and forward slashes work in all of them.
        std::wstring name(32768, L'\0'); const DWORD size = GetShortPathNameW(program.c_str(), name.data(), static_cast<DWORD>(name.size()));
        name.resize(size < name.size() ? size : 0); if (name.empty()) name = program;
        std::replace(name.begin(), name.end(), L'\\', L'/');
        auto text = lume::text::Utf8(name); if (text.empty()) return false;
        if (text.find(' ') != std::string::npos) text = "\"" + text + "\"";
        auto& line = (*settings)["statusLine"]; if (!line.is_object()) line = Json::object();
        line["type"] = "command"; line["command"] = text + " " + Flag;
        return Save(*settings);
    } catch (...) { return false; }
}
bool DisconnectClaudeLine(const fs::path& data) {
    try {
        auto settings = Settings(); if (!settings) return false;
        if (Command(*settings).find(Flag) == std::string::npos) return true;
        const auto earlier = ReadFile(EarlierLine(data)); std::error_code error;
        if (earlier && !earlier->empty()) (*settings)["statusLine"]["command"] = *earlier; else settings->erase("statusLine");
        if (!Save(*settings)) return false;
        fs::remove(EarlierLine(data), error); return true;
    } catch (...) { return false; }
}
int RunClaudeLine(const fs::path& data) {
    std::string input; char buffer[8192]; DWORD got = 0; const HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    while (in && in != INVALID_HANDLE_VALUE && input.size() < 1024 * 1024 && ::ReadFile(in, buffer, sizeof(buffer), &got, nullptr) && got) input.append(buffer, got);
    try {
        const auto now = static_cast<std::int64_t>(std::time(nullptr));
        const auto plan = lume::tools::ReadClaudeLimits(input, now);
        if (plan) { std::error_code error; fs::create_directories(data, error); WriteFile(ClaudeLimitsFile(data), input); }
        if (const auto earlier = ReadFile(EarlierLine(data)); earlier && !earlier->empty() && RunEarlier(*earlier, input)) return 0;
        const auto json = nlohmann::json::parse(input, nullptr, false); std::string out = "Claude";
        if (json.is_object() && json.contains("model") && json["model"].is_object() && json["model"].value("display_name", nlohmann::json{}).is_string())
            out = json["model"]["display_name"].get<std::string>();
        if (plan) for (const auto& window : plan->windows) { char text[32]{}; std::snprintf(text, sizeof(text), " · %s %.0f%%", window.length < 86400 ? "5h" : "7d", window.used); out += text; }
        Print(out + "\n");
    } catch (...) {}
    return 0;
}
}
