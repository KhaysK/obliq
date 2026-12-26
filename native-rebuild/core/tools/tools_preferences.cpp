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
    return out;
}
}
