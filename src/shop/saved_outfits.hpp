// ExtendedShops - the wardrobe's check of the saved outfits.
//
// When the wardrobe lists a saved outfit, the shared script (func_76BB79, func_606EBD) goes through its entries: one
// that is an item (_ITEMDATABASE_IS_KEY_VALID) and that the player does not own empties the whole outfit, and the next
// save makes that final. An entry that is no item is passed over. The mod gives NPC kits item records, so a kit the
// game used to pass over (the leads' own brows, the kit inside a game beard, a kit another mod put on) emptied the
// outfit (issue 829, 2026-12-24). In this one check the mod's kits are no items, as without the mod.
#pragma once

#include "game/game_calls.hpp"

#include <cstdint>

namespace extshops {

constexpr NativeSite kSavedOutfitHandleSite{"PERSCHAR::_GET_HANDLE_OF_PERSCHAR_OUTFIT", 0x0E21C2761D0FB0EBull,
                                            0x03E85A00u};
constexpr NativeSite kOutfitElementsSite{"MISC::_GET_ELEMENTS_OF_OUTFIT", 0x279EBA5C6B88DD2Full, 0x03E85370u};
extern Handler g_orig_saved_outfit_handle;
extern Handler g_orig_outfit_elements;
void detour_saved_outfit_handle(NativeCallContext* c);
void detour_outfit_elements(NativeCallContext* c);

// Whether `slot` is one of the places the wardrobe keeps the player's saved outfits in.
bool is_saved_outfit_slot(uint32_t slot);
// The check of a saved outfit begins on this thread: `entries` is the script's array (count, then one 8-byte cell per
// entry). Returns how many entries are the mod's kits, -1 when the array cannot be read.
int saved_outfit_check_begins(const uint64_t* entries);
// Whether this thread's check now asks about one of those entries: true once per entry.
bool saved_outfit_check_passes_over(uint32_t key);

} // namespace extshops
