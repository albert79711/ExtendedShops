# Dressing peds and outfits

Part of the [modding notes](../modding-notes.md) (GTA VI 1.0.2.1, RVAs in `game_scarlett_master.exe` as LarpCity maps it).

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

The lead who is not played is dressed from their stored outfit too (`_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT` fills
it). What it holds is booked into the inventory again: an old hair colour in it takes the only place there, and the
bought or kept one drops to count 0 (2026-12-22, a random look kept 3.4 s before a switch). So a look must be stored
before the switch, not after it.

## Loading an NPC's outfit without the NPC

Kits that only NPCs wear (the gang face tattoos) are in the kit store only while an outfit holding them is loaded.
1947 of the 5054 styles have no outfit in the mod's table: the game keeps most of them, but some come and go (tattoo
`02CFD548` was out for minutes, 2026-12-23) and the mod cannot ask for them. A dressing waits for a worn kit out of the
store; for a character picked in Play as it goes on without the tattoos and the like, which follow once their kit is back.

`MISC::_REQUEST_OUTFIT_FROM_MODEL(model, outfit, 0, type)` does that for scripts, but wraps the request in a script
object. Its engine side can be called directly (`src/styles/npc_outfits.cpp`):

1. model info `0x00FB4C70(u64 model)` → info; outfit count at `+4`, 32-byte outfit entries at `+8`, outfit hash first
2. outfit id `0x027946F0(out, model, outfit hash)` → 12-byte request. It only names the outfit.
3. request load `0x007A0E80(out, request, owner 6, 16 zero bytes, on loaded, on failed)` → the request when taken.
   Every outfit load ends here, the collection load above too. All-zero 32-byte delegates mean no callback.

Five seconds later `MISC::_HAS_OUTFIT_REQUEST_LOADED` is true and the model's kits are in the kit store. Building
the id without step 3 loads nothing, and `MISC::_REQUEST_OUTFIT_PRELOAD` with a model name or kit hash hands out a
request that never loads.

A loaded save empties the kit store although the requests made before it still count as held: the outfit has to be given
back and asked for anew once one of its kits is missing (rack garments and the characters a lead plays as, 2026-12-22).
Until then such a kit is there only while another outfit happens to bring it.

## The ped pool (2026-12-15, dev.167)

- The entity pool table at 0xABBE7C0 holds 32 pools; an entity id names its pool by `(id >> 17) & 0x1F` and its
  index by `id & 0x1FFFF`. Pool: +0 items, +8 item size (u32), +0xC and +0x10 two size fields (the pool statistics
  at 0x88AE4A read both), +0x28 one u32 per index (bits 17..26 the generation, `(word & [+0x30]) == [+0x30]` in
  use). The player's own id gives the ped pool. `peds_in_pool_of` (`src/game/game_calls.cpp`) walks it up to the
  larger size field, after `readable()` of the words and the items.
- The game also keeps per-type lists of used indices (u32 count + u16 array, e.g. 0x77D8E5C / 0x77D8E60 for pool 1,
  loop at 0x33AE66); not used yet.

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
  0x5561790 and SetResourceFlag 0x55AEC40. A store is a pool of a fixed size: size +0x44, used +0x48, first free
  place +0x58 (-2: none). AddSlot on a full one stops the game (int3 at +0x6397B6, crash of 2026-12-23 after an hour
  of random looks). Store 88 holds 45000, the game itself uses some 40000, the mod lists 11500 copies and gives no
  place back; `store_has_room` asks first.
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
- Since 1.2.2-dev.1911 the copies are the only way a style reaches the other body: no slot of the game's models gets
  another file, no NPC is parked or redressed for a slot, the kit store's records are never given other models. A
  face piece made for the other body that has no copy (the leads' own `player_story000` brows and lashes, a few
  `fr1` lashes) is drawn in the own kit by a stand-in (`src/fit/stand_ins.cpp`): the rig pair, else the body's own
  brows or lashes. Only looks of that body see it, so women around Jason keep their own pieces.
- Strand LODs are asked of the game only inside its own call to 0x2BD1980 for a copy's strand (the mod's
  tick never calls into the game's streaming); until all three LODs have a ready copy, the answer lives
  in one small buffer per strand and the waiting LODs are registered by the next tick.

## Special styles: hairstyles of the mod's own (2026-12-17, 1.2.2-dev.1131)

Taken out again in 1.2.2-dev.1621 (the logo as hair and the shaved logo did not look right). What the tests
showed stays below; the code (special.rs, shaved.rs, fit/special_styles, the Special tab entry) is in the history
before that build.

- A hair model's strand parts can be replaced by files with other points: a male topknot's bun and bun2 laid along
  ropes in letter shapes rendered as braided ropes on Lucia (game test 12-17 13:40, written over the converted files).
- Physics is per strand part file: the rope from the hanging part (bun2) fell, the one from the bun stood. Both letters
  are made from the bun now (tools/esconvert/src/special.rs).
- Strand file (type 88) words, offsets from the virtual block: 6 roots (12 B), 12 per-strand f16 length, 13 two f16 per
  point (first unknown; second how firmly the point keeps its place: bun 9.9 at the root down to 0.07 from the
  middle, bun2 20 down to 0.02 from point 6), 14 per point f16 (the strand's length, then each segment's rest length; already up to 25 %
  off the real segment in game files), 15 per segment 4 B (rest direction, below), 16 triangles over the roots, 17/18 points
  (4 x f16), 23 points per strand; body 0x30/0x40 roots box, 0x50/0x60 points box.
