#pragma once
#include <optional>
#include <string>
#include <string_view>

namespace lume::tools {
// Ranking for the search and the window switcher. Higher is better; nothing
// when a word of the query is not in the name at all.
std::optional<int> Score(std::wstring_view query, std::wstring_view name);
// The same keys on the other layout: "ntktuhfv" is "телеграм".
std::wstring OtherLayout(std::wstring_view);
struct WebQuery { std::wstring name, address; };
// "yt lofi", "gh smooth", "вики Дербент", "карты кафе".
std::optional<WebQuery> WebShortcut(std::wstring_view query, bool english);
std::optional<std::wstring> WebAddress(std::wstring_view query);
enum class Engine { Yandex, Google, DuckDuckGo, Bing };
WebQuery WebSearch(std::wstring_view query, Engine, bool english);
std::wstring Encoded(std::wstring_view);   // For the query part of an address.
}
