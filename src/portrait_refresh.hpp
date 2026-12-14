// ExtendedShops - keeps the character switch wheel's portraits current ([Developer] wheel_portrait, default 1).
//
// The game draws a character's wheel portrait only at its own moments (getting up from a shop chair, the wardrobe,
// sleeping, a load), so after a purchase, a random look or the mod's own dressing the portrait stayed one look behind.
// This module watches the kits the player (and the switch partner, while spawned) wears; when the set has changed and
// stayed the same for a moment, it renders the portrait the way the tattoo chair's script does:
//   STREAMING::_STREAMING_PRESET_REQUEST(E5D3FEB6), wait for _STREAMING_PRESET_ARE_ASSETS_READY(),
//   STREAMING::_STREAMING_PRESET_RENDER_CHARACTER(PERSCHAR::_GET_PERSCHAR_NAME(character), ped, 0).
// The first look after a load (or after the mod is loaded) counts as a change, so a load redraws too.
#pragma once

#include <string>

#include <vise.hpp>
#include "game_calls.hpp"

namespace extshops {

void portrait_refresh_configure(bool on, void (*log)(const std::string&));
void portrait_refresh_tick(const vise::Host& host, double dt);
// 0.32.290: the portrait of the player (0) or the other character (1) is drawn again once the look has stayed the
// same for a moment, even when its kit list did not change (a kit was missing in the store when it was last drawn).
void portrait_refresh_redraw(int who);
EntityHandle portrait_partner_ped(const vise::Host& host); // 0.32.362

} // namespace extshops
