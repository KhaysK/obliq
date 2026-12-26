#include "platform/windows/tools/screenshot_store.h"
#include "platform/windows/tools/program_name.h"
#include <wincodec.h>
#include <winrt/base.h>
#include <algorithm>
#include <cstring>

namespace lume::platform::windows::tools {
namespace {
namespace fs = std::filesystem;
using winrt::com_ptr;
constexpr wchar_t Prefix[] = L"Снимок ";
// A DIB in memory is a BMP file without its first fourteen bytes.
std::vector<unsigned char> BmpFile(const std::vector<unsigned char>& dib) {
    if (dib.size() < sizeof(BITMAPINFOHEADER)) return {};
    BITMAPINFOHEADER head{}; std::memcpy(&head, dib.data(), sizeof(head));
    if (head.biSize < sizeof(head) || head.biSize > dib.size()) return {};
    std::size_t offset = head.biSize;
    if (head.biSize == sizeof(BITMAPINFOHEADER) && head.biCompression == BI_BITFIELDS) offset += 12;
    if (head.biBitCount <= 8) offset += static_cast<std::size_t>(head.biClrUsed ? head.biClrUsed : 1u << head.biBitCount) * 4;
    if (offset >= dib.size()) return {};
    BITMAPFILEHEADER file{}; file.bfType = 0x4d42;
    file.bfSize = static_cast<DWORD>(sizeof(file) + dib.size()); file.bfOffBits = static_cast<DWORD>(sizeof(file) + offset);
    std::vector<unsigned char> out(sizeof(file) + dib.size());
    std::memcpy(out.data(), &file, sizeof(file)); std::memcpy(out.data() + sizeof(file), dib.data(), dib.size());
    return out;
}
void KeepNewest(const fs::path& folder, std::size_t keep) {
    std::vector<std::pair<fs::file_time_type, fs::path>> shots; std::error_code error;
    for (const auto& entry : fs::directory_iterator(folder, error)) {
        const auto name = entry.path().filename().wstring();
        if (name.rfind(Prefix, 0) == 0 && entry.path().extension() == L".png") shots.emplace_back(entry.last_write_time(error), entry.path());
    }
    std::sort(shots.begin(), shots.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (std::size_t i = keep; i < shots.size(); ++i) fs::remove(shots[i].second, error);
}
void WriteFile(const std::wstring& path, IWICImagingFactory* factory, IWICBitmapSource* source, UINT width, UINT height) {
    com_ptr<IWICStream> stream; winrt::check_hresult(factory->CreateStream(stream.put()));
    winrt::check_hresult(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE));
    com_ptr<IWICBitmapEncoder> encoder; winrt::check_hresult(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, encoder.put()));
    winrt::check_hresult(encoder->Initialize(stream.get(), WICBitmapEncoderNoCache));
    com_ptr<IWICBitmapFrameEncode> frame; winrt::check_hresult(encoder->CreateNewFrame(frame.put(), nullptr));
    winrt::check_hresult(frame->Initialize(nullptr)); winrt::check_hresult(frame->SetSize(width, height));
    // Screens are opaque; a DIB leaves its fourth byte at zero, which would read as clear.
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR; winrt::check_hresult(frame->SetPixelFormat(&format));
    com_ptr<IWICFormatConverter> opaque; winrt::check_hresult(factory->CreateFormatConverter(opaque.put()));
    winrt::check_hresult(opaque->Initialize(source, GUID_WICPixelFormat24bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
    winrt::check_hresult(frame->WriteSource(opaque.get(), nullptr));
    winrt::check_hresult(frame->Commit()); winrt::check_hresult(encoder->Commit());
}
std::shared_ptr<const WidgetBitmap> Small(IWICImagingFactory* factory, IWICBitmapSource* source, UINT width, UINT height) {
    constexpr double Most = 288;
    const double scale = std::min(1., Most / std::max(width, height));
    const UINT w = std::max(1u, static_cast<UINT>(width * scale)), h = std::max(1u, static_cast<UINT>(height * scale));
    com_ptr<IWICBitmapScaler> scaler; winrt::check_hresult(factory->CreateBitmapScaler(scaler.put()));
    winrt::check_hresult(scaler->Initialize(source, w, h, WICBitmapInterpolationModeFant));
    com_ptr<IWICFormatConverter> pixels; winrt::check_hresult(factory->CreateFormatConverter(pixels.put()));
    winrt::check_hresult(pixels->Initialize(scaler.get(), GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
    auto out = std::make_shared<WidgetBitmap>(); out->width = w; out->height = h; out->pixels.resize(static_cast<std::size_t>(w) * h);
    winrt::check_hresult(pixels->CopyPixels(nullptr, w * 4, w * h * 4, reinterpret_cast<BYTE*>(out->pixels.data())));
    for (auto& pixel : out->pixels) pixel |= 0xff000000u;
    return out;
}
}
bool FromScreenshotProgram() {
    DWORD pid = 0; const HWND owner = GetClipboardOwner();
    if (!owner || !GetWindowThreadProcessId(owner, &pid) || pid == GetCurrentProcessId()) return false;
    const auto name = fs::path(ProcessPath(pid)).filename().wstring();
    for (const auto* known : {L"SnippingTool.exe", L"ScreenClippingHost.exe", L"ScreenSketch.exe", L"ShareX.exe", L"Lightshot.exe", L"Greenshot.exe",
        L"flameshot.exe", L"PicPick.exe"}) if (_wcsicmp(name.c_str(), known) == 0) return true;
    return false;
}
SavedShot SaveShot(const std::vector<unsigned char>& data, bool png, const fs::path& folder, std::size_t keep) {
    SavedShot out;
    const auto file = png ? data : BmpFile(data);
    if (file.empty() || file.size() > 0x7fffffff) return out;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    try {
        com_ptr<IWICImagingFactory> factory;
        winrt::check_hresult(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), factory.put_void()));
        com_ptr<IWICStream> stream; winrt::check_hresult(factory->CreateStream(stream.put()));
        winrt::check_hresult(stream->InitializeFromMemory(const_cast<BYTE*>(file.data()), static_cast<DWORD>(file.size())));
        com_ptr<IWICBitmapDecoder> decoder; winrt::check_hresult(factory->CreateDecoderFromStream(stream.get(), nullptr, WICDecodeMetadataCacheOnLoad, decoder.put()));
        com_ptr<IWICBitmapFrameDecode> frame; winrt::check_hresult(decoder->GetFrame(0, frame.put()));
        winrt::check_hresult(frame->GetSize(&out.width, &out.height));
        out.picture = Small(factory.get(), frame.get(), out.width, out.height);
        fs::create_directories(folder);
        SYSTEMTIME now{}; GetLocalTime(&now); wchar_t stamp[64]{};
        swprintf(stamp, 64, L"%04d-%02d-%02d %02d-%02d-%02d", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
        auto path = folder / (Prefix + std::wstring(stamp) + L".png");
        for (int i = 2; fs::exists(path) && i < 100; ++i) path = folder / (Prefix + std::wstring(stamp) + L" " + std::to_wstring(i) + L".png");
        WriteFile(path.wstring(), factory.get(), frame.get(), out.width, out.height);
        out.path = path.wstring();
        KeepNewest(folder, keep);
    } catch (...) { out.path.clear(); }
    if (SUCCEEDED(com)) CoUninitialize();
    return out;
}
}
