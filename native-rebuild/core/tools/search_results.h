#pragma once
#include "core/tools/match.h"
#include "core/tools/quick_event.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace lume::tools {
struct SearchApp {
    std::wstring id;        // Under shell:AppsFolder, or "steam:<number>".
    std::wstring name;
    std::wstring target;    // The program behind it, when there is one.
};
struct SearchWindow { std::uint64_t handle; std::wstring title, program; };
struct SearchFile { std::wstring path, name; bool folder; };
struct SearchSet { std::wstring id, name; };
enum class FoundKind { Copy, Timer, Event, App, Window, File, Address, Settings, Command, Workspace };
enum class FoundIcon { None, Sum, Timer, Calendar, Web, Settings, Lock, Sleep, Restart, Power, SignOut, Screenshot, Color, Tasks, Folder, File, Workspace, Microphone, Text };
struct Found {
    FoundKind kind; std::wstring title, detail;
    std::wstring value;     // Text to copy, an id, a path or an address.
    FoundIcon glyph = FoundIcon::None;
    std::wstring icon;      // A path to take the picture from; the glyph stands in for it.
    int score = 0; std::uint64_t number = 0;   // A window, seconds of a timer.
    QuickEvent event{};
};
struct SearchInput {
    std::wstring query; bool english = false; Engine engine = Engine::Yandex; calendar::Date today;
    const std::vector<SearchApp>* apps = nullptr; const std::vector<SearchWindow>* windows = nullptr; const std::vector<SearchFile>* files = nullptr;
    const std::vector<SearchSet>* sets = nullptr;
    bool microphone = false, screenText = false;     // Whether these tools are on.
    const std::map<std::wstring, int>* used = nullptr;    // How often something was opened here.
};
// Best first; the web comes last. Nothing for an empty query.
std::vector<Found> Search(const SearchInput&, std::size_t most = 40);
// What to show before anything is typed: the programs opened most from here.
std::vector<Found> SearchStart(const SearchInput&, std::size_t most = 6);
std::wstring DurationText(int seconds, bool english);
std::wstring EventWhen(const QuickEvent&, calendar::Date today, bool english);
}
