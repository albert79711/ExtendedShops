# Modding notes: shops, items and kits in GTA VI 1.0.2.1

What we found while building ExtendedShops, for anyone working on appearance, shops or the inventory. All
addresses are RVAs in `game_scarlett_master.exe` of the Xbox Series build **1.0.2.1** as LarpCity maps it. Native
hashes and handler RVAs are from VISE's `natives.1.0.2.1.json`. Every hook in the mod checks the bytes at its
address first, so the values below double as a reference for that build.

Lists of every style item and NPC style the mod knows, with names, kinds, shops and NPC models, are in
[`styles/`](styles) (`shop_items.csv`, `npc_styles.csv`).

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
- **The menu filters entries** whose item record does not belong to the list it shows. An extra entry has to
  borrow the record of an item that is in that very list (we use the list's first item), not just of an item of the
  same kind. This is why NPC face tattoos and beards first did not show up.

## Items, kits and previews

- **Kit hash == item key.** A shop previews an item with `MISC::_INSERT_OUTFIT_COLLECTION_ITEM(collection,
  0x44E21C90 << 32 | key)` and puts the look on the ped with `INVENTORY::_ADD_INVENTORY_ITEM_TO_PED`.
- `MISC::_GET_KIT_CATEGORY(kit)` (handler `0x03E862D0`) gives a kit's category; for tattoos it is the exact body
  position. It returns 0 while the kit is not streamed in, so cache only non-zero answers.
- Kit store: lookup `0x65FB0(u8 store, hash)` → `0x3E24460`. The store array pointer is at `0xAB566C0`, 0x30 bytes
  per store: +0x10 records (0x58 bytes, category at +0x18), +0x18 group count, +0x20 Swiss-table groups (0xD0
  bytes: 16 control bytes, 16 slots `{u32 hash, u32 record index, u32}`), +0x28 ready flag.
- A tattoo's pose and camera in the studio come from `MISC::_GET_KIT_PROPERTY_VALUES`. Answering it for an own
  item of the same list gives foreign tattoos the right pose.
- The shop menus write the focused tile's item into the player's blackboard (`PED::_SET_PED_BLACKBOARD_HASH(player,
  CC31EF4A, item, -1)`, shared.cs func_78577E; also 2C47B34C, FB84369B, 5DF47896 at a list change) and remove it when
  the menu closes. The nail salon has no camera of its own for the feet: the game sells only fingernails (kit category
  B7F3ECA1), no nail kit has property 002F77D9, and the barber/salon script makes no script camera. The mod's
  Toenails tab therefore renders a script camera on the feet while the key holds an NPC toenail
  (`kept_styles_toenail_camera.cpp`). The salon's view is the gameplay camera steered by a custom camera request
  (func_6FE56A, preset 94DA0DEB; target point via func_3A97DB), and its camera update calls
  `RENDER_SCRIPT_CAMS(false, ...)` every frame (func_3A9A7F, also func_063A05/func_0638EE): a script camera of the mod
  is never shown there unless those calls are skipped (dev.482 log: "rendering no, active no, gameplay camera yes").
- **NPC-only kits are streamed with NPCs.** The 30 "Tattoos/Face" kits (page 20) are only in the kit store while an NPC
  wearing them exists. Nine models together wear all of them: `g_m_m_m7mara_00`, `g_m_m_koltandassoc_00`,
  `cmp_weedg_f_00`, `csc_mom_msevn_m_00`, `g_m_m_koltandassoc_ldr_00`, `s_f_x_dt_tattoopatron_00`,
  `cmp_kdock_m_00`, `ie_gangi_f_00`, `s_f_x_pg_pearlhousesalon_00`. Ped model hash = first half of MurmurHash3 x64
  128 (seed 0) of the name; character kit = `joaat(name)`. `REQUEST_MODEL` loads the model but not its kits, and
  `_REQUEST_OUTFIT_FOR_BODY_TYPE_FROM_KIT` crashes when the kit is not in the store yet.
- Barber beard items are not appearance-table kits and have no kit category. Style pages for facial hair: 3 beards,
  4 beard colours, 5 moustaches, 6 moustache colours.

## Purchases

The shop's sequence: `_INVENTORY_CREATE_ITEM_COLLECTION_BY_SLOT` → `INVENTORY::_INVENTORY_VALIDATE_ITEM_LIST(inv,
list*)` (0 = fine) → `SET_TRANSACTION_ITEM_COLLECTION_INFO` → `INVENTORY::_INVENTORY_APPLY_ITEM_COLLECTION`. The
item list holds pointers only, no item key; the item being bought is the one last previewed.

- The refusals come from the **transaction unlock check** `0x2EC3CA0` `bool(u32 id, u8* flag, ctx)`:
  `B1362542` when the item itself carries flag 8 (not unlocked for purchase), `1AE73071` when a required unlock (a
  pack or edition) is missing. `_INVENTORY_APPLY_ITEM_COLLECTION` runs the check again, so forcing only the
  VALIDATE result books nothing.
- Behind it is the **unlock flag test** `0x6132B0` `bool(set, u32 id, u8 flags)` with 24 callers. An id that is not
  in the set counts as locked.
- `F535BF14` means the item has no entry in the item extras table (see below).

## Item tables

Sorted arrays of fixed-size entries, item key in the first 4 bytes, `{T* entries; u16 count}`:

| Object (pointer at) | Offset | Entry size | Used by |
|---|---|---|---|
| A (`0xABB9AA8`, read at `0x2ED2479`) | +0x18 items | 64 | transaction lookup `0x33397F0` `(db, key) -> record` |
| A | +0x30 item extras | 40 | purchase step |
| B (`0xABB75A0`, read at `0x20A075A`) | +0x58 item definitions | 0x68 | lookup `0xB1ED80` (130 callers: ITEMDATABASE natives, inventory, dressing) |

- A new item needs an entry in **all three**. Copy a real item's entries and replace every u32 equal to its key
  with the new key; with B missing, the inventory booked the template instead.
- Extend the tables **once, early**. Inserting entries while the game runs shifts entries that game code holds:
  it froze the game once. A saved game's inventory is checked against the tables while it loads, so the mod
  extends them from a start thread as soon as table B is built (count steady above 1000).
- Write the new array pointer first, then the larger count: a reader in between sees the old count on the
  longer array.

## Dressing a ped from an outfit collection

The route VISE documents for `VISE::_LOAD_OUTFIT_COLLECTION` works from a native plugin too:

1. `MISC::_REQUEST_OUTFIT_COLLECTION()` → collection handle
2. `MISC::_COPY_PED_OUTFIT_TO_COLLECTION(ped, coll)` (ped is a 16-byte handle, two cells). Both copy natives end in
   `0x1AD8E10(ped, coll, mode)`, which empties the collection first: mode 2 (`_COPY_PED_OUTFIT_TO_COLLECTION`) copies
   everything, mode 0 (`_COPY_APPEARANCE_OF_PED_TO_OUTFIT_COLLECTION`) only appearance items (hair, tattoos ...),
   mode 1 (`_COPY_PED_BASE_OUTFIT_TO_COLLECTION`) only the rest. A look applied from an appearance-only copy leaves
   the ped naked.
3. `MISC::_INSERT_OUTFIT_COLLECTION_ITEM(coll, 0x44E21C90 << 32 | kit)` / `MISC::_REMOVE_OUTFIT_COLLECTION_ITEM`
4. `VISE::_LOAD_OUTFIT_COLLECTION(coll)` (VISE 0.4.0); underneath it is the game's collection load
   `0x27993D0(u32 coll, u8 owner = 6, delegate* on_loaded, delegate* on_failed)` with two zeroed 32-byte delegates,
   which the mod still calls itself on an older VISE
5. `MISC::_GET_APPEARANCE_OF_OUTFIT_COLLECTION(coll)` → 12-byte request (two cells), poll
   `MISC::_HAS_OUTFIT_REQUEST_LOADED(request)`
6. `INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED(ped, request, false)`, then `MISC::_RELEASE_OUTFIT_COLLECTION`

Our first own dressing attempt (`REQUEST` / `COPY` / `INSERT` / `_ADD_INVENTORY_ITEM_TO_PED` straight after a
purchase) crashed the game; skipping the load step is the likely reason.

### Scene looks (2026-12-16, not proven in game)

The shared script builds a look for a ped in `func_75F1E8` (shared.cs ~1340870): from the ped's base outfit
(`_COPY_PED_BASE_OUTFIT_TO_COLLECTION`, which leaves out appearance items such as hair), from one of the character's
stored outfits (`_GET_HANDLE_OF_PERSCHAR_OUTFIT` + `_GET_ELEMENTS_OF_OUTFIT`), or from the ped's appearance only;
then removes items by tag and puts it on with `MISC::_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED` or
`..._AND_OVERRIDES_...` (`func_75FA62`). Argument cells of those handlers: `_FORCE_APPLY_OUTFIT_FROM_COLLECTION_TO_PED`
(u32 collection, cell, ped in cells 2-3, u32 flags), `..._AND_OVERRIDES_...` (collection, cell, ped 2-3, two override
collections, flags), `PED::_SET_PRESET_OUTFIT_FOR_PED` and `PED::_REMOVE_PED_RESTRICTED_OUTFIT_ITEMS` (ped in cells
0-1). A player report (1.1.x): bought styles were gone for a while after sleeping. The sleep's own script is not in
shared.cs, so which route it takes is unknown; the "left the look" line in `logs\styles.log` names it.

## Loading an NPC's outfit without the NPC

Kits that only NPCs wear (the gang face tattoos) are in the kit store only while an outfit holding them is loaded.
`MISC::_REQUEST_OUTFIT_FROM_MODEL(model, outfit, 0, type)` does that for scripts, but wraps the request in a script
object. Its engine side can be called directly (`src/styles/npc_outfits.cpp`):

1. model info `0x00FB4C70(u64 model)` → info; outfit count at `+4`, 32-byte outfit entries at `+8`, outfit hash first
2. outfit id `0x027946F0(out, model, outfit hash)` → 12-byte request. It only names the outfit.
3. request load `0x007A0E80(out, request, owner 6, 16 zero bytes, on loaded, on failed)` → the request when taken.
   Every outfit load ends here, the collection load above too. All-zero 32-byte delegates mean no callback.

Five seconds later `MISC::_HAS_OUTFIT_REQUEST_LOADED` is true and the model's kits are in the kit store. Building
the id without step 3 loads nothing, and `MISC::_REQUEST_OUTFIT_PRELOAD` with a model name or kit hash hands out a
request that never loads.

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

## Inventory and saved games

- A saved game **keeps** bought NPC styles in the inventory, as long as the item tables hold them when the save
  loads. At load the game equips only what it can dress right away: styles whose kits are streamed later (face
  tattoos) are owned but not worn, so they have to be put on again afterwards.
- `INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped)` → i32; the shops' inventory id is also the first argument of
  `_INVENTORY_VALIDATE_ITEM_LIST`. `_INVENTORY_GET_ITEM_QUANTITY_WITH_ITEMID(inv, item, true)` → i32 (handler
  `0x03E8A820`), `_INVENTORY_FIND_GUID_FROM_ITEMID(inv, item)` → 16-byte GUID (`0x03E89E90`),
  `_REMOVE_INVENTORY_ITEM_BY_GUID(inv, guid*)` (`0x04A8BFA0`). Signatures read from the handlers.
- **Who dressed the player?** The return address of `_ADD_INVENTORY_ITEM_TO_PED` / `_APPLY_INVENTORY_ITEM_TO_PED`
  lies in the game, in your own module or in another mod's module (`GetModuleHandleExW` with
  `FROM_ADDRESS`). That is enough to step back when a character editor dresses the player.

## Character kit files

`packs.rpf/packs/base/data/character_kits_streamed.rpf` holds one file per ped model (file name = model name, or 16
hex digits = model hash): the kits the model's outfits can use. Records are 0x58 bytes: kit hash at `+0`, a count
twice at `+8` / `+0xC`, kit category at `+0x18`. A second kind of record is a **variant** `{kit, base kit, 24 zero
bytes, ...}` with no category of its own (it takes the base kit's). Loading a model's first outfit (see above) brings
all of its kits into the kit store. `tools/gen_npc_styles.py` turns a scan of these files into the mod's tables.

## Hair strand parts (type 88)

A hairstyle's strands are type 88 resources named `<model name without _full><suffix>` (`_base`, `_nape`, ...,
each with `_lod1`..`_lod3`); nothing in the kits or the model points at them, so the converter tries the suffixes in
`tools/esconvert/src/hair_suffixes.txt`. A part under an unknown suffix is placed by its points alone ("all88"), and
a part that lies near both base heads or far from both stays as it is (`convert_unplaced.txt`). Most of those were
male parts at the neck and lower edge (male neck height is where the female head sits): on Lucia they floated 9 cm
too high. Names were found by hashing known model names with suffixes built from the words of hair names in
`names.txt` (MurmurHash3 x64 h1, seed 0, lower case): `_nape2`, `_base_bottom`, `_bottom_transition`,
`_dreads_bottom`, `_shortlocks`, `_pony_ends`, `_backextra`, `_base_burnt`, `_fringe_braids`, `_stubble2`,
`_moustache`, `_mustache_base`, `_beard_hairline`, `_dreads_ponytail` (47 of 217 unplaced parts, 46 of them male).
The rest take the body of a known part they lie on (LOD siblings share their points), checked first on named parts.
The mod streams fitted files only for the models the player wears or looks at and finds a model's strand parts by
the name prefix, so a part written as `<hash>.strands` never got its fitted file. Since 1.1.0-dev.137 such a part is
written as `<model base>__<hash>.strands` when a known part of that model covers it; 381 more suffixes (`_topfill`,
`_fade3`, `_base_back`, ...) came from a second hash search over all placed unnamed parts (395 of 1214 named).

## Menu colours and layout (research, unfinished)

- **Colour table:** `platform:/data/ui/loose/main_colortable` (in `data.rpf`), loaded by `0x01B19640`. Store object
  pointer at `0x09E24DB8`: entries at `+0x28`, count (u16) at `+0x30`. An entry is 20 bytes: `joaat` of the colour's
  name (`COLOR_RED` ...) and four ARGB values; 1,010 entries. Changing an entry would recolour every user of that
  name, not one menu.
- **Layout source:** `0x04062610(parser, element, destination)` turns layout elements into widgets (VISE detours it
  too). Element: `+8` attributes (24 bytes: `char* name`, value, kind at `+0x10`, 0 = string), `+0x10` count (u16),
  `+0x30` next sibling, `+0x48` first child, `+0x50` / `+0x58` child array and count. **-1 is used as an empty
  pointer**: check for it before following a child.

## Helpers kept for reference (not compiled)

Two functions nothing in the mod calls any more. They are kept here because they hold researched addresses and
layouts of 1.0.2.1; the names they use (`wearer_of`, `kTakeKitOff`, `readable`, `g_log` ...) are those of the file
they came from.

### Taking a kit off a ped without asking the kit store (`src/game/game_calls.cpp`)

What `PED::_REMOVE_OUTFIT_KIT_FROM_PED` does once it knows the kit: the wearer's info (`kWearerInfoOfId`, flag at
+0x2A), then the two calls at `kTakeKitOff` and `kTakePartOff`.

```cpp
bool take_kit_off_wearer(EntityHandle ped, uint32_t kit)
{
    const Wearer w = wearer_of(ped);
    if (!w.wearer || !kit)
        return false;
    const uint8_t* info = reinterpret_cast<uint8_t* (*)(uint32_t)>(w.base + kWearerInfoOfId)(w.id);
    if (!info)
        return false;
    const uint8_t flag = info[0x2A];
    reinterpret_cast<void (*)(uint8_t*, uint32_t, uint8_t, uint32_t)>(w.base + kTakeKitOff)(w.wearer, kit, flag, 0);
    reinterpret_cast<void (*)(uint8_t*, uint32_t, uint8_t)>(w.base + kTakePartOff)(w.wearer, kit, flag);
    return true;
}
```

### Finding the item whose UI data holds a picture key (`src/shop/item_tables.cpp`)

The UI data table (pointer at image + 0x0ABB75A0, array +0x110, count +0x118, 0x30 bytes an entry) holds each item's
pictures at +0x20 (count +0x28), three 64-bit values a picture.

```cpp
// Developer: which item's UI data holds `key` among its pictures (three 64-bit values each), and in which place.
void developer_find_picture_key(uintptr_t image_base, uint64_t key, uint32_t texture)
{
    auto* db = *reinterpret_cast<const uint8_t**>(image_base + 0x0ABB75A0u);
    if (!g_log || !db || !readable(db, 0x120))
        return;
    const uint8_t* arr = *reinterpret_cast<const uint8_t* const*>(db + 0x110);
    const size_t n = *reinterpret_cast<const uint16_t*>(db + 0x118);
    if (!arr || !n || !readable(arr, n * 0x30))
        return;
    char line[300];
    size_t with_pictures = 0;
    for (size_t i = 0; i < n; ++i) {
        const uint8_t* e = arr + i * 0x30;
        const auto* images = *reinterpret_cast<const uint64_t* const*>(e + 0x20);
        const uint16_t count = *reinterpret_cast<const uint16_t*>(e + 0x28);
        if (!images || !count || count > 16 || !readable(images, count * 24u))
            continue;
        ++with_pictures;
        for (size_t q = 0; q < count * 3u; ++q)
            if (images[q] == key && (!texture || static_cast<uint32_t>(images[q / 3 * 3]) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3 + 1]) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3 + 2]) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3] >> 32) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3 + 2] >> 32) == texture)) {
                const uint64_t* im = images + q / 3 * 3;
                std::snprintf(line, sizeof line,
                              "dev: picture key %016llX is value %zu of picture %zu (of %u) of item %08X: %016llX %016llX %016llX",
                              static_cast<unsigned long long>(key), q % 3, q / 3, count,
                              *reinterpret_cast<const uint32_t*>(e), static_cast<unsigned long long>(im[0]),
                              static_cast<unsigned long long>(im[1]), static_cast<unsigned long long>(im[2]));
                g_log(line);
                return;
            }
    }
    std::snprintf(line, sizeof line, "dev: picture key %016llX is in no item's UI data (%zu of %zu items have pictures)",
                  static_cast<unsigned long long>(key), with_pictures, n);
    g_log(line);
}
```

## The inventory's add record type

- The record the scripts hand to `_INVENTORY_ADD_ITEM_BY_GUID` starts with a pointer to a type object; the type holds
  0 at +0, the fixed hash `D21B3990DF027728` at +0x10 and two pointers into the same 4 GB area at +0x20 / +0x28. The
  object lives in the scripts' memory and moves with every game start and save load (seen: `1D0E608228`,
  `1D12A08228`, `1D13208228`). Fixed are only the hash and the place inside its block: always `0x8228` past a 64 KB
  border. The mod looks there first and reads the whole memory only when that fails (1.0.43).
- Whether a pointer in the exe leads to it: developer probe `dev/type_probe.cpp` (dev.53-58, removed in dev.60: no
  fixed way exists and the probe cost 150-270 ms per second after the type was found). First result (2026-12-15, type at `1D13208228`): three
  steps back from the type itself found 2, then 5, then 0 places pointing at it and no pointer in the exe. All three
  addresses seen are `0x8228` past a 2 MB border too, so from dev.55 the probe also follows pointers to the starts
  of the type's memory (allocation, region, 2 MB and 64 KB block), goes five steps, reads every module's data and
  mapped memory and logs where each place lies. Result (08:08, type at `1D12A08228`): the type lies in one large
  private allocation that starts at `1D00000000`, the same 4 GB area as every address seen. From dev.56 the search
  first tries `+0x8228` in each 2 MB block of the allocation the remembered address lies in (a few hundred reads),
  then every 64 KB block, then the whole memory.
- The search asks `VirtualQuery` once per region: a query inside a large committed region looks through it to its
  end (several ms), which made the game stutter for minutes when it was asked per 64 KB step (dev.52).

## Where a booked item goes (2026-12-15)

- The add record (`type_D21B3990DF027728`, shared.cs func_219DB1): +8 reason, +0x24 item, +0x28 count, +0x2C parent
  instance (16 bytes), +0x3C slot under that parent, +0x40 pathset (FFFFFFFF when a parent is given). The shops' own
  add record of beard `078C943A` names parent `80000000:459582302BBD3F` and slot `1EEEB258`.
- Booked by the pathset alone (parent empty), a style is held (count 1, the save keeps it) but never gets a worn mark:
  the game does not dress it after a load. Booked with the parent and slot `05A6C39D` (the purchase transaction's own
  slot, a separate argument of the put-in, not the item's slot) the game answers and adds nothing (count 0).
- The item's slot is what `_GET_ALL_INVENTORY_ITEMS_FOR_SLOT(inventory, item, pathset, 1, &array)` lists (shared.cs
  func_03747A reads it for the put-in record): array object count at +8, entry size 0x20 at +0x10, entries from
  +0x28 (parent instance, item at +0x10, slot at +0x14, quantity at +0x18), also for an item not held yet.
  dev.79 books into that place: the count then survives save and load.
- A slot holds one equipped item at a time. Every tattoo, the game's and the NPC ones, sits in the same slot
  `1E13E02C` (173 in Lucia's test inventory); equipping one takes the mark from the one before, also on a purchase.
  The game keeps tattoos on through the character's stored look: two game tattoos, only one marked, both were back
  after a load (2026-12-15 13:08). NPC tattoos are not put back by the game because their kits leave the kit store
  during the loading screen; the mod puts them on once at the load.
- `INVENTORY_GET_CHILDREN_IN_SLOT_COUNT(inventory, parent*, slot)` / `_INVENTORY_GET_CHILDREN_IN_SLOT_ITEM(inventory,
  parent*, slot, index, out)`: 64-byte record, +0 the instance, +0x10 the item, +0x14 the parent, +0x24 the slot,
  +0x28 equipped (1/0).
- `_REMOVE_INVENTORY_ITEM_BY_GUID(inventory, guid*)` answers 0 for a booked NPC style and leaves it (count 1).
- The use record (the barber's remove, `_INVENTORY_USE_STACKABLE_ITEM(inventory, record)`, record type
  `type_5C1D1191FBC36CF7`) takes a booked NPC tattoo out: 4C03AF9A count 1 -> 0 within 1.5 s (dev.88, no stall). Its
  type object holds the hash at +0x10 like the add record's and lies in the same allocation, 0xABE0 into a 64 KB
  block (1D5B5CABE0 beside add type 1D5B608228); a purchase's out record (second cell = bare slot 05A6C39D) has the
  same type.
- `INVENTORY_GET_GUID_FROM_ITEMID(inventory, parent*, item, slot, guid*)`: the parent is an input (empty = the whole
  inventory). `_INVENTORY_FIND_GUID_AT_SLOT(inventory, 4, out)` gives the appearance parent.

## Teeth and grillz

- Every adult ped wears the same teeth: `teethmodular_fr1_000_regular_ws00_full` (female) and
  `teethmodular_mr1_000_regular_ws00_full` (male), with `+hi` (about 3,600 vertices) and `+lo`; Jason and Lucia have no
  teeth or mouth model of their own. The female teeth sit 2.2 mm farther back and 1.9 mm lower than the male ones moved
  by the male-to-female head move.
- Upper teeth hang on bone `B724BD57`, the lower ones on the jaw `B995B182`; single teeth have bones of their own. The
  grillz use the same bones (`fr1_001` / `mr1_001` upper row only, `mr1_004` both rows), so a fit in the bind pose holds
  when the mouth opens.
- The four grill models (`teethaccsgrills_fr1_001`, `mr1_001`, `mr1_002`, `mr1_004`, `_regular_ws00_full`) lie on the
  tooth surface itself: `mr1_002` and `mr1_004` are behind the tooth front in 20 and 30 of 100 places (up to 6 mm),
  `fr1_001` and `mr1_001` up to 0.7 mm. The converter lays them over the wearer's teeth
  (`tools/esconvert/src/teeth.rs`).
- Grill parts (184 bytes, kit file `character_kits_streamed.zmt`) carry either a real texture set of their model
  (`fr1_001`: `DB74B933...` / `6EB9DCFF...`, `mr1_001`: `010BEF70...`; the set of the other body draws black) or the
  palette set `D2288F45 13B3A5B9 8DC90D48` with a palette name at part +0x40 (`fr1_001` `C31870ED`, `mr1_001`
  `D23C8F39`, lists in `kit_settings.zmt`). A palette part is coloured by the kit record's tint bytes (+0x20, three
  bytes; +0x1C goes with them, `2071BB12` on the game's grills). NPC Grillz `3B367C8F` and `9CB0EAB2` are the
  game's templates with tints `FF FF FF` (unset) and draw nothing when worn alone; the game's own grills are kits
  made from them (`5E8B3D38`, `11E6C54D` and their children) with real sets or tints. Kit records are 0x58 bytes:
  kit, base, part count twice, parts pointer, category, +0x1C, tints.
- Kit properties: record +0x30 points to entries of 24 bytes sorted by key (key, 0, u32 count twice, pointer to
  u32 values), +0x38 two u16 counts. `2D497CDB` (joaat `kittype`) is `3AA5D196` (`garment`) on the kits the game
  puts on and `F68E1EC3` on 103 templates its own kits are made from; `1C65C1AA` lists the part slots a kit shows
  (`5E8B3D38`, made from `3B367C8F`, lists the template's five part slots); templates have none. The look build
  leaves a template out on every ped: copies loop test 1.1.3-dev.401 put `3B367C8F` and `9CB0EAB2` on Jason and four
  NPCs of both bodies, all missing, while `2D949F89` and `052BB0D0` (made from them) stayed on; kittype `garment`
  alone (dev.406) did not keep them on, nor did the shown-slot list (407), the colour (408), all properties of
  `11E6C54D` or palette names 0 (probe dev.409). With the whole record of `5E8B3D38` the template stayed on all six
  peds. Taking away the parts' choice map `35FF19D7` (part +0x58, reference +0x60, u16 counts +0x68, only on the 1271
  kits other kits are made from) and the store's field +0x54, with the real grill's properties and colour, was still
  not enough (dev.433). The cause is the parts' materials (dev.441, 2026-12-16 16:45): templates draw with the
  palette set `D2288F45` / `13B3A5B9` / `8DC90D48` and a palette name at part +0x40 (fr1 `C31870ED`); only the 601
  kits other kits are made from use it, the kits made from them name real materials. With the materials of
  `5E8B3D38` / `11E6C54D` in each slot, both templates stayed on Jason and four NPCs; parts lying in the mod's own
  memory are fine. The two templates are the only ones in the mod's tables; `fit/kit_templates.cpp` gives their
  records own parts in the materials of their game grill, without the choice maps, +0x54 0 and the colour of the
  game's grill made from them (1.1.3-dev.492).
- The game's grills are colour variants of two kits made from the templates, `5E8B3D38` (Lucia's `fr1_001`, five
  parts in real materials) and `11E6C54D` (Jason's `mr1_001`, fifteen parts): each sold grill names one of them as
  its base, has no parts of its own (`2D949F89` / `052BB0D0` add two gem parts) and differs only in its properties
  (the shown part slots `1C65C1AA` pick the design) and its three tint bytes at +0x20 (palette indices 0x00-0x3F):
  Lucia's Gold Panels `14A3ED98` `22 3B 34`, Gold & Diamond Bejeweled `E267091F` `13 3B 13`, Gold Window Frame
  `F33AAAC6` `1D 3B 1D`, Gold Canine Panels `492B56B6` `31 3B 31`, Gold & Pink Bejeweled `2D949F89` `3B 1D 3B`;
  Jason's Gold Panels `27DAF62E` `3B 22 3F`, Gold & Pink Bejeweled `052BB0D0` `3B 1D 3F`, Diamond Bejeweled
  `3FC7A60F`, Window Frame `AD01C06A` and Canine Panels `B29F0BB8` `3B 3F 3F` (+0x1C `2071BB12` on Jason's, 0 on most
  of Lucia's). The palettes are named in `kit_settings.zmt` (`C31870ED` 182 entries, `D23C8F39` 272; an entry is a
  name hash and an index byte, no colour). The mod's own grill colours are such kits under a name of their own
  (`fit/grill_colours.cpp`, `tools/grill_colours.tsv`): the game grill's record with other tint bytes, answered at the
  kit store lookup `0x65FB0` like the per-character copies.

## The ped pool (2026-12-15, dev.167)

- The entity pool table at 0xABBE7C0 holds 32 pools; an entity id names its pool by `(id >> 17) & 0x1F` and its
  index by `id & 0x1FFFF`. Pool: +0 items, +8 item size (u32), +0xC and +0x10 two size fields (the pool statistics
  at 0x88AE4A read both), +0x28 one u32 per index (bits 17..26 the generation, `(word & [+0x30]) == [+0x30]` in
  use). The player's own id gives the ped pool. `peds_in_pool_of` (`src/game/game_calls.cpp`) walks it up to the
  larger size field, after `readable()` of the words and the items; the shop priority logs both fields once.
- The game also keeps per-type lists of used indices (u32 count + u16 array, e.g. 0x77D8E5C / 0x77D8E60 for pool 1,
  loop at 0x33AE66); not used yet.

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

## Per-character copies (2026-12-16, 1.1.3-dev.205 to dev.362)

One model streams one file for everyone, so a style converted for the other body was either right on Jason or on
Lucia. A copy is a model of its own: the converted file renamed with the same length (`_mr1_` -> `_fx1_` for the
female copy, `_fr1_` -> `_mx1_` for the male one), its `<name>.#dr` string and the u32 `joaat(name)` key in the
file patched (4-aligned; `hairbuzzcut_fx1` key at 0x6C0). Strand files stay as they are and are registered under the
copy's hash. What the game asks of a copy, each answered by a hook in `src/fit/copies_hooks.cpp`:

