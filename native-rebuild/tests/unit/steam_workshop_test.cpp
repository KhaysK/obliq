#include "core/wallpaper/steam_workshop.h"
#include <cstdio>
#include <filesystem>
#include <fstream>

// Wallpapers that Steam has downloaded are read in place, on any drive.
namespace fs = std::filesystem;
using namespace lume::wallpaper;
static int failures = 0;
#define CHECK(value) do { if (!(value)) { ++failures; std::fprintf(stderr, "line %d: %s\n", __LINE__, #value); } } while (0)

static void Write(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

int main() {
    const auto base = fs::temp_directory_path() / "uyut-steam-test";
    std::error_code error; fs::remove_all(base, error);
    const auto steam = base / "Steam", second = base / "Second drive", root = base / "Wallpapers";
    CHECK(ReadSteamWorkshop({}).status == SteamWorkshop::Status::NoSteam);
    CHECK(ReadSteamWorkshop(steam.u8string()).status == SteamWorkshop::Status::NoSteam);

    // Steam is there, Wallpaper Engine is not.
    std::string other = second.u8string(), escaped;
    for (const char ch : other) { if (ch == '\\') escaped += '\\'; escaped += ch; }
    Write(steam / "steamapps" / "libraryfolders.vdf",
        "\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"X:\\\\nowhere\"\n\t}\n\t\"1\"\n\t{\n\t\t\"path\"\t\t\"" + escaped + "\"\n\t}\n}\n");
    CHECK(ReadSteamWorkshop(steam.u8string()).status == SteamWorkshop::Status::NoEngine);
    CHECK(fs::equivalent(fs::u8path(SteamGamesFolder(steam.u8string())), steam / "steamapps"));

    // Installed on the second drive, nothing chosen in the Workshop yet.
    Write(second / "steamapps" / "appmanifest_431960.acf", "\"AppState\"{}");
    auto read = ReadSteamWorkshop(steam.u8string());
    CHECK(read.status == SteamWorkshop::Status::Ready && read.items.empty());

    // The page is given the folder now, before the first wallpaper is there.
    CHECK(fs::equivalent(fs::u8path(read.folder), second / "steamapps") && read.folder == SteamGamesFolder(steam.u8string()));

    const auto content = second / "steamapps" / "workshop" / "content" / "431960";
    const std::string sea = "\xD0\x9C\xD0\xBE\xD1\x80\xD0\xB5"; // Sea, in Russian
    Write(content / "111" / "project.json", "{\"type\":\"Video\",\"title\":\"" + sea + "\",\"file\":\"" + sea + " 1.mp4\",\"preview\":\"preview.jpg\"}");
    Write(content / "111" / fs::u8path(sea + " 1.mp4"), "film");
    Write(content / "111" / "preview.jpg", "small");
    Write(content / "222" / "project.json", "{\"type\":\"scene\",\"title\":\"Scene\",\"file\":\"scene.json\"}");
    Write(content / "333" / "project.json", "{\"type\":\"video\",\"title\":\"  \",\"file\":\"film.mp4\",\"preview\":\"gone.gif\"}");
    Write(content / "333" / "film.mp4", "film");
    Write(content / "444" / "project.json", "{\"type\":\"video\",\"title\":\"Outside\",\"file\":\"../111/film.mp4\"}");
    Write(content / "555" / "project.json", "{\"type\":\"video\",\"title\":\"Not here yet\",\"file\":\"film.mp4\"}");
    Write(content / "666" / "project.json", "{ damaged");
    Write(content / "notes" / "project.json", "{\"type\":\"video\",\"file\":\"film.mp4\"}");
    // Scenes and web pages, whole or packed; programs are left out.
    for (const char* number : {"701", "702", "703", "704"}) Write(content / number / "preview.gif", "small");
    Write(content / "701" / "project.json", "{\"type\":\"Scene\",\"title\":\"Rain\",\"file\":\"scene.json\",\"preview\":\"preview.gif\"}");
    Write(content / "701" / "scene.pkg", "packed");
    Write(content / "702" / "project.json", "{\"type\":\"web\",\"title\":\"Page\",\"file\":\"index.html\",\"preview\":\"preview.gif\"}");
    Write(content / "702" / "index.html", "page");
    Write(content / "703" / "project.json", "{\"type\":\"application\",\"title\":\"Program\",\"file\":\"a.exe\",\"preview\":\"preview.gif\"}");
    Write(content / "703" / "a.exe", "program");
    Write(content / "704" / "project.json", "{\"type\":\"scene\",\"title\":\"Not here yet\",\"file\":\"scene.json\",\"preview\":\"preview.gif\"}");
    read = ReadSteamWorkshop(steam.u8string());
    CHECK(read.items.size() == 4 && read.other == 3 && !read.folder.empty());

    Library library(root.u8string());
    CHECK(library.Load().ok);
    library.SetSteam(read.items);
    CHECK(library.Items().empty() && library.Steam().size() == 4);
    const auto scene = library.ResolvePlayablePath("steam-701");
    CHECK(scene.ok && scene.path == kScenePrefix + (content / "701").make_preferred().u8string());
    CHECK(library.Find("steam-702")->scene && !library.Find("steam-111")->scene);
    const auto found = library.Find("steam-111");
    CHECK(found && found->item.title == sea && found->steam && found->imported && !found->protectedMedia);
    CHECK(found && UrlPath(found->steamFile) == "workshop/content/431960/111/%D0%9C%D0%BE%D1%80%D0%B5%201.mp4" && found->steamPreview == "workshop/content/431960/111/preview.jpg");
    const auto unnamed = library.Find("steam-333");
    CHECK(unnamed && unnamed->item.title == "Steam 333" && unnamed->steamPreview.empty());
    CHECK(library.ResolvePlayablePath("steam-111").ok);

    // The files belong to Steam: we neither remove them nor write them down.
    CHECK(library.Remove("steam-111").error == "WALLPAPER_STEAM_ITEM" && fs::exists(content / "111" / "preview.jpg"));
    CHECK(library.Save().ok);
    Library again(root.u8string());
    CHECK(again.Load().ok && again.Items().empty() && !again.Find("steam-111"));

    // Gone from Steam: the wallpaper cannot be played and is not listed.
    fs::remove_all(content / "111", error);
    CHECK(library.ResolvePlayablePath("steam-111").error == "WALLPAPER_FILE_MISSING");
    CHECK(ReadSteamWorkshop(steam.u8string()).items.size() == 3);

    // The wallpaper for music comes with the program.
    CHECK(!library.NowPlaying());
    Write(base / "Included" / "now-playing" / "music.json", "{}");
    Write(base / "Included" / "previews" / "now-playing.jpg", "small");
    library.SetNowPlaying((base / "Included").u8string());
    CHECK(library.ResolvePlayablePath("now-playing").ok && fs::exists(root / "media" / "now-playing.preview.jpg"));
    CHECK(library.Remove("now-playing").error == "WALLPAPER_COMES_WITH_PROGRAM");
    fs::remove_all(base, error);
    if (!failures) std::puts("steam workshop: ok");
    return failures ? 1 : 0;
}
