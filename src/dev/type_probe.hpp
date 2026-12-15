// ExtendedShops - research probe (developer=1): is there a fixed way from the game's exe to the inventory's add
// record type, so the booking needs no memory search? Once the type is known, the probe walks the game's memory
// backwards: who points at the type (or a little before it), who points at those, ... (three steps), and every
// pointer that sits in the exe's own data is logged as a chain "exe+RVA +off -> ... -> type". Places where the type's
// hash is stored apart from the type itself (a table of types by hash) are followed the same way. Each new type
// address (after every save load) is probed again, so chains that hold across loads and game starts show in
// logs\dev.log ("type probe:" lines).
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// Game script thread, developer=1 only. type: the add record type the mod knows now (0 = none yet); hash: the hash
// the type holds at +0x10; folder: plugins\ExtendedShops\ (the ways found go to type_probe_chains.txt there and are
// checked again at the next game start). Does a few ms of work per call while a probe runs.
void type_probe_tick(uint64_t type, uint64_t hash, const std::wstring& folder);

} // namespace extshops
