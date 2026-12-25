# Purchases and the inventory

Part of the [modding notes](../modding-notes.md) (GTA VI 1.0.2.1, RVAs in `game_scarlett_master.exe` as LarpCity maps it).

## Purchases

The shop's sequence: `_INVENTORY_CREATE_ITEM_COLLECTION_BY_SLOT` → `INVENTORY::_INVENTORY_VALIDATE_ITEM_LIST(inv,
list*)` (0 = fine) → `SET_TRANSACTION_ITEM_COLLECTION_INFO` → `INVENTORY::_INVENTORY_APPLY_ITEM_COLLECTION`. The
item list holds pointers only, no item key; the item being bought is the one last previewed.

- The refusals come from the **transaction unlock check** `0x2EC3CA0` `bool(u32 id, u8* flag, ctx)`:
  `B1362542` when the item itself carries flag 8 (not unlocked for purchase), `1AE73071` when a required unlock (a
  pack or edition) is missing. `_INVENTORY_APPLY_ITEM_COLLECTION` runs the check again, so forcing only the
  VALIDATE result books nothing.
- VISE 0.9.9 and newer hook this check too, for clothing other mods add (`VISE::_ITEM_INFO_ADD`), only while its first 12
  bytes are the game's. The mod's hook therefore sits at `+0x13` (`shop/unlock_check_stub.hpp`), behind four pushes,
  `sub rsp, 98h` and `mov r14, [0xA922F90]` (the unlock set); id, flag and transaction are still in ecx, rdx and r8
  there. With VISE's hook in front the return address lies in VISE: `game_code_that_asked` finds the game's own caller.
- Behind it is the **unlock flag test** `0x6132B0` `bool(set, u32 id, u8 flags)` with 24 callers. An id that is not
  in the set counts as locked.
- `F535BF14` means the item has no entry in the item extras table (see below).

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

## A tattoo purchase takes out by the shop's place, not by the kit category (2026-12-22)

The place is a value of the kit's part, property `D4A5BD74` (the part record's list at +0xA8, count at +0xB0).
`_GET_GARMENT_CATEGORY_AND_CONFLICTS(kit, part)` answers it instead of the kit category where it is set, with the list
of that place in `kit_settings.zmt` (pointer at RVA `0xAB567F8`, count at `0xAB56800`, 40-byte entries, lookup
`0x3E49510`). Almost every tattoo the studios sell has one, and its list names the single tattoos it may not be worn
with. The shop's script takes out every worn kit whose place is in the list of the bought one. So two tattoos of
different tabs can shut each other out by the game's own data: L Script `F36C145D` (neck, place `A168F983`) and
Smoking Floral `FDFA2C18` (left arm, place `968BB8AB`) name each other (issue 622, seen in the game on Jason), Unlucky
in Love Patchwork `887B2913` (left arm too) goes with both. The mod does not touch these lists.

The game took 029D01B0 (category `7FEA21F5`) out of the inventory when 021C498D (`86CC072B`) was bought, count 0 in the
first tick. The mod compared kit categories and left the old one on the player; 0.4 s later the shop wrote both into the
stored look, and after the next load the old one was drawn. So the game's own out record decides (dev.4252,
`take_off_tattoo_the_game_took_out`).
