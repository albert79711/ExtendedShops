# Mod menu stage: camera and slow world (2026-12-19)

What the game did when the mod menu put the character in its middle.

## Slow world

- `MISC::SET_TIME_SCALE(float)` slows everything, the player too (tested at 0.35 and 0.1 on LarpCity).
- `TASK::SET_ANIM_RATE(ped, rate, 0, false)` and `PED::SET_PED_MOVE_RATE_OVERRIDE(ped, rate)` (every frame) both
  return without error but change nothing visible on the slowed player.
- `PLAYER::_SPECIAL_ABILITY_ACTIVATE(player index, 0)`: the world runs on at normal speed (1.2.2-dev.3170).
- No call that slows only the world is known, so the slow-world test was removed in 1.2.2-dev.3201 (maybe
  later).

## Wall check

- `SHAPETEST` line probe from the character to the camera (flags 1 | 16) finds glass doors and walls; the result's
  hit point comes back packed or padded, both are read.

## Opened while running (2026-12-22)

- Reported: opened while running, the character runs out of the picture. The camera was aimed once, at the place of
  the opening. It now follows them as it follows a rolling car, and they are turned to the front again once they stand.
- Not measured yet: how far they run on although the controls are blocked and `TASK_TURN_PED_TO_FACE_COORD` was given
  (`mod menu stage: the character ran on N m` in `styles.log`).

## Head below the page's tabs (2026-12-23)

- The page Shops has its tabs across the picture down to 28.5 % of the height; a tall character's head stood behind
  them. The camera now looks higher on such a page, so that the top of the head (`SKEL_Head` 34C53E77 + 0.24 m) comes
  right below the tabs (`styles/stage_aim.hpp`), and glides there and back when the page changes.
- Not measured yet: whether 0.24 m is enough for high hair (`mod menu stage: the head reaches N m` in `styles.log`).

## Keys (2026-12-23)

- The pad's mask does not stop the keyboard: the runners make a pad of it themselves through `GetAsyncKeyState`. A
  panel of the mod that uses keys must hide them there too (`gui_hide_panel_keys`), or arrow up also opens the phone
  and Esc the pause menu.
