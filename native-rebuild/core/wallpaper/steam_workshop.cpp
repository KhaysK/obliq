#include "core/wallpaper/steam_workshop.h"
#include "vendor/nlohmann/json.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

namespace lume::wallpaper {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;
constexpr std::size_t kMaxFolders = 20000;
constexpr std::uintmax_t kMaxTextBytes = 4u * 1024u * 1024u;

std::string ReadText(const fs::path& path) {
    std::error_code error;
    const auto size = fs::file_size(path, error);
    if (error || size > kMaxTextBytes) return {};
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return file ? text.str() : std::string{};
}
std::string Lower(std::string value) {
    for (auto& ch : value) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return value;
}
// The folders with games: "path" "D:\\SteamLibrary" in libraryfolders.vdf.
std::vector<fs::path> GameFolders(const fs::path& steam) {
    std::vector<fs::path> result{steam};
    const auto text = ReadText(steam / "steamapps" / "libraryfolders.vdf");
    const std::string key = "\"path\"";
    for (auto at = text.find(key); at != std::string::npos; at = text.find(key, at)) {
        at += key.size();
        const auto open = text.find('"', at);
        if (open == std::string::npos) break;
        std::string value;
        auto next = open + 1;
        for (; next < text.size() && text[next] != '"'; ++next) {
            if (text[next] == '\\' && next + 1 < text.size()) ++next;
            value.push_back(text[next]);
        }
        at = next;
        if (!value.empty()) result.push_back(fs::u8path(value));
    }
    return result;
}
bool Number(const std::string& value) {
    return !value.empty() && value.size() <= 20 &&
        std::all_of(value.begin(), value.end(), [](unsigned char ch) { return ch >= '0' && ch <= '9'; });
}
// The names in project.json come from strangers: they may only point inside
// the folder of that wallpaper.
bool Inside(const std::string& value) {
    if (value.empty() || value.size() > 240 || value.find_first_of(":\\") != std::string::npos || value.front() == '/') return false;
    std::istringstream parts(value);
    for (std::string part; std::getline(parts, part, '/');)
        if (part.empty() || part == "." || part == "..") return false;
    return std::none_of(value.begin(), value.end(), [](unsigned char ch) { return ch < 32; });
}
std::string Text(const Json& json, const char* name) {
    const auto found = json.find(name);
    return found != json.end() && found->is_string() ? found->get<std::string>() : std::string{};
}
std::string Title(std::string value, const std::string& number) {
    value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char ch) { return ch < 32; }), value.end());
    if (value.size() > 200) {
        std::size_t end = 200;
        while (end && (static_cast<unsigned char>(value[end]) & 0xC0) == 0x80) --end;
        value.resize(end);
    }
    return value.find_first_not_of(' ') == std::string::npos ? "Steam " + number : value;
}
// The status and the folder, without the wallpapers.
SteamWorkshop ReadFolders(const std::string& steamDirectory) noexcept {
    SteamWorkshop result;
    try {
        std::error_code error;
        const auto steam = fs::u8path(steamDirectory);
        if (steamDirectory.empty() || !fs::is_directory(steam, error)) return result;
        result.status = SteamWorkshop::Status::NoEngine;
        const auto manifest = std::string("appmanifest_") + kSteamWallpaperApp + ".acf";
        auto chosen = steam / "steamapps";
        for (const auto& folder : GameFolders(steam)) {
            const auto apps = folder / "steamapps";
            if (!fs::is_regular_file(apps / manifest, error)) continue;
            result.status = SteamWorkshop::Status::Ready;
            chosen = apps;
            break;
        }
        if (fs::is_directory(chosen, error)) result.folder = chosen.make_preferred().u8string();
    } catch (...) {}
    return result;
}
} // namespace

