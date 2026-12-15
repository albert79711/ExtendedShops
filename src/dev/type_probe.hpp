// ExtendedShops - research probe (developer=1): is there a fixed way from the game's exe to the inventory's add
// record type, so the booking needs no memory search? Once the type is known, the probe walks the game's memory
// backwards: who points at the type (or a little before it), who points at those, ... (three steps), and every
// pointer that sits in the exe's own data is logged as a chain "exe+RVA +off -> ... -> type". Places where the type's
// hash is stored apart from the type itself (a table of types by hash) are followed the same way. Each new type
// address (after every save load) is probed again, so chains that hold across loads and game starts show in
// logs\dev.log ("type probe:" lines).
// dev.55: three steps from the type alone found no way (0 pointers in the exe). The walk now also starts from the
// starts of the memory the type lies in (its allocation, region, 2 MB and 64 KB block: the type was 0x8228 into a
// 2 MB block at every start), goes five steps, looks into every module's data and mapped memory, and logs where each
// place it found lies, so the log can be read for a pattern even when no way is found.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// Game script thread, developer=1 only. type: the add record type the mod knows now (0 = none yet); hash: the hash
// the type holds at +0x10; folder: plugins\ExtendedShops\ (the ways found go to type_probe_chains.txt there and are
// checked again at the next game start). Does a few ms of work per call while a probe runs.
void type_probe_tick(uint64_t type, uint64_t hash, const std::wstring& folder);

} // namespace extshops
