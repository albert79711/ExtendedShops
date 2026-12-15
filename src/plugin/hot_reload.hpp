// ExtendedShops - what one copy of the mod hands to the next when VISE swaps in a new .asi while the game runs (a hot
// reload), so that the new copy goes on where the old one stopped instead of starting blind (1.0.38, Nico
// 2026-12-14: after a reload the shop menus lost ticks, "Remove Makeup" and badges until the game was restarted).
//
// What a copy learns only by watching the game (which ped the shop shows, the make-up bought last, the labels it
// gave the other character's styles) is not in any file: without the hand-over a reloaded copy did not know it.
// VISE unloads the old copy first (its "shutting down" line comes before the new copy's first line), and the old
// module stays in memory (it pins itself), so the hand-over is a block of memory named in the process environment:
// nothing on disk, nothing left behind by a game that is closed.
//
// The hand-over has its own log, plugins\ExtendedShops\logs\hot_reload.log: what was handed over and taken back on each
// reload. The main log keeps one line per reload that points there.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace extshops {

// Named lists of numbers; each unit writes and reads its own names.
struct Handover {
    std::map<std::string, std::vector<uint64_t>> values;
    const std::vector<uint64_t>* find(const std::string& name) const;
};

// Text form, one line per name: "<name> <hex> <hex> ...". Kept apart for the tests.
std::string handover_to_text(const Handover& h);
Handover handover_from_text(const std::string& text);

// Plugin shutdown: leaves the hand-over for the next copy. Plugin init: takes what the copy before left (once;
// empty when there is none or it is older than a minute, then `found` is false).
void handover_leave(const Handover& h);
Handover handover_take(bool* found);

// The hand-over's own log (plugins\ExtendedShops\logs\hot_reload.log). Kept small: a file over 256 KB starts again.
void hot_reload_log_open(const std::wstring& dir);
void hot_reload_log(const std::string& line);

} // namespace extshops
