#include "platform/windows/tools/program_name.h"
#include <shobjidl.h>
#include <filesystem>
#include <vector>

namespace lume::platform::windows::tools {
namespace {
std::wstring Description(const std::wstring& path) {
    DWORD unused = 0; const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &unused);
    if (!size || size > 1024 * 1024) return {};
    std::vector<unsigned char> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())) return {};
    struct Language { WORD language, codepage; }* languages = nullptr; UINT bytes = 0;
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&languages), &bytes) || bytes < sizeof(Language)) return {};
    wchar_t query[64]{}; swprintf(query, 64, L"\\StringFileInfo\\%04x%04x\\FileDescription", languages->language, languages->codepage);
    wchar_t* text = nullptr; UINT length = 0;
    if (!VerQueryValueW(data.data(), query, reinterpret_cast<void**>(&text), &length) || !text || length < 2) return {};
    std::wstring out(text, wcsnlen(text, length));
    while (!out.empty() && out.back() == L' ') out.pop_back();
    return out.size() > 60 ? std::wstring{} : out;
}
std::wstring ShellName(const std::wstring& id) {
    // Known by its registration first: that is what its notifications say.
    for (const HKEY root : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
        wchar_t text[128]{}; DWORD bytes = sizeof(text);
        const auto key = L"Software\\Classes\\AppUserModelId\\" + id;
        if (RegGetValueW(root, key.c_str(), L"DisplayName", RRF_RT_REG_SZ, nullptr, text, &bytes) == ERROR_SUCCESS && text[0] &&
            text[0] != L'@' && wcsncmp(text, L"ms-resource:", 12) != 0) return text;
    }
    IShellItem* item = nullptr; std::wstring out;
    if (SUCCEEDED(SHCreateItemFromParsingName((L"shell:AppsFolder\\" + id).c_str(), nullptr, IID_PPV_ARGS(&item)))) {
        wchar_t* text = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_NORMALDISPLAY, &text)) && text) { out = text; CoTaskMemFree(text); }
        item->Release();
    }
    return out;
}
}
std::wstring ProcessPath(DWORD pid) {
    const HANDLE process = pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : nullptr;
    if (!process) return {};
    std::wstring path(32768, L'\0'); DWORD size = static_cast<DWORD>(path.size());
    if (!QueryFullProcessImageNameW(process, 0, path.data(), &size)) size = 0;
    CloseHandle(process); path.resize(size); return path;
}
std::wstring ProgramName(const std::wstring& value) {
    if (value.size() > 2 && value[1] == L':') {
        const auto name = Description(value);
        return name.empty() ? std::filesystem::path(value).stem().wstring() : name;
    }
    return ShellName(value);
}
}
