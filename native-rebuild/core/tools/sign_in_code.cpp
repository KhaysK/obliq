#include "core/tools/sign_in_code.h"
#include "core/tools/words.h"
#include <algorithm>
#include <cstdlib>
#include <vector>

namespace lume::tools {
namespace {
constexpr const wchar_t* Hints[]{L"code", L"otp", L"one-time", L"one time", L"passcode", L"verification", L"verify", L"login",
    L"log in", L"sign in", L"sign-in", L"2fa", L"код", L"парол", L"подтвержд", L"вход", L"kod", L"haslo", L"weryfik", L"logowani",
    L"codigo", L"codice", L"bestatigung"};
bool Alphanumeric(wchar_t c) { return Digit(c) || (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z'); }
bool Plausible(const std::wstring& word) {
    const auto digits = static_cast<std::size_t>(std::count_if(word.begin(), word.end(), Digit));
    if (digits == word.size()) {
        const bool year = word.size() == 4 && (word.rfind(L"19", 0) == 0 || word.rfind(L"20", 0) == 0);
        return word.size() >= 4 && word.size() <= 8 && !year;
    }
    // Mixed codes: upper case only, with at least one digit.
    return word.size() >= 6 && word.size() <= 8 && digits > 0 &&
        std::none_of(word.begin(), word.end(), [](wchar_t c) { return c >= L'a' && c <= L'z'; });
}
}
std::wstring SignInCode(std::wstring_view text) {
    const auto low = Fold(text);
    auto hint = std::wstring::npos;
    for (const auto* word : Hints) hint = std::min(hint, low.find(word));
    if (hint == std::wstring::npos) return {};
    struct Word { std::size_t at; std::wstring text; bool other; };
    std::vector<Word> words;
    const auto one = [&](std::size_t at, const wchar_t* set) {
        return at < text.size() && std::wstring_view(set).find(text[at]) != std::wstring_view::npos;
    };
    for (std::size_t i = 0; i < text.size();) {
        if (!Alphanumeric(text[i])) { ++i; continue; }
        const auto from = i;
        while (i < text.size() && Alphanumeric(text[i])) ++i;
        // Part of a price, a time, a number of an order or an address.
        bool other = (from > 0 && one(from - 1, L"$€£₽#.,:/+@")) || one(i, L":/%@₽$€") ||
            (one(i, L".,") && i + 1 < text.size() && Digit(text[i + 1]));
        if (other && from > 0 && text[from - 1] == L':' && (from < 2 || !Digit(text[from - 2])) && !one(i, L":/%@")) other = false;  // "код:482913"
        words.push_back({from, std::wstring(text.substr(from, i - from)), other});
    }
    std::vector<std::pair<std::size_t, std::wstring>> found;
    const auto three = [](const std::wstring& word) { return word.size() == 3 && std::all_of(word.begin(), word.end(), Digit); };
    // "482 913" and "482-913" are one code.
    for (std::size_t i = 0; i + 1 < words.size(); ++i)
        if (three(words[i].text) && three(words[i + 1].text) && words[i + 1].at == words[i].at + 4 && !words[i].other && !words[i + 1].other)
            found.emplace_back(words[i].at, words[i].text + words[i + 1].text);
    for (const auto& word : words) if (!word.other && Plausible(word.text)) found.emplace_back(word.at, word.text);
    if (found.empty()) return {};
    const auto rank = [&](const auto& value) {
        return std::pair(value.second.size() != 6, std::llabs(static_cast<long long>(value.first) - static_cast<long long>(hint)));
    };
    return std::min_element(found.begin(), found.end(), [&](const auto& a, const auto& b) { return rank(a) < rank(b); })->second;
}
}
