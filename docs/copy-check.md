# Sort styles and Find copies

Both tools start from the mod window's **Sort & check** page (since 1.1.0-dev.150, for every player; before that
they were developer tools in the random look panel). The guide's [Sort & check](guide.md#sort--check) says what they
are for; this page lists what they compare and every button. Each tool runs inside random mode: the menu turns it on,
and <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd> ends the tool and random mode together, so the look of before comes
back. **Export my sorting** writes `category_fixes.txt` and `copy_check.txt` into one file in
`plugins\ExtendedShops\exports`; `tools/gen_default_category_fixes.py <repo> <export>` makes its category fixes the
mod's default (`src/generated/default_category_fixes.hpp`).

## What it compares
- **D groups**: NPC styles whose kit data is byte for byte the same as another style's
  (`tools/gen_identical_styles.py` -> `src/generated/identical_styles.hpp`, list in
  [styles/identical_styles.md](styles/identical_styles.md)). With `compare_identical=1` (developer=1) they also stand together at
  the front of their NPC tab, each tile named with its group (`· D12`). The proven copies the mod leaves out
  (`shop/style_copies.hpp`, [styles/proven_copies.md](styles/proven_copies.md)) are then back in the shops and in
  these groups, to look at them beside their original.
- **U1 / U2**: one style of every beard colour group whose colour preset the game never sells, U1 the moustache
  colours (page 6), U2 the beard colours (page 4), to compare across groups.
- **H groups**: per 3D model, the game's hairstyle and the NPC hairstyles that use the same model (the hair
  variants, `src/generated/hair_duplicates.hpp`). The game's hairstyle shown is one the character owns when there is
  one, else the first.

## How to use it
Sort & check -> **Find styles that look the same** (panel title "Find copies"). Each style of the group goes on the character through the
random look's own roll, so the look of before comes back when random mode ends and nothing is kept.

| Pad | Keys | |
|---|---|---|
| left / right | arrows | next / previous style of the group |
| up / down | arrows | other group |
| A / Cross | Enter | same (in U1/U2: every group of the list but the outliers same) |
| X / Square | Del | different (in U1/U2: mark the style shown as an outlier, again to undo) |
| Y / Triangle | Space | play the group round and round (2.5 s each once worn), again to pause |
| LB / RB (L1 / R1) | Page up / down | move the NPC style shown one place up / down in its group or list, U1/U2 included (the game's style stays first) |
| B / Circle | Esc | back to the random look |

- About a second after each switch the panel says whether the style is really worn and whether another style of
  the check of that kind is still on; the others of its kind come off before each switch.
- Game styles the character does not own are put on directly (their kits go into every dressing like a developer
  test style) and come off with the next switch; nothing is bought or booked.
- Styles the appearance table does not know get their kind from the kit tables.
- Beard and moustache colours are always shown on the same beard (first NPC beard, page 3) or moustache (first NPC
  moustache, page 5), whatever the character wore before.
- The head stays straight ahead while the check runs (look-ats cleared, head IK off; back on when it ends).
- The camera turns to the face for everything but tattoos and nails; grillz open the mouth; tattoos are shown in
  underwear (switched off again when the check leaves tattoos, unless it was on before).

## Sort styles
Sort & check -> **Sort styles into the right tabs** (panel title "Sort styles").
The NPC styles are shown one kind at a time, as the shop tabs file them: **Hairstyles** (Short, Medium, Long,
Braids, Buns, Ponytails, Dreads, Afro, Mohawk), **Hair colours** (the colour families), **Beards** (beard or
moustache), **Piercings** (set, earring, nose, lips, brows, other), **Moustache colours** and **Beard colours**
(not sorted, black, brown, blonde, red, grey & white, green, blue, other: the mod knows no colour of them by itself,
so they all start in "Not sorted"). It opens again on the kind left last. The panel names the kind open now in capitals
and lists every kind of the list; the cursor starts on the kind the style shown is filed under.

| Pad | Keys | |
|---|---|---|
| up / down | arrows | pick a kind in the list |
| A / Cross | Enter | file the style shown under the kind picked (or keep it), then the next style goes on |
| left / right | arrows | other style without filing |
| LB / RB (L1 / R1) | Page up / down | open another kind (the next list after the last kind of one) |
| X / Square | Del | turn the camera round the character a quarter (front, left, back, right) |
| Y / Triangle | Space | play through the kind, again to pause |
| B / Circle | Esc | back to the random look |

- Under the list a line says in plain words what belongs in the kind picked.
- The list marks where the style is filed (`filed here`, `(fixed)` when that is a correction) and the mod's own kind.
  A moved style stays in the kind open until the next start; filing it under the mod's own kind removes the
  correction.
- The corrections go to `category_fixes.txt` beside the ini at once (`<list> <kit> <kind>`, e.g.
  `piercing 1A2B3C4D Earring`). It is read at every game start, also with `developer=0`: the barbers' and studios'
  tabs and the random look's hair colour row file the styles by it. The shop rows are put together once per game,
  so a correction shows in the shop after a restart.
- `sort_check.request` beside the ini runs it without the pad: started, one step, the style moved to the next kind
  and back (no correction left), ended (lines `copy check: self test` in `logs\random.log`).

## The copies the mod removes (developer=1)
- Sort & check page, right column, row "Check the copies the mod removes" (only with `developer=1`): the same panel,
  but only the proven copies of `generated/proven_copies.hpp` (beard and moustache colours, hair colours, a few
  hairstyles). One group `R<n>` per style that stays, that style first (the game's when it is one), then its copies
  marked `(removed)`; groups ordered by kind. Shown even though the shops leave them out; players keep them out.
- A = same, X = different, Y plays the group; verdicts go to `removed_copies_check.txt` beside the ini (not into
  `copy_check.txt`). A "different" there means the copy must go back into the mod (generator).

## Files
- `copy_check.txt` beside the ini: every group with its verdict (`same`, `different`, `open`) and the outliers of
  U1/U2. Read back when the check starts, so nothing is lost; delete it (or keep only its first line) to start over.
- Each group's line lists its styles in the order shown; a moved order is read back from it at the next start, and
  the line `Order moved (LB/RB):` names the groups moved by hand (meant as the display order of the variants later).
- What the check does goes to `logs\random.log`, lines starting with `copy check`; when a start does nothing, the
  line says why.
- `copy_check.request` (any content) beside the ini runs it without the pad: random mode on if it was off, the check
  started, one step to the next style, then both ended again (lines `copy check: self test`).
