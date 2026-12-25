# Items, kits and their files

Part of the [modding notes](../modding-notes.md) (GTA VI 1.0.2.1, RVAs in `game_scarlett_master.exe` as LarpCity maps it).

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
- VISE 0.9.5 and newer hook the lookup `0xB1ED80` too, for clothing other mods add (`VISE::_ITEM_INFO_ADD`): once a
  session, at the first call, and only while the function's first 16 bytes are the game's. The mod's hook therefore sits
  behind those bytes (`shop/item_lookup_stub.hpp`): push rsi, push rdi, `sub rsp, 28h`, key to esi, database to rdi and
  a call of the check `0x93E910`, whose answer (al) the code from byte 16 on tests. The stub undoes them and goes to the
  mod's lookup; the mod's call of the game's lookup does them again. VISE places its hook when a mod asks for it.
- Up to 1.3.1-dev.4315 (1.3.0 too) the mod took its hook off while a save was loading and had VISE place its five hooks.
  VISE stops every thread of the game for each and lists the threads anew while they are stopped. One of seven starts
  stood still there (2026-12-24, 12:41): the mod's last line was the call of `VISE::_ITEM_INFO_ADD`, VISE's log had no
  hook installed, 199 of 200 threads were stopped. Which lock VISE waited for is not known.
- Both sides publish new arrays: one that still holds the mod's entries counts as extended (`takes_over_grown_array`).
- `VISE::_ITEM_SET_ADD_TO_NODE` puts another mod's item into the game's own list of a clothing rack, at any time. The
  mod answers a rack from a list made once, so each ask looks for items that are new in the game's list
  (`take_items_other_mods_put_on_rack`). VISE's counter functions hook four `PLAYER::` interaction natives, again only
  on untouched code: the developer trace leaves those alone when VISE offers them (`wide_trace_leave_rack_natives`).

## The kit store counts its holders (2026-12-24)

- Store 0 (`[0xAB566C0]`): a slot is 12 bytes, hash, record index and at +8 a 16-bit count. Every loaded outfit that
  names a kit counts once; at 0 the kit leaves and the store's last record moves into the gap, so neither a record's
  address nor its index may be kept.
- Insert `0x3E4A090(store, const u32* kit)`: a kit that is there only gets its count raised and nothing but the hash is
  read; for one that is not there a whole record is copied from the caller. Remove `0x3E4A410(0xAB566B0, store, hash)`
  takes the lock itself. Lock `0x4B40` / unlock `0x4D9DAB0` on `0x98D4618`, one thread may take it more than once.
- NPC outfits given back took the kits of worn tattoos and garments along: tattoos came and went, and the game's own
  dressing after a load found no kit. `fit/kit_hold.cpp` counts the mod as one holder more for what the leads keep or
  wear, only while the kit is in the store and under the lock. Nothing is given back during a session.
- Of five worn NPC garments a load brought back two or three (issue 839, logs of 1.3.0). The mod remembered the one put
  on last; the others came back only where the inventory still marked them worn, and an older pair of boots that had
  kept its mark came back instead of the ones worn. The game filled the rest with clothes of its own. When it takes the
  marks off is not known: `kept_styles_worn_look.cpp` writes the moment to `styles.log` ("lost its worn mark"). Since
  then the save holds the whole look (`styles/worn_look.hpp`).
- The game saves 1 to 2 s after the wardrobe closes (2026-12-24, dev.4311). Taking a garment off or putting an outfit on
  there takes the worn marks off at once, before the lead is dressed anew, so the marks count for the save. A game
  start dropped three of five marks without a line in the log.
- After a load the game's scripts can work an item transaction off (`_INVENTORY_APPLY_ITEM_COLLECTION`, reason
  `C2BB4AFA`, no key pressed) and dress the lead with `_ADD_INVENTORY_ITEM_TO_PED`: NPC glasses lost their mark and came
  off (2026-12-24, 6 s after the loading screen; at another load of the same day it came before the mod's dressing and
  did no harm). What the transaction is for is not known. The mod looks once, 6 s after its dressing.
- Where the save has the lead wear nothing (NPC trousers and shoes, no top), the game may put clothing of its own on at a
  load. It is told by its place, which nothing in the worn look dresses (`put_on_where_bare`), and comes off with the
  mod's dressing; it does not enter the worn look. From the first look at the dressed lead on, or once a clothing store
  or the wardrobe was open, what is put there counts as worn.
  With those clothes comes a bracelet of the game's (`6539DB49` on Lucia, dev.4316), which goes too
  (`game_extras_on`). Lucia keeps a top on when she would have no bra under it (`kept_for_decency`). The wardrobe takes
  off no trousers or shoes, and Lucia's tank top stays under what she takes off.
