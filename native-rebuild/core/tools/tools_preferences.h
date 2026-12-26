#pragma once
#include "core/tools/match.h"
#include <array>
#include <string>
#include <string_view>

namespace lume::tools {
// One switch for each tool. The order is the order in the file and on the page.
enum class Tool { Screenshots, Codes, Privacy, Limits, Search, Switcher, Mixer, ColorPicker, PowerMode, DockDrag, DockTint, Count };
inline constexpr std::size_t ToolCount = static_cast<std::size_t>(Tool::Count);
inline constexpr std::array<const char*, ToolCount> ToolNames{"screenshots", "codes", "privacy", "limits", "search", "switcher",
    "mixer", "colorPicker", "powerMode", "dockDrag", "dockTint"};
struct ToolsPreferences {
    bool enabled = true;
    // The tint is the only one that changes how something of ours looks, so it waits to be asked for.
    std::array<bool, ToolCount> on{true, true, true, true, true, true, true, true, true, true, false};
    Engine engine = Engine::Yandex;
    std::string github;     // Whose activity the GitHub widget shows.
    bool On(Tool tool) const { return enabled && on[static_cast<std::size_t>(tool)]; }
    bool operator==(const ToolsPreferences& other) const { return enabled == other.enabled && on == other.on && engine == other.engine && github == other.github; }
};
std::string EncodeTools(const ToolsPreferences&);
// Unknown and damaged values keep their defaults.
ToolsPreferences DecodeTools(std::string_view);
const char* EngineName(Engine);
bool ParseEngine(std::string_view, Engine&);
}
