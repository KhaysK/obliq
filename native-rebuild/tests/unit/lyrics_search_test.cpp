#include "core/music/lyrics_search.h"
#include <cstdio>
using namespace lume::music;
static int failures = 0;
#define CHECK(value) do { if (!(value)) { ++failures; std::fprintf(stderr, "line %d: %s\n", __LINE__, #value); } } while (0)
int main() {
    const auto urls = LyricsSearchUrls("Кукушка (Official Video)", "Кино");
    CHECK(urls.size() == 2 && urls[0] == "https://lrclib.net/api/search?track_name=%D0%9A%D1%83%D0%BA%D1%83%D1%88%D0%BA%D0%B0&artist_name=%D0%9A%D0%B8%D0%BD%D0%BE");
    CHECK(LyricsSearchUrls("  ", "x").empty() && LyricsSearchUrls("Song", "").size() == 1);
    const std::string reply = R"([
        {"trackName":"Кукушка","artistName":"Полина Гагарина","duration":300.0,"syncedLyrics":"[00:01.00] чужая"},
        {"trackName":"КУКУШКА","artistName":"КИНО","duration":399.0,"syncedLyrics":"[00:01.00] первая\n[00:05.00] вторая"},
        {"trackName":"Кукушка","artistName":"Кино","duration":240.0,"syncedLyrics":"[00:01.00] короткая"},
        {"trackName":"Кукушка","artistName":"Кино","duration":398.0,"syncedLyrics":null}])";
    const auto lines = PickLyrics(reply, "Кукушка - Remastered 2015", "Кино", 398);
    CHECK(lines.size() == 2 && lines[0].fullText == "первая" && lines[1].startTime == 5);
    CHECK(PickLyrics(reply, "Кукушка", "Земфира", 398).empty() && PickLyrics(reply, "Кукушка", "Кино", 500).empty());
    CHECK(PickLyrics("not json", "a", "b", 1).empty() && PickLyrics("{}", "a", "b", 1).empty());
    const std::string duo = R"([{"trackName":"Blinding Lights","artistName":"The Weeknd feat. Rosalía","duration":200,"syncedLyrics":"[00:02.50] text"}])";
    CHECK(PickLyrics(duo, "blinding lights", "ROSALÍA, The Weeknd", 201).size() == 1);
    CHECK(PickLyrics(duo, "Blinding Lights", "The Weeknd", 0).size() == 1);
    if (!failures) std::puts("lyrics search: ok");
    return failures ? 1 : 0;
}
