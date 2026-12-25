#include "core/music/lyrics_search.h"
#include "vendor/nlohmann/json.hpp"
#include <algorithm>
#include <cmath>

namespace lume::music {
namespace {
using Text = std::u32string;

Text Decode(std::string_view value) {
    Text result;
    for (std::size_t i = 0; i < value.size();) {
        const auto c = static_cast<unsigned char>(value[i]);
        const int extra = c < 0x80 ? 0 : c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : -1;
        if (extra < 0 || i + static_cast<std::size_t>(extra) >= value.size()) { ++i; continue; }
        char32_t code = extra == 0 ? c : static_cast<char32_t>(c & (0x3F >> extra));
        for (int k = 1; k <= extra; ++k) code = (code << 6) | (static_cast<unsigned char>(value[i + static_cast<std::size_t>(k)]) & 0x3F);
        result.push_back(code);
        i += static_cast<std::size_t>(extra) + 1;
    }
    return result;
}
char32_t Lower(char32_t c) {
    if ((c >= U'A' && c <= U'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x410 && c <= 0x42F) || (c >= 0x391 && c <= 0x3A9)) return c + 0x20;
    if (c >= 0x400 && c <= 0x40F) c += 0x50;
    if (c == 0x451) return 0x435;                               // ё is often written as е
    if (c >= 0x100 && c <= 0x17F && c != 0x130 && c != 0x131) return ((c >= 0x139 && c <= 0x148) || c >= 0x179) ? (c & 1 ? c + 1 : c) : (c | 1);
    return c;
}
bool Letter(char32_t c) {
    return (c >= U'0' && c <= U'9') || (c >= U'a' && c <= U'z') || (c >= 0xDF && c != 0xF7 && !(c >= 0x2000 && c <= 0x206F) && !(c >= 0x3000 && c <= 0x303F));
}
// Letters and digits only, so that case, spaces and punctuation do not matter.
Text Plain(const Text& value) {
    Text result;
    for (const auto c : value) if (const auto low = Lower(c); Letter(low)) result.push_back(low);
    return result;
}
// The title without remarks such as "(Official Video)" or "- Remastered 2011".
Text Short(const Text& value) {
    auto end = value.size();
    for (std::size_t i = 1; i < value.size(); ++i) {
        const bool bracket = value[i] == U'(' || value[i] == U'[' || value[i] == U'{';
        const bool dash = value[i - 1] == U' ' && (value[i] == U'-' || value[i] == 0x2013 || value[i] == 0x2014) && i + 1 < value.size() && value[i + 1] == U' ';
        if (bracket || dash) { end = i; break; }
    }
    auto result = value.substr(0, end);
    while (!result.empty() && result.back() == U' ') result.pop_back();
    return result.empty() ? value : result;
}
std::vector<Text> Artists(const Text& value) {
    std::vector<Text> result;
    Text part;
    const auto finish = [&] { if (auto name = Plain(part); !name.empty()) result.push_back(std::move(name)); part.clear(); };
    for (std::size_t i = 0; i < value.size(); ++i) {
        const auto c = value[i];
        if (c == U'/' || c == U',' || c == U'&' || c == U';') { finish(); continue; }
        if (c == U' ') {
            bool joined = false;
            for (const auto* word : {U" feat", U" ft.", U" x "}) {
                const Text w(word);
                bool same = i + w.size() <= value.size();
                for (std::size_t k = 0; same && k < w.size(); ++k) same = Lower(value[i + k]) == w[k];
                if (!same) continue;
                finish(); i += w.size() - 1;
                while (i + 1 < value.size() && value[i + 1] != U' ' && w.back() != U' ') ++i;
                joined = true; break;
            }
            if (joined) continue;
        }
        part.push_back(c);
    }
    finish();
    return result;
}
std::string Encode(const Text& value) {
    static constexpr char Hex[] = "0123456789ABCDEF";
    std::string result;
    const auto byte = [&](unsigned value8) { result += '%'; result += Hex[(value8 >> 4) & 15]; result += Hex[value8 & 15]; };
    std::size_t used = 0;
    for (const auto c : value) {
        if (++used > 160) break;
        if ((c >= U'0' && c <= U'9') || (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || c == U'-' || c == U'_' || c == U'.') result += static_cast<char>(c);
        else if (c < 0x20) byte(0x20);
        else if (c < 0x80) byte(c);
        else if (c < 0x800) { byte(0xC0 | (c >> 6)); byte(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { byte(0xE0 | (c >> 12)); byte(0x80 | ((c >> 6) & 0x3F)); byte(0x80 | (c & 0x3F)); }
        else { byte(0xF0 | (c >> 18)); byte(0x80 | ((c >> 12) & 0x3F)); byte(0x80 | ((c >> 6) & 0x3F)); byte(0x80 | (c & 0x3F)); }
    }
    return result;
}
}  // namespace

std::vector<std::string> LyricsSearchUrls(std::string_view title, std::string_view artist) {
    const auto name = Short(Decode(title)), singer = Decode(artist);
    if (Plain(name).empty()) return {};
    const std::string base = "https://lrclib.net/api/search?";
    if (Plain(singer).empty()) return {base + "track_name=" + Encode(name)};
    return {base + "track_name=" + Encode(name) + "&artist_name=" + Encode(singer),
            base + "q=" + Encode(name) + "%20" + Encode(singer)};
}

std::vector<LyricLine> PickLyrics(std::string_view reply, std::string_view title, std::string_view artist, double duration) {
    const auto json = nlohmann::json::parse(reply, nullptr, false);
    if (!json.is_array()) return {};
    const auto full = Decode(title);
    const auto exact = Plain(full), brief = Plain(Short(full));
    const auto singers = Artists(Decode(artist));
    if (brief.empty()) return {};
    const std::string* best = nullptr;
    double bestScore = 0, bestLength = 0;
    for (const auto& item : json) {
        if (!item.is_object()) continue;
        const auto name = item.find("trackName"), who = item.find("artistName"), lyrics = item.find("syncedLyrics"), length = item.find("duration");
        if (name == item.end() || !name->is_string() || lyrics == item.end() || !lyrics->is_string() || lyrics->get_ref<const std::string&>().empty()) continue;
        const auto candidate = Decode(name->get_ref<const std::string&>());
        if (Plain(Short(candidate)) != brief) continue;
        double score = Plain(candidate) == exact ? 0 : 10;
        if (!singers.empty()) {
            const auto others = Artists(Decode(who != item.end() && who->is_string() ? who->get_ref<const std::string&>() : std::string{}));
            if (!std::any_of(singers.begin(), singers.end(), [&](const auto& s) { return std::find(others.begin(), others.end(), s) != others.end(); })) continue;
        }
        const double seconds = length != item.end() && length->is_number() ? length->get<double>() : 0;
        if (duration > 1 && seconds > 1) {
            const double gap = std::abs(seconds - duration);
            if (gap > 6) continue;
            score += gap;
        } else score += 5;
        if (!best || score < bestScore) { best = &lyrics->get_ref<const std::string&>(); bestScore = score; bestLength = seconds; }
    }
    if (!best) return {};
    auto result = ParseLrc(*best, bestLength > 1 ? bestLength : duration);
    return result.error.empty() && ValidateLyrics(result.lines) ? std::move(result.lines) : std::vector<LyricLine>{};
}
}
