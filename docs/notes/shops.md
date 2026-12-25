# Shops and their menus

Part of the [modding notes](../modding-notes.md) (GTA VI 1.0.2.1, RVAs in `game_scarlett_master.exe` as LarpCity maps it).

## Shop types and menu trees

| Shop type | Key |
|---|---|
| Barber (Jason) | `0x50D3744E` |
| Barber, hair and make-up (Lucia) | `0x1546FB62` |
| Tattoo studio (Lucia) | `0x3C360116` |
| Tattoo studio (Jason) | `0x5552F91C` |
| Nail salon | `0x817A7937` |

- `ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SET_ENTRIES(u32 shop_type, u32 node, i32)` returns a span
  `{const Entry* entries; u32 count; u32 stride}` with 24-byte entries, the item key in the first 4 bytes. Both
  characters' trees use the same node keys.
- `ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SOURCE_LIST(u32 list, Out* out, u32)` writes
  `{u32 key; u32 pad; const u64* entries; u32 count; u32 stride = 8}` (item key in the low half).
- `ITEMDATABASE::_ITEMDATABASE_IS_SOURCE_LIST_ITEM(u32 item, u32 list, ...)` and the `UNLOCK::*` natives
  (`UNLOCK_IS_UNLOCKED`, `UNLOCK_IS_VISIBLE`, `UNLOCK_IS_UNLOCK_FLAG_SET`, `_UNLOCK_IS_LOOTABLE`) decide what is
  shown and what is locked. For an item, the unlock id is the item key.
- Handing back your own span works. Keep replaced spans alive: scripts hold on to the view for a while.
- Node labels are in `data.rpf/.../idb_shop_menu.json`, the tree in `catalog_shop_sp`. Nodes used by the mod:
  `7A9FF002` Hairstyle / Special (both barbers), `509DE9C8` Facial Hair Style with `67EC88AD` Signature,
  `6683B22B` Shaves, `9D468CD0` Standard, `84CD3221` Magazine Styles, `3F76EDD7` Facial Hair Color, tattoo studio
  `3F83FAF0` Head & Neck with `75BFC66B` Signature, and the studio node labelled `9AB9D8BE` (Piercings).
- **The tree in memory** (catalog pointer at RVA `0x0ABB8E50`): `+0x10` shop types (40 bytes each, sorted by key),
  `+0x18` their count (u16). Shop type: `+0` key, `+8` root nodes (array of node pointers), `+0x10` count (u16).
  Node: `+0` key, `+4` kind of node (the same for all nodes of a level), `+8` flags, `+0x10` a switch, `+0x18` child
  nodes (array of node pointers), `+0x20` count (u16), `+0x28` items (24 bytes each), `+0x30` count (u16).
- **Tabs** are the child nodes of the node that is open: `ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SUBSETS(u32 shop
  type, path of node keys, 0)` (handler `0x03E8DD30`) returns one `{key, kind, flags, switch}` per child. A tab's
  title is the text whose label is the node's key.
  Order in a row: the game's first tab, the mod's, the other character's, the game's others; with `game_tabs_first=1`
  the game's tabs, the mod's, the other character's (`add_first_mod_tab`). A new tab copies kind,
  flags and switch from the row's first tab, never from the last one, whose flags may hide it.
