# Screenshot scenes (developer)

Only with `developer=1`. The mod window then has a page **Screenshots** after Sort & check. Each button closes the
window and makes one situation of the mod's pictures in the game; the scene stays until the next one or
**End the scene**.

| Button | What it does |
| --- | --- |
| Same style on Jason and Lucia | The other character is brought beside you; both get afro `804836C5`, beard `C845A4DF`, brows `FEA19074` and lashes `28F74D48` (the styles of the copies loop test, [copies-loop-test.md](copies-loop-test.md)) |
| Same style on Jason, Lucia and four NPCs | The same, and four NPCs (female and male in turn) appear in a half circle in front of you with those styles; they stand still |
| Combined make-up | One NPC lipstick, eyeshadow, eyeliner and blush (appearance pages 11 to 14) on your character, picked anew at each press |
| Face tattoo and piercings | One NPC tattoo of the studio's Head & neck row and three NPC piercings of different kit categories |
| Next hairstyle and colour | A random NPC hairstyle and NPC hair colour, another one at each press |
| Green afro | The afro with the NPC hair colour Green `88C2987D` |
| End the scene | Takes the scene's styles off, both characters get the look they had before, the spawned NPCs are deleted |
| Show a sample message | The mod's small message window with the hot reload text |

How it works (`src/styles/kept_styles_shots.cpp`): the characters' looks are saved first; each ped is dressed through
a copy of its look with the scene's kits in it (the dressing the copies loop uses, `kept_styles_test_dressing.cpp`).
A scene with the same peds as the one on now only swaps the styles (the old ones are taken off the peds first, since
putting a look on only adds kits); a scene with other peds ends the one on now first. Picks come only from styles the
game has loaded (`random_style_usable`), and copies left out of the shops are skipped.

Nothing goes into the inventory or the kept list, so a load or a character switch dresses the characters as before.
End the scene before saving the game, and before a hot reload: the scene is not handed over, its styles and NPCs
would stay.

`logs\shots.log` names every scene with its kits and, two seconds after the dressing, which of them each ped wears
(`scene: Lucia: 804836C5 on; C845A4DF MISSING;`). The small window says when a scene is on, and how many styles are
missing.
