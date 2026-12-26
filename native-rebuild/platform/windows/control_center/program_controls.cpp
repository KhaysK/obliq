#include "platform/windows/control_center/program_controls.h"
#include "platform/windows/tools/program_name.h"
#include <windows.h>
#include <audiopolicy.h>
#include <mmdeviceapi.h>
#include <winrt/base.h>
#include <algorithm>
#include <cmath>
#include <map>

namespace lume::platform::windows::control_center {
namespace {
using winrt::com_ptr;
struct Session { com_ptr<IAudioSessionControl2> control; com_ptr<ISimpleAudioVolume> volume; std::wstring program; };
std::vector<Session> Sessions() {
    std::vector<Session> out;
    com_ptr<IMMDeviceEnumerator> devices; com_ptr<IMMDevice> device; com_ptr<IAudioSessionManager2> manager; com_ptr<IAudioSessionEnumerator> list;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), devices.put_void())) ||
        FAILED(devices->GetDefaultAudioEndpoint(eRender, eMultimedia, device.put())) ||
        FAILED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, manager.put_void())) || FAILED(manager->GetSessionEnumerator(list.put()))) return out;
    int count = 0; if (FAILED(list->GetCount(&count))) return out;
    for (int i = 0; i < count && i < 256; ++i) {
        com_ptr<IAudioSessionControl> plain; if (FAILED(list->GetSession(i, plain.put()))) continue;
        Session session; session.control = plain.try_as<IAudioSessionControl2>(); session.volume = plain.try_as<ISimpleAudioVolume>();
        AudioSessionState state{};
        if (!session.control || !session.volume || FAILED(session.control->GetState(&state)) || state == AudioSessionStateExpired) continue;
        if (session.control->IsSystemSoundsSession() != S_OK) {
            DWORD pid = 0; if (FAILED(session.control->GetProcessId(&pid))) continue;
            session.program = tools::ProcessPath(pid); if (session.program.empty()) continue;
        }
        out.push_back(std::move(session));
    }
    return out;
}
// The names that belong to the slider in Windows' own power settings.
constexpr GUID Saver{0x961cc777, 0x2547, 0x4f9d, {0x81, 0x74, 0x7d, 0x86, 0x18, 0x1b, 0x8a, 0x7a}};
constexpr GUID Better{0x3af9b8d9, 0x7c97, 0x431d, {0xad, 0x78, 0x34, 0xa8, 0xbf, 0xea, 0x43, 0x9f}};
constexpr GUID Best{0xded574b5, 0x45a0, 0x4f42, {0x87, 0x37, 0x46, 0x34, 0x5c, 0x09, 0xc2, 0x38}};
template<class Function> Function Power(const char* name) {
    static const HMODULE module = LoadLibraryExW(L"powrprof.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return module ? reinterpret_cast<Function>(reinterpret_cast<void*>(GetProcAddress(module, name))) : nullptr;
}
}
std::vector<ProgramVolume> ProgramVolumes() {
    static std::map<std::wstring, std::wstring> names;   // Worker thread only; reading a name opens the file.
    std::vector<ProgramVolume> out;
    for (const auto& session : Sessions()) {
        AudioSessionState state{}; session.control->GetState(&state); const bool playing = state == AudioSessionStateActive;
        const auto same = std::find_if(out.begin(), out.end(), [&](const auto& row) { return _wcsicmp(row.program.c_str(), session.program.c_str()) == 0; });
        if (same != out.end()) { same->playing = same->playing || playing; continue; }
        float level = 1; BOOL muted = FALSE; session.volume->GetMasterVolume(&level); session.volume->GetMute(&muted);
        ProgramVolume row{session.program, {}, static_cast<int>(std::lround(level * 100)), muted != FALSE, playing};
        if (!row.program.empty()) {
            if (names.size() > 300) names.clear();
            auto name = names.find(row.program); if (name == names.end()) name = names.emplace(row.program, tools::ProgramName(row.program)).first;
            row.name = name->second;
        }
        out.push_back(std::move(row));
    }
    // By name, so that rows do not jump while something starts to play; Windows itself last.
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
        if (a.program.empty() != b.program.empty()) return b.program.empty();
        return CompareStringOrdinal(a.name.c_str(), -1, b.name.c_str(), -1, TRUE) == CSTR_LESS_THAN;
    });
    return out;
}
bool SetProgramVolume(const std::wstring& program, int percent) {
    bool any = false;
    for (const auto& session : Sessions()) if (_wcsicmp(session.program.c_str(), program.c_str()) == 0) {
        any = SUCCEEDED(session.volume->SetMasterVolume(static_cast<float>(std::clamp(percent, 0, 100)) / 100.f, nullptr)) || any;
        if (percent > 0) session.volume->SetMute(FALSE, nullptr);
    }
    return any;
}
bool SetProgramMute(const std::wstring& program, bool muted) {
    bool any = false;
    for (const auto& session : Sessions()) if (_wcsicmp(session.program.c_str(), program.c_str()) == 0) any = SUCCEEDED(session.volume->SetMute(muted, nullptr)) || any;
    return any;
}
PowerMode ReadPowerMode() {
    const auto read = Power<DWORD(WINAPI*)(GUID*)>("PowerGetEffectiveOverlayScheme"); GUID mode{};
    if (!read || read(&mode) != ERROR_SUCCESS || !Power<DWORD(WINAPI*)(GUID)>("PowerSetActiveOverlayScheme")) return PowerMode::None;
    return IsEqualGUID(mode, Saver) ? PowerMode::Saver : IsEqualGUID(mode, Best) || IsEqualGUID(mode, Better) ? PowerMode::Performance : PowerMode::Balanced;
}
bool SetPowerMode(PowerMode mode) {
    const auto write = Power<DWORD(WINAPI*)(GUID)>("PowerSetActiveOverlayScheme");
    return write && mode != PowerMode::None && write(mode == PowerMode::Saver ? Saver : mode == PowerMode::Performance ? Best : GUID{}) == ERROR_SUCCESS;
}
}
