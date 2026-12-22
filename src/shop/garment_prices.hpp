// ExtendedShops - what the NPC clothing costs: the price of a garment the clothing stores sell of the same kind
// (generated/garment_prices.hpp), spread from the cheapest to the dearest. The costs themselves are written by
// sync_npc_style_costs (item_tables.cpp).
#pragma once

#include <cstddef>
#include <cstdint>

namespace extshops {

// The game garment whose price the NPC garment at `place` of garment_pairs() has. `usable` says whether an item's
// price can be paid by everyone; if not, the nearest one of the same kind that can. 0: none of the kind.
uint32_t garment_price_item(size_t place, bool (*usable)(uint32_t item));

} // namespace extshops
