// ExtendedShops - research probe for the clothing store racks (1.2.2, Nico 2026-12-20: colours and tabs on the racks).
//
// The game's variant groups are not drawn on a rack and tab nodes for 249 racks overran the store script's memory
// (round 4049). Colours and looks the mod steps itself need the rack's list to change while the store is open. A
// file "rack_probe.request" beside the ini (developer=1) cycles how the racks' NPC garments are answered:
// 0 as always, 1 every second NPC garment left out (does the rack read its list again, and when?), 2 the first NPC
// garment swapped with the second (does a tile take another item in place?). Each call of GET_ITEM_SET_ENTRIES for
// a clothing store is logged ("dev: rack asked ..."), at most once a second per node.
// A file "rack_colour.request" (Page Down style step, developer=1) writes the next garment of the focused NPC
// garment's 3D model group into the player's focus key of the shop (blackboard CC31EF4A, which the shop script writes
// on each tile focus, shared.cs func_78577E): does the preview, and does a purchase, follow the key? Logs
// "dev: rack colour: ...". A file "rack_tiles.request" searches the store script's copy of the open rack's list for
// the focused garment, writes the next colour of its cut there and hops the focus: does the tile take it for the
// preview and the purchase? Logs "dev: rack tiles: ...". Removed once answered.
#pragma once

#include <vise.hpp>

#include <atomic>

namespace extshops {

inline std::atomic<int> g_rack_probe_mode{0};

void rack_probe_tick(const vise::Host& host, double dt); // script thread

} // namespace extshops
