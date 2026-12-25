# Menu trees (developer tool)

The game builds its menus from layout trees: elements with a name, attributes and children (`rage__fwuiPanel`,
`rage__fwuiStackPanel`, text leaves such as `Name` or `Texture`). The shop script only fills lists of tiles and is
told which tile has the focus; where the tiles stand and how the D-pad moves between them is in such a tree. This
tool writes the trees, to find the shop's tile row and what it can be changed to (several columns instead of one
row).

It runs only with `developer=1` (`[Developer] ui_trees=0` turns it off), reads through `ReadProcessMemory` and never
changes anything. Code: `src/dev/ui_research.cpp` (`shop_layout_research`), called from the layout parser detour in
`src/shop/native_hooks_ui.cpp` at the parser's outermost call only (it calls itself for nested lists).

## What it writes

From 45 seconds after the start (the parser reads all game data at boot) every tree that holds a `fwui` element goes
to `plugins\ExtendedShops\dev\ExtendedShops_ui_trees.txt`, at most 24 MB a session (the file starts anew above
32 MB), and one Debug line to `logs\ui.log`:

```
dev: ui tree 3: 812 elements, words: Shop Tile GRD_, root <Root> @000001F2... flags 00000000
```

The file has a header per tree (time, number, element count, the words found) and the tree, one element per line:
name, attributes (`key="text"` or `key=(kind)hex`), text leaves as `<Name>text</>`.

## How to read it

Open a shop, switch a tab, close it; repeat once. The trees whose time matches the shop's open in `shop.log` and
whose words name tiles are the shop menu; whether a second visit writes them again tells whether the menu is read at
every visit or once a session.

## The tile row as a grid (test)

The style shops' tile row is `GRD_Tile_Row > SP_List_And_ScrollBar > SV_List` (`rage__fwuiScrollViewer`, horizontal
scroll bar) `> SP_List` (`rage__fwuiVirtualizingStackPanel`, horizontal). The game's own full-list view shows the same
items (`shop_controller_menu.ItemSource`) in a `rage__fwuiVirtualizingWrapPanel` with a vertical scroll bar.

With `developer=1` the row's elements are also written raw (all 0x60 bytes each, numbers are no text leaves) under
`# ... tile row SV_List raw`, and `ui.log` gets `dev: tile row found`. `[Developer] tile_grid_test` changes the row
before the game reads the tree, in parts that can be tried one by one (add them up): `1` turns the row's sideways
scrolling off, `2` gives the panel the wrap panel's type, `4` gives its parameters the wrap parameters' type, `8` gives
the row's scroll viewer a fixed width as the game's own grid has it (`maxWidth` becomes `width`, `widthContentMode`
becomes `CONTENT_MODE_RAW`; without it the wrap panel wraps after every tile, one column), `16` makes the panel stretch to the viewer's width
(`HALIGN_STRETCH`, its text buffer swapped with the row's scroll bar container, which has it; fixed width alone left
one column in 1.2.2-dev.3501), `32` gives the viewer a fixed height so a long list scrolls instead of growing
upwards off the screen (the row sits at the bottom of the product panel): the viewer has no height leaf, so its
scroll bar container's `height` leaf is moved (relinked) under it (trading contents with the viewer's
`verticalAlignment` leaf instead stopped the game at the next shop visit, 1.2.2-dev.4026), and `heightContentMode` becomes
`CONTENT_MODE_RAW`. `64` lets up and down go to the tile below (with it the mod's NPC hairstyle variants are its own groups, not the
game's, and step with Page Up / Down, on a controller with the hold button + D-pad down: the game's variant tiles
keep up / down to themselves): the row's navigable behaviour has only
`NAV_FLAGS_INSTANT_SCROLL_ON_FOCUS_HINT`, the game's grid `NAV_FLAGS_WRAPPING_Y` (written over it in place). `128` gives
the description and counter grid above the row (`GRD_Description_And_Counter_Container`) the grid's width, so the
counter sits above the grid's right edge instead of the row's. `256` renames the row's `hScrollBarVisibility` to `vScrollBarVisibility` (same length and text, hash
`AAE66720`) instead of part `1`: without it the viewer did not scroll down, and the barber's list stopped at 19 of 51
(round 12, 4 columns). Alone that left sideways scrolling on: one long row again and a stop (80000003) seconds later
(round 13). So part `256` also turns it off with a second leaf the row lacks: the left arrow's numeric
`IgnoreWidthConstraintOnRawSize` leaf is renamed to `scrollHorizontally`, set to no and moved (relinked) under the
viewer's `ScrollViewerParams`. `512` sets the panel's `VirtualizationThreshold` (6 in the row) to
`[Developer] tile_grid_ahead` (0 = 6; five columns want 30): five columns stopped at tile 18 with 6 (round 15); 60 and 10 got past it but
stopped the game (80000003) when a second category opened in the same visit (rounds 29, 30; 4081: 6 stays at 18, 15
and 30 get past it, 30 shows three rows, all three stopped at the second category). The cause is the game's wrap
panel: before it has measured a tile of the new list it counts 0 columns and divides by them (C0000094 at
+0x2A38B55), then hits its own trap. With part `2` the mod hooks its column count (+0x2A38B70) and answers one column
instead of none until it has measured again. Its tile width is an estimate that came out a third of the real one with
five columns (down went a page of 15 instead of a row of 5, round 4082), so for the grid's own width the hook answers
the grid's columns (width / 236 px) and logs `dev: grid: the wrap panel counted N columns ... told M` when it differs. `tile_grid_width`,
`tile_grid_height` and `tile_grid_ahead` are read anew at every shop open, so a round can try values without a
restart. While the game's own full-list grid (`WRAP_Shops_Grid_View`) is read, ui.log gets
`dev: game grid: tiles made ahead ...; viewer width ...; padding ...` (its values, for comparison). With
`developer=1` the first traps the game hits itself (int3, 80000003, which its own handler turns into an exit) are
written to ExtendedShops.log as `dev: the game hit its own trap | ... | stack ...`, with the callers. `1023` does all (part `1` is then left out); a session that already ran part `1` or
`256` needs a restart. `[Developer] tile_grid_height` sets
the height (0 = 708, three rows; 472 showed two). With `63` (1.2.2-dev.4018) the grid showed in all three shops, 3 x 2,
but down went to the next tile and the counter stayed at the row's right edge. Up and down also switch a tile's
variants (hair variants, the game's own variant groups), so `191` (all but `64`) is the set to test first. With `31`
and width 712 the clothes shop showed three columns; the barber's long lists pushed tiles, name and price off the top,
the tattoo studio's grid sat partly above the screen. (A test that swapped in the game's own full-list grid viewer
was dropped: that tree is built anew at each shop open and freed after it is read.) The line then ends with `grid test N`, and for each part `side scroll off`, `panel wrap`, `parameters wrap` (or
`NOT changed` for a part that was not found). Every change is written into the game's own buffers (a shorter text over the old one; the
yes/no leaf's attribute in the old text's buffer): the game frees the menu source's strings itself, and a copy on the
mod's heap that it was handed (1.2.2-dev.3032, part 4) stopped the game when it freed it. Shared strings are never
written. Once changed, the row keeps the change until the game restarts, also with `tile_grid_test=0`.
The menu is read at every shop visit, so the switch takes effect at the next visit.

