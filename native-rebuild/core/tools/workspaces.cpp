#include "core/tools/workspaces.h"
#include "core/tools/utf.h"
#include "vendor/nlohmann/json.hpp"
#include <algorithm>
#include <cmath>

namespace lume::tools {
namespace {
using Json = nlohmann::ordered_json;
std::string Text(const Json& json, const char* key) {
    const auto at = json.find(key); return at != json.end() && at->is_string() ? at->get<std::string>() : std::string{};
}
bool Flag(const Json& json, const char* key) { const auto at = json.find(key); return at != json.end() && at->is_boolean() && at->get<bool>(); }
std::string Low(std::string text) { for (auto& c : text) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return text; }
}
bool ValidWorkspaceName(std::string_view name) {
    const auto wide = utf::Wide(name);
    return !wide.empty() && wide.size() <= 40 && wide.front() != L' ' && wide.back() != L' ' &&
        std::none_of(wide.begin(), wide.end(), [](wchar_t c) { return c < 32 || c == 127; });
}
std::string EncodeWorkspaces(const std::vector<Workspace>& all) {
    auto list = Json::array();
    for (const auto& one : all) {
        auto windows = Json::array();
        for (const auto& w : one.windows) windows.push_back(Json{{"program", w.program}, {"name", w.name}, {"screen", w.screen}, {"place", w.place}, {"maximized", w.maximized}});
        list.push_back(Json{{"id", one.id}, {"name", one.name}, {"closeOthers", one.closeOthers}, {"wallpaper", one.wallpaper}, {"windows", std::move(windows)}});
    }
    return Json{{"version", 1}, {"workspaces", std::move(list)}}.dump(2, ' ', false, Json::error_handler_t::replace);
}
std::vector<Workspace> DecodeWorkspaces(std::string_view bytes) {
    std::vector<Workspace> out; const auto json = Json::parse(bytes.begin(), bytes.end(), nullptr, false);
    if (!json.is_object() || !json.contains("workspaces") || !json["workspaces"].is_array()) return out;
    for (const auto& row : json["workspaces"]) {
        if (!row.is_object()) continue;
        Workspace one; one.id = Text(row, "id"); one.name = Text(row, "name"); one.closeOthers = Flag(row, "closeOthers"); one.wallpaper = Text(row, "wallpaper");
        if (one.id.empty() || one.id.size() > 32 || !ValidWorkspaceName(one.name) || std::any_of(out.begin(), out.end(), [&](const auto& w) { return w.id == one.id; })) continue;
        if (row.contains("windows") && row["windows"].is_array()) for (const auto& item : row["windows"]) {
            if (!item.is_object()) continue;
            WorkspaceWindow w; w.program = Text(item, "program"); w.name = Text(item, "name"); w.screen = Text(item, "screen"); w.maximized = Flag(item, "maximized");
            if (w.program.size() < 4) continue;
            if (const auto at = item.find("place"); at != item.end() && at->is_array() && at->size() == 4)
                for (std::size_t i = 0; i < 4; ++i) if ((*at)[i].is_number()) { const double v = (*at)[i].get<double>(); if (std::isfinite(v)) w.place[i] = std::clamp(v, -1., 2.); }
            if (w.place[2] - w.place[0] < .02 || w.place[3] - w.place[1] < .02) w.place = {0, 0, 1, 1};
            one.windows.push_back(std::move(w)); if (one.windows.size() == MostWorkspaceWindows) break;
        }
        if (one.windows.empty()) continue;
        out.push_back(std::move(one)); if (out.size() == MostWorkspaces) break;
    }
    return out;
}
std::array<double, 4> PlaceIn(const Box& w, const Box& work) {
    const double width = std::max(1, work.right - work.left), height = std::max(1, work.bottom - work.top);
    return {(w.left - work.left) / width, (w.top - work.top) / height, (w.right - work.left) / width, (w.bottom - work.top) / height};
}
Box PlaceOn(const std::array<double, 4>& p, const Box& work) {
    const int width = work.right - work.left, height = work.bottom - work.top;
    const auto x = [&](double v) { return static_cast<int>(std::lround(v * width)); }; const auto y = [&](double v) { return static_cast<int>(std::lround(v * height)); };
    const int w = std::clamp(x(p[2]) - x(p[0]), std::min(160, width), width), h = std::clamp(y(p[3]) - y(p[1]), std::min(100, height), height);
    const int left = work.left + std::clamp(x(p[0]), 0, width - w), top = work.top + std::clamp(y(p[1]), 0, height - h);
    return {left, top, left + w, top + h};
}
std::vector<int> MatchWindows(const std::vector<std::string>& wanted, const std::vector<std::string>& open) {
    std::vector<int> out(wanted.size(), -1); std::vector<bool> taken(open.size());
    for (std::size_t i = 0; i < wanted.size(); ++i) for (std::size_t k = 0; k < open.size(); ++k)
        if (!taken[k] && Low(open[k]) == Low(wanted[i])) { out[i] = static_cast<int>(k); taken[k] = true; break; }
    return out;
}
ClockSlot SlotAt(const WallpaperClock& clock, int day, int minute) {
    const int a = clock.dayStart, b = clock.nightStart;
    if (a == b) return {false, day * 2};
    // Before the first change of the day it is still what the day before ended with.
    const int first = std::min(a, b), last = std::max(a, b); const bool lastIsNight = b > a;
    if (minute < first) return {lastIsNight, day * 2 - 1};
    if (minute < last) return {!lastIsNight, day * 2};
    return {lastIsNight, day * 2 + 1};
}
}
