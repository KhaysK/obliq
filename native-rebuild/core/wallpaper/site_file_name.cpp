#include "core/wallpaper/site_file_name.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

namespace lume::wallpaper {
namespace {
constexpr std::size_t kMaxTitle = 100;
wchar_t Lower(wchar_t ch) { return ch >= L'A' && ch <= L'Z' ? static_cast<wchar_t>(ch - L'A' + L'a') : ch; }
bool Digit(wchar_t ch) { return ch >= L'0' && ch <= L'9'; }
// 3840x2160
bool Resolution(const std::wstring& word) {
    const auto cross = word.find(L'x');
    if (cross == std::wstring::npos || cross < 3 || word.size() - cross < 4) return false;
    for (std::size_t i = 0; i < word.size(); ++i) if (i != cross && !Digit(word[i])) return false;
    return true;
}
}
std::wstring SiteFileName(const std::wstring& suggested) {
    static const wchar_t* const kinds[] = {L".mp4", L".webm", L".mov", L".m4v", L".mkv",
        L".jpg", L".jpeg", L".png", L".webp", L".gif", L".bmp", L".avif"};
    const auto dot = suggested.rfind(L'.');
    if (dot == std::wstring::npos) return {};
    auto extension = suggested.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(), Lower);
    if (std::none_of(std::begin(kinds), std::end(kinds), [&](const wchar_t* kind) { return extension == kind; })) return {};
    std::wstring title, word;
    const auto finish = [&] {
        std::wstring small = word;
        std::transform(small.begin(), small.end(), small.begin(), Lower);
        if (!word.empty() && !Resolution(small) && small != L"4k" && small != L"hd") {
            if (!title.empty()) title += L' ';
            title += word;
        }
        word.clear();
    };
    for (std::size_t i = 0; i < dot && title.size() + word.size() < kMaxTitle; ++i) {
        const auto ch = suggested[i];
        if (ch < 32 || std::wstring(L" -_.,+<>:\"/\\|?*%").find(ch) != std::wstring::npos) finish();
        else word += ch;
    }
    // A title cut in the middle of a character pair is not text.
    if (!word.empty() && word.back() >= 0xD800 && word.back() <= 0xDBFF) word.pop_back();
    finish();
    if (title.empty()) title = L"Wallpaper";
    if (title.front() >= L'a' && title.front() <= L'z') title.front() = static_cast<wchar_t>(title.front() - L'a' + L'A');
    return title + extension;
}
}
