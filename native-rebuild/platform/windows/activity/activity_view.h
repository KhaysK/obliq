#pragma once
#include "core/tools/activity.h"
#include "core/tools/racing.h"
#include "platform/windows/widget_ui/widget_canvas.h"
#include <string>
#include <vector>

namespace lume::platform::windows {
// Two strips for the desktop (400x190 by default, scaled as a whole).
struct ScreenTimeReading {
    int today = 0, yesterday = 0;                   // Seconds.
    std::vector<int> week;                          // The last seven days, today last.
    struct Row { std::wstring name; int seconds; };
    std::vector<Row> programs;                      // Longest first.
    std::wstring weekdays;                          // One letter for each day of `week`.
};
void DrawScreenTime(WidgetCanvas&, float width, float height, const ScreenTimeReading&, bool english);
enum class GitHubStatus { NoName, Loading, Ready, NotFound, Offline };
struct GitHubReading { std::wstring name; GitHubStatus status = GitHubStatus::NoName; std::vector<lume::tools::Contribution> days; int today = 0; };
void DrawGitHub(WidgetCanvas&, float width, float height, const GitHubReading&, bool english);
// Formula 1: the next race with the time until it, and the first five drivers.
struct FormulaReading { bool offline = false; lume::tools::Season season; lume::tools::Standings standings; std::int64_t now = 0; std::wstring when; };
void DrawFormula(WidgetCanvas&, float width, float height, const FormulaReading&, bool english);
}
