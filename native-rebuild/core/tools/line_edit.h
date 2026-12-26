#pragma once
#include "core/tools/words.h"
#include <algorithm>
#include <string>
#include <string_view>

namespace lume::tools {
// One line of text with a caret and a selection: what a search box needs,
// without a system control that would not fit into a glass window.
class LineEdit {
public:
    static constexpr std::size_t Longest = 256;
    const std::wstring& Text() const { return text_; }
    std::size_t Caret() const { return caret_; }
    std::size_t From() const { return std::min(caret_, anchor_); }
    std::size_t To() const { return std::max(caret_, anchor_); }
    bool Selected() const { return caret_ != anchor_; }
    std::wstring Selection() const { return text_.substr(From(), To() - From()); }
    void Set(std::wstring value) { text_ = value.substr(0, Longest); caret_ = anchor_ = text_.size(); }
    void SelectAll() { anchor_ = 0; caret_ = text_.size(); }
    bool Insert(std::wstring_view value) {
        std::wstring clean;
        for (const wchar_t c : value) if (c >= L' ' && c != 0x7f) clean += c; else if (c == L'\n' || c == L'\t') clean += L' ';
        Remove();
        clean.resize(std::min(clean.size(), Longest - text_.size()));
        text_.insert(caret_, clean); caret_ += clean.size(); anchor_ = caret_;
        return !clean.empty();
    }
    bool Remove() {
        if (!Selected()) return false;
        const auto from = From(); text_.erase(from, To() - from); caret_ = anchor_ = from; return true;
    }
    void Back(bool word) { if (!Remove()) { Move(-1, true, word); Remove(); } }
    void Forward(bool word) { if (!Remove()) { Move(1, true, word); Remove(); } }
    void Home(bool select) { caret_ = 0; if (!select) anchor_ = 0; }
    void End(bool select) { caret_ = text_.size(); if (!select) anchor_ = caret_; }
    void Place(std::size_t at, bool select) { caret_ = std::min(at, text_.size()); if (Split(caret_)) --caret_; if (!select) anchor_ = caret_; }
    void Move(int step, bool select, bool word) {
        // Without Shift a selection collapses to its end instead of moving on.
        if (Selected() && !select) { caret_ = anchor_ = step < 0 ? From() : To(); return; }
        do caret_ = Next(caret_, step); while (word && caret_ > 0 && caret_ < text_.size() && !Boundary(caret_));
        if (!select) anchor_ = caret_;
    }
private:
    bool Split(std::size_t at) const {
        return at > 0 && at < text_.size() && (text_[at] & 0xfc00) == 0xdc00 && (text_[at - 1] & 0xfc00) == 0xd800;
    }
    std::size_t Next(std::size_t at, int step) const {
        if (step < 0) { if (at) --at; if (Split(at)) --at; }
        else { if (at < text_.size()) ++at; if (Split(at)) ++at; }
        return at;
    }
    bool Boundary(std::size_t at) const { return text_[at - 1] == L' ' && text_[at] != L' '; }
    std::wstring text_; std::size_t caret_ = 0, anchor_ = 0;
};
}
