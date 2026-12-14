// ExtendedShops - developer aid: dumps what the item database says about every style item, and which
// appearance kits exist, to plugins\ExtendedShops\ExtendedShops_dump.txt (input of tools/gen_virtual_*.py).
#pragma once

#include <vise.hpp>

#include <string>

namespace extshops {

// Must run on the game's script thread (the VISE tick).
void dump_style_data(const vise::Host& host, const std::wstring& path);

} // namespace extshops
