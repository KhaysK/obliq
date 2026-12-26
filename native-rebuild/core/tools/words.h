#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// Lower case and without accents, for Latin and Cyrillic: enough to compare
// what somebody typed with the names of programs, windows and days.
wchar_t Fold(wchar_t);
std::wstring Fold(std::wstring_view);
bool Digit(wchar_t);
bool Letter(wchar_t);          // Of any alphabet.
std::vector<std::wstring> Words(std::wstring_view);
}
