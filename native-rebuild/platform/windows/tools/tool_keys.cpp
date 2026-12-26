#include "platform/windows/tools/tool_keys.h"
#include "platform/windows/diagnostics/runtime_log.h"
#include <algorithm>
#include <atomic>
#include <string>
#include <thread>

namespace lume::platform::windows::tools {
namespace {
constexpr ULONG_PTR Ours = 0x55595554;   // Marks keys we send ourselves.
bool Down(int key) { return GetAsyncKeyState(key) < 0; }
}
struct ToolKeys::Impl {
    HWND target = nullptr; UINT message = 0;
    std::atomic<bool> search{false}, switcher{false}, switching{false};
    std::atomic<ULONGLONG> screenshot{0};
    std::thread worker; std::atomic<DWORD> thread{0};
    lume::tools::KeyMachine machine;   // Hook thread only.
    inline static thread_local Impl* current = nullptr;

    void Tell(lume::tools::ToolKey key, WPARAM value = 0) const { PostMessageW(target, message, static_cast<WPARAM>(key), static_cast<LPARAM>(value)); }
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
        return verdict.swallow;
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
        machine = {};
        worker = std::thread([this, ready] {
            MSG queue{}; PeekMessageW(&queue, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
            thread = GetCurrentThreadId(); current = this;
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
            const auto hook = SetWindowsHookExW(WH_KEYBOARD_LL, Hook, GetModuleHandleW(nullptr), 0);
            if (!hook) diag::Log("tools", "keys-hook-failed code=" + std::to_string(GetLastError()));
            if (ready) SetEvent(ready);
            if (hook) { while (GetMessageW(&queue, nullptr, 0, 0) > 0) {} UnhookWindowsHookEx(hook); }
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
    if (search || switcher || screenshots) impl_->Start(); else impl_->Stop();
}
void ToolKeys::Switching(bool value) { impl_->switching = value; }
bool ToolKeys::Running() const { return impl_->worker.joinable(); }
unsigned ToolKeys::SinceScreenshotKeys() const {
    const auto at = impl_->screenshot.load();
    return at ? static_cast<unsigned>(std::min<ULONGLONG>((GetTickCount64() - at) / 1000, 86400)) : 86400;
}
}
