# Modding notes: shops, items and kits in GTA VI 1.0.2.1

What we found while building ExtendedShops, for anyone working on appearance, shops or the inventory. All
addresses are RVAs in `game_scarlett_master.exe` of the Xbox Series build **1.0.2.1** as LarpCity maps it. Native
hashes and handler RVAs are from VISE's `natives.1.0.2.1.json`. Every hook in the mod checks the bytes at its
address first, so the values below double as a reference for that build.

Lists of every style item and NPC style the mod knows, with names, kinds, shops and NPC models, are in
[`styles/`](styles) (`shop_items.csv`, `npc_styles.csv`).

The notes are split by topic:

- [Shops and their menus](notes/shops.md): [Shop types and menu trees](notes/shops.md#shop-types-and-menu-trees) · [Item names, badges and texts](notes/shops.md#item-names-badges-and-texts) · [Pictures and message cards](notes/shops.md#pictures-and-message-cards) · [Own menu entries and action tiles](notes/shops.md#own-menu-entries-and-action-tiles) · [Menu colours and layout (research, unfinished)](notes/shops.md#menu-colours-and-layout-research-unfinished) · [The barber's remove prompt (2026-12-16, 1.1.3-dev.301)](notes/shops.md#the-barbers-remove-prompt-2026-12-16-113-dev301) · [Clothing store racks (2026-12-20, 1.2.2-dev.4049)](notes/shops.md#clothing-store-racks-2026-12-20-122-dev4049)
- [Items, kits and their files](notes/items-and-kits.md): [Items, kits and previews](notes/items-and-kits.md#items-kits-and-previews) · [Item tables](notes/items-and-kits.md#item-tables) · [Character kit files](notes/items-and-kits.md#character-kit-files) · [Hair strand parts (type 88)](notes/items-and-kits.md#hair-strand-parts-type-88) · [Teeth and grillz](notes/items-and-kits.md#teeth-and-grillz)
- [Dressing peds and outfits](notes/dressing.md): [Dressing a ped from an outfit collection](notes/dressing.md#dressing-a-ped-from-an-outfit-collection) · [Loading an NPC's outfit without the NPC](notes/dressing.md#loading-an-npcs-outfit-without-the-npc) · [The ped pool (2026-12-15, dev.167)](notes/dressing.md#the-ped-pool-2026-12-15-dev167) · [Per-character copies (2026-12-16, 1.1.3-dev.205 to dev.362)](notes/dressing.md#per-character-copies-2026-12-16-113-dev205-to-dev362) · [Other player models and body controls (2026-12-17, 1.2.2-dev.561)](notes/dressing.md#other-player-models-and-body-controls-2026-12-17-122-dev561) · [Playing as another character (2026-12-18 and 19, 1.2.2-dev.1941 to dev.2311)](notes/dressing.md#playing-as-another-character-2026-12-18-and-19-122-dev1941-to-dev2311) · [Characters the player has met (2026-12-19, 1.2.2-dev.2371 to dev.2581)](notes/dressing.md#characters-the-player-has-met-2026-12-19-122-dev2371-to-dev2581)
- [Purchases and the inventory](notes/inventory.md): [Purchases](notes/inventory.md#purchases) · [Inventory and saved games](notes/inventory.md#inventory-and-saved-games) · [The inventory's add record type](notes/inventory.md#the-inventorys-add-record-type) · [Where a booked item goes (2026-12-15)](notes/inventory.md#where-a-booked-item-goes-2026-12-15)
- [Mod menu stage](notes/menu-stage.md): [Slow world](notes/menu-stage.md#slow-world) · [Wall check](notes/menu-stage.md#wall-check)
- [Menu sounds](notes/menu-sounds.md): [The path](notes/menu-sounds.md#the-path) · [The pause menu's sounds](notes/menu-sounds.md#the-pause-menus-sounds) · [Did not work](notes/menu-sounds.md#did-not-work)
- [Helpers kept for reference and what did not work](notes/reference.md): [Helpers kept for reference (not compiled)](notes/reference.md#helpers-kept-for-reference-not-compiled) · [Things that did not work](notes/reference.md#things-that-did-not-work)
