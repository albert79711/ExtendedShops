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
`# ... tile row SV_List raw`, and `ui.log` gets `dev: tile row found`. With `[Developer] tile_grid_test=1` the row's
panel and its parameters get the wrap panel's type names and the scroll bar the vertical one, before the game reads
the tree; the line then ends with `grid test: panel wrap, parameters wrap, scroll bar vertical` (or `NOT changed` for
a part that was not found). The names point at copies on the process heap that are never freed (the menu source stays loaded and is read again at each visit, also after a hot reload); the game's shared strings are never written. Once changed, the row stays a grid until the game restarts, also with `tile_grid_test=0`.
The menu is read at every shop visit, so the switch takes effect at the next visit.

**Known crash (1.2.2-dev.2261):** with `tile_grid_test=1` the game stopped (breakpoint exception) 4 ms after the
change, inside the layout parse. Elements are matched by a hash of their name at `+0x20` (case-sensitive joaat), not
by the name text, so changed texts alone do not make a consistent tree. Do not switch the test on until the
attribute records (now written raw under each element, `attrs @...`) show where a type's hash is kept. The game's
own full-list grid is written the same way under `# game's full-list grid SV_List raw` for comparison.
