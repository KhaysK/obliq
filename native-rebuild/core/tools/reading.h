#pragma once
#include <string>
#include <vector>

namespace lume::tools {
// Text recognised on a picture. Windows reads with one language at a time, and
// with the wrong one Russian comes out as a jumble of Latin letters and digits.
// Higher is more like real words.
double ReadingScore(const std::wstring&);
// The best of several readings of the same picture; the first wins a draw.
std::wstring BestReading(const std::vector<std::wstring>&);
}
