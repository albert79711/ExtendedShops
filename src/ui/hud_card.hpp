// ExtendedShops - one of the game's own message cards (HUD message type 12: a picture, a title and a line), with
// the mod's logo as its picture.
//
// How such a card is built and posted was worked out and documented by the VISE project (MIT): docs/ui/hud.md and
// core/src/game_ui.cpp there. VISE offers cards to Luau scripts only, and its picture loader made no texture in
// the running game, so the mod posts the card itself with the picture it has put into the texture store.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// Posts the card; returns the game's message id, 0 when the game build's code does not match or the game turned
// the card down. `dictionary` and `texture`: the picture's texture dictionary key and the texture's name hash in
// it (0, 0: no picture). Call on the script thread. `log` gets one line when the code does not match.
uint32_t show_card(uintptr_t image_base, const std::string& title, const std::string& line, uint64_t dictionary,
                   uint32_t texture, float seconds, void (*log)(const std::string&));

} // namespace extshops
