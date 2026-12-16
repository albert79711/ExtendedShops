# Screenshot scenes (developer)

Only with `developer=1`. A side panel in the game, in the place and look of the random look's panel
(`src/styles/kept_styles_shots_panel.cpp`; not in the mod window, so the game stays in view):

| | Controller | Keyboard |
| --- | --- | --- |
| Open / close | R3 + D-pad left (the random look's hold button, while random mode is off) | Ctrl + Shift + P |
| Move | D-pad up / down | Arrow up / down |
| Change (Pose, Mouth open) | D-pad left / right | Arrow left / right |
| Select | A or X | Enter |
| Close | B | Backspace or Esc |

While the panel shows, the pad's buttons do not reach the game. It closes when random mode goes on or a shop opens
(the same place on the screen). Each row makes one situation of the mod's pictures in the game; the scene stays until
the next one or **End the scene**. The panel's top lines say which scene and pose are on.

| Row | What it does |
| --- | --- |
| Same style: Jason and Lucia | The other character is brought beside you; both get the same NPC hairstyle, hair colour, beard and beard colour, picked anew at each press, and brows `FEA19074` and lashes `28F74D48` (of the copies loop test, [copies-loop-test.md](copies-loop-test.md)) |
| Same style: with four NPCs | The same, and four NPCs (female and male in turn, random ambient or gang models of the NPC style table, new ones at each press) appear in a half circle in front of you with those styles; they stand still |
| Combined make-up | One NPC make-up of each layer (face, eyes, lips, cheeks: appearance pages 11 to 14) on your character, picked anew at each press, from styles NPCs of your character's body wear where there are enough |
| Face tattoo and piercings | One NPC face tattoo (page 20; else one of the studio's Head & neck row) and three NPC piercings of different kit categories, from styles NPCs of your character's body wear where there are enough |
| Next hairstyle and colour | A random NPC hairstyle and NPC hair colour, another one at each press |
| Green afro | The afro with the NPC hair colour Green `88C2987D` |
| End the scene | Takes the scene's styles off, both characters get the look they had before, the spawned NPCs are deleted |
| Pose | Left / right picks one of ten of the game's own scenarios (arms crossed, flirty, selfies, smoking, cheering, dancing ...), select plays it on your character and, in the two "Same style" scenes, on the other character too; "None" ends it (`TASK_START_SCENARIO_IN_PLACE_HASH`, as the game's scripts start `stand_generic`; `CLEAR_PED_TASKS`) |
| Mouth open | Your character keeps the mouth open: the barber's facial clip the random look plays for grillz |
| Show a sample message | The mod's small message window with the hot reload text |

How it works (`src/styles/kept_styles_shots.cpp`): the characters' looks are saved first; a rolled style not in the
game's kit store is asked for at once and the dressing waits for it (at most 10 s). The four NPCs spawn at the same time,
and all peds are dressed at the same time, each through
a copy of its look with the scene's kits in it (the dressing the copies loop uses, `kept_styles_test_dressing.cpp`).
A scene with the same characters and no NPCs only swaps the styles (the old ones are taken off first, since putting a
look on only adds kits; a kit the game does not take for a body is left out and named in the log). Any other scene,
and each press of the scene with NPCs, ends the one on now first: the NPCs are deleted and new ones spawned, as
taking styles off a spawned woman took her clothes too. Picks come only from styles the
game has loaded (`random_style_usable`), and copies left out of the shops are skipped.

Nothing goes into the inventory or the kept list, so a load or a character switch dresses the characters as before.
End the scene before saving the game, and before a hot reload: the scene is not handed over, its styles and NPCs
would stay.

`logs\shots.log` names every scene with its kits and, a second after the dressing, which of them each ped wears
(`scene: Lucia: 804836C5 on; C845A4DF MISSING; (52 kits worn, 50 before the dressing)`; a spawned NPC is dressed
only once the game has put its clothes on, its worn kits unchanged for 1.5 s, at most 8 s after the spawn). The NPC
guard leaves the spawned NPCs alone. The small window says when a scene is on, and how many styles are
missing.

Poses and the open mouth end with **End the scene**. A pose also ends when you move.

## Expressions: the anim probe

The names of the game's facial moods and expressions are in no script or list we have. With `developer=1` and
`[Developer] anim_probe=1` in the ini (default 0; it switches the wide trace's hooks on, so the game runs a little
slower), every different call of the game's own code to `PED::PLAY_FACIAL_ANIM`, `PED::_SET_PLAYER_FACIAL_MOOD`,
`PED::_PUSH_MOOD_ON_PED`, `PED::_PUSH_TEMPORARY_MOOD_ON_PED`, `ENTITY::IS_ENTITY_PLAYING_ANIM`,
`STREAMING::REQUEST_ANIM_DICT` and `TASK::TASK_START_SCENARIO_IN_PLACE_HASH` is written once to
`plugins\ExtendedShops\dev\anim_seen.tsv` (time, native, the arguments that name clip, dictionary, mood or
scenario, in hex); `logs\shots.log` counts them. Play a while with it on (phone calls, cutscenes, shops, NPCs
talking), then the clips found are tried on the player; those that show an expression become a choice in the
panel. The probe is removed once it has given its answer.

## Glasses

The panel's Glasses row works while a scene holds the two characters: left / right picks their own glasses, none,
or another pair an NPC near the player wears (one of the played body first, a new one at each press); select puts it
on. `logs\shots.log` names what came off and went on (`glasses: ...`). The scene's end gives the own pair back.
