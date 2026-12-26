#include "core/tools/toast_text.h"
#include <cstdint>
#include <cstdlib>

namespace lume::tools {
namespace {
constexpr auto None = std::string_view::npos;
// A '>' inside of quotes does not end a tag.
std::size_t TagEnd(std::string_view text) {
    char quote = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (!quote && c == '>') return i;
        if (!quote && (c == '"' || c == '\'')) quote = c;
        else if (c == quote) quote = 0;
    }
    return None;
}
void Append(std::string& out, std::uint32_t code) {
    if (code < 0x80) out += static_cast<char>(code);
    else if (code < 0x800) { out += static_cast<char>(0xc0 | code >> 6); out += static_cast<char>(0x80 | (code & 63)); }
    else if (code < 0x10000) { out += static_cast<char>(0xe0 | code >> 12); out += static_cast<char>(0x80 | ((code >> 6) & 63)); out += static_cast<char>(0x80 | (code & 63)); }
    else { out += static_cast<char>(0xf0 | code >> 18); out += static_cast<char>(0x80 | ((code >> 12) & 63)); out += static_cast<char>(0x80 | ((code >> 6) & 63)); out += static_cast<char>(0x80 | (code & 63)); }
}
std::string Plain(std::string_view text) {
    std::string out;
    while (!text.empty()) {
        const auto at = text.find('&');
        out += text.substr(0, at);
        if (at == None) break;
        text.remove_prefix(at);
        const auto end = text.substr(0, 12).find(';');
        const auto name = end == None ? std::string{} : std::string(text.substr(1, end - 1));
        std::uint32_t code = name == "quot" ? '"' : name == "apos" ? '\'' : name == "lt" ? '<' : name == "gt" ? '>' : name == "amp" ? '&' : 0;
        if (name.size() > 1 && name[0] == '#') {
            const bool hex = name[1] == 'x' || name[1] == 'X';
            code = static_cast<std::uint32_t>(std::strtoul(name.c_str() + (hex ? 2 : 1), nullptr, hex ? 16 : 10));
            if (code > 0x10ffff || (code >= 0xd800 && code < 0xe000)) code = 0;
        }
        if (code) { Append(out, code); text.remove_prefix(end + 1); }
        else { out += '&'; text.remove_prefix(1); }
    }
    return out;
}
std::string_view Trim(std::string_view text) {
    const auto from = text.find_first_not_of(" \t\r\n");
    return from == None ? std::string_view{} : text.substr(from, text.find_last_not_of(" \t\r\n") - from + 1);
}
}
std::vector<std::string> ToastLines(std::string_view xml) {
    std::vector<std::string> out;
    // Buttons and fields come after the visible part.
    auto rest = xml.substr(0, xml.find("</visual"));
    for (auto at = rest.find("<text"); at != None && out.size() < 16; at = rest.find("<text")) {
        rest.remove_prefix(at + 5);
        const auto end = TagEnd(rest);
        if (end == None) break;
        const auto tag = rest.substr(0, end);
        rest.remove_prefix(end + 1);
        // "<text/>" is empty, "<textbox>" is something else.
        if (!tag.empty() && (tag.back() == '/' || std::string_view(" \t\r\n").find(tag[0]) == None)) continue;
        const auto close = rest.find("</text");
        if (close == None) break;
        auto words = Trim(rest.substr(0, close));
        constexpr std::string_view open = "<![CDATA[";
        const bool raw = words.substr(0, open.size()) == open && words.size() >= open.size() + 3 && words.substr(words.size() - 3) == "]]>";
        const auto line = raw ? std::string(Trim(words.substr(open.size(), words.size() - open.size() - 3))) : std::string(Trim(Plain(words)));
        rest.remove_prefix(close);
        if (!line.empty()) out.push_back(line);
    }
    return out;
}
}
