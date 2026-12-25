#pragma once
#include <atomic>
#include <string>
#include <string_view>
#include <unordered_map>

// Texts are written in Russian in the source. Tr() returns the English one from
// english.inc while English is selected; a text without a pair stays as written.
namespace lume::localization {
inline std::atomic_bool english{false};
inline bool English() noexcept { return english.load(std::memory_order_relaxed); }
inline void SetEnglish(bool value) noexcept { english.store(value, std::memory_order_relaxed); }
namespace detail {
struct Entry { const wchar_t* russian; const wchar_t* english; const char* russian8; const char* english8; };
#define LUME_TEXT(ru, en) {L##ru, L##en, u8##ru, u8##en},
inline constexpr Entry Entries[] = {
#include "core/localization/english.inc"
};
#undef LUME_TEXT
}
inline const wchar_t* Tr(const wchar_t* text) {
    if (!text || !English()) return text;
    static const auto table = [] {
        std::unordered_map<std::wstring_view, const wchar_t*> result;
        for (const auto& entry : detail::Entries) result.emplace(entry.russian, entry.english);
        return result;
    }();
    const auto found = table.find(text);
    return found == table.end() ? text : found->second;
}
inline const char* Tr(const char* text) {
    if (!text || !English()) return text;
    static const auto table = [] {
        std::unordered_map<std::string_view, const char*> result;
        for (const auto& entry : detail::Entries) result.emplace(entry.russian8, entry.english8);
        return result;
    }();
    const auto found = table.find(text);
    return found == table.end() ? text : found->second;
}
}
namespace lume { using localization::Tr; }
