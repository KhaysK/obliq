#include "core/tools/calculator.h"
#include "core/tools/words.h"
#include <cmath>
#include <cstdio>
#include <string>

namespace lume::tools {
namespace {
// Recursive descent over a string without spaces; `failed` ends everything.
class Reader {
public:
    explicit Reader(std::wstring value) : text_(std::move(value)) {}
    std::optional<double> Whole() {
        const double value = Sum();
        return failed_ || at_ != text_.size() || !std::isfinite(value) ? std::nullopt : std::optional<double>(value);
    }
private:
    static constexpr int Deepest = 64;
    wchar_t Peek() const { return at_ < text_.size() ? text_[at_] : L'\0'; }
    bool Eat(wchar_t c) { if (Peek() != c) return false; ++at_; return true; }
    double Fail() { failed_ = true; return 0; }
    double Sum() {
        if (++depth_ > Deepest) return Fail();
        double value = Product();
        while (!failed_) {
            if (Eat(L'+')) value += Product();
            else if (Eat(L'-')) value -= Product();
            else break;
        }
        --depth_;
        return value;
    }
    double Product() {
        double value = Signed();
        while (!failed_) {
            if (Eat(L'*')) value *= Signed();
            else if (Eat(L'/')) value /= Signed();
            else if (Peek() == L'(') value *= Signed();
            else break;
        }
        return value;
    }
    double Signed() {
        bool minus = false;
        while (Peek() == L'-' || Peek() == L'+') minus ^= text_[at_++] == L'-';
        const double value = Power();
        return minus ? -value : value;
    }
    double Power() {
        double value = Atom();
        while (!failed_ && Eat(L'%')) value /= 100;
        if (!failed_ && Eat(L'^')) {
            if (++depth_ > Deepest) return Fail();
            value = std::pow(value, Signed());
            --depth_;
        }
        return value;
    }
    double Atom() {
        if (failed_) return 0;
        if (Eat(L'(')) { const double value = Sum(); return Eat(L')') ? value : Fail(); }
        const auto from = at_;
        while (Digit(Peek()) || Peek() == L'.') ++at_;
        if (at_ > from) {
            // Read by hand: the decimal sign of the system does not matter.
            double value = 0, step = 1; bool point = false;
            for (auto i = from; i < at_; ++i) {
                if (text_[i] == L'.') { if (point) return Fail(); point = true; }
                else if (point) value += (text_[i] - L'0') * (step /= 10);
                else value = value * 10 + (text_[i] - L'0');
            }
            return at_ - from == 1 && point ? Fail() : value;
        }
        while (Peek() >= L'a' && Peek() <= L'z') ++at_;
        const auto name = text_.substr(from, at_ - from);
        if (name == L"pi") return 3.14159265358979323846;
        if (name == L"e") return 2.71828182845904523536;
        if (name.empty() || !Eat(L'(')) return Fail();
        const double value = Sum();
        if (!Eat(L')')) return Fail();
        if (name == L"sqrt") return std::sqrt(value);
        if (name == L"sin") return std::sin(value);
        if (name == L"cos") return std::cos(value);
        if (name == L"tan") return std::tan(value);
        if (name == L"ln") return std::log(value);
        if (name == L"log") return std::log10(value);
        if (name == L"abs") return std::fabs(value);
        if (name == L"round") return std::round(value);
        return Fail();
    }
    std::wstring text_; std::size_t at_ = 0; int depth_ = 0; bool failed_ = false;
};
}
std::optional<double> Calculate(std::wstring_view source) {
    std::wstring text; bool digit = false, sign = false;
    const auto words = Words(Fold(source));
    for (const auto& word : words) {
        if (word == L"of" || word == L"от" || word == L"x" || word == L"х") { text += L'*'; sign = true; continue; }
        text += word;
    }
    while (!text.empty() && text.back() == L'=') text.pop_back();
    if (text.empty() || text.size() > 256) return {};
    for (auto& c : text) {
        if (c == L',') c = L'.';
        else if (c == 0xd7) c = L'*';
        else if (c == 0xf7 || c == L':') c = L'/';
        else if (c == 0x2212 || c == 0x2013) c = L'-';
        digit = digit || Digit(c);
        sign = sign || !(Digit(c) || c == L'.');
    }
    if ((!digit && text.find(L"pi") == std::wstring::npos) || !sign) return {};
    // "-5" is a number too.
    if (text.find_first_not_of(L"0123456789.", text[0] == L'-' ? 1 : 0) == std::wstring::npos) return {};
    return Reader(std::move(text)).Whole();
}
std::wstring NumberText(double value) {
    char text[64]{};
    if (value == std::trunc(value) && std::fabs(value) < 1e15) std::snprintf(text, sizeof(text), "%.0f", value);
    else std::snprintf(text, sizeof(text), "%.10f", value);
    std::string out = text;
    for (auto& c : out) if (c == ',') c = '.';
    if (out.find('.') != std::string::npos) {
        while (out.back() == '0') out.pop_back();
        if (out.back() == '.') out.pop_back();
    }
    // What rounds away to nothing has no sign either.
    if (out == "-0") out = "0";
    return std::wstring(out.begin(), out.end());
}
}
