#pragma once
#include "core/tools/match.h"
#include "core/tools/workspaces.h"
#include <array>
#include <string>
#include <string_view>

namespace lume::tools {
// One switch for each tool. The order is the order in the file and on the page.
enum class Tool { Screenshots, Codes, Privacy, Limits, Search, Switcher, Mixer, ColorPicker, PowerMode, DockDrag, DockTint,
    Agents, MicKey, ScreenText, Workspaces, WallpaperClock, Phrases, Count };
inline constexpr std::size_t ToolCount = static_cast<std::size_t>(Tool::Count);
inline constexpr std::array<const char*, ToolCount> ToolNames{"screenshots", "codes", "privacy", "limits", "search", "switcher",
    "mixer", "colorPicker", "powerMode", "dockDrag", "dockTint",
    "agents", "micKey", "screenText", "workspaces", "wallpaperClock", "phrases"};
// The key that turns the microphone off for everybody.
enum class MicKeyChoice { CtrlAltM, Pause, ScrollLock };
inline constexpr std::array<const char*, 3> MicKeyNames{"ctrlAltM", "pause", "scrollLock"};
struct ToolsPreferences {
    bool enabled = true;
    // What changes how the desktop looks waits to be asked for: the tint and the wallpapers by the clock.
    std::array<bool, ToolCount> on{true, true, true, true, true, true, true, true, true, true, false, true, true, true, true, false, true};
    Engine engine = Engine::Yandex;
    std::string github;     // Whose activity the GitHub widget shows.
    MicKeyChoice micKey = MicKeyChoice::CtrlAltM;
    lume::tools::WallpaperClock clock;
    int clockSlot = 0;      // The last change that was made.
    bool On(Tool tool) const { return enabled && on[static_cast<std::size_t>(tool)]; }
    bool operator==(const ToolsPreferences& other) const { return enabled == other.enabled && on == other.on && engine == other.engine && github == other.github &&
        micKey == other.micKey && clock == other.clock && clockSlot == other.clockSlot; }
};
std::string EncodeTools(const ToolsPreferences&);
// Unknown and damaged values keep their defaults.
ToolsPreferences DecodeTools(std::string_view);
const char* EngineName(Engine);
bool ParseEngine(std::string_view, Engine&);
}
