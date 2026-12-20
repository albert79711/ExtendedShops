// ExtendedShops - the colour step of an NPC garment's rack tile in the key bar at the bottom right ("Color 3/22 ·
// PgUp / PgDn"), where the game shows its own wear style prompt ("SHOW TANK TOP (1/2)" on F).
//
// The racks' wear prompt is one UI object of the store script (shared.cs func_75DB3A): its text field holds a
// _CREATE_LOCALIZED_TEXT result, the bytes 8 and 7 before it are both 1 while the prompt shows (both 0
// hidden, round 4134), and 20 bytes before the text sits the hash B21FB560 (round 4130, docs/notes/shops.md). The store sets it at
// every tile it focuses: shown on a tile with wear styles, hidden on the others. On a hidden one whose tile has
// colours the mod puts its colour line there and tells the UI; a tile with wear styles keeps the game's prompt (the
// line under the tile's name says the colour there).
#pragma once

#include <cstdint>

namespace extshops {

// Before UIEVENTS::_EVENTS_UI_NOTIFY_FIELD_CHANGED (game script thread): finds the prompt's object.
void rack_key_hint_field_notified(uint64_t field);
// Game script thread, every tick at a rack: `kit` is the colour the focused tile shows when it has colours, else 0.
void rack_key_hint_tick(bool menu_open, uint32_t kit);

} // namespace extshops
