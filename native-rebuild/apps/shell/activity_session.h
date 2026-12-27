#pragma once
#include "apps/shell/material_selection_request.h"
#include "core/ui/page_bridge.h"
#include <windows.h>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace lume::shell {
// Three desktop widgets: time in front of each program, counted here while the
// widget is on, the public activity of a GitHub profile, and Formula 1.
enum class ActivityKind { ScreenTime, GitHub, Formula };
struct ActivityOptions {
    std::string path;                               // Widget preferences; the counted time lies beside them.
    std::function<bool()> english;
    std::function<std::string()> name;              // The GitHub name.
    std::function<void()> openSettings, changed;
    bool verification = false;                      // Touches neither the web nor other windows.
};
class ActivitySession final {
public:
    ActivitySession(HINSTANCE, ActivityKind, ActivityOptions);
    ~ActivitySession();
    bool Restore();
    std::optional<std::wstring> HandlePage(ui::PageCommand);
    void SetMaterialSelectionHandler(MaterialSelectionHandler);
    void NameChanged();
    void Redraw();
    bool Enabled() const;
    HWND Handle() const;
    void Shutdown();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
