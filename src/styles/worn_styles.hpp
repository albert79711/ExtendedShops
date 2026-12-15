// ExtendedShops - debug list of the styles the player wears right now (0.32.41).
//
// For bug reports: every kit on the player's ped, sorted by kind (hairstyle, tattoo, piercing ...), with its name
// (the game's text, or the mod's name of an NPC style), its hash and where it comes from (a game item, the mod's NPC
// style, the other character's item). While the menu's toggle is on, a panel of the mod's own at the right edge shows
// it and follows every change (0.32.47); it is also written to
// plugins\ExtendedShops\ExtendedShops_worn_styles.txt and the log, so users can send it.
#pragma once

#include <vise.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace extshops {

struct AppearanceItem;

void worn_styles_configure(const std::wstring& file, void (*log)(const std::string&));
void worn_styles_set(bool on);                            // the menu's toggle (any thread): the panel on/off
void worn_styles_tick(const vise::Host& host, double dt); // VISE tick (script thread)

// Shared with the developer recorder (dev/recorder*.cpp):
// The kits and parts on the player's ped now (script thread); model: the ped's model hash. False while there is none.
bool player_worn_kits(const vise::Host& host, std::vector<uint32_t>& kits, std::vector<uint32_t>& parts,
                      uint32_t* model = nullptr);
std::string style_kind_text(const AppearanceItem& a);     // "Hairstyle", "Beard color", "Tattoo" ...
std::string style_name_of(uint32_t item, bool npc_style); // the shop's name of an item (the mod's for an NPC style)

} // namespace extshops
