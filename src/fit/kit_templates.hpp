#pragma once
// ExtendedShops - the game's grill templates as wearable kits: NPC Grillz 3B367C8F and 9CB0EAB2 are kits of the
// kind "template", which the game never keeps on a ped (Nico 2026-12-16: bought, booked, marked worn, left off).

namespace extshops {

// Gives the mod's template kits the properties of the game's own grills made from them, once they are in the kit
// store and again whenever the store's record was written anew. Two record reads every 2 s. Game thread.
void make_template_kits_wearable();

} // namespace extshops
