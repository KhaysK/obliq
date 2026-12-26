#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lume::tools {
struct Area { int left = 0, top = 0, right = 0, bottom = 0; };
// Where a window of that size goes when it is dropped at a point: around it,
// but never over the edges of `work`, and no larger than that.
inline Area Land(int width, int height, int x, int y, const Area& work) {
    const int w = std::min(width, work.right - work.left), h = std::min(height, work.bottom - work.top);
    const int left = std::clamp(x - w / 2, work.left, std::max(work.left, work.right - w)), top = std::clamp(y - h / 2, work.top, std::max(work.top, work.bottom - h));
    return {left, top, left + w, top + h};
}
// The colour a picture gives its surroundings: strong colours count for more
// than grey ones, and the result is dark enough for light icons on it.
inline std::uint32_t Tint(const std::vector<std::uint32_t>& pixels) {
    double red = 0, green = 0, blue = 0, weight = 0;
    for (const auto pixel : pixels) {
        const double r = (pixel >> 16) & 255, g = (pixel >> 8) & 255, b = pixel & 255;
        const double strong = std::max({r, g, b}) - std::min({r, g, b}), one = 12 + strong * strong / 32;
        red += r * one; green += g * one; blue += b * one; weight += one;
    }
    if (weight <= 0) return 0;
    red /= weight; green /= weight; blue /= weight;
    const double light = (red * 299 + green * 587 + blue * 114) / 1000, scale = light > 110 ? 110 / light : 1;
    const auto byte = [scale](double v) { return static_cast<std::uint32_t>(std::lround(std::clamp(v * scale, 0., 255.))); };
    return byte(red) << 16 | byte(green) << 8 | byte(blue);
}
inline int Distance(std::uint32_t a, std::uint32_t b) {
    int out = 0; for (const int shift : {0, 8, 16}) out = std::max(out, std::abs(static_cast<int>((a >> shift) & 255) - static_cast<int>((b >> shift) & 255)));
    return out;
}
// A step from one colour towards another.
inline std::uint32_t Towards(std::uint32_t from, std::uint32_t to, float amount) {
    std::uint32_t out = 0;
    for (const int shift : {0, 8, 16}) { const float a = static_cast<float>((from >> shift) & 255), b = static_cast<float>((to >> shift) & 255); out |= static_cast<std::uint32_t>(std::lround(a + (b - a) * amount)) << shift; }
    return out;
}
}
