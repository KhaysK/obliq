#pragma once
#include "core/music/music_lyrics.h"
#include <string>
#include <string_view>
#include <vector>

// Lyrics from LRCLIB (https://lrclib.net), an open catalogue without accounts.
namespace lume::music {
// Addresses to try in order: by title and artist, then as free text.
std::vector<std::string> LyricsSearchUrls(std::string_view title, std::string_view artist);
// The timed lyrics of the best matching record in a search reply. A record of
// another singer or of a clearly different length is never used.
std::vector<LyricLine> PickLyrics(std::string_view reply, std::string_view title, std::string_view artist, double duration);
}
