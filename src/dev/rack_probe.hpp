// ExtendedShops - research probe for the clothing store racks (1.2.2, Nico 2026-12-20: colours and tabs on the racks).
//
// The game's variant groups are not drawn on a rack and tab nodes for 249 racks overran the store script's memory
// (round 4049). Colours and looks the mod steps itself need the rack's list to change while the store is open. A
// file "rack_probe.request" beside the ini (developer=1) cycles how the racks' NPC garments are answered:
// 0 as always, 1 every second NPC garment left out (does the rack read its list again, and when?), 2 the first NPC
// garment swapped with the second (does a tile take another item in place?). Each call of GET_ITEM_SET_ENTRIES for
// a clothing store is logged ("dev: rack asked ..."), at most once a second per node. Removed once answered.
#pragma once

#include <atomic>

namespace extshops {

inline std::atomic<int> g_rack_probe_mode{0};

void rack_probe_tick(double dt); // script thread

} // namespace extshops
