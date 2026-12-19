# Met probe (developer tool)

Playing as another character with `play_as_met_only=1` (preset Immersive) offers only characters the player has met.
"Met" is the game's own list of discovered names ([notes](notes/dressing.md#characters-the-player-has-met-2026-12-19-122-dev2371-to-dev2581)).
The probe shows what the game answers for every character the mod knows of, to check that list against the story.

Only with `developer=1`. Drop an empty file `met_probe.request` beside `ExtendedShops.ini` while in the world; within
two seconds it is read and deleted, and `logs\styles.log` gets one line per ped near the player (its name asked with
the kinds 0 and 1 going in) and one per listed character:

```
dev: met probe: ped near 95FDE9269319160E name <hash> kind 0-><kind> known 1000 label <label> "Raina"
dev: met probe: cs_vicki 63073D1EE4A0783A name 00000000 kind 0->0 known 0000 label 00000000 ""
```

- `name`: the discoverable name (`PLAYER::GET_DISCOVERABLE_NAME_HASH_AND_TYPE_FOR_ENTITY` for a ped; for a listed
  character the name learnt from its ped, 0 while none of its peds was near). By model
  (`_GET_DISCOVERABLE_NAME_HASH_FOR_MODEL`) the game answered 0 for all 117 models (dev.2432).
- `kind`: what went in and what the game gave back.
- `known`: `PLAYER::_GET_HAS_PLAYER_DISCOVERED_CHARACTER_NAME_SP` for the kinds 0, 1, 2 and 3.
- `label` and the text: the name the HUD shows (`PLAYER::_GET_DISCOVERABLE_LINKED_NAME_HASH`).

Code: `probe_if_asked` in `src/styles/kept_styles_met.cpp`.
