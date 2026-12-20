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
