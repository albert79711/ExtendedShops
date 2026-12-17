# The developer recorder

Part of [Logs and log codes](../logging.md).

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
