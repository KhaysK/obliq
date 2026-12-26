#include "platform/windows/tools/microphones.h"
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <wrl/client.h>
#include <algorithm>

namespace lume::platform::windows::tools {
namespace {
using Microsoft::WRL::ComPtr;
template <class Use> int Each(Use use) {
    ComPtr<IMMDeviceEnumerator> list; ComPtr<IMMDeviceCollection> devices; UINT count = 0; int seen = 0;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&list))) ||
        FAILED(list->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &devices)) || FAILED(devices->GetCount(&count))) return 0;
    for (UINT i = 0; i < count; ++i) {
        ComPtr<IMMDevice> device; ComPtr<IAudioEndpointVolume> volume; LPWSTR id = nullptr;
        if (FAILED(devices->Item(i, &device)) || FAILED(device->GetId(&id)) || !id) continue;
        const std::wstring name(id); CoTaskMemFree(id);
        if (FAILED(device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(volume.GetAddressOf())))) continue;
        ++seen; use(name, *volume.Get());
    }
    return seen;
}
}
std::optional<bool> MicrophonesMuted() {
    bool all = true;
    const int seen = Each([&](const std::wstring&, IAudioEndpointVolume& volume) { BOOL muted = FALSE; volume.GetMute(&muted); all = all && muted; });
    return seen ? std::optional<bool>(all) : std::nullopt;
}
std::vector<std::wstring> MuteMicrophones() {
    std::vector<std::wstring> out;
    Each([&](const std::wstring& id, IAudioEndpointVolume& volume) { BOOL muted = FALSE; if (SUCCEEDED(volume.GetMute(&muted)) && !muted && SUCCEEDED(volume.SetMute(TRUE, nullptr))) out.push_back(id); });
    return out;
}
void UnmuteMicrophones(const std::vector<std::wstring>& ids) {
    Each([&](const std::wstring& id, IAudioEndpointVolume& volume) { if (ids.empty() || std::find(ids.begin(), ids.end(), id) != ids.end()) volume.SetMute(FALSE, nullptr); });
}
}
