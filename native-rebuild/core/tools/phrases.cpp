#include "core/tools/phrases.h"
#include "core/tools/utf.h"
#include "core/tools/words.h"
#include "vendor/nlohmann/json.hpp"
#include <algorithm>
#include <cwchar>

namespace lume::tools {
bool ValidPhraseKey(std::wstring_view key) {
    if (key.size() < 2 || key.size() > 24) return false;
    if (std::any_of(key.begin(), key.end(), [](wchar_t c) { return c <= L' ' || c == 0xa0 || (c >= 0xd800 && c <= 0xdfff) || c == 0x7f; })) return false;
    return !std::all_of(key.begin(), key.end(), [](wchar_t c) { return Letter(c); });
}
std::string EncodePhrases(const std::vector<Phrase>& all) {
    auto list = nlohmann::json::array();
    for (const auto& phrase : all) list.push_back({{"key", utf::Narrow(phrase.key)}, {"text", utf::Narrow(phrase.text)}});
    return nlohmann::json{{"version", 1}, {"phrases", std::move(list)}}.dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
}
std::vector<Phrase> DecodePhrases(std::string_view bytes) {
    std::vector<Phrase> out; const auto json = nlohmann::json::parse(bytes.begin(), bytes.end(), nullptr, false);
    if (!json.is_object() || !json.contains("phrases") || !json["phrases"].is_array()) return out;
    for (const auto& row : json["phrases"]) {
        if (!row.is_object() || !row.contains("key") || !row["key"].is_string() || !row.contains("text") || !row["text"].is_string()) continue;
        Phrase phrase{utf::Wide(row["key"].get<std::string>()), utf::Wide(row["text"].get<std::string>())};
        if (!ValidPhraseKey(phrase.key) || phrase.text.empty() || phrase.text.size() > LongestPhrase) continue;
        if (std::any_of(out.begin(), out.end(), [&](const Phrase& p) { return p.key == phrase.key; })) continue;
        out.push_back(std::move(phrase)); if (out.size() == MostPhrases) break;
    }
    return out;
}
std::wstring FillPhrase(const std::wstring& text, int year, int month, int day, int hour, int minute) {
    wchar_t date[24]{}, time[12]{};
    std::swprintf(date, 24, L"%02d.%02d.%04d", day, month, year); std::swprintf(time, 12, L"%02d:%02d", hour, minute);
    std::wstring out = text;
    for (const auto& [mark, value] : {std::pair<const wchar_t*, const wchar_t*>{L"{дата}", date}, {L"{date}", date}, {L"{время}", time}, {L"{time}", time}})
        for (std::size_t at = 0; (at = out.find(mark, at)) != std::wstring::npos;) { out.replace(at, std::wcslen(mark), value); at += std::wcslen(value); }
    return out;
}
void PhraseMatcher::SetKeys(std::vector<std::wstring> keys) { keys_ = std::move(keys); held_.clear(); }
std::optional<std::size_t> PhraseMatcher::Feed(wchar_t c) {
    if (keys_.empty()) return {};
    held_ += c;
    while (!held_.empty() && std::none_of(keys_.begin(), keys_.end(), [&](const std::wstring& key) { return key.compare(0, held_.size(), held_) == 0; })) held_.erase(0, 1);
    for (std::size_t i = 0; i < keys_.size(); ++i) if (keys_[i] == held_) { held_.clear(); return i; }
    return {};
}
}