**Switching list and grid in an open shop (research):** the layout is read only when a shop opens (browsing tabs and
tiles reads nothing), so a switch needs the menu screen built anew. To find out whether that can happen while the
shop, its own ped and its camera stay, the parse that holds the tile row writes one Debug line per shop open to
`logs\ui.log`: `dev: menu with the tile row built on thread N, parser vtable ..., destination vtable ..., callers ...`
(game offsets `+RVA`; the vtables with their first six slots). It needs `tile_grid_test` or the tile row dump on.
Round 29 (1.2.2-dev.4034): the menu is built on a worker thread of its own (callers `+115DA8 ... +2215ECA`, thread
start), not on the script thread. The shop menu is the UI app `SHOP_MENU` (`4CE02008`): the scripts open it and close
it through its handle, and pick its page by shop kind. Closing the UI apps from code (`UIAPPS::_CLOSE_ALL_UIAPPS`, tried in 1.2.2-dev.4036)
leaves the shop cleanly, its ped goes after a second, but the menu is not built again: the switch needs a new visit.

**Crash of 1.2.2-dev.2261 and the fix:** the first test only changed the panel and stopped the game (breakpoint
exception) inside the layout parse. The attribute records (`attrs @...`, 24 bytes: name, value, kind in the low byte
of the third word: 2 a decimal number, 3 yes/no) carry no hash, so the type comes from its text; elements are matched
by a hash of their name at `+0x20` (case-sensitive joaat). The likely cause: the row's scroll viewer scrolls sideways (it
leaves `scrollHorizontally` out, which means on), and a panel that wraps sideways has no width to wrap at inside it.
The game's own grid sets `scrollHorizontally` 0, so part `1` turns the row's only scroll parameter
(`hScrollBarVisibility`) into that yes/no leaf (name, hash `454894AE`, flags, one `value` of kind 3 whose name is the
game's own `value` string, as the game's grid has it). 1.2.2-dev.2971 with all parts still stopped the game the same
way, so the parts are now tried one at a time. `[Developer] tile_grid_width` (pixels) sets that fixed
width with part `8` (0 = 712, three tiles: the row holds six in 1432), without it the row's `maxWidth` (0 = the game's 1432). Part 1 alone
and parts 4 and 7 ran without a crash in 1.2.2-dev.3411; 7 put the tiles into one column.

Part `16` also puts the panel at its viewer's top (`VALIGN_BOTTOM` -> `VALIGN_TOP`, in place, as the game's grid
panel has it): at the bottom, down went 16 -> 30 and did nothing in other categories (round 4102).

Round 4122 (setting on): within a page up / down move by 5, but down at a page's end lands on the next page's last
tile, up past the top empties the grid, the third row at tile 16 shows two tiles, and after a category switch (the
panel counted 0 columns) up / down do nothing. The panel finds and makes rows from its estimate of one tile
(+0x1D8 width, +0x1DC height, from +0x1C4 measured tiles): ui.log/shop.log `dev: grid: the wrap panel's tile W x H
from N measured ...` (12 at most); `[Developer] tile_grid_fix_sizes=1` writes the real tile (width / columns, 236 px)
there before the panel counts.

**Which menus:** all shops of the game open this one menu, so the grid goes only to the shop types in
`src/shop/shop_menu_kind.cpp` (`menu_kind_of`); `tile_grid_test` too. For any other menu the line ends with
`not of a shop of the mod's: left alone`.

**The setting:** `[ExtendedShops] shop_grid` (3 or 0, Settings > Shop tiles; an old 5 reads as 3) runs all parts (`1022`) with width
712 (five columns only through `tile_grid_width=1200`), height 708 and 30 tiles made ahead, read at the start. With `developer=1` a non-zero `tile_grid_test`
and `tile_grid_width` / `_height` / `_ahead` still override it for research.
