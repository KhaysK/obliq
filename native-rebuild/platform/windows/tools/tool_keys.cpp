#include "platform/windows/tools/tool_keys.h"
#include "platform/windows/diagnostics/runtime_log.h"
#include "core/tools/phrases.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>

namespace lume::platform::windows::tools {
namespace {
constexpr ULONG_PTR Ours = ToolKeys::Ours;
constexpr UINT TypeIt = WM_APP + 0x6e4;
bool Down(int key) { return GetAsyncKeyState(key) < 0; }
}
struct ToolKeys::Impl {
    HWND target = nullptr; UINT message = 0;
    std::atomic<bool> search{false}, switcher{false}, switching{false};
    std::atomic<ULONGLONG> screenshot{0};
    std::thread worker; std::atomic<DWORD> thread{0};
    lume::tools::KeyMachine machine;   // Hook thread only.
    std::mutex phraseMutex; std::vector<lume::tools::Phrase> newPhrases, known;   // known: hook thread only.
    std::atomic<bool> phrasesChanged{false}, phrases{false}; bool other = false;
    lume::tools::PhraseMatcher matcher; HWND typedIn = nullptr; DWORD phraseKey = 0; bool ownWindow = false;   // Hook thread only.
    inline static thread_local Impl* current = nullptr;