- **The menu filters entries** whose item record does not belong to the list it shows. An extra entry has to
  borrow the record of an item that is in that very list (we use the list's first item), not just of an item of the
  same kind. This is why NPC face tattoos and beards first did not show up.

## Item names, badges and texts

- **Text lookup** `0x037580D0(table selector, u32 label, bool flag, unused)` → text entry or null. The flag is 1 for
  "does this label exist" and 0 for the lookup the shop menus use, so answer both. A plain text entry is
  `{vtable 0x06501A20, words}`; slot 1 of that vtable (`0x03756770`) hands out the words. Answering labels the game
  does not know gives any number of own texts. `VISE::_SET_TEXT_LABEL` only overrides existing labels (at most 64),
  too few for 1,600 item names. VISE 0.4.0 detours this function itself with an `FF 25` jump: chain after it.
- **UI data** (names and pictures of an item): object B (`0xABB75A0`) `+0x110` entries (48 bytes, sorted by key),
  `+0x118` count (u16). Entry: `{labels*, u16 count, u16 cap}` at `+0x10`, `{images*, count}` at `+0x20`. A label is
  24 bytes `{u32 type, 0, u32* values, u16 count, u16 cap}`; type `1E32A1BB` is always the name, `73186832` /
  `00DCA6E6` the detail line (tattoo Colored/Shaded, piercing material). `_ITEMDATABASE_FILLOUT_UI_DATA` (handler
  `0x03E8CF70` → `0x01A87A70`) finds the entry and `0x01A87D70(out, block, type, type)` copies it into script lists.
  The same data is static in the game files: `catalog_sp.zmt`, texts in `idb_cosmetic.json`.
- **Badge and bottom line** ("EXCLUSIVE" `5E8EF73C`, "Part of the Ultimate Edition" `C73C7691`, "Free with the
  Ultimate Edition" `A2E1C211`) are labels shared by every item, and the menu looks a label's words up only when a
  widget's label changes. So no rule in the text lookup can make them read differently per item. What works is the
  menu's **data binding** step `0x0100B0C0(binding, source, ...)`: the source's 11th virtual function gives the
  address of the value, the 12th its size. The bottom line's model has the item's name label 0x68 bytes before the
  line. The badge lives in a small model of its own for the highlighted item (binding path step
  `6E3C5C6BC5E4FF4C`). Overwrite the label in the model right before it is bound.

## Pictures and message cards

- Menus name a picture by a 64-bit key and ask the **asset lookup** `0x04037A10` for it. The tile picture of an
  item does **not** come from its UI data entry at tile time: changing those entries changed nothing.
- An own picture: decode a PNG, put it into the texture store as a dictionary of its own (the route of VISE's
  `picture_load`, see `src/shop/mod_picture.cpp`) and answer its key in the asset lookup. The game's list of picture
  assets (inner function `0x04F66AC0`; the outer `0x04F66960` starts with a thread-local read that LarpCity rewrites)
  must see the key as one of its own, already loaded pictures: own answers for size and loaded state drew nothing.
- The game's message card (HUD message type 12: picture, title, line) can be posted from a plugin, as VISE documents
  in `docs/ui/hud.md`; `src/ui/hud_card.cpp` has the functions for this build.

- **Icons inside a text** (a tab title like "~BLIP_PICKER_LUCIA~ Lucia", label `06663381`: Lucia's face in front of
  the word) are map blip pictures. The text parser (`0x05B6D2E0`) reads the word after `~BLIP_`: `BLIP_STYLE_...` and
  `BLIP_MOD...` are named styles (kind 4); any other name is looked up in the blip name table (`0x012DA520`, kind 0,
  a blip picture index) or kept as a string (kind 2). An own picture in a text (the mod's logo in front of its tab
  titles) would have to stand in for one blip picture where it is drawn; that drawing path is not found yet.

## Own menu entries and action tiles

- **Own tab:** allocate a node, copy the first 0x18 bytes of a sibling (key, kind, flags), set your key, and give the
  parent a new, longer child array. Answer its items in the `_ITEMDATABASE_GET_ITEM_SET_ENTRIES` hook and its title
  in the text lookup (label = node key). At the barber a new entry of its own next to *Creative Styles* was asked
  for its items but never shown; new tabs are shown.
- **A tile that does something instead of selling something:** let it preview what it will do, then refuse the
  purchase: answer `_INVENTORY_VALIDATE_ITEM_LIST` with 1 (the script then skips the apply) and return null from the
  purchase's item lookup. Nothing is booked or paid, and the plugin does the action itself.

## Menu colours and layout (research, unfinished)

- **Colour table:** `platform:/data/ui/loose/main_colortable` (in `data.rpf`), loaded by `0x01B19640`. Store object
  pointer at `0x09E24DB8`: entries at `+0x28`, count (u16) at `+0x30`. An entry is 20 bytes: `joaat` of the colour's
  name (`COLOR_RED` ...) and four ARGB values; 1,010 entries. Changing an entry would recolour every user of that
  name, not one menu.
- **Layout source:** `0x04062610(parser, element, destination)` turns layout elements into widgets (VISE detours it
  too). Element: `+8` attributes (24 bytes: `char* name`, value, kind at `+0x10`, 0 = string), `+0x10` count (u16),
  `+0x30` next sibling, `+0x48` first child, `+0x50` / `+0x58` child array and count. **-1 is used as an empty
  pointer**: check for it before following a child.

## The barber's remove prompt (2026-12-16, 1.1.3-dev.301)

- Every make-up, game or NPC, is held in inventory slot `D1845892`; the game marks one of them worn. The prompt
  ("Remove Makeup" `F8C0D865`, action `184FA700`; nails "Remove Polish" `EF364213`) and its remove ask that slot's
  children (`_INVENTORY_GET_CHILDREN_IN_SLOT_ITEM`, 64-byte record: item +0x10, worn byte +0x28) and take the first
  one marked worn (shared.cs func_60592A). The focus and press paths ask `ITEMDATABASE_FILLOUT_ITEM_INFO` of the
  tile right before; the confirm asks it of `184FA700`. The game's dressing asks the same slot with the kit
  category in the slot argument's high half.
- func_43AD46 sets the prompt only on make-up (`4BDD4939`) and nails (`2610E645`) tiles and returns on any other
  item without touching it. Its UI object: text field +0x98 (`_CREATE_LOCALIZED_TEXT` result, then
  `_EVENTS_UI_NOTIFY_FIELD_CHANGED(&+0x98)`), shown bytes +0x90 and +0x91 (func_29B1BB / func_29B272, each told to
  the UI with `_EVENTS_UI_NOTIFY_FIELD_CHANGED` on its own address).
- After a remove the item-changed callback (reason `518E5C1C`) sets the prompt off by itself; a purchase (reasons
  `C2BB4AFA`, `05A6C39D`) sets it on.

## Clothing store racks (2026-12-20, 1.2.2-dev.4049)

- Wear prompt in the key bar ("SHOW TANK TOP (1/2)" on F, round 4130): text field = `_CREATE_LOCALIZED_TEXT` result
  (labels `DE0AEB07` / `1F0A02D6`, other kind `A6082603` / `1C9F5A83`), bytes -8 and -7 both 1 shown, both 0 hidden, -20
  (decimal) holds `B21FB560`; the object moves at every rack opening. The store notifies -8, -7, -20 at every focused tile
  (hidden on tiles without wear styles), plus -4 and the text when shown; F changes only -4 and the text. Seen on NPC
  garments too (Tourist Shirts, Lucia's Denim Jacket 1, Robe, Jason's T-shirts), only "Show/Hide Tank Top" and
  "Show/Hide Shirt". A kit can be in the store without its models (outfit "models NOT loaded"): the store's preview
  then shows no garment at all.
- `HUD::_CREATE_LOCALIZED_TEXT` takes three arguments (0, label, a pointer into script memory); a call with two
  crashed (rounds 4135/4136). The text the field points at is freed once the prompt hides (round 4138: the memory
  held tile data): writing a label there would damage the store's data. The key-bar colour hint was dropped for now.
- Wear prompt words: `DE0AEB07` "Show ~1~ (~2~/~3~)", `1F0A02D6` "Hide ~1~ (~2~/~3~)" (~1~ = the garment's kind; the
  key symbol is drawn by the key bar, not the text). Any text draws a key symbol for `~INPUT_<action>~` (round 4144):
  FRONTEND_RS = C, FRONTEND_SOCIAL_CLUB = V, FRONTEND_LS = Ctrl, FRONTEND_X / RLEFT = Space, FRONTEND_Y / MAP_POI = F,
  FRONTEND_RRIGHT = R, FRONTEND_RIGHT = E, FRONTEND_LB = Tab, FRONTEND_RB = Q, FRONTEND_LT / RT = right / left mouse,
  FRONTEND_UP / DOWN / LEFT = arrows, FRONTEND_PAUSE = Esc; unknown names draw nothing. No action shows Page Up / Down
  or the mouse wheel. At a rack C, V, Ctrl, left click do nothing, right click closes, the wheel moves a row. The
  colour line names V (View on a pad, one key that cycles) that way; `[Developer] colour_keys` replaces them (read at the start and at a hot reload).

- The female store tree (`9D28EA9C`) is one root `44C6B5A1` with 254 racks as its children: the racks are the tabs of
  a row whose header the rack menu does not show. A rack opens straight at its node, and the menu asks
  `GET_ITEM_SET_ENTRIES` for that node.
- The tree has no variant group nodes (kind `2587FED1`). Group nodes the mod put below a rack were not drawn: the rack
  showed only its own items. Up / down move between the rack's rows of tiles; Page Up / Down do nothing there.
- The game has one rack with tabs: `E03EC1CD`, kind `89BA4F9A` (a category), no items, two children of kind
  `70734FA0` with the items (36 and 29).
- Tabs below every rack (1.2.2-dev.4049: ~5 per rack, 249 racks) stopped the game when a store was entered: the store
  script makes an array with one 64-byte entry per node (1342 entries, 85,928 bytes) and its allocator gave up
  (breakpoint at the game image +0x690555, called from +0x51A437C). About 254 entries are fine; where the limit lies
  is not known.
- A rack reads its list only when it opens; an open rack keeps its tiles and their items (tried in dev.4051).
- The shop script writes the focused tile's item into the player's blackboard key `CC31EF4A`
  (`PED::_SET_PED_BLACKBOARD_HASH`, seen at a rack too). `rack_colour.request` (developer=1) writes the next garment
  of the focused NPC garment's 3D model group into that key (`dev: rack colour: ...`), to see whether the preview and
  a purchase follow it. Answer (dev.4052): they don't.
- The store script copies a rack's list into an array of its own when the rack opens (shared.cs `func_6444CB`,
  `p1->f_20`, 24-byte entries as `GET_ITEM_SET_ENTRIES` hands them out) and reads the focused tile's item from it.
  `rack_tiles.request` (developer=1) searches the script's private memory for that copy (the focused garment with its
  list neighbours), writes the next colour of its cut into the tile and hops the focus (`dev: rack tiles: ...`): if
  the preview and the purchase follow, a rack can show one tile per cut and step its colours in place.
  Answer (dev.4055): they do (preview, name and purchase take the written colour). 8 copies at stride 24 in several
  regions, found in 8 s at 3 ms per tick; an open rack keeps the written colour after close and reopen in the same
  visit (no new GET_ITEM_SET_ENTRIES). Built as `shop/rack_colours` (ini clothing_colours_in_tile).
  dev.4061: Lucia's racks 4983 tiles (of ~14.5k garments) on 249 racks; first search 5.7 s over 14 GB (2 copies,
  one region), later 16 ms from the known region. While a focus hop runs the focus key names the neighbour tile;
  a reopened rack left an old copy holding the colour; a colour whose holder outfit is not loaded previews the
  store's own garment.
  dev.4062/4063: fixed. Look tabs with one tile per cut (Lucia 12867 tiles, 54 racks with 399 tabs): no crash at
  crop tops / tank tops (the short lists fit the script allocator). Colour steps inside tabs wrote copies found by
  list neighbours but the tile kept its colour: copies are now found by item + fields. First search 16 s, ~11 ms a
  tick (GetTickCount64 too coarse for a 3 ms budget).
