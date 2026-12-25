#pragma once
#include "core/dynamic_island/island_model.h"
#include "core/music/music_lyrics.h"
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace lume::shell {

// The line whose time contains position; a gap shorter than a few seconds
// keeps the previous line instead of blinking empty.
std::wstring LyricLineAt(const std::vector<music::LyricLine>& lines, double position);
// The island's timed form of lyric lines (empty lines kept as gaps).
dynamic_island::LyricCues LyricCuesOf(const std::vector<music::LyricLine>& lines);

// Lyrics for music another program plays (Spotify, a browser, ...). Windows
// hands over only title, artist and, from some players, the position: the
// lyrics are looked up in the open LRCLIB catalogue on a background thread and
// cached. Players without a measured position keep their track information and
// controls; synchronized lyrics require a real timeline, including after a seek.
class ExternalLyrics final {
public:
    ExternalLyrics();
    ~ExternalLyrics();
    ExternalLyrics(const ExternalLyrics&) = delete;
    ExternalLyrics& operator=(const ExternalLyrics&) = delete;
    // Adds the lyrics to the snapshot (none while loading, without lyrics, or
    // when the position is unknown). Never changes the playback position.
    // Call from one thread.
    void Apply(dynamic_island::Media& media);
    void Clear();
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
    std::thread worker_;
};

}  // namespace lume::shell
