// ExtendedShops - the mouse in the mod's own windows (0.32.270, Nico 2026-12-13: "die maus ist nicht freigegeben").
//
// The mod's windows are see-through layered windows that never take the focus, so the game keeps its keys. While
// one of them asks for the mouse (the mod window, the random look panel), this module:
//  - lays a nearly invisible window (alpha 1) over the game's window: the Windows arrow shows everywhere over the
//    game, even when the game hides its cursor;
//  - frees the cursor: ClipCursor(NULL) once, and the game's own ClipCursor / SetCursorPos calls (import tables of
//    every module but this one) do nothing until the mouse is given back;
//  - reads the mouse with a low-level hook: moves go on as normal (the cursor must move), clicks and the wheel go
//    to the window under the cursor and never reach the game.
#pragma once

#include <windows.h>

#include <string>

namespace extshops {

enum class MouseEv { Move, Left, Right, Wheel };
// Called on the hook's thread (keep it short). `screen` = cursor in screen pixels, `wheel` = notches (+ = up).
// Returns true when the point is on the client's window.
using MouseHandler = bool (*)(MouseEv ev, POINT screen, int wheel);

void mouse_ui_start(void (*log)(const std::string&));
void mouse_ui_stop();
// Slot 0 = the mod window, 1 = the random look panel (0 gets the events first). window / fn null = slot off.
// The mouse is taken while a slot is on, its window is visible and the game is in front.
void mouse_ui_client(int slot, HWND window, MouseHandler fn);

} // namespace extshops
