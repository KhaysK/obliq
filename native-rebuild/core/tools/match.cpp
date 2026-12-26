#include "core/tools/match.h"
#include "core/tools/words.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace lume::tools {
namespace {
std::optional<int> WordScore(const std::wstring& word, const std::wstring& low, const std::vector<bool>& starts) {
    const auto size = word.size();
    if (!size || size > low.size()) return {};
    std::optional<int> best;
    for (auto at = low.find(word); at != std::wstring::npos; at = low.find(word, at + 1)) {
        const int value = at == 0 && size == low.size() ? 1000 : at == 0 ? 800 : starts[at] ? 600 : 300 - static_cast<int>(std::min<std::size_t>(at, 40));
        best = std::max(best.value_or(0), value + static_cast<int>(size) * 4);
    }
    if (best) return best;
    // Initials: "vsc" finds Visual Studio Code.
    std::wstring initials;
    for (std::size_t i = 0; i < low.size(); ++i) if (starts[i] && (Letter(low[i]) || Digit(low[i]))) initials += low[i];
    if (size >= 2 && initials.compare(0, size, word) == 0) return 500 + static_cast<int>(size) * 4;
    if (size < 3) return {};
    // Letters in order from the start of a word, without big holes: a typo or a skipped letter.
    for (std::size_t from = 0; from < low.size(); ++from) {
        if (!starts[from] || low[from] != word[0]) continue;
        auto at = from; int gaps = 0; bool whole = true;
        for (std::size_t i = 1; i < size && whole; ++i) {
            const auto next = low.find(word[i], at + 1);
            if (next == std::wstring::npos) whole = false;
            else { gaps += static_cast<int>(next - at) - 1; at = next; }
        }
        if (whole && gaps <= static_cast<int>(size)) best = std::max(best.value_or(0), 200 - gaps * 15);
    }
    return best;
}
bool Address(const std::wstring& host) {
    const auto dot = host.rfind(L'.');
    if (dot == std::wstring::npos || dot == 0 || dot + 1 >= host.size()) return false;
    const auto zone = host.substr(dot + 1);
    for (const auto* known : {L"com", L"org", L"net", L"io", L"dev", L"ru", L"su", L"eu", L"de", L"uk", L"app", L"ai", L"gg", L"tv", L"me",
        L"co", L"gov", L"edu", L"xyz", L"рф", L"online", L"store", L"site", L"pl", L"fr", L"it", L"es", L"kz", L"by"}) if (zone == known) return true;
    return false;
}
}
std::optional<int> Score(std::wstring_view query, std::wstring_view name) {
    const auto low = Fold(name);
    std::vector<bool> starts(low.size());
    const auto upper = [&](std::size_t i) { return Letter(name[i]) && low[i] != name[i]; };
    for (std::size_t i = 0; i < low.size(); ++i)
        starts[i] = i == 0 || !(Letter(low[i - 1]) || Digit(low[i - 1])) || (upper(i) && !upper(i - 1)) || (Digit(low[i]) && !Digit(low[i - 1]));
    const auto words = Words(Fold(query));
    if (words.empty()) return {};
    int total = 0;
    for (const auto& word : words) {
        const auto one = WordScore(word, low, starts);
        if (!one) return {};
        total += *one;
    }
    return total - static_cast<int>(low.size()) / 4;
}
std::wstring OtherLayout(std::wstring_view text) {
    static constexpr std::wstring_view latin = L"qwertyuiop[]asdfghjkl;'zxcvbnm,.`", russian = L"йцукенгшщзхъфывапролджэячсмитьбюё";
    std::wstring out;
    for (const wchar_t original : text) {
        wchar_t c = original;
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + 32);
        else if (c >= 0x410 && c <= 0x42f) c = static_cast<wchar_t>(c + 32);
        if (const auto at = latin.find(c); at != std::wstring_view::npos) out += russian[at];
        else if (const auto back = russian.find(c); back != std::wstring_view::npos) out += latin[back];
        else out += original;
    }
    return out;
}
std::wstring Encoded(std::wstring_view text) {
    static constexpr wchar_t hex[] = L"0123456789ABCDEF";
    std::wstring out;
    const auto byte = [&](unsigned value) { out += L'%'; out += hex[(value >> 4) & 15]; out += hex[value & 15]; };
    for (std::size_t i = 0; i < text.size(); ++i) {
        auto code = static_cast<std::uint32_t>(text[i]);
        if (code >= 0xd800 && code < 0xdc00 && i + 1 < text.size() && (static_cast<std::uint32_t>(text[i + 1]) & 0xfc00) == 0xdc00)
            code = 0x10000 + ((code - 0xd800) << 10) + (static_cast<std::uint32_t>(text[++i]) - 0xdc00);
        if ((code < 0x80 && (Digit(static_cast<wchar_t>(code)) || (code >= 'a' && code <= 'z') || (code >= 'A' && code <= 'Z'))) ||
            code == '-' || code == '_' || code == '.' || code == '~') out += static_cast<wchar_t>(code);
        else if (code < 0x80) byte(code);
        else if (code < 0x800) { byte(0xc0 | code >> 6); byte(0x80 | (code & 63)); }
        else if (code < 0x10000) { byte(0xe0 | code >> 12); byte(0x80 | ((code >> 6) & 63)); byte(0x80 | (code & 63)); }
        else { byte(0xf0 | code >> 18); byte(0x80 | ((code >> 12) & 63)); byte(0x80 | ((code >> 6) & 63)); byte(0x80 | (code & 63)); }
    }
    return out;
}
std::optional<WebQuery> WebShortcut(std::wstring_view query, bool english) {
    const auto words = Words(query);
    if (words.size() < 2) return {};
    const auto key = Fold(words[0]);
    std::wstring rest;
    for (std::size_t i = 1; i < words.size(); ++i) rest += (rest.empty() ? L"" : L" ") + words[i];
    const auto is = [&](std::initializer_list<const wchar_t*> list) { return std::any_of(list.begin(), list.end(), [&](const wchar_t* x) { return key == x; }); };
    if (is({L"yt", L"ютуб", L"youtube"})) return WebQuery{L"YouTube", L"https://www.youtube.com/results?search_query=" + Encoded(rest)};
    if (is({L"gh", L"github", L"гитхаб"})) return WebQuery{L"GitHub", L"https://github.com/search?q=" + Encoded(rest)};
    if (is({L"wiki", L"вики", L"википедия"})) return english ? WebQuery{L"Wikipedia", L"https://en.wikipedia.org/w/index.php?search=" + Encoded(rest)} :
        WebQuery{L"Википедия", L"https://ru.wikipedia.org/w/index.php?search=" + Encoded(rest)};
    if (is({L"maps", L"карты", L"карта"})) return english ? WebQuery{L"Google Maps", L"https://www.google.com/maps/search/" + Encoded(rest)} :
        WebQuery{L"Яндекс Карты", L"https://yandex.ru/maps/?text=" + Encoded(rest)};
    return {};
}
std::optional<std::wstring> WebAddress(std::wstring_view query) {
    const auto words = Words(query);
    if (words.size() != 1) return {};
    const auto& text = words[0]; const auto low = Fold(text);
    if (low.rfind(L"https://", 0) == 0 || low.rfind(L"http://", 0) == 0) return text.size() > 10 ? std::optional<std::wstring>(text) : std::nullopt;
    return Address(low.substr(0, low.find(L'/'))) && low.find(L'@') == std::wstring::npos ? std::optional<std::wstring>(L"https://" + text) : std::nullopt;
}
WebQuery WebSearch(std::wstring_view query, Engine engine, bool english) {
    switch (engine) {
    case Engine::Google: return {L"Google", L"https://www.google.com/search?q=" + Encoded(query)};
    case Engine::DuckDuckGo: return {L"DuckDuckGo", L"https://duckduckgo.com/?q=" + Encoded(query)};
    case Engine::Bing: return {L"Bing", L"https://www.bing.com/search?q=" + Encoded(query)};
    default: return {english ? L"Yandex" : L"Яндекс", L"https://yandex.ru/search/?text=" + Encoded(query)};
    }
}
}