- Every point gets the root's firmness (word 13). special\recipe.txt holds the recipe, a set with an older one is made again by one short run.
- Word 15 per segment: the direction the strand keeps at rest (3 B, b/127.5-1, then a 0/1 byte): drawn from the root
  these directions give a smooth shape the game pulls the strand back into (the bun's rise from the crown and curl).
  Left as the bun's, the letters became two horns (dev.1231/1281) and loose curls (dev.1361, strands rooted along the
  letter). Since dev.1362 written from the letter's own segments.
- Placement: the male bun sits at the back of the crown, under the head's top, so letters laid there were hidden
  behind the head seen from the front (dev.1231-1362: "horns"). The letters now stand in the middle over the head
  (7.5 cm forward of the bun, 7 cm over its roots), SCALE 4 (huge, out of proportion, clearly readable).
- Length: the game draws a strand only about as long as it was; lengthened strands (dev.1281, dev.1391) showed only
  their first part. dev.1431: strands keep their length (words 12/14 untouched) and their roots move along the
  letter (in the air), each stroke getting strands by its length, starts spread evenly; word 15 from the letter.
- dev.1431 in game: loose loops from the crown. The game binds each strand's root to the scalp (word 6, 12 B a
  strand, looks like six u16: scalp mesh references, not a position), so roots in the air go back to the bun; the
  bun's 25 strands are 8 to 22 cm, game strands at most about 35 cm. Strands cannot hold a letter bigger than that.
- dev.1511: the letters are a solid model. Source: `cs_kent_legacyhaircs_mr1_000_regular_ws00_full`, an NPC's old
  style hair of plain triangles (916 vertices, 514 triangles: a cap and 189 single triangles). The single triangles
  become the letters' front and back faces (50 cm high, 9 cm strokes, 6 cm deep), taking the look of quads at the
  top of the cap; the cap folds into one point inside the head, so the topknot's strands (the kit's own parts, kept
  from the game) show under the letters. Index data: meshlets (layout in special.rs); their cone bytes are set so they
  are never culled; drawable box/sphere and the geometry boxes grow to the letters.
- The game keeps what it read of a loose file it opened once (size, layout): the special model rewritten with
  another size by the short run while the game ran stopped it at the barber (dev.1511, int3 in the loader's pointer
  check at +0x4DA6315, pointer 0x50000D70 past the old file). Each recipe now writes into special\r<rig>\<recipe>\.
- A special style is a model of its own (`_mr1_` -> `_es2_` Jason, `_es1_` Lucia) registered like a copy (until dev.1431 with
  strand parts under their own hashes, every LOD of the game part pointing at them); no +lo/+hi (they would draw the game
  style). Its kit E57D7000+n is answered with the game kit's record drawing Jason's special model; Lucia's looks swap
  it for hers through the copies' own kits (model_of_original[1] keyed by Jason's special model).
- dev.1591 (RECIPE 9, tools/esconvert/src/shaved.rs): "ExtendedShops Shaved Logo" (kit E57D7002, game kit 02469F79,
  crew cut `haircrew_mr1_000_wavy_l03_non_sl_n`). Strands whose root lies in a letter stroke on a side of the head
  (|x - middle| > 4.5 cm; letters 5 cm high, strokes 1.3 cm, foot 11.5 cm under the highest root) are folded into the
  head: short, pointing inside, length tables (words 12, 14) and rest directions (word 15) to match. Every part gets a
  specialt line. Seen from the +x side the viewer's right is +y (the back of the head; the bun sits at +y). Untested in
  game: whether the game's sparse guide strands (a bob has 273) draw the letters sharply enough.

## Other player models and body controls (2026-12-17, 1.2.2-dev.561)

- A swap mod's look on Jason or Lucia (Protagonist Swap default mode) keeps the lead's model, `IS_PED_MALE` and
  played character; only the worn kits change (about 30 to 40). Its "Body: theirs" changes the model only after a
  save and load (e.g. `E4A0783A`), and the played character stays the lead's (`D058819F` for Lucia).
- The head kits (category `378AD10C`) of Lucia (`144E6EE3`, the head the game puts on her) and a story woman
  (`E76EE9CC`; taken for Lucia's until 1.2.2-dev.1121) carry the same model
  `CABDB7BFF241A3EC` = `head_fr1_base_000_m_full`; Jason's (`1FFA54DC`) carries `512D17003DF0721D`. A face is the
  shared base head, its face and skin parts and the ped's body controls.
- Body controls: shape values keyed by hash, about 150 to 190 a ped, read by `ped_body_controls`
  (`src/game/game_calls.cpp`, path through the entity object described there). The value setter is at `0x4F95310`
  (body, control hash, float).

### The skeleton a face is shaped on (2026-12-17, 1.2.2-dev.631 to dev.671, CNF)

- The ped's virtual function at vtable + 0xA8 gives the skeleton object (the player's ped, also found at
  game + 0xAB56E38). `[+0]` is the pose list, `[+8]` points back into the ped (not the skeleton data).
- `[+0x14]` is the number of skeleton pieces, their skeleton data at `+0x18 + 8 * i`: the body first (560 bones on
  Jason), then pieces of hair and clothes (5 to 69 bones each; one data can be listed twice). Each piece is laid out
  as the skeleton in the files: bones at `[+0x28]`, 0x50 bytes each, name hash (joaat of the lower-case name) at
  bone + 0x1C, the count as u16 at +0x6C. `+0x1D0` is the body's bone count, `+0x1D4` and `+0x1D8` the pose count.
