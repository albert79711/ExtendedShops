# Shop open probe (developer tool)

Research for opening a style shop without walking to it, and later for a shop or a stand of the mod's own: which
script and which call start a shop visit. The shop's own script (program `9866AF61`) builds the visit from the
script library (`08D17348`), but what hands it the open request goes through a method table that no decompiled
script shows. The probe looks at it in the running game.

Only with `developer=1` (the wide trace's black box needs `[Developer] purchase_trace`, on by default with it). Drop
an empty file `shop_open_probe.request` beside `ExtendedShops.ini` while in the world, then walk to a barber or a
studio, sit down and open the menu; leave as usual. Within a second the file is read and deleted, and `logs\shop.log`
gets Debug lines:

```
dev: shop open probe: armed: 41 script threads (id:name) 7:71BD9CF7 2A:9866AF61 ...
shop open black box: a style shop's menu was found open (shop open probe) -- the game's native events of the last 15 s (...):
  box -14210 ms PLAYER::_ADD_INTERACTION_OPTION(...)
  ...
shop open black box: end
dev: shop open probe: menu open: ... script threads (id:name) ...
dev: shop open probe: menu open: started since the last list: ...
dev: shop open probe: menu open: ended since the last list: ...
dev: shop open probe: menu closed: ...
dev: shop open probe: over
```

The threads are listed as the game's scripts walk them (`SCRIPT_THREAD_ITERATOR_*`, `GET_NAME_OF_SCRIPT_WITH_THIS_ID`
gives the script's name hash). The black box holds the game's native events of the 15 s before the menu was found
open (the first preview); calls of natives about interactions, activities, script events, script starts and shops
are kept for every new set of arguments, not only once a second. One request covers one visit. Removed once
answered; what it shows goes into `docs/notes/shops.md`.
