#pragma once
#include <dwrite.h>
#include <string>
// The faces of the whole themes lie in ui/assets/fonts/themes and are never installed in Windows.
namespace lume::platform::windows::theme_font {
// True when the program has this face; GDI knows it from then on.
bool Ready(const wchar_t* family);
// The collection to create a text format in: ours for one of these faces, null (that of Windows) for any other.
IDWriteFontCollection* Collection(IDWriteFactory*, const wchar_t* family);
}
