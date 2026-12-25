#include "core/wallpaper/library.h"
#include <cstdio>
#include <filesystem>
#include <fstream>

// The wallpapers that come with the program: added once, gone for good when
// the user removes them, and new ones appear with a new version.
namespace fs = std::filesystem;
using lume::wallpaper::Library;
static int failures = 0;
#define CHECK(value) do { if (!(value)) { ++failures; std::fprintf(stderr, "line %d: %s\n", __LINE__, #value); } } while (0)

static void Write(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}
static std::string Item(const std::string& name, const std::string& kind) {
    const auto file = name + (kind == "video" ? ".mp4" : ".jpg");
    return "{\"id\":\"included-" + name + "\",\"file\":\"" + file + "\",\"preview\":\"previews/" + name +
        ".jpg\",\"kind\":\"" + kind + "\",\"width\":2560,\"height\":1440,\"ru\":\"\xD0\x9C\xD0\xBE\xD1\x80\xD0\xB5\",\"en\":\"Sea\"}";
}

int main() {
    const auto base = fs::temp_directory_path() / "uyut-included-test";
    std::error_code error; fs::remove_all(base, error);
    const auto pack = base / "included", root = base / "Wallpapers";
    for (const auto* name : {"sea", "snow", "dunes"}) Write(pack / "previews" / (std::string(name) + ".jpg"), "small");
    Write(pack / "sea.mp4", "video"); Write(pack / "snow.mp4", "video!"); Write(pack / "dunes.jpg", "picture");
    Write(pack / "included.json", "[" + Item("sea", "video") + "," + Item("dunes", "image") + "]");

    Library first(root.u8string());
    CHECK(first.Load().ok && first.InstallIncluded(pack.u8string()).ok);
    CHECK(first.Items().size() == 2);
    CHECK(fs::is_regular_file(root / "media" / "included-sea.mp4") && fs::is_regular_file(root / "media" / "included-sea.preview.jpg"));
    CHECK(first.ResolvePlayablePath("included-dunes").ok);
    CHECK(first.Included("included-sea") && first.Included("included-sea")->titleEn == "Sea" && !first.Included("other"));

    // The next start finds the same two and adds nothing.
    Library second(root.u8string());
    CHECK(second.Load().ok && second.Items().size() == 2 && second.InstallIncluded(pack.u8string()).ok);
    CHECK(second.Items().size() == 2 && second.Find("included-sea")->item.width == 2560);
    CHECK(second.Remove("included-sea").ok && !fs::exists(root / "media" / "included-sea.preview.jpg"));
    CHECK(fs::is_regular_file(pack / "sea.mp4"));

    // A new version brings one more; the removed one stays removed.
    Write(pack / "included.json", "[" + Item("sea", "video") + "," + Item("dunes", "image") + "," + Item("snow", "video") + "]");
    Library third(root.u8string());
    CHECK(third.Load().ok && third.InstallIncluded(pack.u8string()).ok && third.Items().size() == 2);
    CHECK(!third.Find("included-sea") && third.Find("included-snow") && third.Find("included-dunes"));

    // A damaged or missing list never harms the library.
    Write(pack / "included.json", "[{\"id\":\"../x\"}]");
    Library fourth(root.u8string());
    CHECK(fourth.Load().ok && !fourth.InstallIncluded(pack.u8string()).ok && fourth.Items().size() == 2);
    fs::remove(pack / "included.json");
    CHECK(fourth.InstallIncluded(pack.u8string()).ok && fourth.Items().size() == 2);
    fs::remove_all(base, error);
    if (!failures) std::puts("included wallpapers: ok");
    return failures ? 1 : 0;
}
