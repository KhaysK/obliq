#pragma once
#include <optional>
#include <string>
#include <string_view>

namespace lume::tools {
// "2*(3+4)", "sqrt(2)", "15% of 80", "15% от 80". A bare number is not a sum.
std::optional<double> Calculate(std::wstring_view);
std::wstring NumberText(double);
}
