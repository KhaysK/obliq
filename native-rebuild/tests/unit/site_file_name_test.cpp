#include "core/wallpaper/site_file_name.h"
#include <cstdio>

using lume::wallpaper::SiteFileName;
static int failures = 0;
#define CHECK(value) do { if (!(value)) { ++failures; std::fprintf(stderr, "line %d: %s\n", __LINE__, #value); } } while (0)

int main() {
    CHECK(SiteFileName(L"phantom-blade-zero-warrior-in-the-rain.3840x2160.mp4") == L"Phantom blade zero warrior in the rain.mp4");
    CHECK(SiteFileName(L"wallhaven-6l7zpl.jpg") == L"Wallhaven 6l7zpl.jpg");
    CHECK(SiteFileName(L"snow_4K.WEBM") == L"Snow.webm");
    CHECK(SiteFileName(L"3840x2160.mp4") == L"Wallpaper.mp4");
    CHECK(SiteFileName(L"..\\..\\evil.mp4") == L"Evil.mp4");
    CHECK(SiteFileName(L"file (1).png") == L"File (1).png");
    // Not wallpapers: programs, archives and files without a kind.
    CHECK(SiteFileName(L"setup.exe").empty() && SiteFileName(L"pack.zip").empty());
    CHECK(SiteFileName(L"film.mp4.exe").empty() && SiteFileName(L"film").empty() && SiteFileName(L"").empty());
    CHECK(SiteFileName(std::wstring(500, L'a') + L".mp4").size() <= 110);
    if (!failures) std::puts("site file name: ok");
    return failures ? 1 : 0;
}
