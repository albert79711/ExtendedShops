# Menu sounds (2026-12-17, 1.2.2-dev.1401)

How the game's own menus play their clicks, and which ones the pause menu uses. Hashes are lower-case joaat.

## The path

- The menus play a sound through `0x01D28D60(player, sound, set, 0, 0, float volume)`: the sound hash comes first,
  its set second. About 30 callers.
- A layout's `uiTriggeredFeedbackSound` (vtable `0x061CDE10`, Trigger `0x02379880`) does not play anything itself.
  It writes one qword into a slot of the interface's feedback manager through `0x023796E0`
  (`mov [rcx+0x50], rdx; ret`): the low dword is the sound, the high dword its set.
- The manager is `[0x07BC7EC0]`, read by `0x0583E680` (`mov rax, [rip+x]; ret`).
- The interface update `0x00BBAF00 -> 0x023C2B90 -> 0x023C2BF0` plays the slot with the player at `0x0AB43450`.
  It runs while the game is paused, also where a runner stops the plugin tick in its pause menu, so a sound put
  into the slot from any thread is heard there.

## The pause menu's sounds

| What | Sound | Set |
| --- | --- | --- |
| Move up / down | `NAV_UP` `DCC558BB` / `NAV_DOWN` `ABA68430` | `PAUSE_MENU_SOUNDSET` `A20024D0` |
| Accept | `ACCEPT` `5DAFDC72` | `PAUSE_MENU_SOUNDSET` |
| Back | `BACK` `37418674` | `PAUSE_MENU_SOUNDSET`, `SETTINGS_MENU_SOUNDSET` `D181A1DB` |
| Left / right in Settings | `BE530FA2` / `94C04065` (names unknown) | `SETTINGS_MENU_SOUNDSET` |
| Close | `RESUME` `2505A370` | `C39B8368` (name unknown), from `0x043D8CC2` |
| Open (likely) | `9D8CDDC8` (name unknown) | `C39B8368` |

Still unnamed: sounds `4C3FE1E7`, `4D99BF9C`, `728E4B44`; set `FD94C5AA` (another menu).

## Did not work

- The script natives for frontend sounds only flag per-script slots.
- `0x014A55D0`, `0x014A5530` and `0x005DC830` carry no menu clicks; `0x005DC830` holds the persistent frontend
  slots (the pause ambience `592B49D2`).
- The set lookup `0x01789170` does not know `INVENTORY_WEAPON_MENU_SOUNDSET`.
