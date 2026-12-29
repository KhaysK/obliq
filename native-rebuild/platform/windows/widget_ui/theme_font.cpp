#include "platform/windows/widget_ui/theme_font.h"
#include <windows.h>
#include <atomic>
#include <cwchar>
#include <filesystem>
#include <mutex>
#include <new>
#include <vector>
namespace lume::platform::windows::theme_font {
namespace {
struct Face { const wchar_t* family; const wchar_t* files[2]; };
constexpr Face kFaces[]{{L"Obliq Race", {L"race.ttf", nullptr}}, {L"Obliq Race Text", {L"race-text.ttf", L"race-text-bold.ttf"}}, {L"Obliq Material", {L"material.ttf", L"material-bold.ttf"}}, {L"Obliq Mono", {L"mono.ttf", L"mono-bold.ttf"}}};
std::filesystem::path Folder() {
    wchar_t module[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, module, 32768);
    return std::filesystem::path(std::wstring(module, length)).parent_path() / L"ui" / L"assets" / L"fonts" / L"themes";
}
const std::vector<std::wstring>& Files() {
    static const auto files = [] {
        std::vector<std::wstring> found; std::error_code error; const auto folder = Folder();
        for (const auto& face : kFaces) for (const auto file : face.files) if (file && std::filesystem::is_regular_file(folder / file, error)) found.push_back((folder / file).wstring());
        return found;
    }();
    return files;
}
const Face* Find(const wchar_t* family) {
    if (family) for (const auto& face : kFaces) if (!std::wcscmp(face.family, family)) return &face;
    return nullptr;
}
class Enumerator final : public IDWriteFontFileEnumerator {
public:
    explicit Enumerator(IDWriteFactory* factory) : factory_(factory) { factory_->AddRef(); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** result) override {
        if (!result) return E_POINTER;
        *result = nullptr;
        if (iid != __uuidof(IUnknown) && iid != __uuidof(IDWriteFontFileEnumerator)) return E_NOINTERFACE;
        *result = static_cast<IDWriteFontFileEnumerator*>(this); AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references_; }
    ULONG STDMETHODCALLTYPE Release() override { const ULONG count = --references_; if (!count) delete this; return count; }
    HRESULT STDMETHODCALLTYPE MoveNext(BOOL* has) override {
        if (!has) return E_POINTER;
        *has = FALSE;
        if (current_) { current_->Release(); current_ = nullptr; }
        while (index_ < Files().size())
            if (SUCCEEDED(factory_->CreateFontFileReference(Files()[index_++].c_str(), nullptr, &current_))) { *has = TRUE; break; }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile** file) override {
        if (!file) return E_POINTER;
        *file = current_;
        if (!current_) return E_FAIL;
        current_->AddRef(); return S_OK;
    }
private:
    ~Enumerator() { if (current_) current_->Release(); factory_->Release(); }
    std::atomic<ULONG> references_{1};
    IDWriteFactory* factory_;
    IDWriteFontFile* current_ = nullptr;
    std::size_t index_ = 0;
};
// Lives as long as the program.
class Loader final : public IDWriteFontCollectionLoader {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** result) override {
        if (!result) return E_POINTER;
        *result = nullptr;
        if (iid != __uuidof(IUnknown) && iid != __uuidof(IDWriteFontCollectionLoader)) return E_NOINTERFACE;
        *result = static_cast<IDWriteFontCollectionLoader*>(this); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(IDWriteFactory* factory, const void*, UINT32, IDWriteFontFileEnumerator** result) override {
        if (!result) return E_POINTER;
        *result = new (std::nothrow) Enumerator(factory); return *result ? S_OK : E_OUTOFMEMORY;
    }
};
}
bool Ready(const wchar_t* family) {
    const auto* face = Find(family);
    if (!face) return false;
    static const bool added = [] { for (const auto& file : Files()) AddFontResourceExW(file.c_str(), FR_PRIVATE, nullptr); return !Files().empty(); }();
    if (!added) return false;
    for (const auto& file : Files()) if (std::filesystem::path(file).filename() == face->files[0]) return true;
    return false;
}
IDWriteFontCollection* Collection(IDWriteFactory* factory, const wchar_t* family) {
    if (!factory || !Find(family)) return nullptr;
    // Every caller asks DirectWrite for its shared factory, so one collection serves them all.
    static std::mutex guard; static IDWriteFontCollection* ready = nullptr; static bool tried = false;
    const std::lock_guard lock(guard);
    if (!tried) {
        tried = true; static Loader loader; static const int key = 0;
        if (!Files().empty() && SUCCEEDED(factory->RegisterFontCollectionLoader(&loader)) &&
            FAILED(factory->CreateCustomFontCollection(&loader, &key, sizeof(key), &ready))) ready = nullptr;
    }
    return ready;
}
}  // namespace lume::platform::windows::theme_font
