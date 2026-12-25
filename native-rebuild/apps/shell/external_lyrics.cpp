#include "apps/shell/external_lyrics.h"
#include "core/music/lyrics_search.h"
#include "platform/windows/weather/weather_http.h"
#include "platform/windows/text_util.h"
#include <windows.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>

namespace lume::shell {

std::wstring LyricLineAt(const std::vector<music::LyricLine>& lines, double position) {
    const music::LyricLine* current = nullptr;
    for (const auto& line : lines) { if (line.startTime > position + .15) break; current = &line; }
    if (!current) return {};
    const auto end = current->endTime > current->startTime ? current->endTime : current->startTime + 8;
    if (position > end + 3) return {};
    return text::Wide(current->fullText);
}

dynamic_island::LyricCues LyricCuesOf(const std::vector<music::LyricLine>& lines) {
    if (lines.empty()) return nullptr;
    auto cues = std::make_shared<std::vector<dynamic_island::LyricCue>>();
    cues->reserve(lines.size());
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];
        const double next = i + 1 < lines.size() ? lines[i + 1].startTime : line.startTime + 8;
        cues->push_back({line.startTime, line.endTime > line.startTime ? line.endTime : next, text::Wide(line.fullText)});
    }
    return cues;
}

namespace {
struct Request { std::string key; std::wstring title, artist; double duration = 0; std::uint64_t generation = 0; };
}  // namespace

struct ExternalLyrics::Impl {
    std::mutex mutex;
    std::condition_variable wake;
    std::atomic<bool> stop{false};
    bool done = false;
    std::optional<Request> pending;
    std::atomic<std::uint64_t> generation{0};
    // Results by track, oldest first out. A network failure retries after a minute.
    struct Entry { dynamic_island::LyricCues cues; bool failed = false; ULONGLONG at = 0; };
    std::map<std::string, Entry> cache;
    std::deque<std::string> order;

    // UI-thread state: the current track. Position always belongs to the player.
    std::string key;
    bool requested = false;

    // Stops the request in progress when the track changes.
    std::shared_ptr<weather::Cancellation> active;
    void CancelActive() {
        std::lock_guard lock(mutex);
        if (active) active->Cancel();
    }

    std::vector<music::LyricLine> Find(const Request& request) {
        const auto cancel = std::make_shared<weather::Cancellation>();
        {
            std::lock_guard lock(mutex);
            if (stop || generation.load() != request.generation) return {};
            active = cancel;
        }
        const auto title = text::Utf8(request.title), artist = text::Utf8(request.artist);
        const platform::windows::WeatherHttp http;
        bool answered = false;
        for (const auto& url : music::LyricsSearchUrls(title, artist)) {
            weather::HttpRequest query;
            query.url = url;
            query.timeoutMs = 20000;
            const auto reply = http.Get(query, *cancel);
            if (cancel->Cancelled()) return {};
            if (reply.status != 200) continue;
            answered = true;
            if (auto lines = music::PickLyrics(reply.body, title, artist, request.duration); !lines.empty()) return lines;
        }
        if (!answered) throw std::runtime_error("lyrics unavailable");
        return {};
    }
    void Run() {
        for (;;) {
            Request request;
            {
                std::unique_lock lock(mutex);
                wake.wait(lock, [this] { return stop || pending; });
                if (stop) return;
                request = std::move(*pending);
                pending.reset();
            }
            Entry entry;
            try { entry.cues = LyricCuesOf(Find(request)); }
            catch (...) { entry.failed = true; }
            // A lookup cut short by a newer track is not a result.
            if (generation.load() != request.generation) { std::lock_guard lock(mutex); if (stop) return; continue; }
            entry.at = GetTickCount64();
            std::lock_guard lock(mutex);
            if (stop) return;
            if (!cache.count(request.key)) {
                order.push_back(request.key);
                while (order.size() > 32) { cache.erase(order.front()); order.pop_front(); }
            }
            cache[request.key] = std::move(entry);
        }
    }
};

ExternalLyrics::ExternalLyrics() : impl_(std::make_shared<Impl>()) {
    worker_ = std::thread([state = impl_] {
        state->Run();
        std::lock_guard lock(state->mutex);
        state->done = true;
        state->wake.notify_all();
    });
}
ExternalLyrics::~ExternalLyrics() {
    std::unique_lock lock(impl_->mutex);
    impl_->stop = true;
    ++impl_->generation;
    if (impl_->active) impl_->active->Cancel();
    impl_->wake.notify_all();
    // A lookup blocked on the network must not stall exit; the worker owns its state.
    const bool finished = impl_->wake.wait_for(lock, std::chrono::milliseconds(1500), [this] { return impl_->done; });
    lock.unlock();
    if (finished) worker_.join();
    else worker_.detach();
}

void ExternalLyrics::Clear() {
    auto& s = *impl_;
    if (!s.key.empty()) { ++s.generation; s.CancelActive(); }
    s.key.clear();
    s.requested = false;
    std::lock_guard lock(s.mutex);
    s.pending.reset();
}

void ExternalLyrics::Apply(dynamic_island::Media& media) {
    auto& s = *impl_;
    const auto now = GetTickCount64();
    media.lyrics.reset();
    if (!media.available || media.title.empty() || !media.positionKnown) { Clear(); return; }
    const auto key = media.app + "\n" + text::Utf8(media.title) + "\n" + text::Utf8(media.artist);
    if (key != s.key) {
        s.key = key;
        s.requested = false;
    }

    dynamic_island::LyricCues cues;
    {
        std::lock_guard lock(s.mutex);
        const auto found = s.cache.find(key);
        const bool retry = found != s.cache.end() && found->second.failed && now - found->second.at > 60000;
        if (found != s.cache.end() && !retry) cues = found->second.cues;
        else if (!s.requested || retry) {
            s.requested = true;
            if (retry) found->second.at = now;
            s.pending = Request{key, media.title, media.artist, media.duration, ++s.generation};
            if (s.active) s.active->Cancel();
            s.wake.notify_all();
        }
    }
    if (!cues) return;
    media.lyrics = std::move(cues);
}

}  // namespace lume::shell
