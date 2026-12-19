# Mod menu stage: camera and slow world (2026-12-19)

What the game did when the mod menu put the character in its middle.

## Slow world

- `MISC::SET_TIME_SCALE(float)` slows everything, the player too (tested at 0.35 and 0.1 on LarpCity).
- `TASK::SET_ANIM_RATE(ped, rate, 0, false)` and `PED::SET_PED_MOVE_RATE_OVERRIDE(ped, rate)` (every frame) both
  return without error but change nothing visible on the slowed player.
- `PLAYER::_SPECIAL_ABILITY_ACTIVATE(player index, 0)`: the world runs on at normal speed (1.2.2-dev.3170).
- No call that slows only the world is known, so the slow-world test was removed in 1.2.2-dev.3201 (Nico: maybe
  later).

## Wall check

- `SHAPETEST` line probe from the character to the camera (flags 1 | 16) finds glass doors and walls; the result's
  hit point comes back packed or padded, both are read.
