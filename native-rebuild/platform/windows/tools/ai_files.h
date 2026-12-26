#pragma once
#include "platform/windows/text_util.h"
#include "vendor/nlohmann/json.hpp"
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

// What the limits and the watching of Claude Code and Codex share: finding,
// reading and safely changing the files of those programs.
namespace lume::platform::windows::tools::ai {
namespace fs = std::filesystem;
using Json = nlohmann::ordered_json;    // The user's file keeps its order.
inline std::wstring Environment(const wchar_t* name) {
    std::wstring out(32768, L'\0'); const DWORD size = GetEnvironmentVariableW(name, out.data(), static_cast<DWORD>(out.size()));
    out.resize(size < out.size() ? size : 0); return out;
}
inline fs::path ClaudeFolder() {
    const auto own = Environment(L"CLAUDE_CONFIG_DIR"), home = Environment(L"USERPROFILE");
    return !own.empty() ? fs::path(own) : home.empty() ? fs::path{} : fs::path(home) / L".claude";
}
inline std::optional<std::string> ReadFile(const fs::path& path, std::uintmax_t most = 1024 * 1024) {
    std::error_code error; const auto size = fs::file_size(path, error);
    if (error || size > most) return {};
    std::ifstream in(path, std::ios::binary); std::string text(static_cast<std::size_t>(size), '\0');
    in.read(text.data(), static_cast<std::streamsize>(size)); text.resize(static_cast<std::size_t>(in.gcount()));
    return in.bad() || !in.is_open() ? std::nullopt : std::optional(std::move(text));
}
inline bool WriteFile(const fs::path& path, const std::string& text) {
    const auto pending = fs::path(path.wstring() + L".uyut-new");
    { std::ofstream out(pending, std::ios::binary | std::ios::trunc); out << text; out.flush(); if (!out) return false; }
    if (MoveFileExW(pending.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    std::error_code error; fs::remove(pending, error); return false;
}
// Nothing when it cannot be understood: better not to touch it then.
inline std::optional<Json> ReadSettings(const fs::path& path) {
    std::error_code error;
    if (!fs::exists(path, error)) return error ? std::nullopt : std::optional<Json>(Json::object());
    auto text = ReadFile(path); if (!text) return {};
    if (text->rfind("\xef\xbb\xbf", 0) == 0) text->erase(0, 3);
    if (text->find_first_not_of(" \t\r\n") == std::string::npos) return Json::object();
    auto json = Json::parse(*text, nullptr, false);
    return json.is_object() ? std::optional<Json>(std::move(json)) : std::nullopt;
}
inline std::int64_t Written(const fs::path& path) {
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info)) return 0;
    const auto ticks = (static_cast<std::int64_t>(info.ftLastWriteTime.dwHighDateTime) << 32) | info.ftLastWriteTime.dwLowDateTime;
    return ticks / 10000000 - 11644473600;
}
inline bool SaveSettings(const fs::path& path, const Json& settings) {
    return WriteFile(path, settings.dump(2, ' ', false, Json::error_handler_t::replace) + "\n");
}
// A copy of the file from before we first touched it.
inline bool KeepCopy(const fs::path& path) {
    std::error_code error; const auto copy = fs::path(path.wstring() + L".before-uyut");
    return !fs::exists(path, error) || fs::exists(copy, error) || fs::copy_file(path, copy, error);
}
// It runs in whatever shell the other program uses: a short name has no spaces
// to quote, and forward slashes work in Git Bash and PowerShell alike.
inline std::string ShellName(const std::wstring& program, bool forward) {
    std::wstring name(32768, L'\0'); const DWORD size = GetShortPathNameW(program.c_str(), name.data(), static_cast<DWORD>(name.size()));
    name.resize(size < name.size() ? size : 0); if (name.empty()) name = program;
    if (forward) std::replace(name.begin(), name.end(), L'\\', L'/');
    auto text = lume::text::Utf8(name);
    return text.find(' ') == std::string::npos ? text : "\"" + text + "\"";
}
inline fs::path CodexFolder() {
    const auto own = Environment(L"CODEX_HOME"), home = Environment(L"USERPROFILE");
    return !own.empty() ? fs::path(own) : home.empty() ? fs::path{} : fs::path(home) / L".codex";
}
}
