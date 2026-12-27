#pragma once
#include <string_view>
// The names the interface theme is saved under. The first two are the usual look.
namespace lume::theme {
inline constexpr std::string_view kUsual[]{"dark-violet", "light-blue"};
inline constexpr std::string_view kWhole[]{"material", "caelestia", "race", "tokyo-night", "edge-runner", "gruvbox", "mocha", "decay-green",
    "synth-wave", "graphite", "sakura", "andrea", "z0mbi3", "jan", "h4ck3r"};
constexpr bool Whole(std::string_view name) { for (const auto known : kWhole) if (name == known) return true; return false; }
constexpr bool Valid(std::string_view name) { for (const auto known : kUsual) if (name == known) return true; return Whole(name); }
}
