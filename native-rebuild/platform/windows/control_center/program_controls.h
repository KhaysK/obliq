#pragma once
#include <string>
#include <vector>

namespace lume::platform::windows::control_center {
// The volume of each program that has sound open on the current output, and the
// power mode of Windows. All functions block and belong on the panel's worker.
struct ProgramVolume {
    std::wstring program;       // Its path; empty for the sounds of Windows itself.
    std::wstring name;
    int volume = 100;           // 0-100, under the volume of the output.
    bool muted = false, playing = false;
};
std::vector<ProgramVolume> ProgramVolumes();
bool SetProgramVolume(const std::wstring& program, int percent);
bool SetProgramMute(const std::wstring& program, bool muted);

enum class PowerMode { None, Saver, Balanced, Performance };   // None: this power plan has no modes.
PowerMode ReadPowerMode();
bool SetPowerMode(PowerMode);
}
