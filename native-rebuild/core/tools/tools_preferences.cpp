#include "core/tools/tools_preferences.h"
#include "core/tools/activity.h"
#include "vendor/nlohmann/json.hpp"

namespace lume::tools {
namespace {
constexpr std::array<const char*, 4> Engines{"yandex", "google", "duckduckgo", "bing"};
}
const char* EngineName(Engine engine) { return Engines[static_cast<std::size_t>(engine)]; }
bool ParseEngine(std::string_view name, Engine& out) {
    for (std::size_t i = 0; i < Engines.size(); ++i) if (name == Engines[i]) { out = static_cast<Engine>(i); return true; }
    return false;
}
std::string EncodeTools(const ToolsPreferences& value) {
    nlohmann::ordered_json json{{"version", 1}, {"enabled", value.enabled}};
    for (std::size_t i = 0; i < ToolCount; ++i) json[ToolNames[i]] = value.on[i];
    json["engine"] = EngineName(value.engine);
    json["github"] = value.github;
    json["micKeyChoice"] = MicKeyNames[static_cast<std::size_t>(value.micKey)];
    json["clock"] = {{"day", value.clock.day}, {"night", value.clock.night}, {"dayStart", value.clock.dayStart}, {"nightStart", value.clock.nightStart}, {"slot", value.clockSlot}};
    return json.dump(2);
}
ToolsPreferences DecodeTools(std::string_view text) {
    ToolsPreferences out;
    const auto json = nlohmann::json::parse(text.begin(), text.end(), nullptr, false);
    if (!json.is_object()) return out;
    const auto flag = [&](const char* key, bool& value) {
        if (const auto at = json.find(key); at != json.end() && at->is_boolean()) value = at->get<bool>();
    };
    flag("enabled", out.enabled);
    for (std::size_t i = 0; i < ToolCount; ++i) flag(ToolNames[i], out.on[i]);
    if (const auto at = json.find("engine"); at != json.end() && at->is_string()) ParseEngine(at->get<std::string>(), out.engine);
    if (const auto at = json.find("github"); at != json.end() && at->is_string() && ValidGitHubName(at->get<std::string>())) out.github = at->get<std::string>();
    if (const auto at = json.find("micKeyChoice"); at != json.end() && at->is_string())
        for (std::size_t i = 0; i < MicKeyNames.size(); ++i) if (at->get<std::string>() == MicKeyNames[i]) out.micKey = static_cast<MicKeyChoice>(i);
    if (const auto at = json.find("clock"); at != json.end() && at->is_object()) {
        const auto id = [&](const char* key, std::string& to) { if (const auto v = at->find(key); v != at->end() && v->is_string() && v->get<std::string>().size() <= 160) to = v->get<std::string>(); };
        const auto minute = [&](const char* key, int& to) { if (const auto v = at->find(key); v != at->end() && v->is_number_integer() && *v >= 0 && *v < 1440) to = v->get<int>(); };
        id("day", out.clock.day); id("night", out.clock.night); minute("dayStart", out.clock.dayStart); minute("nightStart", out.clock.nightStart);
        if (const auto v = at->find("slot"); v != at->end() && v->is_number_integer()) out.clockSlot = v->get<int>();
    }
    return out;
}
}
