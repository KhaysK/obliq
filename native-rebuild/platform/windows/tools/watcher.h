#pragma once
#include <windows.h>
#include <functional>
#include <thread>

namespace lume::platform::windows::tools {
// A thread that sleeps until something happens or it is told to go.
class Watcher {
public:
    Watcher() = default;
    ~Watcher() { Stop(); }
    Watcher(const Watcher&) = delete;
    Watcher& operator=(const Watcher&) = delete;
    // `run` returns as soon as the event is set.
    void Start(std::function<void(HANDLE stop)> run) {
        if (thread_.joinable()) return;
        stop_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (stop_) thread_ = std::thread([run = std::move(run), stop = stop_] { run(stop); });
    }
    void Stop() {
        if (thread_.joinable()) { SetEvent(stop_); thread_.join(); }
        if (stop_) CloseHandle(stop_);
        stop_ = nullptr;
    }
    bool Running() const { return thread_.joinable(); }
private:
    std::thread thread_; HANDLE stop_ = nullptr;
};
}