- Look tabs (dev.4054, budget 400 tab nodes): opening the crop top rack stopped the game in the script allocator
  (+0x690555 from +0x51A437C, A6A8h bytes asked; 4049: 14FA8h) - the store script's memory runs out with long lists.

- Colour step without a hop (1.2.2-dev.4123/4125): the mod dresses the rack's preview ped itself (look copied from
  the ped, old garment out, new kit in, `load_outfit_collection`, then the request applied once loaded: asked for
  before the load it never came) and writes the new colour's labels into the store's UI fields that hold the
  garment's name and colour line (noted from `_EVENTS_UI_NOTIFY_FIELD_CHANGED`, then notified). 40-140 ms, the
  focus stays. A preview held back for a late kit is put on the same way. No focus hop is left at the racks.

- What a store leaves out: it keeps an entry only when `IS_SOURCE_LIST_ITEM(item, shop type, store rules, node, 0)`
  says yes. The source list pairs each item with the key of the rack it hangs on, so the node must be the rack. Asked
  for the mod's first tab ("All", `E58xxxxF`) the game said no to every garment of the store; the detour puts the rack
  in its place (after 1.2.2-dev.4258: Suburban's shirts 0 of 4 own shown with tabs, 4 without).
- The wardrobe shelves can be filled before the racks are prepared: the racks' lists then hold NPC garments already
  (the t-shirt rack 1384 items). Such a rack is prepared like the others.
- About 2 s after the player's inventory changes (a purchase) the game walks the wardrobe's lists (`584369CB` /
  `D1F7F979`) in the background to sort what is owned (shared.cs func_85F63A, timer 2000 ms, func_85F83A). So a
  `GET_ITEM_SET_ENTRIES` for a wardrobe type does not mean that the wardrobe opens: up to 1.2.2-dev.4278 it turned a
  store opened again into one row and stopped the colour keys. A shop that asked keeps the menu until it closes; the
  script removes the focus key `CC31EF4A` then (func_0FF3C8).
- The panel beside the preview, counted from its name label: colour line +0x10 or +0x24, price +0x34 (before a discount
  +0x38, 0 when the same), price shown +0x30, status text +0x68 / shown +0x50, tick +0x58 / shown +0x60 (shared.cs
  func_2D1DD2, func_2D238A, func_2D2883, func_2D21BE). A grid tile, from its name label: `90E38586` at -4, `4CE02008` at
  +0x14, tick +0x74 / shown +0x70 (func_2A222B, func_087083). Ticks: worn `3DBC53CCE0D7040F`, owned
  `F895ABA1F6B04599`. They are worked out only when a tile is bound or focused, so a colour shown in place writes them.
- A look the rack put on before the garment's models were in stays bare although a check of the kit's parts says
  "loaded" (39 of 165 tiles of one round, 24 of them loaded within 0.2 s). Whether it can be drawn tells only a look of
  the mod's own that holds the garment (`garment_models_ready`); 1.2.2-dev.4261 puts such a tile on again in place.
- Under a shirt the store script lays a piece of its own (Jason: his t-shirt `028692F9`). For three hospital gowns it was
  the G-String `41102F7B` that Lucia wears; since 1.2.2-dev.4261 garments of the other body stay out of a rack's look.
- `garment_groups.hpp` and `item_names.hpp` are made from `npc_garments.hpp`: whenever that table changes, run
  `tools/gen_garment_groups.py` and `tools/gen_item_names.py` too. Without it a new piece takes the name of the game's
  piece it copies and has no tile of its own cut (760 pieces up to 1.2.2-dev.4260, `tests/run.sh` tells).
- The prompt "Show/Hide ..." of racks and wardrobe hides one garment per body place (region and layer). It takes the
  garments from the lead's stored outfit where there is one, else from the ped, and of two in one place the last listed.
  Hiding takes the piece out of the look being built (`_REMOVE_OUTFIT_COLLECTION_ITEM`). In the game (2026-12-24,
  1.3.1-dev.4311): a shirt bought while the jacket is hidden takes the jacket off, a shirt of the game's own just like an
  NPC's (its worn mark is gone before the mod reads the marks); bought while it shows, the jacket stays on. The key goes
  round jacket, T-shirt, nothing; at "T-shirt" the game lays the T-shirt worn last under the shirt, and it stays on.
- An NPC shirt can poke through a jacket: the game's shirts have models of their own for under a jacket (part tags), the
  NPC shirts tried (`24890903`, `052AE6B1`, `499964A2`) have none.
- Every real jacket, the game's or an NPC's, is of kit category `B82D0DBA`; bags, straps, armour, badges and aprons on
  the jacket racks are of others (`jacket_rack_places.hpp`, `is_jacket`).

## The game's script memory (2026-12-20, 1.2.2-dev.4066)
- One block set up at the game start: 13 MB (`mov qword [rdi], 0xD00000` at 0x29DEBDE), the first 2 MB for new
  objects, then 176 pages of 64 KB (0x5B53D90). Globals: 0xABCE178 start, 0xABCE180 page count, 0xABCE188 bytes
  handed out, 0xABCE198 offset of the pages, 0xABCE1B8 page table (one byte a page, 0 = free). Normal use ~5.6 MB.
- Allocator 0x68F130: up to 0x2000 bytes from size classes on 16 KB pieces of pages (0x1C34E0), larger through
  0x3E20C70 (below 0xF801 from 1 KB pieces of a page, above from free pages in a row, 0x209E230). With no free page
  after a cleanup (0x3E20780) it stops the game: int3 at 0x690555 (the look tabs' crashes, 0x14FA8 and 0xA6A8 bytes).
- 0x3E20F10 keeps references to new objects only for 16 MB from [0xABCE1E8]: a bigger block is unsafe.
- The page table counts dropped arrays as used until that cleanup: 0x68F130 tries, cleans up (0x3E20780), tries again
  and only then stops. Free pages went between 21 and 97 of 176 in the logs of 2026-12-22, from 50 to 93 within two
  seconds. A low count is no sign of a full memory; the rule up to 2026-12-23 asked for 16 free pages even for a
  small rack and cut one minutes after a game start (2026-12-23).
- `game/script_heap` reads the table (never writes it): a rack of up to 1317 tiles always goes out whole, a longer one
  only as far as the store script's copies fit (`shop/rack_memory.hpp`, SHOP-W10), and the rack colour search walks
  this block first.

## What opens a shop (2026-12-20, 1.2.2-dev.4037 to 4082)
- A barber, studio or clothing rack opens through an interaction option: `_REGISTER_INTERACTION_GROUP(AF7C55A7, x, y, z)`
  at a place in the world (the arguments are float coordinates), `_ADD_INTERACTION_OPTION(group, 86466347)`,
  `_REGISTER_INTERACTION_ON_TRIGGERED(option, script delegate)`, `_INCLUDE_INTERACTION` and `_GRANT_INTERACTION` by the
  shop script itself. A clothing store makes one such group per rack (about 20). Groups `40D33625` with option
  `63364687` belong to the player ped, not to a shop.
- When the key is held, the engine calls the delegate; the script calls no native in between. At the open it sets the
  player's blackboard `6F330D45` to the activity (barber `B0F66050`, studio `3AB37BA4`), `669F81FA` = 1, inhibits its
  groups and announces the activity (`_ANNOUNCE_ACTIVITY_START`).
- `_GRANT_INTERACTION`, `_HOLD_INTERACTION` (+ `_HOLD_INTERACTION_CLEAR`) and `_GRANT_INTERACTION_GROUP` on the shop's
  ready option (prompt shown) do not set it off: it stays not active and the menu stays closed (dev.4082, barber and
  studio). Next: `shop_trigger_probe.request` (docs/shop-trigger-probe.md) looks for the code that does.

## Grid: up / down dead from the second opening of a category (2026-12-20, 1.2.2-dev.4151 to 4157)
- From the second opening of any category in one shop visit, up / down did nothing in the grid (left / right worked)
  until the shop was left. The key never reached the grid: it arrived as the ADJUST message (vtable 63187D0, byte +8
  = 1 down / -1 up) of the shop menu's vertical adjust hotkey (vertAdjButton, class 61B99F0, SHOP_MENU / VertCycle,
  hint IB_ADJUST, Enabled = shop_controller_menu.ShowVertAdjustableButton: how the original cycles a tile's variants
  with up / down) instead of the move message (63179F0), and nobody took it. In the game's one-row list up / down
  have no other use, so the original never shows it.
- Cause (round 4157): the hotkey binds up / down at every register (+0x2332FF0, binding type 7A6BC5A2 through
  +0x2A26360) and hands its Enabled on afterwards (+0x2323FA0 -> [ctx]+0xA8). At the first opening it registers ON
  and is switched off 26-40 ms later: the binding takes the off. From the second opening it registers already OFF;
  that off does not reach the fresh binding, which swallows the keys.
- Fix: a vertical adjust hotkey (+0x90 set, +0x94 bit 0) that registers off while a shop menu is open is unregistered
  again (+0x2332F20). Tested: up / down in openings 1-3 of barber categories, held keys, racks, tattoo studio.
- The wardrobe counts as an open shop menu too (its looks are built with the same native), so the fix also took its key
  away: up / down are the wear styles there (hood up, unzipped). Since 2026-12-24 the key is left alone in the wardrobe.
  Read from the code after a player's report, not tested in the game yet.
- Input path learned: +0x583F9B0 -> +0x22BEDA0 (top input scope) -> +0x22BEE30 (listener lists; another mod hooks it)
  -> +0x22BF0F0 per listener; the first non-zero answer keeps a message. Move(component, dx, dy) +0x232FFC0 /
  +0x2A29B60, panel hand-over +0x2A2B090, wrap panel focus step +0x2A39790 (slot 308; [ctx+0xD8] remembered index);
  wrap panel +0x200 last row index, +0x204 tiles per row, +0x208 tiles in the last row.

## One menu for every shop (issue 903, 2026-12-25, read in the scripts and the item data, not tested in the game)
- All shops open the UI app `SHOP_MENU` with the same layout and the same tree class (shared.cs func_87458E). Its
  constructor walks the whole tree with `GET_ITEM_SUBSETS(shop type, path)`, so a shop's type is known before its menu
  can open; `GET_ITEM_SET_ENTRIES` names it again per list, but only the first time a list is opened.
- Shop types (joaat): `497F3BBE` st_mod_shop, `676BDEEC` st_mod_shop_bike, `15812A9B` st_ammunation, `782D43DB`
  st_ammunation_mods, `C30AD964` st_pawn_shop, `154B9850` st_food_drink, `DBA0DF4B` / `E4E0F6F0`
  st_electronics_store_female / _male, `F5244559` / `E993EC0D` st_safehouse_mirror_female / _male (the barber's class with
  other flags, a list of its own). Without a name: `B1A2942D` (five paint colours, PAYSPRAY in the item names),
  `E7D23526` (nearly all weapons), `18A93C8A` / `78A16518` (wardrobe lists used once `FB488E67` is unlocked).
- Up to 1.3.2 every menu but the wardrobe's became the grid. In the car mod shop up / down pick the paint type
  (vertical adjust hotkey), so the grid's rows and that key were in each other's way. Now the grid and its keys go only to
  the types named in `menu_kind_of`; a type not named there stays the game's.

## Hairstyle variants in the grid (2026-12-22, 1.2.2-dev.4265)
- A step (V / View) puts the variant on the shop's preview ped in place: a copy of what the ped wears, the group's other
  kits out, the variant in, loaded, applied; the text field gets a label of the variant's own (the menu looks a text up
  only when the label changes). Before, the mod moved the focus one tile off and back. Untested in the game when written.