- Asset registry, lookup 0x257FE90 (groups, table, hash), table at `[0x9DC62C8]`: value `{drawable, lo, hi, word}`.
  The copy gets the original's value with the copy's own names (dev.205, dev.222).
- Model data 0x694620 (hash, flags): object 0x40 bytes, +0x10 the list of a hair model's strand parts (u32 header,
  count `(hdr >> 3) + (hdr & 7)`, then qword hashes; 0x110 bytes copied). The copy's list names the copied strands.
- Strand LODs 0x2BD1980 (out `{pointer, count}`, strand hash): three LOD hashes (dev.231).
- Files: `RegisterStreamingFile` 0x258E220 for the model (raw entry via the RawStreamer 0x7BC7FC0 vtable +0x2A8);
  strands are refused there and go into store 88 with AddSlot (GetModule 0x55AEC90, vt+0xE0), SetObjectHandle
  0x5561790 and SetResourceFlag 0x55AEC40.
- Everything handed to the game for a copy lives in never-freed VirtualAlloc memory: after a hot reload the DLL's
  globals are gone while the copy stays loaded (dev.307: bald).
- A look's body: the look object of the build 0x2795BD0 holds at +0xB0 female `3639210EAB791B13` or male
  `AE1C116888BE974A`. Each kit object of the look is filled by 0x3E4AB30 (store, kit, part, kit object; only caller
  0x2792EEE). Swapping the kit there is not enough: the look's kit list (+0x190, u32 count +0x18C, 24-byte entries:
  +0 kit, +8 part) and its items (u32 count +0x350, block pointers from +0x358, 16 entries of 8 bytes: u8 kind 4,
  u32 item at +4) must name the same kit (dev.303, dev.308).
