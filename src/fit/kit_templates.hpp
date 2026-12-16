#pragma once
// ExtendedShops - the game's grill templates as wearable kits: NPC Grillz 3B367C8F and 9CB0EAB2 are template kits the
// game's own grills are made from; worn as they are, the look build leaves them off every ped (Nico 2026-12-16:
// bought, booked, marked worn, left off).

namespace extshops {

// Gives the mod's template kits what the game's grills made from them have: parts in their materials, without
// the template's choice lists, and their colour. Once they are in the kit store and again whenever the store wrote
// the record anew. Two record reads every 2 s. Game thread.
void make_template_kits_wearable();

} // namespace extshops