- The key symbol in the name covered the number of the tile counter: the menu seems to measure the line without the
  symbol (read from one picture, not from code). No-break spaces behind it make the room.

- The shop knows only the tile: the purchase books the tile's own hairstyle and dresses the player in it. The look is no
  help (the variant put into it right before `_ADD_INVENTORY_ITEM_TO_PED` did not show, dev.4267): the call's 4th
  argument is a list the script read from the look earlier (dev.4268 log: an object with a data pointer at +0x10 and
  0x00140001 or 0x000A0001 at +0x18, 20 or 10 entries; entry layout not known), and that list is what goes on. The same
  brought the beard of a bought remove tile back into the preview. dev.4269 leaves the list alone and puts the corrected
  look on the same ped again once it wears a kit that had left the look (`kept_styles_corrected_look.cpp`); the bought
  variant is booked and worn a moment after the purchase (`kept_styles_bought_variant.cpp`).
- A tab's first tile can go on the shop's ped without its own kit while its neighbours' looks hold theirs (fit log of
  2026-12-23: every neighbour's kit object was asked for, the tile's own only at the second visit): a bald preview. Which
  step of the shop loses it is not known. The ped is read 400 ms after each look the shop puts on it, and the focused
  tile's hairstyle goes on in place where it is missing (`kept_styles_tile_hair.cpp`).
