# Helpers kept for reference and what did not work

Part of the [modding notes](../modding-notes.md) (GTA VI 1.0.2.1, RVAs in `game_scarlett_master.exe` as LarpCity maps it).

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
