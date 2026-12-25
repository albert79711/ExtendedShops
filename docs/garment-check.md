# Garment check (developer tool)

Which NPC garments of the clothing racks does the game never load? Walking every rack tile by tile takes hours, and
some racks were never reached by a self-test. The check loads each garment's look the way a rack tile does, on nobody,
eight at a time, and names those that did not load within 12 seconds of their kit being in the store. One that did not
is asked a second time alone before it is named. A kit that never came says nothing about the style: such a style is
"not checked".

Only with `developer=1`. Drop an empty file `garment_check.request` beside `ExtendedShops.ini` while in the world, no
shop menu open; within two seconds it is read and deleted. It goes over the garments of the played lead's body, one per
cut (its colours share the 3D model), so once as Jason and once as Lucia covers every cut. A file with kits in it (hex, one per line) asks for those only, the word `styles`
for every NPC style of the barbers and studios. Lines in the dev log:

```
dev: garment check: 800 garments of the male body to load
dev: garment check: 1 suspects are asked once more, one at a time
dev: garment check: 9B98DC25 NOT loaded, twice, with its kit in the store, holder AF5824FC117F8F72
dev: garment check: done: 799 loaded, 1 not, 0 not checked
```

A look that never loads is more than an empty tile: looked at once, it keeps the next saved game behind its loading
screen for good, as the game waits for every look a shop has asked for (2026-12-25, tattoo `8FD8C03B`, two loads out of
two). A style like that goes into `kStylesThatNeverLoad` (`src/shop/style_copies.cpp`). Result of 2026-12-25 on Jason's
body: 6,064 of 6,096 styles loaded, one not, 31 not checked (ten of them are the mod's own remove tiles).

Check it first with a few styles that are known to work: all of them have to read loaded. On 2026-12-25 it named
dozens of good ones, because a probe's hook on the game's outfit request had switched the mod's outfit loader off
("NPC outfits: code does not match this game build" in the styles log): then no kit comes and no result counts.

"NOT loaded" is a candidate, not a proof: `07B7F0D7` never reads loaded and is drawn all the same. Look at the tile
before a garment goes into `kGarmentsWithoutModels` (`src/shop/npc_garments.cpp`). Removed once the list is complete.
