// ExtendedShops - reads Markdown the way GitHub shows it (headings, lists, bold, code, tables, diff blocks), so a
// release's notes look the same in the game's changelog window as on the release page (Nico 2026-12-15).
// No drawing here (ui/notes_view.hpp draws it), no game: the tests check it (tests/tests.cpp).
#pragma once

#include <string>
#include <vector>

namespace extshops {

enum SpanStyle : unsigned {
    kSpanPlain = 0,
    kSpanBold = 1,
    kSpanItalic = 2,
    kSpanCode = 4,
    kSpanLink = 8,
    kSpanStrike = 16
};

struct MarkdownSpan {
    std::string text;
    unsigned style = kSpanPlain;
    bool operator==(const MarkdownSpan&) const = default;
};
using MarkdownLine = std::vector<MarkdownSpan>;

enum class MarkdownKind : unsigned char { Heading, Paragraph, ListItem, Code, Table, Quote, Rule };

struct MarkdownBlock {
    MarkdownKind kind = MarkdownKind::Paragraph;
    int level = 0;                                // Heading: 1-6; ListItem: depth from 0
    std::string marker;                           // ListItem: "1." for a numbered item, empty for a bullet
    MarkdownLine spans;                           // Heading, Paragraph, ListItem, Quote
    std::string language;                         // Code: the word after the fence ("diff" colours + and - lines)
    std::vector<std::string> code;                // Code: its lines as they are
    std::vector<std::vector<MarkdownLine>> table; // Table: rows of cells, the first row is the header
    std::vector<char> align;                      // Table: per column 'l', 'c' or 'r'
};

std::vector<MarkdownBlock> parse_markdown(const std::string& text);
// One line of inline Markdown: **bold**, *italic*, `code`, ~~strike~~, [links](...); pictures and HTML tags go.
MarkdownLine parse_inline_markdown(const std::string& text);

} // namespace extshops
