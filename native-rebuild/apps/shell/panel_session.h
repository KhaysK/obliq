#pragma once
#include "core/ui/page_bridge.h"
#include <windows.h>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace lume::shell {
// What the panel replaces while it is on: each of them would sit in its place
// or show the same thing twice.
struct PanelReplaces {
    bool dock=false,island=false,taskbar=false;
};
struct PanelSessionOptions {
    std::string path;            // settings file; empty keeps nothing
    std::wstring program;        // uyut-panel.exe
    std::wstring data;           // the panel's own folder
    std::function<PanelReplaces()> setAside;            // switch them off, tell what was on
    std::function<void(const PanelReplaces&)> putBack;  // switch those on again
    std::function<bool()> taskbarSettled;               // the taskbar is as Windows made it
    std::function<bool()> english;
};
// Starts and stops the panel, a separate program made from Smooth (GPL-3.0).
// The panel's own guard process gives the Windows taskbar back however it ends.
class PanelSession final {
public:
    using Notify=std::function<void(const std::wstring&)>;
    PanelSession(HINSTANCE,PanelSessionOptions,Notify);
    ~PanelSession();
    bool Restore();
    std::optional<std::wstring> HandlePage(ui::PageCommand);
    void LanguageChanged();
    std::wstring State() const;
    bool Enabled() const;
    bool Running() const;
    bool Shutdown();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
