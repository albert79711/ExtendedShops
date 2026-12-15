// ExtendedShops - NPC styles that are copies of another style: the shops list only one of each look.
//
// Two sources (Nico 2026-12-15: "of what is marked as a copy only one may be in the shop, over all tabs, the game's
// and ours"):
// - proven copies (generated/proven_copies.hpp, tools/gen_identical_styles.py): hair and beard colours and
//   hairstyles whose data makes the same look; they are out of the mod for everyone.
// - copies marked by the player in the copy check (copy_check.txt beside the ini, groups with the verdict "same"):
//   the group's first style stays, the others are hidden. Read at start; the shop rows are made once per game, so
//   a new mark shows after a restart.
// A game item is never hidden: no two of the game's own items have the same data (checked by the generator), so the
// game's style is always the one that stays. A copy bought or kept before counts as the style it copies.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace extshops {

// The style `kit` copies (the one the shops keep), or 0 when it is no copy. Any thread.
uint32_t original_of_copy(uint32_t kit);
inline bool is_left_out_copy(uint32_t kit) { return original_of_copy(kit) != 0; }
// Proven copies only (the generated table): the copy check leaves these out, as there is nothing left to check.
bool is_proven_copy(uint32_t kit);
size_t marked_copy_count();
size_t proven_copy_count(); // the generated table's copies (out of the mod unless compare_identical)
// Reads the player's marks from the copy check's summary (at start, before the shop lists are made).
// `show_proven` (ini compare_identical, developer=1): the proven copies stay in the shops and the copy check, beside
// their original and named with their group, so they can be compared in game (Nico 2026-12-15).
void style_copies_load(const std::wstring& copy_check_file, bool show_proven, void (*log)(const std::string&));

} // namespace extshops
