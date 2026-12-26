#pragma once
#include "core/tools/match.h"
#include <algorithm>
#include <string>
#include <vector>

namespace lume::tools {
// Which windows the switcher shows for what was typed, best first; everything,
// front to back, while nothing is.
struct NamedWindow { std::wstring title, program; };
inline std::vector<std::size_t> OrderWindows(const std::vector<NamedWindow>& windows, const std::wstring& query) {
    std::vector<std::pair<int, std::size_t>> found;
    const auto other = OtherLayout(query);
    for (std::size_t i = 0; i < windows.size(); ++i) {
        if (query.empty()) { found.emplace_back(0, i); continue; }
        int best = -1;
        for (const auto* name : {&windows[i].title, &windows[i].program}) {
            if (const auto s = Score(query, *name)) best = std::max(best, *s);
            else if (const auto o = Score(other, *name); o && *o > 300) best = std::max(best, *o - 60);
        }
        if (best >= 0) found.emplace_back(best, i);
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<std::size_t> out;
    for (const auto& [score, index] : found) out.push_back(index);
    return out;
}
// Cards in rows: as many columns as fit, no more than there are cards, and the
// rows that fit; the rest is on further pages.
struct CardGrid { std::size_t columns = 1, rows = 1; std::size_t Page() const { return columns * rows; } };
inline CardGrid LayCards(std::size_t count, float width, float height, float card, float cardHeight, float gap) {
    CardGrid grid; if (!count) return grid;
    const auto fit = [gap](float room, float size) { return static_cast<std::size_t>(std::max(1.f, (room + gap) / (size + gap))); };
    const auto most = std::min<std::size_t>(fit(width, card), 7), rows = std::min<std::size_t>(fit(height, cardHeight), 4);
    grid.columns = std::min(most, count);
    // A few more than one row holds look better as two even ones.
    if (count > most && count < most * 2 && rows > 1) grid.columns = (count + 1) / 2;
    grid.rows = std::min(rows, (count + grid.columns - 1) / grid.columns);
    return grid;
}
}
