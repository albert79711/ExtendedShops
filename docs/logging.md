# Logs and log codes

ExtendedShops writes its logs to `bin\plugins\ExtendedShops\` (since 1.0.35):

| File | What is in it |
|---|---|
| `ExtendedShops.log` | The session's header (version, runner, VISE, game build, settings), the core of the mod, and every warning and error of every part |
| `logs\<area>.log` | Everything of one part: `shop`, `styles`, `random`, `convert`, `fit`, `ui`, `update`, `dev`, `reload` (what a hot reload hands from one copy of the mod to the next), `record` (the developer recorder, below), `install` (the install check), `start` (the developer start watch, [start-watch.md](start-watch.md)), `shots` (the developer screenshot scenes, [screenshot-scenes.md](screenshot-scenes.md)) |
| `logs\summary.txt` | Per game start: lines per level and part, every code seen (how often, first and last time), how the last session ended. Rewritten every 30 s, a second after any warning or error, when the game closes, and at a crash (`ended: crash at ...` with the module and offset). Its `last game call:` line names the game function the mod called last, or the hook of the mod the game was in (below) |
| `dev\anim_seen.tsv` | Developer anim probe (`developer=1` and `[Developer] anim_probe=1`): the game's facial clips, moods, animation dictionaries and scenarios, each once ([screenshot-scenes.md](screenshot-scenes.md)) |
| `logs\install_check.txt` | The install check of this game start (also on the menu's **Install** page): VISE, the mod's files, the fitted styles, mods known to clash (the setup's `tools/installer/conflicts.ini`, built into the mod), the other mods VISE and the runner loaded. Written again by **Check again** |
| `data\install_check_seen.txt` | The clashing files already told in a message; a new one is told once |
| `*.previous.log`, `logs\summary.previous.txt` | The same of the session before (at the next game start they go to the archive) |
| `logs\archive\` | Files that grew too big (4 MB main, 2 MB a part) and older sessions; deleted after 14 days or above 64 MB (oldest first), checked at every game start |
| `logs\version.txt` | The version that last cleaned up: the first start of a new version removes log files nothing writes any more (`copy_check.log`, `hot_reload.log`, `AllStyles*.log`, area files of areas that are gone) |

## Reading a session quickly

`tools/logsum.py --dir <plugins\ExtendedShops>` (repository tool, not shipped) prints how the session ended and its warnings and errors grouped by code, with counts, first and last time and a few example texts; `--previous` for the session before, `--code CONV-W02` for every line of one code, `--file logs\styles.log` for one part's file. `tools/logq.py` searches the developer recorder (below).

## A line

```
05:12:03.004 | WARN  | convert | CONV-W02 | measuring hair failed (see convert_measure_errors.txt) | kind=hair
```

time (with milliseconds) | level | area | code (`-` for info lines) | text | `key=value` details (left out when there
are none). A text over several lines goes on indented by four spaces. The same line many times in a row is written
once, then `same as above xN`.

## The last game call

Nothing in the mod catches a crash around a call into the game: that would only hide it. Instead the mod notes the
name of every game call it makes (its game-call wrappers, every native it calls through VISE, its outfit requests) and
of every hook of it the game calls, before it runs, and notes when it came back (`src/game/game_call_mark.hpp`; a few
stores per call, nothing more). The note is written as `last_call=` in these lines:

| Line | What `last_call` says |
|---|---|
| `CORE-E02` (the game crashed) | the last call when the crash came, and `(the crashing thread)` when that thread made it |
| `CORE-W04` (the tick hangs) | what the mod is waiting on |
| `CORE-W03` (the last session did not end normally) | the `last game call:` of last session's summary: at most 30 s old (a second after any warning) |
| `the mod is unloaded` | the last call before a hot reload or the game closing |

It reads `<part>: <name> on thread <id>, still running` or `came back`. `<part>` is the mod's part that made the call
(`game`, `styles`, `ui`, `plugin`, `dev`); `shop hook` means the game was inside one of the mod's hooks (`detour_...`
or the name of a native the mod answers for). A native called through VISE shows as `native 0x<hash>`.

## Levels

| Level | Written |
|---|---|
| `ERROR` | always: a feature does not work |
| `WARN` | always: something went wrong, the mod went on |
| `INFO` | always (ini `[Log] level=warn` or `error` leaves them out) |
| `DEBUG` | only with `developer=1`, for the parts in `[Log] debug_areas` (default `all`) |
| `TRACE` | only with `developer=1`, for the parts in `[Log] trace_areas` (default none) |

Ini section `[Log]`: `level`, `debug_areas`, `trace_areas` (`all` or a list such as `styles,convert`),
`archive_days` (14), `archive_mb` (64).

The mod's menu has a **Status** page (what runs, problems of this session, newest lines) and a **Logs** page (files,
sizes, open the folder, remove old logs, clear all logs).

## Why bought styles left the look

`logs\styles.log` explains, without a timer, when bought styles stop showing on the played character. The mod's
hooks on the natives that put a look on a ped (`_ADD_` / `_APPLY_INVENTORY_ITEM_TO_PED`, the scene outfits
`MISC::_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED` and `..._AND_OVERRIDES_...`, `PED::_SET_PRESET_OUTFIT_FOR_PED`,
`PED::_REMOVE_PED_RESTRICTED_OUTFIT_ITEMS`, `PED::_REMOVE_OUTFIT_KIT_FROM_PED`) note an event when their arguments
name the player and the call is not the mod's own; the mod's own dressing is an event too. About a second after the
last event of a burst (and only outside shop menus) the bought styles the player wears are compared with the check
before. Only a change writes a line:

```
06:02:11.420 | INFO  | styles  | -        | 2 of 6 bought styles left the player's look: 0A1B2C3D NPC Hairstyle, 01BD932C NPC Make-up | cause=MISC::_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED by game | clock=23:41
06:02:40.015 | INFO  | styles  | -        | 2 bought styles are on the player again: ... | cause=INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED by game | left_with=MISC::_FORCE_APPLY_... by game | off_s=28 | clock=23:41 -> 07:00 | time_skip=game clock moved 7 h 19 min in 28 s (a time skip such as sleeping)
```

`cause` is the last call before the check (`by game`, `by the mod` or another mod's file); `(last of N looks)` when
several came in a row. `clock` is the game's clock; `time_skip` names a jump of an hour or more of game time faster
than real time. A loading screen or a character switch starts the comparison again (the mod's dressing after a load
has its own line). With `developer=1` every such event is a Debug line (`dev: a look is put on the player: ...`) and
the recorder gets a `styles lost` / `styles back` trigger.

## The developer recorder (developer=1 only)

With `developer=1` the mod records what the game's own code does (`src/dev/recorder.hpp`); a player's game never
does. Ini section `[Recorder]` (only read, never written): `record` (1), `max_mb` (16 per game start), `scene_key`
(a virtual key, pressed with Ctrl; 0x78 = F9).

| What | Where |
|---|---|
| Native calls of the game's code that are events (its first call, a small answer that changed for the same arguments, a call after a quiet second that asks something else or gets another answer, the same question and answer again only after 30 s, the first call of each native in a scene), with arguments, answer, the trigger before them (`trig=tile:<item>`, `preview:<kit>`, `purchase`, `shop-open:<studio>`, `shop-closed`, `switch-to-jason` / `-lucia`) and the time since it (`after_ms`). A native with more than 40 events in 10 s is muted for a minute | `logs\record.log` |
| Scenes: <kbd>Ctrl</kbd>+<kbd>F9</kbd> or a file `scene.request` beside the ini (its first line: the scene's name) starts one, the next ends it. `scene start` / `scene end` lines carry game and mod version, character, worn and kept kits, and what was added and removed | `logs\record.log` (`scene=` on every line in between) |
| Every shop tile highlighted, once per item and character: kind, source, template, kit, price, name, studio, NPC model, item database cells | `dev\items.tsv` |
| The kit properties and texts the shop read for those tiles | `dev\kit_properties.tsv`, `dev\texts.tsv` |

Every data row ends with game version, mod version and time. Search it all with `tools/logq.py` (in the repository
only): `python tools/logq.py --dir <...>\plugins\ExtendedShops scenes`, `calls -s "hair" -n INVENTORY`,
`natives -t purchase`, `diff "scene 1" "scene 2"`, `around 05:12:03`, `items -q curly`, `props 89A8D826`, `texts -q price`.

## Codes

A code never changes its meaning; a new problem gets a new number. `E` = error, `W` = warning.
The same table is in `src/game/log_codes.hpp`.

| Code | Meaning | Likely cause | Written in |
|---|---|---|---|
| `CORE-E01` | the game is not the version the mod was made for: the mod stays off | a game update or a runner with another game build | `src/plugin/plugin_main.cpp` |
| `CORE-E02` | the game crashed (an exception nobody handled); the line names the module and offset | the module named: ExtendedShops.asi = the mod, the game's exe = often a style or file the game cannot handle | `src/game/log.cpp` |
| `CORE-W01` | not every hook could be put in place: some features are off (the line names what, where the mod knows it) | another mod hooks the same game code in a way the mod cannot follow, or a game update moved it; the hook lines above it name the hook | `src/shop/native_hooks.cpp` |
| `CORE-W02` | VISE refused the mod's tick: settings window and messages do not run | VISE too old or failing | `src/plugin/plugin_main.cpp` |
| `CORE-W03` | the last game session did not end normally | the game crashed or was killed (Task Manager) | `src/game/log.cpp` |
| `CORE-W04` | the mod's tick ran longer than 3 s: the game waited for it | a slow step (named in the line) or a lock held by another thread | `src/game/safe_lock.cpp` |
| `CORE-W05` | a lock was asked for again by the thread holding it: the mod went on instead of waiting | a hook called back into the mod while it held its lock | `src/game/safe_lock.cpp` |
| `CORE-W06` | a thread of the mod did not stop in time at the unload: the unload went on without it | the thread waits on the network, a file or the game (named in the line) | `src/game/thread_stop.cpp` |
| `CORE-W07` | a file of an earlier version could not be moved into the mod's folders: it is used where it is | the file is open in another program, or no rights to write there | `src/plugin/folder_migration.cpp` |
| `SHOP-W01` | a style asks the shop for its own kits in a loop | how that style is sorted in the game's tables | `src/shop/native_aliases.cpp` |
| `SHOP-W02` | the mod's logo was dropped from the game's picture store | memory pressure in the game | `src/plugin/plugin_main.cpp` |
| `SHOP-W03` | the shop menu could not be moved off a tile | end of the list both ways | `src/styles/hair_variants.cpp` |
| `SHOP-W04` | NPC styles were left out of a shop row: their kind does not match the game's items of their kit category | a style filed under the wrong group, or a kit category the mod reads wrong | `src/shop/native_hooks_lists.cpp` |
| `SHOP-W05` | a purchase the shop started without a press of the player was refused | the game's menu took a confirm right after the mod's own menu keys or the click that brought the window back | `src/shop/native_aliases.cpp` |
| `STYL-W01` | kept NPC styles could not be put back on after a load | the character was not ready or the kits were not loaded in time | `src/styles/kept_styles.cpp` |
| `STYL-W02` | the game's purchase record type was not found | first start without a shop visit yet | `src/styles/kept_styles.cpp` |
| `STYL-W03` | older NPC make-ups or nails could not be used up | the inventory did not answer | `src/styles/kept_styles.cpp` |
| `STYL-W04` | a style could not be removed | the game kept the item worn | `src/styles/kept_styles_removal.cpp` |
| `STYL-W05` | tied-back hair could not go into a shop preview | the hairstyle's kits were not loaded | `src/styles/kept_styles_tied_hair.cpp` |
| `STYL-W06` | the player's look could not be read for the worn styles list | loading screen or no player yet | `src/styles/worn_styles.cpp` |
| `STYL-W07` | the tattoo studio menu could not be moved off a tile | no direction reached another tile | `src/styles/tattoo_camera.cpp` |
| `STYL-W08` | a style was not taken into the inventory place the game named: booked by its pathset instead | the game refused the place (the style is held, but may not be worn after a load) | `src/styles/kept_styles.cpp` |
| `STYL-W09` | the scripts' use record type was not found in the game's memory | the save's scripts were not up yet; a removed style stays in the inventory until a shop shows the record | `src/styles/kept_styles.cpp` |
| `STYL-W10` | a removed style could not be taken out of the inventory | the use record type is not known yet: the style stays owned in this save | `src/styles/kept_styles_removal.cpp` |
| `STYL-W11` | the game's ped pool could not be read: in a shop only the NPCs near get other styles | a game update moved the pool, or its size fields look wrong (named in the line) | `src/styles/kept_styles_shop_priority.cpp` |
| `STYL-W12` | an NPC lost kits besides its old style when the mod gave it a stand-in: they are put back | the copy of the NPC's look the stand-in went into lacked them (the line names the kits) | `src/styles/kept_styles.cpp` |
| `STYL-W13` | the nail salon's camera on the feet could not be made | the game refused a scripted camera | `src/styles/kept_styles_toenail_camera.cpp` |
| `RAND-W01` | the random look's face camera could not be made | the game refused a scripted camera | `src/styles/kept_styles_face_camera.cpp` |
| `RAND-W02` | the clothes could not be saved: nothing was taken off for underwear | the outfit was not readable | `src/styles/kept_styles_underwear.cpp` |
| `CONV-E01` | esconvert.exe could not be started | file missing (converter\esconvert.exe) or blocked by antivirus | `src/fit/convert.cpp` |
| `CONV-E02` | the game folder was not found: nothing can be converted | an unusual install; set [Convert] game_folder= in the ini | `src/fit/convert.cpp` |
| `CONV-E03` | the conversion stopped with an error | see convert_errors.txt beside the ini | `src/fit/convert.cpp` |
| `CONV-W01` | esconvert could not be tied to the game: it may outlive a game crash | Windows refused the job object | `src/fit/convert.cpp` |
| `CONV-W02` | measuring a kind of style failed | see convert_measure_errors.txt | `src/fit/convert.cpp` |
| `CONV-W03` | the short run for reported styles could not start | esconvert.exe missing or blocked | `src/fit/convert.cpp` |
| `FIT-E01` | the game cannot open a converted file: the game's own model is used for it | the file is damaged or was deleted while the game ran | `src/fit/body_fit_guard.cpp` |
| `FIT-W01` | converted styles are off for this version: the last session crashed while a converted file was loading | a crash while the game loaded a converted file (up to 30 s after the mod switched one on, or inside one of the mod's converted-file hooks), or two sessions in a row that ended without a close or crash the mod saw | `src/plugin/plugin_main.cpp` |
| `FIT-W02` | the game's file opening (CreateFileW, else CreateFile2) was not found: converted files are not checked | a runner that loads the game in another way | `src/fit/body_fit_guard.cpp` |
| `FIT-W03` | a copy of a converted style for the other character could not be registered: that character shows the game's own model of it | the original model has no entry in the game's asset list, or the game did not take the file | `src/fit/copies.cpp` |
| `FIT-W04` | the last session crashed or ended unseen, not while a converted file was loading: converted styles stay on | a crash elsewhere in the game or the mod, or the game was ended from outside (the second such unseen end in a row gives FIT-W01) | `src/plugin/plugin_main.cpp` |
| `UI-W01` | the game's alert could not be shown: the message went to another place | a menu was open | `src/ui/notify.cpp` |
| `UI-W02` | the banner picture could not be decoded: the window shows without it | damaged mod file | `src/ui/mod_gui.cpp` |
| `UPD-W01` | GitHub could not be reached: no update check this time | offline, firewall or a timeout | `src/plugin/update_check.cpp` |
| `UPD-W02` | GitHub's answer had no release tag | GitHub changed its answer or limited the requests | `src/plugin/update_check.cpp` |
| `UPD-W03` | the update check's thread could not start | Windows refused a new thread | `src/plugin/update_check.cpp` |
| `UPD-W04` | the update's Setup was not downloaded | offline, GitHub busy, or the update folder not writable | `src/plugin/auto_update.cpp` |
| `UPD-W05` | the update was not downloaded: the release gives no SHA-256 or is not the mod's own | the release was made without GitHub's file hashes | `src/plugin/auto_update.cpp` |
| `UPD-W06` | the present files could not be backed up: the update was not started | a file is locked or the disk is full | `src/plugin/auto_update.cpp` |
| `UPD-W07` | an update chosen in the menu was not installed | the Setup could not write the files or was ended (see `update\install.log`) | `src/plugin/auto_update.cpp` |
| `UPD-W08` | the update could not be installed while the game runs: the old files were put back | a file was locked or the Setup failed (see `update\install.log`) | `src/plugin/auto_update.cpp` |
| `UPD-W09` | the update was installed while the game runs but VISE did not swap it in: restart the game | VISE's plugin watch did not react | `src/plugin/auto_update.cpp` |
| `UPD-E01` | the downloaded Setup does not match GitHub's SHA-256: deleted, nothing installed | a broken download, or the file was changed on the way or on disk | `src/plugin/auto_update.cpp` |
| `UPD-E02` | the Setup could not be started | the antivirus or Windows blocked it | `src/plugin/auto_update.cpp` |
| `INST-W01` | a mod known to clash with ExtendedShops is installed (the line names the file and why) | an old or second copy of the mod, or a loader that fights VISE (tools/installer/conflicts.ini) | `src/plugin/install_check.cpp` |
| `INST-W02` | the install check found a problem: VISE missing or too old, or a file of the mod missing | an install by hand that left a file out, or an old VISE | `src/plugin/install_check.cpp` |
| `INST-W03` | files of the fitted styles are missing | deleted or moved by hand, or a cut-off fitting | `src/plugin/install_check.cpp` |