- An NPC shirt put on and taken off again in one wardrobe visit was put on again as it closed (dev.4316, 2 of 2): at the
  second press the wardrobe asks for no garment any more, so the press was not seen. The worn mark goes at once and
  counts now (`note_picked_garment_taken_off`).
- A look names a garment with its way of wearing (part tag: trousers `1AB6387F` as `0CA9532A` without a belt, as
  `44E21C90` with one). The mod's dressing named the plain way, so after a load the trousers had a belt, though the
  saved outfit held the right tag (dev.4317, 3 of 4 starts). The way is read off a copy of the lead's look and kept
  beside the worn look (`kept_styles_worn_ways.cpp`, save line `a`, `way` in KeptStyles.txt); a garment without a known
  one goes on in the first way it lists, as the stores put it on (`garment_first_way`).
- Lucia's piercing set `022B34A7` went off for good as the styles were put on anew 20 s after a start with her save
  (2 of 2, dev.4317): taken off and applied in one tick, the game left it off, though the look named it. Why this one and
  none of Jason's is not known. What such a renewal loses goes on once more (`put_back_what_a_renewal_lost`).
- The game's dressing at a character switch looks like a wardrobe that closes (outfit "Nightwear", 5 s before the mod
  dresses the lead). Until the mod's dressing after a load is through, it says nothing about what is worn.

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
  peds. Taking away the parts' map of hidden zones `35FF19D7` (part +0x58, reference +0x60, u16 counts +0x68, only on the 1271
  kits other kits are made from) and the store's field +0x54, with the real grill's properties and colour, was still
  not enough (dev.433). The cause is the parts' materials (dev.441, 2026-12-16 16:45): templates draw with the
  palette set `D2288F45` / `13B3A5B9` / `8DC90D48` and a palette name at part +0x40 (fr1 `C31870ED`); only the 601
  kits other kits are made from use it, the kits made from them name real materials. With the materials of
  `5E8B3D38` / `11E6C54D` in each slot, both templates stayed on Jason and four NPCs. `fit/kit_templates.cpp` writes
  the materials of their game grill into the store's own parts, sets +0x54 0 and gives them the colour of the game's
  grill made from them (1.1.3-dev.492; in place since 1.2.2-dev.1861).
- Part +0x40 is the part's own layer and the map `35FF19D7` the zones it hides, per layer (u32 layer, 32 bytes of zone
  bits; a vertex names its zone in the first byte of slot 26). Only templates name them, the kits made from them
  inherit both. Piercing sets and grills hold every piece in one model and hide zones of layer `275822C4`: each part
  slot (way of wearing) leaves out other pieces. Set `piercingsmulti_fr1_020` (template `D1BDBEB4`): ears 0, 1, 11, 33,
  34, nostrils 10 and 16/17, brows 21 and 26, bridge 31, septum 32 (the brow and nose pieces are only in the `+hi`
  model); an NPC wears it in way `C259C4D2`, which hides all but 0, 10 and 16. The mod cleared both fields in the
  shared templates up to 1.3.0, so NPCs showed every piece (issue 848, read from the files 2026-12-24).
- The kit store owns a record's parts array and frees it: when it removes a record it moves the last one into its
  slot (+0x3E4A894, the 184-byte part array assign +0x55682B0 frees the old parts and their lists through +0x3AB0).
  +0x3AB0 asks each of the game's allocators whether it owns the pointer and stops at `int3` +0x3BF4 when none does.
  Parts the mod allocated itself (`VirtualAlloc`, 1.1.3-dev.492 to 1.2.2-dev.1832) crashed CNF there 2026-12-18
  00:32 while NPC outfits were given back in the Piercing Sets tab (freed pointer page-aligned, its parts in the
  piercing template material `D01C36CA...`). Never point a store record at memory the game did not allocate.
- The game leaves a piercing off when a look holds a piercing set (`1B2AE76C`) and an ear lobe piercing (`CC2298F7`),
  although their categories differ; upper ear, nose, brow and lip go with a set. With a lobe piercing worn all 62 set
  tiles showed nothing (2026-12-23). The mod counts both as one place (`styles/piercing_places.hpp`).
- `copies_hooks` detours the kit lookup `0x65FB0`: a check of its bytes after that sees the mod's own jump. NPC
  piercings stayed black because the step that gives them their metal was switched off by such a check (2026-12-23).
