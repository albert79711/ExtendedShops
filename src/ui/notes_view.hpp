// ExtendedShops - draws a release's notes (ui/markdown.hpp) the way GitHub's release page lays them out: headings with
// their lines, lists, bold and code, tables, quotes, and diff blocks with green and red lines (Nico 2026-12-15). The
// mod window (mod_gui.cpp) shows it full screen when the player opens the changelog.
#pragma once

#include "ui/markdown.hpp"

#include <windows.h>

#include <vector>

namespace extshops {

// Draws `doc` into `dc` inside `area` (nothing outside it), moved up by `scroll` pixels. `u` is the layout unit
// (10 at 1080p). Returns the height of the whole text, so the caller knows how far it can scroll.
int draw_markdown(HDC dc, int u, const RECT& area, int scroll, const std::vector<MarkdownBlock>& doc);

} // namespace extshops