- The barbers' hairstyles with a headband or a tie (`29BD2A5F`, `866E9471` ..., 20 of them seen) are items without hair:
  the shop makes two looks for the tile, 5 ms apart. A small one starts with the item (kit category 0); the mod saw no
  hair in it and put the kept NPC hairstyle in, which hid the one looked at, and the purchase was undone 0.1 s later
  ("it changed: out 02469F79 count 1 worn"). The whole one holds the worn look, the hairstyle (`140A2F46`, for some an
  NPC's such as `302A68D6`), for most a garment (`B807BD4D`) and the item (2026-12-23, look trail of tile 61).
  `note_accessory_kits` reads from the whole look which hairstyle an item brings and puts the small one right;
  the kept one stays out of the look, and buying such an item takes it off the kept list. The garment is filed as made
  for a female body; the rule that keeps garments of the other body out of a look leaves it alone
  (`is_hairstyle_headband`), else Jason lost the headband at the next load.
- A tile bought before its hairstyle was on the shop's ped dresses the lead from a look without it: bald, the hairstyle
  held and marked worn. Looked at once after the shop has closed (`kept_styles_bought_variant.cpp`).

## The wardrobe's shelves (2026-12-21, 1.2.2-dev.4185 to dev.4191)

- The wardrobe (script Story000, 5B5EEFFE) does not list what the player owns. Each shelf (Tops > Shirts > Casual ...)
  walks a fixed list of item keys and asks the inventory for each one (`_GET_ALL_INVENTORY_ITEMS_FOR_SLOT`,
  `INVENTORY_GET_GUID_FROM_ITEMID`); an owned key gets a tile. A bought item in no list never gets one.
- The lists are in the loaded shop catalog `catalog_shop_sp` (a PSIN image in the streaming heap, never moved while the
  game runs). Header "PSIN", from +0x18 sections `{u32 id, u32 size, u64 at}`. Section `2A3854F6`: entries of 0x18
  bytes (item key, `D3B360C4`, 16 bytes), one shelf's items after each other (Casual: 15 shirts from Vintage Alpha Gas
  `F40317DB`). Section `89140876`: 0x38-byte nodes; a shelf's node holds its group hash (Casual `8ED27279`) and at
  +0x28 `{entries*, u16 count, u16 count, u32 0}`. The script reads the entries directly, no native in between.
