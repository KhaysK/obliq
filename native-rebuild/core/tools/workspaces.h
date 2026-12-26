#pragma once
#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// A set of programs with their places on the screen, opened with one click.
struct WorkspaceWindow {
    std::string program;            // A path, or "app:<id>" for one from the Store.
    std::string name;               // For people.
    std::string screen;             // The monitor's device name.
    // Left, top, right and bottom as parts of that monitor's work area.
    std::array<double, 4> place{0, 0, 1, 1};
    bool maximized = false;
};
struct Workspace {
    std::string id, name;
    std::vector<WorkspaceWindow> windows;
    bool closeOthers = false;
    std::string wallpaper;          // Empty leaves it as it is.
};
inline constexpr std::size_t MostWorkspaces = 12, MostWorkspaceWindows = 24;
bool ValidWorkspaceName(std::string_view);
std::string EncodeWorkspaces(const std::vector<Workspace>&);
// Damaged entries are left out, the others stay.
std::vector<Workspace> DecodeWorkspaces(std::string_view);

struct Box { int left = 0, top = 0, right = 0, bottom = 0; };
std::array<double, 4> PlaceIn(const Box& window, const Box& work);
// The same place on a monitor of another size, never outside of it.
Box PlaceOn(const std::array<double, 4>& place, const Box& work);

// Which open window belongs to which saved one: the same program, each once,
// in the order they lie on the screen. -1 where it has to be opened.
std::vector<int> MatchWindows(const std::vector<std::string>& wanted, const std::vector<std::string>& open);

// Wallpapers that change with the time of day.
struct WallpaperClock {
    std::string day, night;         // Wallpaper ids; empty leaves it as it is.
    int dayStart = 8 * 60, nightStart = 20 * 60;
    bool operator==(const WallpaperClock& o) const { return day == o.day && night == o.night && dayStart == o.dayStart && nightStart == o.nightStart; }
};
// Grows with every change from day to night and back, so that each change is
// made once and whatever the person picks in between stays.
struct ClockSlot { bool night; int number; };
ClockSlot SlotAt(const WallpaperClock&, int day, int minute);
}
