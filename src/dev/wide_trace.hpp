// ExtendedShops - wide research trace ([Developer] wide_trace=1, off by default): which natives the game's own code
// calls at one moment (first use: what getting up from the tattoo chair calls that redraws the switch wheel's
// portraits).
//
// About 2900 natives (PED, INVENTORY, HUD, UI, GRAPHICS, STREAMING, CAMERA, MISC, PLAYER, ITEMDATABASE; see
// tools/gen_wide_sites.py) and the alias-hooked ones are watched; only calls from the game image count. A file
// "wide_trace.request" beside the ini starts a run: for `baseline` seconds (default 15, the file may hold
// "<baseline> <watch>") every native used is only noted, then for `watch` seconds (default 120) the FIRST call of every
// native not seen in the baseline is logged with its arguments and the second it came at. No file, no logging.
// The developer recorder (dev/recorder.hpp) gets the game's calls of these natives through the same hooks.
#pragma once

#include <cstdint>
#include <string>

#include "game/game_calls.hpp"

namespace extshops {

int install_wide_trace(uintptr_t image_base, void (*log)(const std::string&), std::string& details);
void wide_trace_configure(const std::wstring& dir);
void wide_trace_tick(double dt);
// The alias hooks' detours report their calls here (they hold those natives, so the wide trace cannot hook them).
void wide_trace_alias_call(size_t alias_index, const char* name, const NativeCallContext* c, uintptr_t caller);
bool wide_trace_running();
// 0.32.109 focus trace (camera research): a file camera_trace.request beside the ini at load installs the hooks
// and arms it for 20 minutes; each studio kit-property read opens a 1.5 s window of logged native calls.
bool wide_trace_focus_requested(const std::wstring& dir);
void wide_trace_arm_focus(const std::wstring& dir);
bool wide_trace_focus_armed();
void wide_trace_focus(uint32_t key, bool npc_tattoo);
// 0.32.221 purchase black box: ring of the game's native events, written out when a shop starts a purchase.
void wide_trace_set_purchase_box(bool on);
bool wide_trace_purchase_box();
void wide_trace_purchase_started(const std::string& why);

} // namespace extshops