- A sorted table item key -> group (2480 pairs) in the same file is not what the wardrobe reads.
- `wardrobe_shelves.cpp` gives every shelf that lists an NPC garment's template a list of its own with the garment
  appended (the template's entry, key changed). It walks the catalog from the game's own pointer (`0xABB8E50`, all
  records and their nodes, as VISE's `_ITEM_SET_ADD_LIKE` does); up to 1.2.2-dev.4258 it searched the memory for the
  image. A record holds a list of its own at +0x18 besides its nodes.
- 1.2.2-dev.4261 (2026-12-22): in the two wardrobes (`584369CB` Jason, `D1F7F979` Lucia) the garments no longer go
  on the game's shelves (all 466 casual shirts share one template, so they all lay under Hawaiian). Each group with a
  shelf that holds a template gets one more shelf at its end, key `0xE59.....`, title "ExtendedShops", copied from the
  sibling (kind, flags). The racks' lists are filled as before.
- The wardrobe's tree (root `8B4AFEEF`, 124 nodes for Jason, 158 for Lucia, each key once): kind `BAEE5C24` the page's
  tabs (Tops `F037FB2C`, Bottoms `9429D50A`, Footwear `BCBE8C8A`, Accessories `022D877B`, One Pieces `A9077E07`),
  `B9FDE434` groups of shelves (Jackets, Shirts `EEF07A0D`, Pants ...), `89BA4F9A` shelves, which hold items or a row of
  tabs `70734FA0` (T-Shirts, Tank Tops, Crop Tops, Baseball Caps). Tops, Footwear and One Pieces hold shelves and groups
  side by side, so their own shelf mixes hoodies, sweatshirts ... Two more small types (`18A93C8A`, `78A16518`) have the
  same root; what they are is not known.

## The wardrobe's check of the saved outfits (2026-12-24)

- Listing a saved outfit, the shared script (func_76BB79, func_606EBD) asks for the stored outfit
  (`_GET_HANDLE_OF_PERSCHAR_OUTFIT`), its entries (`_GET_ELEMENTS_OF_OUTFIT`) and goes through them. An entry that is no
  item (`_ITEMDATABASE_IS_KEY_VALID`) is passed over. An item must be visible (`UNLOCK_IS_VISIBLE`) and owned
  (func_605414), else the slot gets a new empty collection, which the next save makes final. Items of the types
  `47D7C9DA`, `851EBBD3` and `3D13303B` are only taken out of the outfit.
- The mod's item records turned kits the game passed over into items (issue 829: 2 of 4 outfits empty). An NPC garment
  fails the check when it is not owned, and also when it is owned but `npc_clothing=0`: its record stays in the tables,
  `UNLOCK_IS_VISIBLE` says no. `shop/saved_outfits.cpp` answers the check for the mod's kits as the game does without the
  mod. Seen in the game with `npc_clothing=0` (2026-12-24): dev.4311, which could not read the list, had an outfit with
  an NPC piece emptied at the first opening; with dev.4312 all four stayed, also after a restart and a save and load.
- A saved outfit holds clothing only: wearing one left a removed NPC beard off (1.3.1-dev.4311, 2026-12-24).
- `_GET_ELEMENTS_OF_OUTFIT` hands out an array object, not a plain count and cells (dev.4311 could not read it that way).
  It is laid out as the one of `_GET_ALL_INVENTORY_ITEMS_FOR_SLOT` (count +8, entry size +0x10, entries from +0x28).
- Over a save and a game restart an outfit loses NPC pieces, also with `npc_clothing=1` (slot `9C0B9D3B`: 6 entries with
  4 NPC kits before, 2 with 1 after). The entries are gone, not only their kits unloaded. A load without a restart kept
  them. Probably (not proven) entries whose kits are not in the kit store yet have no category and take each other's
  place while the save is read: one was left.
- So every save holds what its outfits with kits of the mod hold (`styles/outfit_record.cpp`, VISE's save data
  `ExtendedShops.outfits`, key and tag per entry), and after a load `styles/kept_styles_saved_outfits.cpp` puts back
  what is missing, each entry once its kit is in the store. The outfits are read once after a load, as the wardrobe's
  scripts list them and as its menu closes, never on a timer. VISE reads a name only at loads that begin after it was
  first asked for: after the update to this version a fresh game start is needed. Seen
  in the game with dev.4314 (2026-12-24): Jason's outfits were whole after three restarts, one deleted and one saved
  over stayed as the player left them, also with `npc_clothing=0` in between.
- Where a lost top, pair of trousers or shoes leaves an outfit bare, the game may put clothing of its own in before the
  mod can look. Lucia's outfit in slot `E251A9C6`, which she wore, came back from the save with the game's top `62D2E13B`
  in place of the NPC top `0C02D6AB`; dev.4314 took that for another outfit and the piece was lost for good. Such a
  stand-in is told by its place on the body (`outfit_stand_ins`) and goes out again once the NPC piece is back. It also
  comes where the player had saved nothing: an outfit of NPC trousers and shoes got a top (dev.4315).
- The list ticks every saved outfit whose entries are exactly what the ped's base outfit holds (func_02B8EE,
  func_00580F), so two outfits with the same content are both ticked, without the mod too.

## Remove tiles the game does not book: their price (2026-12-21, 1.2.2-dev.4197 to dev.4198)

A remove tile the game does not book (Remove Mod Piercings, Tattoos, Grillz, Nails) stands on a game item and shows
its price, although the mod refuses the purchase and removes for nothing. Answering its cost natives
(`_GET_ACQUIRE_COSTS_COUNT`, `_GET_ACQUIRE_COST_BY_INDEX`) with the free salon item 8FFBF352 made the tile read "FREE"
but "Currently sold out" with BUY greyed, with the price modifiers of 8FFBF352 (no entry: result 0) and also with
those of the stand-in (result 1). The cause is the one found for NPC hair before: `ITEMDATABASE_FILLOUT_ITEM_BY_NAME`
hands the menu a record with the costs in it, and it was still answered for the stand-in (cash) while the cost natives
said free; the purchase check found no cost of the kind it asked for. These tiles now have the free item's costs in
their own item entry and are asked by their own key, as every NPC style is when prices are off. Since 2026-12-23 the two
tiles the game does book (Remove Mod Hairstyles, Remove Mod Beards) are free the same way.
