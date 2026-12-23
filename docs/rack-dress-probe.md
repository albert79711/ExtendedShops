# Rack colour dressing probe (developer)

With `developer=1`, `[Developer] rack_dress_way` picks how a rack colour (Page Up / Page Down on a clothing rack
tile, or a garment whose kit came late) is put on the store's preview ped. It is read at every dress, so the value
can be changed in the ini while the game runs.

| Value | What the mod does |
|---|---|
| 5 (default) | a copy of the store's own preview ped's look (the ped it dresses with `_ADD_INVENTORY_ITEM_TO_PED`): old garment out, new kit in, loaded, its outfit request applied to that ped (gone when the menu closes) |
| 4 | the store's own look of the tile edited the same way, loaded again and applied to the store's ped |
| 2 | the store's own order: the preview ped's look copied, old garment out, new kit in, the store's last `_FORCE_APPLY_OUTFIT_AND_OVERRIDES_FROM_COLLECTION_TO_PED` call made again with that look at once, the look let go |
| 0 | the same look handed to the game's collection load first, the call made once its outfit request has loaded |
| 1 | as 0, with `_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED` (no overrides) |
| 3 | as 0, with `INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED` (shows the garment but it stays on the lead after the menu closes: comparison only) |

Lines in `logs\shop.log`: `rack colours: X put on the preview the store's way, called (answer N)` for 2,
`rack colours: X put on the preview in place (way W, answer N) after T ms` for the others.

The ped the player sees at a rack is the store's own, made at every opening; the lead gets only a hidden
`_FORCE_APPLY_OUTFIT_AND_OVERRIDES_FROM_COLLECTION_TO_PED` (round 4127: ways 0, 1 and 2 changed nothing on screen).

## Owned garments in the wardrobe (developer)

With `developer=1`, an empty file `hold_owned_garments.request` beside the ini makes the mod hold, for the rest of
the session, the NPC outfits that bring the kits of every NPC garment the played character owns. It answers whether
the wardrobe leaves bought garments out only because their kits are not in the game's kit store. Lines in
`logs\styles.log`: `hold probe: owned NPC garment X, its outfit is held for the session (kit in store now: yes/no)`
and `hold probe: N owned NPC garments held`.

The stored look of a big body (playing as a character) is researched in `logs\fit.log` (Debug):
`dev: copies: stored kit X, ped entry ...` shows the ped's list entry of each own kit the save gets as the game's kit.

`lookup_callers.request` with up to four item keys (hex) logs in `logs\shop.log`, for 3 minutes, each code place
that looks one of them up in the item tables: `dev: lookup callers: A|B lookup of X from RVA`, once per place and
key. With a game garment the wardrobe lists, opening the wardrobe names the code that builds its list.
While that watch runs, `logs\shop.log` also gets the wardrobe's inventory item collections:
`dev: item collection made with filter: ... filter <16 words>` and `dev: item from collection C index N: ... record <16
words>` (only watched keys, NPC garments and every 100th index; at most 600 lines a session).
The watch takes up to eight words (item keys or the low word of an inventory instance) and also writes every call
of a traced native (wide trace / recorder hooks) whose arguments, or the first 0x20 bytes an argument points to,
hold one of them: `dev: watched word NATIVE(args) -> answer, word W in arg N, points to ...` (item natives after they ran, with the 0x20 bytes the argument points to; collection reads left out; at most 1500 lines a session).
An alias-hooked native whose first argument is a watched key also writes its answer and the record it filled out:
`dev: watched item X: NATIVE -> answer, record <32 words>` (at most 200 lines a session).
`fillout_as_template.request` (any content) gives, for the rest of the session, an NPC garment's
`ITEMDATABASE_FILLOUT_ITEM_INFO` record the 64-bit hash in cell 2 of its template's record (the one cell besides the
key where a bought NPC garment differs from a game garment): `dev: fillout as template: garment X got cell 2 ...`.
Since 4178 the listed game shirt Vintage Alpha Gas always lends its cell (a template carries the garment's own).
Lock tests of a watched key (UNLOCK_IS_UNLOCKED, UNLOCK_IS_VISIBLE, UNLOCK_IS_UNLOCK_FLAG_SET, _UNLOCK_IS_LOOTABLE) write the game's answer and the one the mod hands on: `dev: watched lock test ...`.
The request also writes each key's entry in the four item tables the mod extends (`dev: item table ...`), where each key sits in the inventory (`booking: place of ...`) and what the wardrobe's slots A037E99F, 31EF8D0C, 671DF70D, 1078A25F (and the first key's own slot) hold under that parent: `dev: wardrobe slot ...`.
The collection lines and `dev: watched item` name the calling script (`by script X`, its program hash).
`dev: watched word` lines are written once each (a repeat with the same arguments and answer is left out), at most 5000 per loaded copy; any word of up to eight given (for example both halves of a record's cell 2) is watched, not only item keys. `dev: watched item` shows 0x100 bytes of the filled record.
The request also looks for the shop catalog's table item key -> wardrobe shelf group (Vintage Alpha Gas F40317DB -> 8ED27279, Shirts > Casual) behind the two item database objects: `dev: shelf table? object X +OFF: N pairs ...`, or `dev: shelf table: no pair ...`.
`look_trail.request` (up to eight kits, hex) runs the same watch for as long as the file is there (it is not deleted),
so it also covers a game start and a save load: put it in, restart, load. A collection a watched kit goes into is
watched from then on: `dev: look trail: kit X goes into collection C ...` in `logs\styles.log`, its copy into a
character's stored outfit `dev: look trail: collection C copied to a stored outfit (...)` in `logs\fit.log`, and every
call that names it (applied to a ped, items taken out) as a `dev: watched word` line. Delete the file to end it.
`look_without.request` (kits, hex) takes those kits off the played lead's look at once and keeps them out of every
look the mod dresses for the rest of the session (`dev: look without: ...` in `logs\styles.log`): to find which kit
draws a piece by taking it off. An empty list needs a game restart.
`hash_scan.request` (one value per line, hex) walks the game's readable memory once and logs every place of a 64-bit value; a line with two 32-bit words `KEY VALUE` logs every KEY with VALUE at most 64 bytes (or a third, decimal number of bytes, up to 1024) before or after it (`hash scan: pair, value at N bytes from the key`), for tables whose layout is not known.
While the request watches, every bundle native the game's scripts call (`_ITEMDATABASE_IS_BUNDLE_VALID`, `_GET_BUNDLE_INFO`, `_GET_BUNDLE_ITEM_COUNT`, `_GET_BUNDLE_ITEM_DATA`, ...) is logged once per distinct call with the 0x40 bytes behind each pointer argument: `dev: bundle call ...`.
