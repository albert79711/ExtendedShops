// ExtendedShops - research probe (developer=1 only, 1.1.3): why the game leaves the grill templates 3B367C8F and
// 9CB0EAB2 off every ped while the kits made from them stay on. A file "template_probe.request" beside the ini changes
// a kit's store record the way a line says, so one build tries several records:
//   props <kit> <from>        the kit's record points at the properties of <from>
//   palette0 <kit>            the palette names of the kit's own parts (+0x40) become 0
//   colour <kit> <f> <tints>  record +0x1C and the three tint bytes at +0x20
//   record <kit> <from>       every field of <from>'s record but the kit's hash and base kit
//   material <kit> <from>    materials and palette name of <from>'s part in the same slot
//   copyparts <kit> <from>   <from>'s parts, copied into the mod's own memory
//   watch <kit>               counts how often the look build fills a kit object of it (Debug line every 10 s)
// Removed once it has given its answer.
#pragma once

#include <cstdint>

namespace extshops {

void template_probe_tick(double dt);
void template_probe_note_fill(uint32_t kit); // the look build fills a kit object of `kit` (fit/copies_hooks.cpp)

} // namespace extshops