std::string UrlPath(const std::string& relative) {
    static const char digits[] = "0123456789ABCDEF";
    std::string result;
    for (const unsigned char ch : relative) {
        if (std::isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~' || ch == '/') result.push_back(static_cast<char>(ch));
        else { result.push_back('%'); result.push_back(digits[ch >> 4]); result.push_back(digits[ch & 15]); }
    }
    return result;
}

std::string SteamGamesFolder(const std::string& steamDirectory) noexcept {
    return ReadFolders(steamDirectory).folder;
}
SteamWorkshop ReadSteamWorkshop(const std::string& steamDirectory) noexcept {
    auto result = ReadFolders(steamDirectory);
    if (result.status != SteamWorkshop::Status::Ready) return result;
    try {
        std::error_code error;
        const auto content = fs::u8path(result.folder) / "workshop" / "content" / kSteamWallpaperApp;
        if (!fs::is_directory(content, error)) return result;
        const auto address = std::string("workshop/content/") + kSteamWallpaperApp + "/";

        std::vector<std::pair<fs::file_time_type, LibraryEntry>> found;
        std::size_t folders = 0;
        for (fs::directory_iterator item(content, error), end; !error && item != end && folders < kMaxFolders; item.increment(error)) {
            const auto number = item->path().filename().u8string();
            std::error_code ignored;
            if (!Number(number) || !item->is_directory(ignored)) continue;
            ++folders;
            const auto project = Json::parse(ReadText(item->path() / "project.json"), nullptr, false);
            if (!project.is_object()) continue; // still being downloaded
            const auto file = Text(project, "file"), preview = Text(project, "preview");
            LibraryEntry entry;
            const auto type = Lower(Text(project, "type"));
            if (type == "scene" || type == "web") {
                // A scene usually lies packed beside its description.
                const auto page = item->path() / fs::u8path(file), packed = item->path() / "scene.pkg";
                const auto& source = type == "scene" && fs::is_regular_file(packed, ignored) ? packed : page;
                entry.item.mediaUrl = preview;
                const bool shown = Inside(preview) && !MediaExtension(entry.item).empty() &&
                    fs::is_regular_file(item->path() / fs::u8path(preview), ignored);
                entry.item.mediaUrl.clear();
                if (!Inside(file) || !shown) { ++result.other; continue; }
                if (!fs::is_regular_file(source, ignored)) continue; // still being downloaded
                const auto bytes = fs::file_size(source, ignored);
                entry.item.id = "steam-" + number;
                entry.item.title = Title(Text(project, "title"), number);
                entry.item.kind = MediaKind::Image;
                entry.item.sizeBytes = type == "scene" && !ignored ? bytes : 0;
                entry.localPath = (item->path() / "project.json").make_preferred().u8string();
                entry.imported = true;
                entry.protectedMedia = false;
                entry.steam = entry.scene = true;
                entry.steamFile = entry.steamPreview = address + number + "/" + preview;
                found.emplace_back(fs::last_write_time(item->path() / "project.json", ignored), std::move(entry));
                continue;
            }
            entry.item.mediaUrl = file;
            const auto extension = MediaExtension(entry.item);
            entry.item.mediaUrl.clear();
            if (type != "video" || !Inside(file) || extension.empty()) { ++result.other; continue; }
            const auto media = (item->path() / fs::u8path(file)).make_preferred();
            const auto bytes = fs::file_size(media, ignored);
            if (ignored || !bytes || bytes > kMaxWallpaperBytes) continue;
            entry.item.id = "steam-" + number;
            entry.item.title = Title(Text(project, "title"), number);
            entry.item.kind = MediaKind::Video;
            entry.item.sizeBytes = bytes;
            entry.localPath = media.u8string();
            entry.imported = true;
            entry.protectedMedia = false;
            entry.steam = true;
            entry.steamFile = address + number + "/" + file;
            if (Inside(preview) && fs::is_regular_file(item->path() / fs::u8path(preview), ignored)) entry.steamPreview = address + number + "/" + preview;
            found.emplace_back(fs::last_write_time(item->path() / "project.json", ignored), std::move(entry));
        }
        std::sort(found.begin(), found.end(), [](const auto& left, const auto& right) {
            return left.first != right.first ? left.first > right.first : left.second.item.id > right.second.item.id;
        });
        for (auto& entry : found) result.items.push_back(std::move(entry.second));
    } catch (...) { result.items.clear(); }
    return result;
}

} // namespace lume::wallpaper
