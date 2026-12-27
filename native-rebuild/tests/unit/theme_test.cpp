#include "core/theme/names.h"
#include "core/theme/tonal.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace lume::theme;
#define CHECK(x) do { if (!(x)) { std::printf("failed: %s line %d\n", #x, __LINE__); std::exit(1); } } while (0)
int main() {
    CHECK(Valid("dark-violet") && Valid("race") && !Valid("") && !Whole("dark-violet"));
    // There and back again.
    for (const std::uint32_t rgb : {0x000000u, 0xffffffu, 0x5f7fb8u, 0xdb0a40u, 0x30d158u}) {
        const auto back = FromLch(ToLch(rgb));
        for (const int shift : {0, 8, 16}) CHECK(std::abs(static_cast<int>((rgb >> shift) & 255) - static_cast<int>((back >> shift) & 255)) <= 1);
    }
    // Whatever the wallpaper, words are readable and the roles keep their lightness.
    for (std::uint32_t rgb = 0; rgb < 0x1000000; rgb += 0x030b17) {
        const auto s = DarkScheme(rgb);
        CHECK(std::abs(ToLch(s.background).light - 6) < 1.5 && std::abs(ToLch(s.primary).light - 80) < 1.5);
        CHECK(ToLch(s.text).light > 88 && ToLch(s.onPrimary).light < 22);
    }
    CHECK(ToLch(DarkScheme(0x808080).primary).chroma < 1);
    std::puts("theme: ok");
}
