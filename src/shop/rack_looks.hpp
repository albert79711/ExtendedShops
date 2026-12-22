// What the clothing store's script puts into the looks of its rack tiles.
//
// A garment the mod puts on the store's ped itself (a colour step, a tile whose models came late) goes into a copy of
// what the ped wears. That copy lacks what the tile before had taken off: after a hospital gown (one piece, the
// trousers go) every shirt put on in place stood there without trousers (Nico 2026-12-22 18:02). The store's own look
// of the tile names all its pieces, so the missing ones are taken from there.
#pragma once

#include <cstdint>
#include <vector>

namespace extshops {

// The store put a piece into a look (its item with the way of wearing in the high half). Any thread.
void note_store_look_piece(uint32_t look, uint64_t item);
// The store asked for a look with this garment on top. Any thread.
void note_store_look_garment(uint32_t look, uint32_t garment);
// The pieces of the newest look the store built for `garment`, without the garment itself. Empty: none known.
std::vector<uint64_t> store_look_pieces(uint32_t garment);
void forget_store_looks(); // the menu closed

} // namespace extshops
