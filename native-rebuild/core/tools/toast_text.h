#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace lume::tools {
// The visible words of a Windows notification, from its original XML in UTF-8.
std::vector<std::string> ToastLines(std::string_view xml);
}
