#pragma once
#include <filesystem>
#include <string>

namespace lume::platform::windows {
inline constexpr wchar_t UpdateApplyArgument[] = L"--apply-update";
// Inside the program's folder: what was unpacked, and the old files until the
// new program has started.
inline constexpr wchar_t UpdateWorkFolder[] = L".uyut-update";
// Runs in the freshly unpacked program: closes the installed one, swaps the
// files one by one and starts it again. On any failure everything goes back.
// Files the archive does not have, the person's data above all, are not touched.
int ApplyUpdate(const std::wstring& commandLine);
// On the next start. Only after a finished swap; not for the UI thread.
void CleanAfterUpdate(const std::filesystem::path& install);
// An update swaps files without the installer: Windows' list of programs would
// go on showing the version that was installed first.
void ShowInstalledVersion(const std::filesystem::path& install, const std::wstring& version);
}
