#include "core/tools/reading.h"
#include "core/tools/words.h"
#include <algorithm>
#include <cwctype>

namespace lume::tools {
namespace {
enum class Script { None, Latin, Cyrillic };
Script Of(wchar_t c) { return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= 0xc0 && c <= 0x24f) ? Script::Latin : c >= 0x400 && c <= 0x4ff ? Script::Cyrillic : Script::None; }
bool Upper(wchar_t c) { return Letter(c) && Fold(c) != c && c != L'\x451' && c != L'\x439'; }
bool Vowel(wchar_t c) { return std::wstring_view(L"aeiouyаеиоуыэюя").find(Fold(c)) != std::wstring_view::npos; }
}
double ReadingScore(const std::wstring& text) {
    double good = 0, all = 0; std::size_t from = 0;
    const auto word = [&](std::wstring_view w) {
        const auto letters = std::count_if(w.begin(), w.end(), [](wchar_t c) { return Of(c) != Script::None; });
        if (!letters) return;
        const double size = static_cast<double>(w.size()); all += size;
        bool latin = false, cyrillic = false, digit = false, mixed = false; int vowels = 0;
        for (std::size_t i = 0; i < w.size(); ++i) {
            const auto s = Of(w[i]); latin |= s == Script::Latin; cyrillic |= s == Script::Cyrillic; digit |= Digit(w[i]); vowels += Vowel(w[i]);
            // A capital after a small letter: "nPhBeT".
            if (i && Upper(w[i]) && Of(w[i - 1]) != Script::None && !Upper(w[i - 1])) mixed = true;
        }
        double value = 1;
        if (latin && cyrillic) value -= .8;
        if (digit) value -= .4;
        if (mixed) value -= .5;
        if (letters >= 4 && !vowels) value -= .6;
        good += size * std::max(0., value);
    };
    for (std::size_t i = 0; i <= text.size(); ++i) if (i == text.size() || !(Of(text[i]) != Script::None || Digit(text[i]))) { if (i > from) word(std::wstring_view(text).substr(from, i - from)); from = i + 1; }
    return all > 0 ? good / all : text.empty() ? 0 : .5;
}
std::wstring BestReading(const std::vector<std::wstring>& all) {
    const std::wstring* best = nullptr; double most = -1;
    for (const auto& text : all) { if (text.empty()) continue; const double score = ReadingScore(text); if (score > most + .02) { most = score; best = &text; } }
    return best ? *best : std::wstring{};
}
}
