#include "core/tools/words.h"

namespace lume::tools {
wchar_t Fold(wchar_t c) {
    if (c >= L'A' && c <= L'Z') return static_cast<wchar_t>(c + 32);
    if (c < 0x80) return c;
    if (c >= 0x410 && c <= 0x42f) c = static_cast<wchar_t>(c + 32);       // А..Я
    else if (c >= 0x400 && c <= 0x40f) c = static_cast<wchar_t>(c + 80);  // Ё and its neighbours
    if (c == 0x451) return 0x435;                                         // ё -> е
    if (c >= 0x391 && c <= 0x3a9) return static_cast<wchar_t>(c + 32);    // Greek
    if (c >= 0xc0 && c <= 0xde && c != 0xd7) c = static_cast<wchar_t>(c + 32);
    if (c >= 0xe0 && c <= 0xe5) return L'a';
    if (c == 0xe7) return L'c';
    if (c >= 0xe8 && c <= 0xeb) return L'e';
    if (c >= 0xec && c <= 0xef) return L'i';
    if (c == 0xf1) return L'n';
    if ((c >= 0xf2 && c <= 0xf6) || c == 0xf8) return L'o';
    if (c >= 0xf9 && c <= 0xfc) return L'u';
    if (c == 0xfd || c == 0xff) return L'y';
    if (c == 0xdf) return L's';
    if (c >= 0x100 && c <= 0x17e) {
        switch (c) {
        case 0x104: case 0x105: return L'a';
        case 0x106: case 0x107: case 0x10c: case 0x10d: return L'c';
        case 0x118: case 0x119: case 0x11a: case 0x11b: return L'e';
        case 0x141: case 0x142: return L'l';
        case 0x143: case 0x144: case 0x147: case 0x148: return L'n';
        case 0x15a: case 0x15b: case 0x160: case 0x161: return L's';
        case 0x16e: case 0x16f: return L'u';
        case 0x179: case 0x17a: case 0x17b: case 0x17c: case 0x17d: case 0x17e: return L'z';
        default: break;
        }
    }
    return c;
}
std::wstring Fold(std::wstring_view text) {
    std::wstring out; out.reserve(text.size());
    for (const wchar_t c : text) out += Fold(c);
    return out;
}
bool Digit(wchar_t c) { return c >= L'0' && c <= L'9'; }
bool Letter(wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= 0xc0 && c != 0xd7 && c != 0xf7 && c < 0x2000) || c >= 0x3040;
}
std::vector<std::wstring> Words(std::wstring_view text) {
    std::vector<std::wstring> out; std::wstring word;
    for (const wchar_t c : text) {
        if (c == L' ' || c == L'\t' || c == L'\n' || c == L'\r' || c == 0xa0) {
            if (!word.empty()) { out.push_back(word); word.clear(); }
        } else word += c;
    }
    if (!word.empty()) out.push_back(word);
    return out;
}
}
