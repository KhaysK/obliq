#pragma once

#include "core/wallpaper/catalog.h"

#include <atomic>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace lume::wallpaper {

struct LibraryEntry {
    CatalogItem item;
    std::string localPath; // Absolute UTF-8; always underneath this library root.
    bool imported = false;
    bool protectedMedia = true;
    // Steam keeps this one in its own folder: read there, never saved in
    // library.json and never removed by us. The names are relative to
    // SteamWorkshop::folder.
    bool steam = false;
    std::string steamFile = {}, steamPreview = {};
    // A scene or a web page. localPath is a file in its folder, and the whole
    // folder goes to the separate program that draws it.
    bool scene = false;
};

// In front of a folder that ResolvePlayablePath returns for a scene.
inline constexpr char kScenePrefix[] = "scene:";

struct LibraryResult {
    bool ok = false;
    std::string id;
    std::string path;
    std::string error;
};

// A wallpaper that comes with the program. Its title follows the language.
struct IncludedWallpaper {
    std::string id, file, preview, titleRu, titleEn;
    MediaKind kind = MediaKind::Image;
    std::uint32_t width = 0, height = 0;
};

// All calls are serialized by the owning wallpaper actor.
class Library final {
public:
    // Official media remain encrypted at rest. The resolver returns the owning
    // native protected-media service's capability URL, never a cleartext file.
    using ProtectedResolver = std::function<LibraryResult(const LibraryEntry&)>;
    explicit Library(std::string root);
    LibraryResult Load() noexcept;
    LibraryResult Save() noexcept;
    LibraryResult ImportLocal(const std::string& path, const std::atomic<bool>* cancel = nullptr) noexcept;
    // Adds the wallpapers listed in folder/included.json, each of them once: one
    // that the user removes does not come back with the next start or version.
    LibraryResult InstallIncluded(const std::string& folder) noexcept;
    // Replaces the list of wallpapers read from Steam.
    void SetSteam(std::vector<LibraryEntry> items) noexcept { steam_ = std::move(items); }
    const std::vector<LibraryEntry>& Steam() const noexcept { return steam_; }
    // The wallpaper for the music that is playing, from folder/now-playing. It
    // comes with the program, so it is neither saved nor removed.
    void SetNowPlaying(const std::string& folder) noexcept;
    const std::optional<LibraryEntry>& NowPlaying() const noexcept { return nowPlaying_; }
    const IncludedWallpaper* Included(const std::string& id) const noexcept;
    LibraryResult Remove(const std::string& id) noexcept;
    std::optional<LibraryEntry> Find(const std::string& id) const noexcept;
    LibraryResult ResolvePlayablePath(const std::string& id) const noexcept;
    const std::vector<LibraryEntry>& Items() const noexcept { return items_; }
    LibraryResult RegisterDownload(const CatalogItem& item, const std::string& path) noexcept;
    void SetProtectedResolver(ProtectedResolver resolver) noexcept;
    const std::string& Root() const noexcept { return root_; }
    // True after loading a backup, until a primary load or save succeeds.
    bool Recovered() const noexcept { return recovered_; }

private:
    std::string root_;
    std::vector<LibraryEntry> items_, steam_;
    std::vector<IncludedWallpaper> included_;
    std::optional<LibraryEntry> nowPlaying_;
    ProtectedResolver protectedResolver_;
    bool recovered_ = false;
};

} // namespace lume::wallpaper
