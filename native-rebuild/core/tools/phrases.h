#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// Short things to type that turn into long ones: ";адрес" into the address.
struct Phrase {
    std::wstring key, text;
    bool operator==(const Phrase& o) const { return key == o.key && text == o.text; }
};
inline constexpr std::size_t MostPhrases = 100, LongestPhrase = 2000;
// From two letters, without spaces, and not letters alone: an ordinary word must not turn into something else.
bool ValidPhraseKey(std::wstring_view);
std::string EncodePhrases(const std::vector<Phrase>&);
std::vector<Phrase> DecodePhrases(std::string_view);
// {дата}, {время}, {date} and {time} become today's.
std::wstring FillPhrase(const std::wstring& text, int year, int month, int day, int hour, int minute);
// Follows what is typed. It holds no more than a beginning of one of the keys:
// as soon as the letters lead nowhere they are forgotten.
class PhraseMatcher {
public:
    void SetKeys(std::vector<std::wstring> keys);
    // The index of the key this letter completes.
    std::optional<std::size_t> Feed(wchar_t);
    void Back() { if (!held_.empty()) held_.pop_back(); }
    void Reset() { held_.clear(); }
    bool Empty() const { return keys_.empty(); }
    const std::wstring& Held() const { return held_; }
private:
    std::vector<std::wstring> keys_; std::wstring held_;
};
}