    void Tell(lume::tools::ToolKey key, WPARAM value = 0) const { PostMessageW(target, message, static_cast<WPARAM>(key), static_cast<LPARAM>(value)); }
    // What the key writes in the window in front, in the layout used there.
    // Asking must not disturb a dead key that waits for its letter.
    static std::wstring Written(const KBDLLHOOKSTRUCT& event, HWND front) {
        BYTE state[256]{}; const auto set = [&](int key) { if (Down(key)) state[key] = 0x80; };
        for (const int key : {VK_SHIFT, VK_LSHIFT, VK_RSHIFT, VK_CONTROL, VK_MENU}) set(key);
        if (GetKeyState(VK_CAPITAL) & 1) state[VK_CAPITAL] = 1;
        HKL layout = GetKeyboardLayout(GetWindowThreadProcessId(front, nullptr)); if (!layout) layout = GetKeyboardLayout(0);
        wchar_t text[8]{}; const int size = ToUnicodeEx(event.vkCode, event.scanCode, state, text, 8, 1u << 2, layout);
        return size > 0 ? std::wstring(text, static_cast<std::size_t>(size)) : std::wstring{};
    }
    // Here and not in the window of the program: that one may be busy for a moment,
    // and by then something else is already being typed.
    void TypePhrase(std::size_t index) const {
        if (index >= known.size()) return;
        SYSTEMTIME now{}; GetLocalTime(&now); const auto text = lume::tools::FillPhrase(known[index].text, now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute);
        std::vector<INPUT> input; const auto press = [&](WORD key, WORD scan, DWORD flags) {
            for (const DWORD up : {0ul, static_cast<unsigned long>(KEYEVENTF_KEYUP)}) { INPUT one{}; one.type = INPUT_KEYBOARD; one.ki.wVk = key; one.ki.wScan = scan; one.ki.dwFlags = flags | up; one.ki.dwExtraInfo = Ours; input.push_back(one); } };
        // The last letter never arrived, so there is one less to take back.
        for (std::size_t i = 1; i < known[index].key.size(); ++i) press(VK_BACK, 0, 0);
        for (const wchar_t c : text) {
            if (c == L'\r') continue;
            if (c != L'\n') { press(0, c, KEYEVENTF_UNICODE); continue; }
            // Shift+Enter: in a chat a plain Enter would send the first line.
            INPUT shift{}; shift.type = INPUT_KEYBOARD; shift.ki.wVk = VK_SHIFT; shift.ki.dwExtraInfo = Ours; input.push_back(shift); press(VK_RETURN, 0, 0); shift.ki.dwFlags = KEYEVENTF_KEYUP; input.push_back(shift);
        }
        for (std::size_t from = 0; from < input.size(); from += 200) SendInput(static_cast<UINT>(std::min<std::size_t>(200, input.size() - from)), input.data() + from, sizeof(INPUT));
    }
    bool PhraseEvent(const KBDLLHOOKSTRUCT& event, bool down) {
        if (phrasesChanged.exchange(false)) {
            { std::lock_guard lock(phraseMutex); known = newPhrases; }
            std::vector<std::wstring> keys; for (const auto& phrase : known) keys.push_back(phrase.key);
            matcher.SetKeys(std::move(keys));
        }
        if (!down) { if (phraseKey != event.vkCode || !phraseKey) return false; phraseKey = 0; return true; }
        if (phraseKey == event.vkCode) return true;     // Held down too long.
        if (!phrases || switching) return false;
        const HWND front = GetForegroundWindow(); if (front != typedIn) {
            // In our own settings a phrase is written down, not used.
            DWORD pid = 0; GetWindowThreadProcessId(front, &pid); ownWindow = pid == GetCurrentProcessId(); typedIn = front; matcher.Reset();
        }
        if (ownWindow) return false;
        const auto key = event.vkCode;
        if ((key >= VK_SHIFT && key <= VK_MENU) || (key >= VK_LSHIFT && key <= VK_RMENU) || key == VK_CAPITAL) return false;
        const bool ctrl = Down(VK_CONTROL), alt = Down(VK_MENU);
        if (ctrl != alt || Down(VK_LWIN) || Down(VK_RWIN)) { matcher.Reset(); return false; }
        if (key == VK_BACK) { matcher.Back(); return false; }
        // A click is not seen here; keys that move the caret are.
        if (key < VK_SPACE || (key >= VK_PRIOR && key <= VK_DELETE) || (key >= VK_F1 && key <= VK_F24)) { matcher.Reset(); return false; }
        for (const wchar_t c : Written(event, front)) if (const auto index = matcher.Feed(c)) { phraseKey = key; PostThreadMessageW(GetCurrentThreadId(), TypeIt, *index, 0); return true; }
        return false;
    }
    bool Event(const KBDLLHOOKSTRUCT& event, bool down) {
        using lume::tools::ToolKey;
        const bool win = Down(VK_LWIN) || Down(VK_RWIN);
        if (down && (event.vkCode == VK_SNAPSHOT || (event.vkCode == 'S' && win && Down(VK_SHIFT)))) screenshot = GetTickCount64();
        machine.Agree(event.vkCode, {win, Down(VK_MENU), Down(VK_SHIFT), Down(VK_CONTROL)});
        const bool altKey = event.vkCode == VK_MENU || event.vkCode == VK_LMENU || event.vkCode == VK_RMENU;
        if (switching && !altKey && !machine.AltDown() && !Down(VK_MENU)) { switching = false; Tell(ToolKey::SwitchDone); }  // Let go where we could not see it.
        const auto verdict = machine.Step(event.vkCode, down, {search, switcher, switching});
        if (verdict.key != ToolKey::None) {
            // Before the window gets to it, so that the next key already belongs to the switcher.
            if (verdict.key == ToolKey::Switch || verdict.key == ToolKey::SwitchBack) switching = true;
            if (verdict.key == ToolKey::SwitchDone) switching = false;
            Tell(verdict.key, event.vkCode);
        }
        if (verdict.mask) {
            INPUT keys[2]{};
            for (int i = 0; i < 2; ++i) { keys[i].type = INPUT_KEYBOARD; keys[i].ki.wVk = 0xe8; keys[i].ki.dwExtraInfo = Ours; keys[i].ki.dwFlags = i ? KEYEVENTF_KEYUP : 0; }
            SendInput(2, keys, sizeof(INPUT));
        }
        return verdict.swallow || PhraseEvent(event, down);
    }
    static LRESULT CALLBACK Hook(int code, WPARAM w, LPARAM l) {
        if (code == HC_ACTION && current) {
            const auto& event = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(l);
            if (event.dwExtraInfo != Ours && current->Event(event, w == WM_KEYDOWN || w == WM_SYSKEYDOWN)) return 1;
        }
        return CallNextHookEx(nullptr, code, w, l);
    }
    void Start() {
        if (worker.joinable()) return;
        const HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        machine = {}; matcher.Reset(); phraseKey = 0;
        worker = std::thread([this, ready] {
            MSG queue{}; PeekMessageW(&queue, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
            thread = GetCurrentThreadId(); current = this;
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
            auto hook = SetWindowsHookExW(WH_KEYBOARD_LL, Hook, GetModuleHandleW(nullptr), 0);
            if (!hook) diag::Log("tools", "keys-hook-failed code=" + std::to_string(GetLastError()));
            if (ready) SetEvent(ready);
            // Windows drops a hook without a word when one answer came too late, for example
            // while the computer was waking up, and Alt+Tab is then its own again. There is no
            // way to ask, so the hook is set anew from time to time.
            const auto again = SetTimer(nullptr, 0, 5000, nullptr); bool lost = false;
            while (GetMessageW(&queue, nullptr, 0, 0) > 0) {
                if (queue.hwnd) continue;
                if (queue.message == TypeIt) TypePhrase(queue.wParam);
                else if (queue.message == WM_TIMER && queue.wParam == again) {
                    if (switching && !Down(VK_MENU)) { switching = false; Tell(lume::tools::ToolKey::SwitchDone); }
                    bool held = false; for (int key = 1; key < 255 && !held; ++key) held = Down(key);
                    if (held || switching) continue;
                    machine = {}; phraseKey = 0;   // Nothing is down, whatever was missed.
                    const auto fresh = SetWindowsHookExW(WH_KEYBOARD_LL, Hook, GetModuleHandleW(nullptr), 0);
                    if (!fresh) continue;
                    if (hook && !UnhookWindowsHookEx(hook) && !lost) { lost = true; diag::Log("tools", "keys-hook-was-lost"); }
                    hook = fresh;
                }
            }
            if (again) KillTimer(nullptr, again);
            if (hook) UnhookWindowsHookEx(hook);
            current = nullptr;
        });
        if (ready) { WaitForSingleObject(ready, 2000); CloseHandle(ready); }
    }
    void Stop() {
        if (!worker.joinable()) return;
        PostThreadMessageW(thread, WM_QUIT, 0, 0);
        worker.join(); switching = false;
    }
};
ToolKeys::ToolKeys(HWND target, UINT message) : impl_(std::make_shared<Impl>()) { impl_->target = target; impl_->message = message; }
ToolKeys::~ToolKeys() { impl_->Stop(); }
void ToolKeys::Want(bool search, bool switcher, bool screenshots) {
    impl_->search = search; impl_->switcher = switcher;
    impl_->other = search || switcher || screenshots;
    if (impl_->other || impl_->phrases) impl_->Start(); else impl_->Stop();
}
void ToolKeys::Phrases(std::vector<lume::tools::Phrase> keys) {
    const bool any = !keys.empty();
    { std::lock_guard lock(impl_->phraseMutex); if (impl_->newPhrases == keys && impl_->phrases == any) return; impl_->newPhrases = std::move(keys); }
    impl_->phrasesChanged = true; impl_->phrases = any;
    if (impl_->other || any) impl_->Start(); else impl_->Stop();
}
void ToolKeys::Switching(bool value) { impl_->switching = value; }
bool ToolKeys::Running() const { return impl_->worker.joinable(); }
unsigned ToolKeys::SinceScreenshotKeys() const {
    const auto at = impl_->screenshot.load();
    return at ? static_cast<unsigned>(std::min<ULONGLONG>((GetTickCount64() - at) / 1000, 86400)) : 86400;
}
}
