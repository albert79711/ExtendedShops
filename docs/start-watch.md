# Start watch (developer tool)

Some game starts end with "couldn't load" when the title loads the last saved game by itself, while picking the same
save by hand right after works. The start watch shows what ExtendedShops does from the game's start until a saved game
was loaded, so a good start and a bad start can be laid side by side.

It runs only with `developer=1` and `[Developer] start_watch=1` (the default with `developer=1`), and never after a hot
reload. Code: `src/dev/start_watch.cpp`, the call counting `src/game/hook_count.cpp`.

## What it writes

`plugins\ExtendedShops\logs\start.log` (area `start`), times since the mod started (`+12.345 s`):

| Line | Meaning |
|---|---|
| `start watch: the mod started on thread N` | the mod's start; every later time counts from here |
| `start watch: N hooks counted` | the hooks are in place |
| `first call: hook <name> on thread N, +t` | the game called this hook of the mod for the first time (read every 10 ms) |
| `first call: <area>: <name> on thread N, +t` | the first call the mod made into the game (or a marked hook ran) with this name |
| `event: ...` | the mod's own steps: its first tick, NPC style templates worked out, the game reads a saved game (first item definition lookup), body fit's first early pass, the item tables extended |
| `second to +t | ticks xN | hooks: ... | calls: ...` | one line per second in which something happened, with the counts of that second |
| `start watch ends +t` and the table under it | every hook (calls, first call, threads, or "never called") and every call into the game |

It ends 30 s after the item tables were extended (a saved game was loaded), or 5 minutes after the start.

## How it counts

Each hook gets a small stub in front of its detour: it notes the calling thread, adds one to a count and jumps on to the
detour. The detours themselves stay as they are. The mod's calls into the game are counted through their marks
(`game/game_call_mark.hpp`). After the watch ends the stubs go on counting (a single add per call) until the game ends.

## Reading it

Compare a bad start with a good one, next to `vise.log` ("save blob: ... read by the title") and the area logs: which
hooks and calls came before the automatic load failed, on which thread, and whether the bad start had any the good one
had not.
