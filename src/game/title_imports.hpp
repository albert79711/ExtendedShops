// ExtendedShops - functions the game imports, as the runner gave them to it: opening a file through the game's own
// CreateFileW goes through the runner's path handling (its virtual drives) exactly like the game's own reads.
#pragma once

#include <cstdint>

namespace extshops {

// The address the game's import table holds for `name` (any DLL), nullptr if the image has no such import.
void* title_import(uintptr_t image_base, const char* name);

} // namespace extshops
