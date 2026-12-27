#pragma once
#include <cstdint>
#include <string>
#include <string_view>

// UTF-8 and wide strings without asking the system, so that the logic can be
// tested anywhere. Damaged input gives an empty string.
namespace lume::tools::utf {
inline std::string Narrow(std::wstring_view in) {
    std::string out;
    for (std::size_t i = 0; i < in.size(); ++i) {
        std::uint32_t c = static_cast<std::uint32_t>(in[i]);
        if constexpr (sizeof(wchar_t) == 2) if (c >= 0xd800 && c <= 0xdbff) {
            const std::uint32_t low = i + 1 < in.size() ? static_cast<std::uint32_t>(in[i + 1]) : 0;
            if (low < 0xdc00 || low > 0xdfff) return {};
            c = 0x10000 + ((c - 0xd800) << 10) + (low - 0xdc00); ++i;
        }
        if ((c >= 0xd800 && c <= 0xdfff) || c > 0x10ffff) return {};
        if (c < 0x80) out += static_cast<char>(c);
        else if (c < 0x800) { out += static_cast<char>(0xc0 | (c >> 6)); out += static_cast<char>(0x80 | (c & 63)); }
        else if (c < 0x10000) { out += static_cast<char>(0xe0 | (c >> 12)); out += static_cast<char>(0x80 | ((c >> 6) & 63)); out += static_cast<char>(0x80 | (c & 63)); }
        else { out += static_cast<char>(0xf0 | (c >> 18)); out += static_cast<char>(0x80 | ((c >> 12) & 63)); out += static_cast<char>(0x80 | ((c >> 6) & 63)); out += static_cast<char>(0x80 | (c & 63)); }
    }
    return out;
}
inline std::wstring Wide(std::string_view in) {
    std::wstring out;
    for (std::size_t i = 0; i < in.size();) {
        const auto byte = static_cast<unsigned char>(in[i++]);
        const int more = byte < 0x80 ? 0 : (byte >> 5) == 6 ? 1 : (byte >> 4) == 14 ? 2 : (byte >> 3) == 30 ? 3 : -1;
        if (more < 0 || i + static_cast<std::size_t>(more) > in.size()) return {};
        std::uint32_t c = more == 0 ? byte : more == 1 ? byte & 31u : more == 2 ? byte & 15u : byte & 7u;
        for (int k = 0; k < more; ++k) { const auto next = static_cast<unsigned char>(in[i++]); if ((next >> 6) != 2) return {}; c = (c << 6) | (next & 63u); }
        if (sizeof(wchar_t) == 2 && c >= 0x10000) { c -= 0x10000; out += static_cast<wchar_t>(0xd800 + (c >> 10)); out += static_cast<wchar_t>(0xdc00 + (c & 0x3ff)); }
        else out += static_cast<wchar_t>(c);
    }
    return out;
}
}