- The pose list holds `2n + 1` entries of 0x30 bytes (rotation x y z w, position x y z, w, size x y z, w): first the
  n local poses (the pieces one after another), then one entry that stays the identity, then the n poses in the
  ped's space, in the same order.
- A face from a look mod (Modmee, same model, other head kit with the same base head mesh `512D17003DF0721D`)
  changes about 160 bone sizes and 330 bone positions; the values still move for about a second after the switch.
  Back on the lead's own face they are exactly as before. So the played face is the shared base head deformed by
  these bones.
- The mod uses this since 1.2.2-dev.981 (`src/fit/face_sets.cpp`): a head kit other than the lead's own (Jason
  `1FFA54DC`, Lucia `144E6EE3`) gets a set of the lead's styles fitted to its face (esconvert `--rig --face --face-own`).
- Playing as a character, the look keeps the lead's own head kit and draws the character's (aliases, below), so the
  worn head kit names the lead's own face. Until dev.3912 the face sets took that for the own face: styles stayed
  fitted to Jason's face on Cal, and `faces\own_<rig>.txt` was written with Cal's face shape. Since then the face check
  takes the character's head kit once its look and body controls are on (`play_as_face`), and an own face file
  without the line `# own face` is put back from `src/generated/own_faces.hpp`.
- A face set's copies have the same name, and so the same hash, as the normal set's copy of a model. The game keeps
  one file per hash for the session, so a style drawn once with the normal copy kept that shape after its face copy
  came (barber as Cal, 12-19: "Being fitted to Cal's face" for good). Strand part copy lines of a face set get a hash
  of their own (`own_copy_hash`, the copy hash mixed with the head kit; the mod registers strand files under the hash
  it gives). A model file is registered by its file name: a model copy under another hash was refused by the game
  (FIT-W03 "the game did not take the file", dev.4014), so model copies keep the converter's hash. A face set's copy
  takes the original's place in the copy list; while such a face is worn and its set is not done, styles not fitted
  to the body go straight to the face's run.
- After an on-demand fit the shop shows the new shape when the tile is previewed again. The mod's own tile hop for
  that (right, then left) moved the player's focus; since 12-19 the notice asks to look at the tile again instead.

## Playing as another character (2026-12-18 and 19, 1.2.2-dev.1941 to dev.2311)