- NPC piercing sets have templates too (2026-12-18): 25 NPC piercings draw with the palette set `D2288F45` and a
  palette name `8FF4334D`, tints `FF FF FF`, and showed nothing in the studio. The kits made from them name
  `D01C36CA...` or `2E679672...` materials (per model), either on every part slot or only on the slots of their
  `1C65C1AA` list (most list one, `44E21C90`). `tools/gen_identical_styles.py` gives each template the material of
  a kit made from it whose look no listed style shows on every slot (`generated/piercing_templates.hpp`, worn
  through `fit/kit_templates.cpp`); where only a listed kit showing every slot is left, the template is its proven
  copy (1.2.2-dev.1831).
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
- The three tint bytes are colour zones (test 1.2.2-dev.961 on Panels and Bejeweled of both bodies): the first
  colours the grill's body, the second its stones, the third showed nothing on those designs (maybe used by another
  design). Two-tone grills are therefore body and stones in different palette colours.
- The tints colour a grill only with `2071BB12` at record +0x1C: every one of Jason's grills has it, of Lucia's only
  Gold & Pink Bejeweled `2D949F89` (which also draws its body slot in `6EB9DCFF`, the others in `DB74B933`). Lucia's
  own colours made from her other grills (+0x1C 0) all looked the same gold in game (1.2.2-dev.1741); the mod's own
  colours now carry `2071BB12` (unconfirmed in game whether the texture matters too).
  Jason's Bejeweled drawn with Lucia's texture `DB74B933` stayed gold and white (2026-12-23), so the colours come from
  the tints. The test tiles are gone; their numbers 113 to 119 stay unused.
- A kit part's words at +0x10 are 64-bit texture names (diffuse, then normal and a third map) that override the
  drawable's shader parameters: the grill drawable names its five textures by such hashes only (shader parameters
  of type 6) and holds no texture data. Textures live in the `.ttpf` stores. A kit made from a base can override one
  slot's textures with a part of model 0 (`2D949F89`).
- A game beard item names an outfit, and the kit in it can be one the NPC style tables list too: Pencil Mustache
  `013D77F8` puts on kit `9CE0FB76` ("NPC Beard 196"), Half Horseshoe Mustache `078C943A` kit `7BF39BA2`
  ("NPC Moustache 6"), Horseshoe & Growth `D34B1C10` kit `24ADB8C0`. Dressing a ped from a look also books the
  inventory: every item whose kit the look holds is added and marked worn. An NPC style's kit is its item, so the
  engine added that item to the single beard slot and the bought game beard left the save (count 0, paid). While the
  game dresses from a look (1.5 s from `_ADD_INVENTORY_ITEM_TO_PED`), the item lookups answer "no item" for the
  kits of the game beard worn (`set_kits_of_worn_game_items`, `shop/native_hooks.cpp`).
  Most of the game's beards have such a kit (33 NPC styles, `npc_styles_in_game_beards`, `shop/style_copies.cpp`), as
  Unkempt Full Beard `34AF6B37` with `E8E55D0E`. A load books the save's look itself, 8 s after the loading screen comes
  up and before any look goes on a ped: `03E8FCBA` -> `03E971B8` -> `027C6B8E`, which asks the item definition lookup
  about each kit first and puts the item into the inventory. The inventory cannot be asked by then which beard is worn,
  so that one caller gets "no item" for all 33 during a load, except those a lead bought as NPC styles. Not the other
  callers: `0288B4EB` reads the save's inventory and drops what has no definition.
  Game make-ups with brows or lashes of their own have the same fault: EA0CE93C puts on DC1FC815 and BB0A7FD4, both
  NPC styles. 0.1 s after the purchase the lashes take the worn mark, and the shop's remove takes only them off.
  Hiding the kits from the item lookups as for beards is not enough (tried 2026-12-24, taken back): with count 0 they
  count as shown and not bought (`take_off_unbought_previews`), which takes them off and the mark with them, and a
  remove of the game's item leaves the kits on (`on_item_used_up` passes over game items).
  A dressing from a look can also take a beard's worn mark without another item getting it (Lucia after a night's sleep,
  2026-12-25): the beard is on, its tile reads as not worn. `mark_worn_beard_again` asks for the mark where the mod looks
  at the lead after such an event, three times a session at most for each beard.
  Five make-ups name Lucia's face set (`2E50B2E8 776B20B8 5305781B 72C83830`) for either lead. In Jason's shop look they
  took the place of his `025F155A` and `5D08BCE5`; `keep_own_face_with_game_makeup` puts his back.
  The shops leave such an NPC style out (`game_item_of_kit`, `shop/style_copies.cpp`); all shop
  items were asked for their kits, these three pairs are the whole list.
