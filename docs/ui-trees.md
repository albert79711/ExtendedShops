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
