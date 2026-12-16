// ExtendedShops - research probe ([Developer] anim_probe=1, developer=1 only, 1.1.3-dev.431): which facial clips,
// moods, animation dictionaries and scenarios the game's own code plays, so the screenshot page (and later the random
// look) can offer expressions whose names are not in any script or list we have. Every different call of the natives
// below is written once to dev\anim_seen.tsv. Removed once it has given its answer (docs/screenshot-scenes.md).
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

void anim_probe_configure(bool on, const std::wstring& file, void (*log)(const std::string&));
bool anim_probe_on(); // cheap, any thread
// A native call of the game's code (wide trace hooks, any thread, never waits).
void anim_probe_note(const char* name, const uint64_t* args, int count);
// Script thread: writes what was seen since the last tick.
void anim_probe_tick();

} // namespace extshops
