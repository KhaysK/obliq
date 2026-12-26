#include "platform/windows/tools/agent_files.h"
#include "platform/windows/tools/ai_files.h"
#include "platform/windows/tools/search_sources.h"
#include <tlhelp32.h>
#include <array>
#include <cwctype>
#include <ctime>
#include <map>
#include <memory>

namespace lume::platform::windows::tools {
namespace {
using namespace ai;
using lume::tools::AgentEvent;
using lume::tools::AgentState;
constexpr char Flag[] = "--agent-event";
fs::path EventsFolder(const fs::path& data) { return data / L"Agents"; }
std::int64_t Now() { return static_cast<std::int64_t>(std::time(nullptr)); }
std::vector<const char*> Events(const std::string& agent) {
    // Only events both programs have had for long: an unknown name could make
    // an older version refuse the whole file.
    if (agent == "codex") return {"UserPromptSubmit", "PermissionRequest", "Stop"};
    return {"UserPromptSubmit", "Notification", "Stop", "SessionEnd"};
}
bool Ours(const Json& hook) {
    const auto command = hook.is_object() ? hook.find("command") : hook.end();
    return hook.is_object() && command != hook.end() && command->is_string() && command->get<std::string>().find(Flag) != std::string::npos;
}
std::string ReadPart(const fs::path& path, std::int64_t most, bool end) {
    std::ifstream in(path, std::ios::binary | std::ios::ate); if (!in) return {};
    const auto size = static_cast<std::int64_t>(in.tellg()), from = end ? std::max<std::int64_t>(0, size - most) : 0, count = std::min(size - from, most);
    std::string text(static_cast<std::size_t>(std::max<std::int64_t>(0, count)), '\0'); in.seekg(from); in.read(text.data(), count);
    text.resize(static_cast<std::size_t>(in.gcount())); return text;
}
// This process and the ones that started it, up to the desktop.
std::vector<DWORD> Ancestors() {
    std::map<DWORD, std::pair<DWORD, std::wstring>> all; std::vector<DWORD> out;
    const HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (list == INVALID_HANDLE_VALUE) return out;
    PROCESSENTRY32W entry{}; entry.dwSize = sizeof(entry);
    for (BOOL ok = Process32FirstW(list, &entry); ok; ok = Process32NextW(list, &entry)) all[entry.th32ProcessID] = {entry.th32ParentProcessID, entry.szExeFile};
    CloseHandle(list);
    for (DWORD id = GetCurrentProcessId(); out.size() < 24;) {
        const auto at = all.find(id); if (at == all.end() || !id || _wcsicmp(at->second.second.c_str(), L"explorer.exe") == 0) break;
        if (std::find(out.begin(), out.end(), id) != out.end()) break;
        out.push_back(id); id = at->second.first;
    }
    return out;
}
struct Seek { const std::vector<DWORD>* owners; HWND found; };
HWND WindowOf(const std::vector<DWORD>& owners) {
    // Typing the question brought its window to the front: that is the one.
    if (const HWND front = GetForegroundWindow()) { DWORD pid = 0; GetWindowThreadProcessId(front, &pid); if (std::find(owners.begin(), owners.end(), pid) != owners.end()) return front; }
    return nullptr;
}
HWND AnyWindowOf(const std::vector<DWORD>& owners) {
    Seek seek{&owners, nullptr};
    EnumWindows([](HWND window, LPARAM at) -> BOOL {
        auto& s = *reinterpret_cast<Seek*>(at); DWORD pid = 0; GetWindowThreadProcessId(window, &pid);
        if (!IsWindowVisible(window) || GetWindow(window, GW_OWNER) || GetWindowTextLengthW(window) == 0 || std::find(s.owners->begin(), s.owners->end(), pid) == s.owners->end()) return TRUE;
        s.found = window; return FALSE;
    }, reinterpret_cast<LPARAM>(&seek));
    return seek.found;
}
std::wstring FileName(const AgentEvent& event) {
    std::uint64_t hash = 1469598103934665603ull; for (const char c : event.session) hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    wchar_t name[48]{}; swprintf(name, 48, L"%ls-%016llx.json", event.agent == "codex" ? L"codex" : L"claude", static_cast<unsigned long long>(hash)); return name;
}
struct CodexFile { std::int64_t size = -1, written = 0; std::string first; };
void ReadCodex(std::map<std::wstring, CodexFile>& known, std::vector<AgentEvent>& out) {
    const auto root = CodexFolder(); if (root.empty()) return;
    std::error_code error; const auto now = Now();
    // sessions\2026\12\27: a session stays in the folder of the day it began.
    for (int back = 0; back < 3; ++back) {
        const std::time_t day = static_cast<std::time_t>(now - back * 86400); std::tm local{}; if (localtime_s(&local, &day)) continue;
        wchar_t part[32]{}; swprintf(part, 32, L"%04d\\%02d\\%02d", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
        for (const auto& entry : fs::directory_iterator(root / L"sessions" / part, error)) {
            if (entry.path().extension() != L".jsonl") continue;
            WIN32_FILE_ATTRIBUTE_DATA info{}; if (!GetFileAttributesExW(entry.path().c_str(), GetFileExInfoStandard, &info)) continue;
            const auto written = Written(entry.path()); if (now - written > 20 * 60) continue;
            const auto size = (static_cast<std::int64_t>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
            auto& file = known[entry.path().wstring()]; if (file.size == size && file.written == written) continue;
            file.size = size; file.written = written;
            if (file.first.empty()) { auto text = ReadPart(entry.path(), 1024 * 1024, false); const auto end = text.find('\n'); if (end == std::string::npos) { file.size = -1; continue; } file.first = text.substr(0, end); }
            if (auto event = lume::tools::ReadCodexSession(file.first, ReadPart(entry.path(), 512 * 1024, true), written)) out.push_back(std::move(*event));
        }
    }
}
}
bool HasAgentHooks(const Json& settings) {
    const auto hooks = settings.find("hooks"); if (hooks == settings.end() || !hooks->is_object()) return false;
    for (const auto& [name, groups] : hooks->items()) if (groups.is_array()) for (const auto& group : groups)
        if (group.is_object() && group.contains("hooks") && group["hooks"].is_array()) for (const auto& hook : group["hooks"]) if (Ours(hook)) return true;
    return false;
}
bool RemoveAgentHooks(Json& settings) {
    const auto hooks = settings.find("hooks"); if (hooks == settings.end() || !hooks->is_object()) return false;
    bool any = false; std::vector<std::string> empty;
    for (auto& [name, groups] : hooks->items()) {
        if (!groups.is_array()) continue;
        bool touched = false;
        for (std::size_t g = groups.size(); g-- > 0;) {
            auto& group = groups[g]; if (!group.is_object() || !group.contains("hooks") || !group["hooks"].is_array()) continue;
            auto& list = group["hooks"]; const auto before = list.size();
            for (std::size_t i = list.size(); i-- > 0;) if (Ours(list[i])) list.erase(i);
            if (list.size() == before) continue;
            touched = any = true; if (list.empty()) groups.erase(g);
        }
        if (touched && groups.empty()) empty.push_back(name);
    }
    for (const auto& name : empty) hooks->erase(name);
    if (any && hooks->empty()) settings.erase("hooks");
    return any;
}
void AddAgentHooks(Json& settings, const std::string& program, const std::string& agent) {
    RemoveAgentHooks(settings);
    auto& hooks = settings["hooks"]; if (!hooks.is_object()) hooks = Json::object();
    for (const auto* name : Events(agent)) {
        auto& groups = hooks[name]; if (!groups.is_array()) groups = Json::array();
        groups.push_back(Json{{"hooks", Json::array({Json{{"type", "command"}, {"command", program + " " + Flag + " " + agent}, {"timeout", 10}}})}});
    }
}
CodexHooks CodexHooksState() {
    std::error_code error; const auto folder = CodexFolder();
    if (folder.empty() || !fs::is_directory(folder, error)) return CodexHooks::NoCodex;
    const auto settings = ReadSettings(folder / L"hooks.json"); return settings && HasAgentHooks(*settings) ? CodexHooks::On : CodexHooks::Off;
}
bool ConnectCodex(const std::wstring& program) {
    try {
        if (CodexHooksState() == CodexHooks::NoCodex) return false;
        const auto path = CodexFolder() / L"hooks.json"; auto settings = ReadSettings(path); if (!settings || !KeepCopy(path)) return false;
        const auto name = ShellName(program, false); if (name.empty()) return false;
        AddAgentHooks(*settings, name, "codex"); return SaveSettings(path, *settings);
    } catch (...) { return false; }
}
bool DisconnectCodex() {
    try {
        const auto path = CodexFolder() / L"hooks.json"; auto settings = ReadSettings(path); if (!settings) return false;
        return !RemoveAgentHooks(*settings) || SaveSettings(path, *settings);
    } catch (...) { return false; }
}
int RunAgentHook(const std::wstring& commandLine, const fs::path& data) {
    std::string input; char buffer[8192]; DWORD got = 0; const HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    while (in && in != INVALID_HANDLE_VALUE && input.size() < 8 * 1024 * 1024 && ::ReadFile(in, buffer, sizeof(buffer), &got, nullptr) && got) input.append(buffer, got);
    try {
        const auto at = commandLine.find(AgentHookArgument); const bool codex = commandLine.find(L"codex", at == std::wstring::npos ? 0 : at) != std::wstring::npos;
        auto event = lume::tools::ReadAgentHook(codex ? "codex" : "claude", input, Now()); if (!event) return 0;
        const auto owners = Ancestors();
        if (event->state == AgentState::Working) event->window = reinterpret_cast<std::uintptr_t>(WindowOf(owners));
        const auto folder = EventsFolder(data); std::error_code error; fs::create_directories(folder, error); const auto file = folder / FileName(*event);
        // The window the question was typed in stays the right one.
        if (!event->window) if (const auto text = ReadFile(file)) if (const auto before = lume::tools::DecodeAgentEvent(*text); before && IsWindow(reinterpret_cast<HWND>(static_cast<std::uintptr_t>(before->window)))) event->window = before->window;
        if (!event->window) event->window = reinterpret_cast<std::uintptr_t>(AnyWindowOf(owners));
        WriteFile(file, lume::tools::EncodeAgentEvent(*event));
    } catch (...) {}
    return 0;
}
void AgentWatch::Start(fs::path data, std::function<void(News)> changed) {
    watcher_.Start([folder = EventsFolder(data), changed = std::move(changed)](HANDLE stop) {
        std::error_code error; fs::create_directories(folder, error);
        const HANDLE change = FindFirstChangeNotificationW(folder.c_str(), FALSE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE);
        const HANDLE waits[]{stop, change}; const DWORD count = change == INVALID_HANDLE_VALUE ? 1 : 2;
        std::map<std::wstring, std::string> seen; std::map<std::wstring, CodexFile> codex; std::map<std::string, std::pair<AgentEvent, std::int64_t>> open; bool first = true;
        for (;;) {
            News news; news.first = first;
            try {
                for (const auto& entry : fs::directory_iterator(folder, error)) {
                    if (entry.path().extension() != L".json") continue;
                    if (Now() - Written(entry.path()) > 86400) { std::error_code gone; fs::remove(entry.path(), gone); continue; }
                    const auto text = ReadFile(entry.path()); if (!text) continue;
                    auto& last = seen[entry.path().wstring()]; if (last == *text) continue; last = *text;
                    auto event = lume::tools::DecodeAgentEvent(*text); if (!event) continue;
                    const auto key = event->agent + "/" + event->session;
                    if (event->state == AgentState::Working || event->state == AgentState::Waiting) open[key] = {*event, event->at}; else open.erase(key);
                    news.events.push_back(std::move(*event));
                }
                ReadCodex(codex, news.events);
                // A session writes its transcript while it works, and says there when Esc was pressed.
                for (auto at = open.begin(); at != open.end();) {
                    auto& [event, touched] = at->second; const fs::path path = fs::u8path(event.transcript); const auto written = event.transcript.empty() ? 0 : Written(path);
                    if (written > touched) {
                        touched = written; auto note = event; note.at = written;
                        if (event.agent == "claude" && lume::tools::ClaudeInterrupted(ReadPart(path, 64 * 1024, true))) { note.state = AgentState::Gone; news.events.push_back(note); at = open.erase(at); continue; }
                        news.touched.push_back(std::move(note));
                    }
                    ++at;
                }
            } catch (...) {}
            if (first || !news.events.empty() || !news.touched.empty()) changed(std::move(news));
            first = false;
            const DWORD what = WaitForMultipleObjects(count, waits, FALSE, 3000);
            if (what == WAIT_OBJECT_0) break;
            if (what == WAIT_OBJECT_0 + 1) { FindNextChangeNotification(change); if (WaitForSingleObject(stop, 60) == WAIT_OBJECT_0) break; }
        }
        if (change != INVALID_HANDLE_VALUE) FindCloseChangeNotification(change);
    });
}
HWND AgentWindow(const AgentEvent& event) {
    if (const auto window = reinterpret_cast<HWND>(static_cast<std::uintptr_t>(event.window)); window && IsWindow(window)) return window;
    const auto low = [](std::wstring text) { for (auto& c : text) c = static_cast<wchar_t>(std::towlower(c)); return text; };
    const auto folder = low(lume::text::Wide(event.folder)), name = event.agent == "codex" ? std::wstring(L"codex") : std::wstring(L"claude"); HWND second = nullptr;
    for (const auto& window : OpenWindows()) {
        const auto title = low(window.title), program = low(window.program);
        if (title.find(name) != std::wstring::npos || program.find(L"\\" + name + L".exe") != std::wstring::npos) return window.handle;
        if (!second && folder.size() >= 3 && title.find(folder) != std::wstring::npos) second = window.handle;
    }
    return second;
}
}
