# Logs and log codes

ExtendedShops writes its logs to `bin\plugins\ExtendedShops\` (since 1.0.35):

| File | What is in it |
|---|---|
| `ExtendedShops.log` | The session's header (version, runner, VISE, game build, settings), the core of the mod, and every warning and error of every part |
| `logs\<area>.log` | Everything of one part: `shop`, `styles`, `random`, `convert`, `fit`, `ui`, `update`, `dev`, `reload` (what a hot reload hands from one copy of the mod to the next), `record` (the developer recorder, below), `install` (the install check), `start` (the developer start watch, [start-watch.md](start-watch.md)), `shots` (the developer screenshot scenes, [screenshot-scenes.md](screenshot-scenes.md)) |
| `logs\summary.txt` | Per game start: lines per level and part, every code seen (how often, first and last time), how the last session ended. Rewritten every 30 s, a second after any warning or error, when the game closes, and at a crash (`ended: crash at ...` with the module and offset). Its `last game call:` line names the game function the mod called last, or the hook of the mod the game was in (below) |
| `dev\anim_seen.tsv` | Developer anim probe (`developer=1` and `[Developer] anim_probe=1`): the game's facial clips, moods, animation dictionaries and scenarios, each once ([screenshot-scenes.md](screenshot-scenes.md)) |
| `dev\model_probe.txt` | Developer model probe (`developer=1`): what a mod that swaps the player's look, head or model changed on the played ped, one block per change ([model-probe.md](model-probe.md)) |
| `dev\model_probe_bones.txt` | Developer model probe (`developer=1`): the played ped's skeleton, rest and current pose of the bones its body controls move ([model-probe.md](model-probe.md)) |
| `dev\ExtendedShops_ui_trees.txt` | Developer menu trees (`developer=1`): every menu layout tree the game reads, to find the shop's tile row ([ui-trees.md](ui-trees.md)) |
| `converter\faces\face_<head kit>.txt`, `own_1.txt` / `own_2.txt` | A face another mod gave a lead and the leads' own faces (Lucia 1, Jason 2): every body bone in the ped's space, the converter's input for a face set (`src/fit/face_sets.cpp`) |
| `converter\faces\<head kit>\` | The set of the lead's styles fitted to that face (its own converted.txt, converted\, copies\, journal, progress, `set_done.txt` once its run ended well); `faces\worn.txt` names the set each lead wore last; `faces\names.txt` the name of a face (`<head kit> <name>`, read from Modmee's character file) |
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

Moved to [notes/look-loss-log.md](notes/look-loss-log.md).

## The test state line (developer=1 only)

`logs\dev.log` gets `dev: test state: loading=0 model=3F959856 shop=1 tile=451662A6 kind=npc count=0 worn=0` whenever
one of these changes: loading screen, played model, a shop's menu open, the tile with the focus, what it is (`npc`,
`garment`, `remove`, `game`, `none`) and whether the played inventory holds and wears it. Test scripts wait for that line
instead of a fixed time (`src/dev/test_state.cpp`).

## The developer recorder (developer=1 only)

Moved to [notes/recorder.md](notes/recorder.md).

## Codes

Moved to [notes/log-codes.md](notes/log-codes.md).
