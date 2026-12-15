// ExtendedShops - research log of the played character's skeleton ([Developer] skeleton_probe, on with developer=1).
//
// Why: NPC grillz and some NPC hairstyles do not sit right on Jason and Lucia (a grill on Lucia's forehead, hair
// floating above the head). The game builds a person's skeleton from several parts: the body's own skeleton and one
// part for each worn piece that brings bones of its own (garments hang on GM_ bones that come and go with them).
// This log shows which parts the player's skeleton has, their bones (id, parent, local and model-space position),
// each time the set of parts changes, so the parts a grill or a hairstyle brings can be told apart and compared with
// the body's own teeth and head bones. Read only: nothing in the game is changed. Not part of a release.
//
// Layout read from the 1.0.2.1 image: the bone-id look-up 0x746E0 walks [obj+0x14] skeleton datas, the first at
// [obj+0x18], the others at [obj+0x20 + 8*k]; each has its bone count at +0x6C and an open-address table of
// {bone id, index} pairs at +0x20 (size at +0x18, -1 = empty) used by 0x47DC0. Pose buffer, slot table and parents
// as Modmee's posehook.inc / sculpt.inc read them (GPL-3.0, Modmee Character Editor).
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// Game thread, about once a second. Logs only when the player's skeleton parts change.
void skeleton_probe_tick(uintptr_t image_base, double dt, void (*log)(const std::string&));

// Developer menu: 1 = move an NPC grill onto the player's own mouth (test), 2 = put it back, 3 = flatten it. Runs in the next tick.
void fit_test_request(int what);

// The unload: a running vertex search of the fit test ends and its thread is waited for.
void skeleton_probe_stop();

} // namespace extshops
