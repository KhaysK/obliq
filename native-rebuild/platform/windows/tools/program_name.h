#pragma once
#include <windows.h>
#include <string>

namespace lume::platform::windows::tools {
std::wstring ProcessPath(DWORD pid);
// What people call it: the description inside the file, or its name. For an
// app from the Store, its name in the Start menu. File reads; keep the result.
std::wstring ProgramName(const std::wstring& pathOrAppId);
}