- An own kit is the game kit's hash XOR `9E3779B9` (female) / `7F4A7C15` (male), its record the game's with the
  copies in its parts and, where the base kit draws one, the own base kit at +4 (a variant drawn with the game's base
  kit showed the base's parts, dev.233). The kit store's lookup 0x65FB0 answers it when the game's lookup misses.
  Never put an own kit into the store's slots: the store rebuilds its record array when NPC outfits come and go, and
  a slot's record index then points into nothing (dev.341 crash at 0x3E47955).
- The original model's slots keep the game's file from the start of the game; marking them later came too late once
  a look held the slot (dev.341).
- Worn-kit reads map an own kit back to the game kit (`copies_game_kit_of`), or the mod's own-hair rule dressed the
  player again every 0.6 s (dev.261).

## Things that did not work

- Keeping hidden NPCs spawned for their kits (worked, but nine extra peds; replaced by the outfit requests above).
- Patching a kit's category in the kit store to make the menu show it.
- Forcing `_INVENTORY_VALIDATE_ITEM_LIST` to 0 without the unlock check: "Purchased", but nothing booked.
- Swapping the hairstyle the barber puts back on when leaving the chair: the game dresses from the inventory again
  later.
- Head tattoo pages (20-23) for NPC tattoos: they do not match the studio's zones; the kit category does.
- Unloading a hot-reloaded plugin while game threads may still be in its detours: pin the module and only disable
  the hooks.
- Per-item texts through the text lookup, decided by the order of lookups: the menu looks a shared label up once and
  shows that answer on every row.
- Changing the picture entries in an item's UI data to give a tile a picture.
