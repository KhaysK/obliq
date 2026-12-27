#pragma once
#include <array>
#include <cstdint>

namespace lume::tools {
enum class ToolKey { None, Search, Switch, SwitchBack, SwitchDone, SwitchKey, Phrase };
struct KeyVerdict {
    bool swallow = false;
    // Slip in a key that means nothing, so that letting go of Win or Alt does
    // not count as having pressed it alone.
    bool mask = false;
    ToolKey key = ToolKey::None;
};
struct KeysWanted { bool search = false, switcher = false, switching = false; };
struct KeysHeld { bool win = false, alt = false, shift = false, ctrl = false; };
// What to do with one key event, without asking the system anything. The rule
// that matters: a release goes where its press went. If Windows saw only one
// of them, the key would stay down for every program.
class KeyMachine {
public:
    enum : unsigned { Tab = 0x09, Shift = 0x10, Ctrl = 0x11, Alt = 0x12, S = 0x53, LWin = 0x5b, RWin = 0x5c,
        LShift = 0xa0, RShift = 0xa1, LCtrl = 0xa2, RCtrl = 0xa3, LAlt = 0xa4, RAlt = 0xa5 };
    // Some releases never arrive: after Win+L they go to the lock screen, and
    // an elevated program keeps its keys to itself.
    void Agree(unsigned key, const KeysHeld& held) {
        if (Modifier(key)) return;
        win_ = win_ && held.win; alt_ = alt_ && held.alt; shift_ = shift_ && held.shift; ctrl_ = ctrl_ && held.ctrl;
    }
    KeyVerdict Step(unsigned key, bool down, const KeysWanted& wanted) {
        const auto at = key & 255; const bool was = down_[at]; down_[at] = down;
        auto out = Decide(key, down, was, wanted);
        if (!down) { out.swallow = eaten_[at]; eaten_[at] = false; }
        else if (!out.swallow) eaten_[at] = false;
        else if (!was) eaten_[at] = true;
        return out;
    }
    bool AltDown() const { return alt_; }
private:
    static bool Modifier(unsigned key) {
        return key == LWin || key == RWin || (key >= Shift && key <= Alt) || (key >= LShift && key <= RAlt);
    }
    KeyVerdict Decide(unsigned key, bool down, bool was, const KeysWanted& wanted) {
        KeyVerdict out;
        switch (key) {
        case LWin: case RWin:
            if (down) { if (!was) { win_ = true; kept_ = false; } }
            else { win_ = false; out.mask = kept_; kept_ = false; }
            return out;
        case Alt: case LAlt: case RAlt:
            if (!down) {
                if (wanted.switching) out.key = ToolKey::SwitchDone;
                out.mask = altKept_; altKept_ = false;
            }
            alt_ = down; return out;
        case Shift: case LShift: case RShift: shift_ = down; return out;
        case Ctrl: case LCtrl: case RCtrl: ctrl_ = down; return out;
        default: break;
        }
        // Ctrl+Alt is AltGr, and Ctrl+Alt+Tab belongs to Windows.
        if (key == Tab && alt_ && !win_ && !ctrl_ && (wanted.switcher || wanted.switching)) {
            altKept_ = true;
            return {true, false, down ? (shift_ ? ToolKey::SwitchBack : ToolKey::Switch) : ToolKey::None};
        }
        if (wanted.switching && alt_) { altKept_ = true; return {true, false, down ? ToolKey::SwitchKey : ToolKey::None}; }
        // Win+Shift+S is a screenshot and stays with Windows.
        if (key == S && win_ && !alt_ && !ctrl_ && !shift_ && wanted.search) {
            kept_ = true;
            return {true, false, down && !was ? ToolKey::Search : ToolKey::None};
        }
        return out;
    }
    bool win_ = false, alt_ = false, shift_ = false, ctrl_ = false, kept_ = false, altKept_ = false;
    std::array<bool, 256> down_{}, eaten_{};
};
}
