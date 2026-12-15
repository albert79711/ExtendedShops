// Developer helper (0.32.68): writes the running game's image to a file for offline reading (the RSC8 loose
// resource path of the converter research). Triggered by a file "image_dump.request" in the mod's folder;
// "image_dump.delete" removes the dump again.
#pragma once
#include <cstdint>
#include <string>

namespace extshops {

void game_dump_configure(uintptr_t image_base, const std::wstring& dir, void (*log)(const std::string&));
void game_dump_tick(double dt);
void game_dump_stop(); // the unload: a running dump ends and its thread is waited for

} // namespace extshops
