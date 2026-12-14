// ExtendedShops - research probe: which game call makes the character switch wheel redraw its portraits.
//
// A file "wheel_probe<N>.request" beside the ini (N = 1..9, several files at once run in order) runs one candidate
// for the played character in the next tick and logs what it did and the stored outfit state before and after.
// No file, no effect. Candidates:
//   1 dirt      PERSCHAR::_SET_PERSCHAR_DIRT_INTENSITY(char, 0) + _RESET_PERSCHAR_DIRT(char) (shower / sleep do this)
//   2 update    PERSCHAR::_UPDATE_PERSCHAR_FROM_PED(perschar index of the player ped)
//   3 active    PERSCHAR::_SET_ACTIVE_PERSCHAR_OUTFIT_HASH(char, the active hash it already has)
//   4 handle    the active stored outfit gets a NEW collection with the ped's outfit (release old, set handle;
//               the order of the game's own script, shared.cs func_76BED7)
//   5 looks     the same for the appearance outfit 3DB5F65A (copy appearance of the ped)
//   6 info      only logs the state
//   7 equip     the items the file names (hex keys) are put on again in the inventory (_INVENTORY_EQUIP_ITEM_WITH_GUID)
//   8 off/on    the same items taken off, and put on again 2 s later
//   9 render    STREAMING::_STREAMING_PRESET_REQUEST(E5D3FEB6), wait for its assets, then
//               _STREAMING_PRESET_RENDER_CHARACTER(perschar name, player ped, 0): what the tattoo chair does
#pragma once

#include <string>

#include <vise.hpp>

namespace extshops {

void wheel_probe_configure(const std::wstring& dir, void (*log)(const std::string&));
void wheel_probe_tick(const vise::Host& host, double dt);

} // namespace extshops
