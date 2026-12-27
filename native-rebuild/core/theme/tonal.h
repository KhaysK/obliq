#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Colours of one hue at a chosen lightness, as Material design builds its
// schemes from a wallpaper: lightness is CIE L*, colourfulness is CIE LCh.
namespace lume::theme {
struct Lch { double light = 0, chroma = 0, hue = 0; };
namespace detail {
inline double Linear(double v) { return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); }
inline double Encoded(double v) { return v <= .0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - .055; }
inline double Forward(double t) { return t > 216. / 24389 ? std::cbrt(t) : (24389. / 27 * t + 16) / 116; }
inline double Back(double t) { return t * t * t > 216. / 24389 ? t * t * t : (116 * t - 16) * 27 / 24389; }
}
inline Lch ToLch(std::uint32_t rgb) {
    const double r = detail::Linear(((rgb >> 16) & 255) / 255.), g = detail::Linear(((rgb >> 8) & 255) / 255.), b = detail::Linear((rgb & 255) / 255.);
    const double x = detail::Forward((.4124564 * r + .3575761 * g + .1804375 * b) / .95047), y = detail::Forward(.2126729 * r + .7151522 * g + .0721750 * b),
                 z = detail::Forward((.0193339 * r + .1191920 * g + .9503041 * b) / 1.08883);
    const double p = 500 * (x - y), q = 200 * (y - z);
    double hue = std::atan2(q, p) * 180 / 3.14159265358979323846;
    if (hue < 0) hue += 360;
    return {116 * y - 16, std::hypot(p, q), hue};
}
// The colour nearest to the request that a screen can show: colourfulness gives way, lightness does not.
inline std::uint32_t FromLch(Lch want) {
    const double angle = want.hue * 3.14159265358979323846 / 180;
    for (double chroma = std::max(0., want.chroma);; chroma = std::max(0., chroma - 1)) {
        const double y = (want.light + 16) / 116, x = y + chroma * std::cos(angle) / 500, z = y - chroma * std::sin(angle) / 200;
        const double X = detail::Back(x) * .95047, Y = detail::Back(y), Z = detail::Back(z) * 1.08883;
        const double c[3]{3.2404542 * X - 1.5371385 * Y - .4985314 * Z, -.9692660 * X + 1.8760108 * Y + .0415560 * Z, .0556434 * X - .2040259 * Y + 1.0572252 * Z};
        const bool fits = std::all_of(c, c + 3, [](double v) { return v >= -.0005 && v <= 1.0005; });
        if (!fits && chroma > 0) continue;
        std::uint32_t rgb = 0;
        for (const double v : c) rgb = rgb << 8 | static_cast<std::uint32_t>(std::lround(detail::Encoded(std::clamp(v, 0., 1.)) * 255));
        return rgb;
    }
}
inline std::uint32_t Mix(std::uint32_t a, std::uint32_t b, double part) {
    std::uint32_t rgb = 0;
    for (const int shift : {16, 8, 0}) rgb |= static_cast<std::uint32_t>(std::lround(((a >> shift) & 255) * part + ((b >> shift) & 255) * (1 - part))) << shift;
    return rgb;
}
// The dark "tonal spot" scheme: one source colour, every role a tone of it.
struct Scheme {
    std::uint32_t background, low, container, high, highest, text, textVariant, outline, outlineVariant,
        primary, onPrimary, primaryContainer, secondaryContainer, onSecondaryContainer, tertiary, error;
};
inline Scheme DarkScheme(std::uint32_t source) {
    const auto from = ToLch(source);
    // A grey wallpaper gives a grey scheme.
    const double life = std::clamp(from.chroma / 12, 0., 1.);
    const auto tone = [&](double light, double chroma, double turn = 0) { return FromLch({light, chroma * life, from.hue + turn}); };
    return {tone(6, 4), tone(10, 5), tone(12, 5.5), tone(17, 6), tone(22, 6.5), tone(90, 4), tone(80, 8), tone(60, 8), tone(30, 8),
        tone(80, 36), tone(20, 30), tone(30, 32), tone(30, 16), tone(90, 14), tone(80, 24, 60), 0xffb4ab};
}
}  // namespace lume::theme
