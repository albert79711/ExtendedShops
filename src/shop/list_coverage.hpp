// ExtendedShops - which of the mod's NPC styles the shop lists held this session (developer=1 only).
//
// Every list the mod puts together reports the NPC styles it took. shop_coverage.txt beside the ini then says, per
// kind, how many styles the mod knows, how many a list held, which ones none held and why, and for every list how
// many NPC styles it held each time it was put together: a list that holds a different number on another opening
// was not the same every time (Nico 2026-12-15: every style in the shops, whenever the shop is opened).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace extshops {

void list_coverage_enable(bool on); // developer=1
// A list of shop `shop`, node `node` was put together and holds these NPC styles (hairstyles, kits of
// kVirtualStyleKits); called once per putting together, not per asking.
void note_listed_styles(uint32_t shop, uint32_t node, const uint32_t* kits, size_t count);
// What leaves styles out of every list on purpose (ini npc_brows, npc_body_tattoos): named as the reason.
struct ListCoverageSwitches {
    bool brows = false;
    bool body_tattoos = true;
};
// Writes <dir>shop_coverage.txt a few seconds after lists were put together.
void list_coverage_tick(const std::wstring& dir, const char* version, const ListCoverageSwitches& switches, double dt);

} // namespace extshops
