#pragma once
#include <string>
#include <string_view>

namespace lume::tools {
// The one-time code in a notification ("482913", "7KQ2XM"), or nothing. Prices,
// times, order numbers and addresses are not codes. The text stays here.
std::wstring SignInCode(std::wstring_view text);
}
