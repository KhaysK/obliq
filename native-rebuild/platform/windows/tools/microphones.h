#pragma once
#include <windows.h>
#include <optional>
#include <string>
#include <vector>

namespace lume::platform::windows::tools {
// Every microphone of the computer at once, so that no program hears anything.
// Nothing when there is no microphone. UI thread.
std::optional<bool> MicrophonesMuted();
// The ids of those that changed, to give back exactly these later.
std::vector<std::wstring> MuteMicrophones();
void UnmuteMicrophones(const std::vector<std::wstring>& ids);   // Empty means all.
}