- The lead keeps its model, character, inventory and save; only kits change. A character's face is its eyes kit
  (category `EA24B45E`), head kit (`F87BA513`; the leads' heads are `378AD10C`), brows and lashes; its body is the
  hands kit (`3817131D`, torso and arms) and the feet kit (`44925BFD`, legs). With the body kits of a big character
  the lead's skeleton grows from 617 to 934 bones: the body shape comes with the kits, the body controls refine it.
- Big bodies: the skeleton fragment in `metapeds.zmt` (+0x10 of a model's 384-byte record, the name hash of
  `ambient_femalebb` / `ambient_malebb`); their torso models are `hand_fb1_000_nude_cull` /
  `hand_mb1_000_nude_cull`. A garment made for the lead's body does not follow such a body: esconvert
  `--reskin-list` writes copies (`fit/copies_body.cpp`), drawn only in looks that hold the character's torso kit.
  A part model without a copy is drawn as the game has it.
- Height: the ped object holds its height factor minus one at `+0x5C` and `+0x6C`. The game does not write them
  every frame, but sets them anew a few seconds after a teleport and at a car door, from the block at ped `+0x38`,
  `+0x6C` and `+0x7C`, which it never writes. Writing all four once holds (four teleports, 150 s, rounds 12 to 14).
  The model data's factor (ped `+0x20` -> `+0x1CC`) is not what a ped's height comes from. At twice the height the
  lead sinks into the ground to the knees: only factors of real characters are used.
- Stance (2026-12-19): the ped's origin stands 1 m times the lead's own factor above the ground (1.027 m for
  Jason) in every stance, whatever the four fields hold, so a smaller factor lets the lead float on tiptoe (Cal 0.945:
  feet 0.170 m above the ground against 0.100) and a bigger one sinks in. Not what sets it: putting the lead down in
  place; scaling any float of the ped's own 0x100 bytes (the next 0x100 are another entity's) and of the blocks one and
  two pointers away; the model data's factor (ped `+0x20` -> `+0x1CC`), not even over a save load. Two copies of the
  lead's own factor three pointers away, ped `+0x38` -> `+0x8` -> `+0x158` -> `+0x298` and `+0x20` -> `+0x358`, brought
  Cal's feet down to 0.097 and 0.091 m while written (dev.3443, found by a walk for 1.027); with them at Cal's factor
  the feet stand 0.086 m and the origin 0.945 m above the ground from the lead's first step (dev.3445). That way
  through the blocks differs from one game start to the next (dev.3592: one pointer led nowhere, the other to a 0), so
  play as finds the copies by value (`kept_styles_play_as_stance.cpp`): every float up to three pointers from the ped
  that holds exactly a factor of the lead (its own or the character's), walked a little each tick, kept and checked by
  value before each write. Writing many places three pointers away and putting old values back crashed the game
  (blocks freed and used again): nothing is put back by address. Since 2026-12-23 a place is written only while the
  pointers it was found by still lead to it (`game/pointer_path.hpp`): until then every place ever written got the new
  factor by its address while it held the old one. As Vicki (factor 1.0, a common value) 44 old addresses were written
  at each random look. The game stopped at `+0x3BF4` (its free, no allocator owns the pointer) taking down a part of
  the ped's look (`+0xDC5B30`, the array pointer at `+0x98`): the pointer was `13F800000`, its lower half exactly 1.0f.
  The write itself was not caught in the act.
  The walk goes by distance since 2026-12-23: depth first, a block met at the end of a long way was not read further
  though a shorter way led there too, so the places found changed from walk to walk (6 to 11). A second walk runs 4 s
  after each write.
  In 1.2.2-dev.4288 Cal still floated: the ped's origin stayed at the lead's 1.027 m, and of 12 places found only 2 were
  still there at the end of the walk. A place is kept as its way (which pointer of which block) since then and followed
  anew before each write. The factor written is a marked one, never round (`marked_height`), and only that and the lead's
  own are looked for: values such as 0.95 stand in blocks that are not the ped's. After 17 characters in a row the game
  crashed at `+0x5237FA4`, 0.6 s after a write, on the entry `1_3F7126E9` of a pointer list: 0x3F7126E9 is 0.942, the
  factor just written. The game's heap lies around 0x13F000000, so the lower half of a pointer there reads as a number
  near 1 and was taken for a factor (the crash at `+0x3BF4` with `13F800000` is the same). Dwords with an upper half
  beside them are left alone since (`is_half_a_pointer`). `stance.request` ([docs/stance-probe.md](../stance-probe.md)) lists and writes places by hand.
- A kit record is 0x58 bytes, a part 184: `+0` variant tag (`44E21C90` "base" = worn alone, other tags are picked
  by the game from the other garments worn: a T-shirt's model for under a jacket), `+8` model, `+0x40` its layer,
  `+0x60` the zones of other layers it hides, `+0x78` items per detail level. Byte dumps in logs show layer hashes
  reversed.
- The look and the save keep the lead's own face and body kits. The game dresses the lead from the inventory after
  a load and a teleport: a character's kits put into the look itself were gone then. So the own record of each of
  the lead's kits is built from the character's kit record (`copies_set_lead_aliases`, pairs "own = theirs"). The
  pairs are kept in `data\play_as.txt` (line `pairs`, only when every kit of the character is in the kit store), so a
  copy after a hot reload can map the own hashes worn back to their kits.
- A character's kits leave the kit store with its last ped: `npc_outfit_hold_model` holds the model's first outfit
  while the character is played.
- An own kit a look or a save still names must always be answered: when nothing of the mod draws it any more
  (converted styles off, no character played any more, the character's kit out of the store) the lookup answers the
  game kit's record under the own name (`plain_own_record_locked`, log line "still named ... drawn as the game's
  kit"). Unanswered, the part was left out: after a respawn as Cal the lead was not drawn at all, also after going
  back and a restart (dev.2821, 2026-12-19). Records the mod makes from a game record copy its parts array: the
  store frees it when the kit leaves.
- The mark of a big body in a look is the lead's own torso kit. The game swaps a look's entry to the own hash once
  its kit object is made, so the mark is looked for under both hashes (`rig_of_look`); with the game hash alone every
  garment made after the torso was drawn unconverted (holes at the straps and the back).
- The same swap leaves the own hash of the body worn BEFORE in the next look: Raina after a character of the lead's
  body type named the torso under that type's bits, was built for body 1 and her clothes stayed unfitted; the other
  way round a big body's shoes stayed on the next feet (2026-12-22, 1.2.2-dev.4233). A lead's kits are looked for under
  every hash of the lead's bodies, and each own kit is asked as its game kit first.
- A kit's finished parts are kept from one look of the ped to the next as long as the look names it the same
  (2026-12-22: no kit object asked after a switch between two characters): clothes made for the body before, or while
  their copy was not registered, stay as they are. When the body drawn changes or copies come, the worn clothes with
  a body copy get their other name in the look (`copies_ask_clothes_anew`: the game's kit instead of the big body's
  own one, or the other way round), with the tag of the way they are worn.
- After a hot reload the body copies are listed, but not registered for some seconds. A garment asked for in that
  time gets a placeholder record with its own name (it stays on, drawn as the game has it); a placeholder is never
  answered from the cache, own hashes of a big-body look are asked as their game kits, and once the copies are
  registered the look is built anew (`redress_for_registered_copies`, at most three times a minute).
- The body controls stay after one write over a teleport and a hot reload (dev.2235 to dev.2311), but not over a new
  look (35 of them are set back, measured 2026-12-22, below).
- A shop shows its previews on a ped of its own with the lead's model (a clothes shop too; the other lead standing by
  has another model and is left alone). Its looks draw the character's kits through the aliases, but its body
  controls and height are the model's own: the preview showed Jason's or Lucia's body (2026-12-19). The character's
  controls and the ped's own four height places are written once to each new shop ped, as soon as its control table
  is made (the stance places stay the lead's; `play_as_shop_ped_tick`, log line "written to the shop's ped").
  A ped sitting in the nail salon gets the lead's own height back once the feet are shown: its middle stays at the
  lead's own height, so a taller character's feet were 9 cm in the floor (2026-12-22, `shop_ped_sits_at_own_height`).
  Writes every tick while a shop showed previews (dev.4014) are gone again: the game does not set them back.
- What looked like a reset was not one: a probe (dev.4016) never saw the controls of the studio's ped set back. The flash came from
  the copy hook above: the studio copies its ped's look for every tile, the mod copies the player's look for each of
  its dressings, and every copy got the game's kits in place of the own kits. A look built from such a copy draws the
  lead's own body and head until the game swaps its entries to the own kits: Jason for a moment at every tile, and in
  the street at each of the mod's dressings (2026-12-19). A barber copies the player's appearance for every tile
  (`_COPY_APPEARANCE_OF_PED_TO_OUTFIT_COLLECTION`, 450 copies in a minute): limited to copies of the player
  (dev.4022) the body still popped at each barber tile, and the game crashed three times shortly after leaving or
  opening the barber as Cal (dev.4019, 4021, 4022; kit lookup, model data). Now no copy of a look gets the game's
  kits; only the collection handed to `_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT` (the stored outfit, the one that
  goes into the save) has them for that copy and its own kits back right after (`detour_copy_to_stored`, fit.log
  "stored as the game's kits").
- Standing as Cal the body turned to Jason's for a moment at the mod's dressings (dev.4019: twice in 7 s, both from
  the face tattoo redress of `npc_outfits.cpp`, which fired whenever the set of face tattoo kits changed with all of
  them there). Cause: the own kits in the mod's copies (above). That redress now comes only when a kit was missing;
  the body is written once at `settle_look`, never held every tick (2026-12-19: nothing works against the game
  on a timer).
- What the leads wear is kept per save (2026-12-23): the bought styles worn, taken off or given to another mod, the
  beard and moustache colour and the garment bought last in VISE's save data (`ExtendedShops.styles`,
  `styles/kept_styles_per_save.cpp`; form in `styles/kept_lists.cpp`). The inventory only tells what a save owns: with
  one list for all saves, loading an older save and going back put styles on that the newer save owns but had
  replaced, and its worn shirt was forgotten. A save without that data uses the list of all saves
  (`data\KeptStyles.txt`), as before. VISE reads a name only at loads that begin after it was first asked for: after
  the update to this version a fresh game start is needed. Not checked in the game yet.
- Who a lead plays as is kept per save (2026-12-19, 1.2.2-dev.2361): the character's model per lead in VISE's save
  data (`ExtendedShops.play_as`, one line `lead <model> <character>`), the rest per character in `data\play_as.txt`.
  The save's stored outfit is a copy of the ped's look (`_COPY_PED_OUTFIT_TO_COLLECTION`, then
  `_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT`), and the look names own kits (the shop preview log of 2026-12-19
  08:44 showed `310B9A72` / `6C6B1AE4` = Lucia's head and torso under the big female body's bits): the copy into the
  stored outfit is hooked and the own kits of playing as someone go in as the game's kits (see above). Not checked in the game yet:
  whether the game also writes the stored outfit another way (`PERSCHAR::_UPDATE_PERSCHAR_FROM_PED`).
- Not known yet: what sets a character's voice. Not tried yet: a character switch, a respawn, a big male body.

- The copies hooks inside a look build run for every kit object of every look, on the game's build threads, several
  at once. While a lead played as someone, each one asked `VirtualQuery` a few times (through `readable()`) under a
  lock of the mod: every look build took about a second and the game ran at 0 to 6 frames a second on Vodka and CNF
  (2026-12-19, found by sampling the build threads' stacks, dev.3106). Code there reads through
  `readable_remembered()` and holds no lock while it reads the game's memory.

### High heels on a big body: bare flat feet (2026-12-22, 1.2.2-dev.4233 to dev.4238)

- Lucia's courts E89C5F5F (parts from 61A3B7F3, `shoescourts_fw5_003_low_hh_full`, base 6FD1581B = flat slippers in the
  same three slots) on Raina: right while drawn from the game's model, bare flat feet and a scrap of the shoe behind
  the heel from the fitted copy. Not the cause: the hidden zones (the shoe hides none of the body layer), the emptied
  model data list, the slippers' own record. The converter hangs the shoe on the flat foot of the big body; the copies
  of `_hh_` models are left out of the list.

### A watch of the lead on a big body lies at the ped's root (2026-12-21, 1.2.2-dev.4206 to dev.4211)

- Lucia playing as Raina: her watch `147077F4` (`s01_watchcrowex_fr1_002`) drawn from its `fb1` body copy lies flat on
  the floor between the feet, at the ped's root. Found by taking kits out of the look one by one
  (`look_without.request`); the base kit of her courts `E89C5F5F` (slippers in the same part slots) is not it.
- Not the model data: the original and the copy have none (`copy_data.request` probe, dev.4210: own, made and
  original all null); rigid pieces have none and draw anyway.
- Not vertices left without bones: the converter reports 16 bones dropped and no bare vertex (esconvert 1301).
- The converter treats the watch as cloth (`hangs_on_own_bones`: about half its weight is on bones outside the ped
  skeleton) and reskinned every vertex to the big body's surface: those own bones are what holds it at the wrist, and
  reskinned it was drawn at the root. esconvert 1302 keeps the skin of jewellery (`is_jewellery`, by the kind word of
  the model's name): the watch left the floor (round 22, dev.4211).

## Characters the player has met (2026-12-19, 1.2.2-dev.2371 to dev.2581)

- The game has its own "identity discovery": names the player has learnt, kept in the save. The scripts mark a story
  character when it is introduced (shared.cs `func_08A92C`): `_GET_PERSCHAR_MODEL_NAME`, then
  `PLAYER::_GET_DISCOVERABLE_NAME_HASH_FOR_CHARACTER(model, 0, perschar)` and
  `PLAYER::_SET_PLAYER_HAS_DISCOVERED_CHARACTER_NAME_SP(GET_PLAYER_INDEX(), 0, name, 0, 0)`. The second argument is
  the kind of name: 0 for characters (the native script passes 3 for vehicles, and reads it for an entity with
  `GET_DISCOVERABLE_NAME_HASH_AND_TYPE_FOR_ENTITY(entity, &kind)`).
- Reading it: the name hash of a character comes from its ped, `PLAYER::GET_DISCOVERABLE_NAME_HASH_AND_TYPE_FOR_ENTITY
  (ped, &kind)` (`0x3C09590`); `_GET_DISCOVERABLE_NAME_HASH_FOR_MODEL(model)` (`0x3C09650`) answered 0 for all 117
  story models (dev.2432, it serves vehicles). The mod learns the names from the peds near the player and keeps them in
  `data\play_as_names.txt`.
  `PLAYER::_GET_HAS_PLAYER_DISCOVERED_CHARACTER_NAME_SP(player, kind, name)` (`0x44FF7A0`) says whether it is known,
  `PLAYER::_GET_DISCOVERABLE_LINKED_NAME_HASH(name)` (`0x3C1AD50`) the text label the HUD shows for it (shared.cs
  `func_367C47`). Code: `src/game/discovery_calls.cpp`, `src/styles/kept_styles_met.cpp`.
- Model names of story characters are `cs_<name>` (`cs_vicki` = `63073D1EE4A0783A`, `cs_raina_koleva` =
  `95FDE9269319160E`). `tools/gen_play_as_people.py` guesses them from the NPC model table and from the style models
  of named characters (`cs_vicki_hairbun_fr1_...`); a guess the game does not have (`STREAMING::IS_MODEL_IN_CDIMAGE`)
  is left out at run time (79 of 117 are in the game). Research: [met probe](../met-probe.md).

## Clothing racks: who draws what (2026-12-22, 1.2.2-dev.4239 to dev.4251)

- About 80 ms after a key the rack puts the new tile's look on its own ped with `INVENTORY::_ADD_INVENTORY_ITEM_TO_PED`;
  the focus key on the player's blackboard reads 0 during that call and names the new tile about 13 ms later. The
  picture changes about 180 ms after the call. In the same script step three
  `_FORCE_APPLY_OUTFIT_AND_OVERRIDES_FROM_COLLECTION_TO_PED` calls on the lead build the looks of the focused tile and
  the ones beside it, so the garment such a call names is often a neighbour's.
- A look whose garment has a kit record but no loaded models draws nothing in that place: bare body, or the lead's own
  top, until the mod puts the garment on (seen for about 330 ms in frames).
- `_ADD_INVENTORY_ITEM_TO_PED` on the lead itself while a rack is open is "buy and wear" / "wear"; a plain buy has none.
- With both leads out together a clothing store also opens its racks for the lead standing by (2026-12-22). Whose rack
  it is comes from the ped the preview calls name, else from the model of the store's own ped (`rack_lead_model`, log
  line "a clothing store's rack is open for the other lead"). Which of the two it names then is not seen in a log yet.
- A garment kit that holds one part with a tag other than `base` is made for that way of wearing only (shirt
  `1D30FFF6`: `CEF342B1`, sleeves rolled up). Worn as `base` it gets the hidden zones of its base record, there for
  long sleeves (zones 167-170 and 207-210 more than its own way hides): no forearms.
  Other garments have a way of their own that hides far more than the plain one (model `DDCA264D1771B370`, way
  `05C36E72`: 168 zones), so the mod draws a garment in its own way only when that hides less of the body.
  The shirts of that model (21 colours, `2E5A0E07`) are never drawn on Lucia, whatever the log says ("put on the
  preview in place"), and take her top off: left out of the racks (`kGarmentsWithoutModels`). Their records are built
  like those of `092A9973`, which is drawn (one own part in another way, the plain one in the base's base). Both have
  the unset material in the plain way (see below), so that alone does not make a piece invisible.
- `_GET_EXPANDED_KIT_HASHES(0, kit)` answers with the list of property `1C65C1AA`, null when neither the kit nor its
  bases have one. The story's script `0E8E47D1` looks through it for a pulled down way (`EBFD59B5`, `026594CD`) of every
  worn mask but two kinds (`11695279`, `7F6CA80C`), some seconds after it came on, without a check for null. The
  crash of issue 864 (NPC mask `C961C1DE`, 2026-12-24) fits that: the script interpreter read address 0x8 (game
  +0x3DE915C) while that script ran, about 10 s after the mask came on. 158 of 498 NPC masks have no list; they get the one of a game mask with `44E21C90` alone
  (`answer_ways_of_garment`). Read from the crash log, the scripts and the kit files; not yet seen in the game.
- The material of a part is 24 bytes at +0x10 (three u64, each taken from the first record of the chain that sets it).
  `D2288F458AC8C7E2 13B3A5B916AC7F30 8DC90D4805245ED9` is the unset one the templates carry: the piece shows without
  its colours or not at all. No garment of the game is worn in a way with it; 872 NPC garments were (122 T-shirts, 112
  polo shirts, 83 brogues, 50 sneakers ...), because their colours are only in the ways their NPCs wear: the Hiking
  Sneakers `15B57F73` (issue 865, 2026-12-24). `way_with_colour` takes a listed way with a colour, else the one that
  hides the most similar zones, but none that hides over 50 zones more (`092A9973`: 98 against 1): 812 pieces get
  their colours, 60 stay as they were. Read from the kit files, not yet looked at in the game; `36A40AF1`, `992CD979`,
  `D801AEA1` and `18B2F3A2` in `kGarmentsWithoutModels` have the same fault and may go back on the racks once seen drawn.
- Property `1C65C1AA` of a kit lists its ways of wearing; the stores and the inventory's dressing take the first. For 255
  NPC garments (119 shirt dresses, 41 casual shirts, 30 polo shirts ...) no record of the chain has a part with that tag
  (`B0413688` and `468E7EA4`: `F656C40F`), so nothing is drawn although kit and models are loaded, in the preview and on
  the lead after the purchase. The look build asks for no kit object then, so the way is changed to the plain one where a
  script names it and in the look's list before the build (`way_with_a_part`, 1.2.2-dev.4264).
- The wardrobe names a garment with its way at every build of a tile's look. The mod's dressing in place put it in the
  plain way (`44E21C90`), so the wear style changed about 100 ms after the tile opened and `0AC04512` (`8E14AAC1`) could
  lose the body under it. It takes the way the rack named last (`rack_way_of`, 1.2.2-dev.4267).
- The same in every dressing of the mod's and in the stored look: they name a garment the plain way. One whose list has no
  plain way (`02D5C4D4`: `8E14AAC1`) is drawn in the first way it lists that has a model (`first_listed_way`,
  1.2.2-dev.4271).
- Every look that goes on a ped sets 35 of its 165 body controls back (23 to the lead's own value, 12 to 1.0), some ticks
  after the call. While a character is played they are written again right then (`keep_body_after_look`), 31 to 94 ms
  after it, which showed as a flash of the lead's body at every shop tile. So the setter `0x4F95310` is hooked and
  writes the character's values itself, whenever it is called (`game/body_control_hook.cpp`; until 1.2.2-dev.4277 only
  for 3 s after a look, too short for a colour still loading). That the look
  goes through this setter is an inference from the code (16 callers, best candidate `0x556CB00`), not seen in the
  game yet: with `developer=1` the styles log names the callers ("dev: body controls of ... set").
- The setter's first 16 bytes stay the game's (2026-12-24): Kerosene compares them once at its start and locks its Body
  Shape menu for the session when they differ, its add-on Heavy Weight does the same and puts its own jump there. Modmee checks
  the same 16 bytes for its body controls, ViceHook searches for the first 36 at its start (`pedBodySet`). The
  hook sits at byte 16, between two instructions, and reaches the mod through `game/body_control_stub.cpp`. Any mod may
  come first; the mod's value is the last one written. It goes in only once a lead is drawn as a character. Kerosene's
  sliders write through this setter: while a lead plays as a character, the character's values win.
- Seen in the game (1.2.2-dev.4274): at a shop tile the look sets 49 controls from `+0x1184325` (35 kept at the
  character's) and 52 from `+0x3998155` (21 kept), through this setter; the flash is gone.
- A skeleton read right after a load or a switch can be unposed: 253 or 280 bones, `SKEL_Head` `34C53E77` with rotation
  0 0 0 1 at 0 0 1.35 (1.75). A face written from it moves every strand fitted to it 1.3 to 1.8 m to the side (a lock
  floating beside Jason, 1.2.2-dev.4272). Since 1.2.2-dev.4275 such a reading is not written and is read again every
  5 s, such files count as missing, and face sets with strands far off are deleted once at a game start
  (`fit/face_files.cpp`). The boxes in a strand file do not show it, only the points do.
- Two controls are moved between 0 and 1 by the game while a ped lives (setter calls from `+0x4F95157`, the values of its
  animations): `C9E5717C` and `1BD90917`. Both leads always read 1, 30 of 50 learnt characters read 0. With `C9E5717C`
  held at 0 the ped has no torso, the shoulders sit on the hips (2026-12-23: a character read twice within 75 s, 210
  controls the same but for these two, broken with 0, whole with 1). The mod no longer learns or keeps them
  (`is_moved_by_the_game`).
- The control table is built anew by `0x54F9A40` (only caller `0x2BA9DA0`): it saves the values into the body's map
  (`+0xA8`) first and takes them from there, so it does not reset anything.
- The lead standing by gets its character's controls, height and stance too, each ped with its own places (`g_stances`,
  1.2.2-dev.4273).
- A bare template (`640582EB`) is dropped before the ped is dressed: the look names it, the ped has no top. So the call
  that builds the look names the garment made from it (`garment_to_name`); swapping the kit object is too late.
- 270 NPC tops name no ways at all, so they are worn plain, and their plain way hides the body's neck and chest zones
  (0 to 6 and more): an open collar shows the inside. Of the game's own garments with such a plain way (141) none lists it
  first. Since 1.2.2-dev.4263 they are drawn in the way with the same model that leaves the neck (`way_with_a_neck`).
- The mod's own dressing at a rack starts from a copy of the ped: a hospital gown (one piece) had taken the trousers off,
  and every shirt put on in place after it stood there without. The pieces missing against the store's own look of the
  tile go back in (`shop/rack_looks.hpp`).
- The rack's `_ADD_INVENTORY_ITEM_TO_PED` call cannot be kept back and made a tick later: the game crashed as the rack
  opened (dev.4245, 2 of 2: +0x3DF4D9C, then the assert trap +0x22106E0). The call always goes through.
- Six models that sold garments name are in none of the game's files (all archives searched): the "invisible" bra and
  shorts (5 garments, left out: `kGarmentsWithoutModels`), two stockings, a thong and a novelty glove (25 garments).
- The rack's `_ADD_INVENTORY_ITEM_TO_PED` answers with a pointer into the script's memory, not a yes or no: a made-up
  answer crashes the script. Of the `_FORCE_APPLY_...` looks built in the same burst the first one is the focused tile's.
- A garment that is in no NPC outfit asks for the outfit of an NPC with the same model (`garment_holder_model`).
- Every flicker left in dev.4248 (8 of 25 first visits) was a tile whose models were missing at the focus. An outfit
  collection with the garment in it, loaded by the mod, brings them (47-125 ms), so `shop/garment_models.cpp` loads one
  for the focused tile and the six after it.
- `copies_kit_models_loaded` is no loading check: 37 of the crop rack's 106 garments read "loaded" and 69 "not loaded" on
  two builds and after two starts alike, and garments of both groups are drawn. The model data map holds some models only.
  Whether a garment can be put on is told by the request of the look the mod holds for it (`garment_models_ready`).
- A big body's rack (play as) flickered up to a second after a step: each fitting run for the tiles ahead ended in a
  tile hop. The hop is only made when the tile looked at got a copy itself (dev.4252).
- An NPC's outfit is only needed for the garment's kit record; the look the mod loads brings the models, whichever outfit
  it was (garment check: 13875 of 13879 of Lucia's, dev.4252). Asking outfit after outfit until the model data map
  said yes kept dozens of them going, 12 to 19 given back and asked for in one tick, and the game stopped itself
  (+0xB46F7C, twice as Jason). From dev.4253 an outfit counts as soon as the kit is in the store.
- A garment the lead wears is taken out of the copied look before it is put in: a second insert is refused, and the
  garment read "NOT loaded" (`052AE6B1`).
- A store asks for the lists of all its racks and tabs when it opens, so the list asked for last does not name the rack
  on screen. Up to dev.4253 the tiles loaded ahead were taken from it: `00D82766` follows `00BE8414` on the screen and
  its look was only asked for at the focus (187 ms); a garment on two racks got the other rack's neighbours
  (`0B9482A1`, dev.4254). Now they come from the view the menu binds tiles of (`tile_places.hpp`), without the tiles the
  store does not stock, for the game's own racks too.
- The kits of `9B98DC25`, `43D76491` and `CD122B19` never come: the game refuses the only outfit that has them.
  `761EC031` has its kit and its look never loads; it draws nothing (2026-12-25) and is out of the racks
  (`kGarmentsWithoutModels`).
- A look a shop asked for that never loads keeps the next saved game behind its loading screen for good: tattoo
  `8FD8C03B`, looked at once, two loads out of two (2026-12-25). Of 6,096 styles it is the only one; it is left out
  (`kStylesThatNeverLoad`).
- Buying a garment with wear dresses the lead anew and can take off a bought piercing (`07686BAD`, with the set
  `061117DD` owned as well, which excludes it). The mod puts it on again once the rack has closed.
- After a game start the first switch to the other lead puts the game's own outfit on them (`_ADD_INVENTORY_ITEM_TO_PED`
  by the game, Jason in swim shorts `8303B5E0`), not the clothes worn at the save.
- `70DAE552` ("NPC Nails 79", `toenailsnatural_fr1_000_short`) is Lucia's own pair of toenails: three of her own outfits
  hold it beside her brows and lashes (`character_kits_streamed.zmt`). It is no style: no tile, no item, and a removal
  puts it back (`put_own_toenails_back`, issue 863). An entry of it on the off list marks a save where an older version
  took it off; the next dressing puts it back and drops the entry.
- All rigged long nails are made for the female body. Up to 1.2.1 a pair bought for Lucia while Jason was played was
  booked for Jason; `take_nails_off_jason` clears what is left of it (issue 878, not seen in a log).
- A piece with a model for the other lead's body hangs in the air on this one (an earring at Jason's throat, issue 890).
  `kept_styles_unfitted.cpp`: a worn piece without a fitted copy or stand-in comes off at the next dressing where the
  lead neither owns nor keeps it, also out of the stored outfit. A bought one waits off the lead and goes on once its copy
  is made; with fitting switched off it stays as the player has it. Hair is left alone, nobody goes bald. Not in shops,
  during a random look or in another mod's look.
- No dressing of the mod leaves the lower body bare, nor Lucia's upper body: what covers it stays on where nothing that
  goes on with its kit in the store covers the place (`kept_so_nobody_is_naked`). It adds nothing, so nothing of it is
  saved.
- A full chest tattoo (`69DABB8B`) and one on the left or right half (`16AF092E`, `68A2BD50`) shut each other out: with
  both kept, each dressing left one off and the next put it on again (`9FA83A7A`, `331D78D3`, 2026-12-25). The newer one
  is worn, a purchase takes the other out (`styles/tattoo_places.hpp`). Seen left off as well, partner not proven: full
  back `0D1F1B4D`, right leg sleeve `012A53DE` with lower right leg `509345D4`.
- Of a mask over the ears and an ear piercing the one put into a look first is left off. After a load the mask went in
  before the kept piercings and never came on; it goes in last now.
