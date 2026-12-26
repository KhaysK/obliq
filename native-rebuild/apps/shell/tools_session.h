#pragma once
#include "core/tools/quick_event.h"
#include "core/tools/tools_preferences.h"
#include "core/ui/page_bridge.h"
#include "platform/windows/dynamic_island/island_window.h"
#include "platform/windows/tools/flyout_window.h"
#include <windows.h>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace lume::shell {
// The desktop widgets that belong to the tools.
enum class DeskWidget { ScreenTime, GitHub, Formula };
// UI-thread ports: the tools have no windows of the island, the calendar or the
// settings, they only ask for them.
struct ToolsSessionOptions {
    std::string path;                       // tools-preferences.json; empty keeps nothing.
    std::wstring data;                      // Folder for screenshots and limits.
    std::function<bool()> english;
    std::function<platform::windows::tools::Look()> look;
    std::function<bool()> islandRunning;
    std::function<bool(const platform::windows::IslandNotification&)> notice;
    std::function<void(const platform::windows::IslandSignals&)> signals;
    std::function<void(const std::wstring& path, const std::wstring& replaced)> stage;   // Into the island's file tray.
    std::function<bool(const tools::QuickEvent&)> addEvent;
    std::function<void()> openCalendar, openSettings;
    std::function<void(bool drag, bool tint)> dock;
    std::function<bool(DeskWidget)> widgetOn;
    std::function<void(DeskWidget, bool on)> setWidget;
    std::function<void(const std::string& id)> setWallpaper;   // On every screen.
    std::function<void()> githubChanged;
};
// The small tools: screenshots, sign-in codes, microphone and camera, limits and
// work of Claude Code and Codex, search, Alt+Tab, text from the screen, phrases,
// workspaces, wallpapers by the clock, and what the control center and the
// Dock got from them. Each has a switch of its own.
class ToolsSession final {
public:
    using Notify = std::function<void(const std::wstring&)>;
    ToolsSession(HINSTANCE, ToolsSessionOptions, Notify);
    ~ToolsSession();
    bool Restore();
    std::optional<std::wstring> HandlePage(ui::PageCommand);
    std::optional<std::wstring> HandleMessage(std::wstring_view json);
    std::wstring State() const;
    const tools::ToolsPreferences& Snapshot() const;
    // A game runs in front: nothing of ours should cost it anything.
    void SetGameIdle(bool);
    void IslandChanged();
    void Shutdown();
    HWND SearchHandle() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
