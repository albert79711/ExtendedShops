# ExtendedShops mod API

Other mods can ask a running ExtendedShops about its styles: the name and kind of every NPC style it puts into the
shops, whether a kit is one of them, and which styles a player model bought. A look editor can then show
"NPC Hairstyle 17" instead of an unknown kit, save it under that name, and leave a bought style on instead of putting
its own piece over it.

The API only reads. It calls nothing of the game, changes nothing, and costs nothing while no mod uses it.

## Files

| File | What it is |
| --- | --- |
| [`sdk/extendedshops_api.h`](../sdk/extendedshops_api.h) | The API: a C header, usable from C and C++ |
| [`sdk/example/es_api_example.cpp`](../sdk/example/es_api_example.cpp) | Short examples: a name for a kit, is it ours, bought styles, every style |

These two may be copied unchanged into another mod and shipped with it (their own notice says so). Everything else of
ExtendedShops stays under its [licence](../LICENSE).

## Finding ExtendedShops

ExtendedShops writes the address of its function table into the process environment variable `EXTENDEDSHOPS_API`
(hex) when it loads. `es_api_get()` from the header reads it, checks the table's magic and version, and gives the
table or `NULL`:

```cpp
#include "extendedshops_api.h"

const ES_Api* api = es_api_get();
if (api && api->is_ready()) {
    ES_StyleInfo info = {};
    info.size = sizeof info;
    if (api->find_style(kit, &info))
        show_name(info.name); // "NPC Hairstyle 17"
}
```

- `NULL`: ExtendedShops is not installed, is older than 1.2.2, or has not loaded yet. Ask again later (for example at
  your first tick or when you need a name); nothing has to be loaded in any order.
- The table stays valid for the rest of the game, also over a hot reload of ExtendedShops: the old copy stays in
  memory and hands every call to the new one. Keeping the pointer is fine; calling `es_api_get()` each time is cheap
  too.
- The functions may be called from any thread.

## Functions

| Function | Answer |
| --- | --- |
| `mod_version(text, size)` | ExtendedShops' version (`1.2.2`, `1.2.2-dev.1461`), cut to `size` and 0-terminated; returns the full length |
| `is_ready()` | 1 once the names are there (right after ExtendedShops loaded), 0 before and after it shut down |
| `style_count()` | How many styles there are |
| `style_at(index, out)` | The style at `index` (0 .. count-1, sorted by kit) |
| `find_style(kit, out)` | 1 when `kit` is one of ExtendedShops' styles (and `out`, if not `NULL`, filled), else 0 |
| `bought_styles(model, kits, capacity)` | The styles bought in the shops for a player model: up to `capacity` kits written, returns how many there are |
| `is_shop_open()` | 1 while a style shop's menu is open |

Set `out->size = sizeof(ES_StyleInfo)` before a call that fills an `ES_StyleInfo`.

`model` is the model hash as `ENTITY::GET_ENTITY_MODEL` gives it: Jason `0x1545B75D`, Lucia `0x3F959856`. A mod that
puts another model on a lead gets that model's own list.

## A style

| Field | Meaning |
| --- | --- |
| `kit` | The kit hash. The game's kit and inventory natives take it, and it is the style's item key in the shops and the save |
| `kind` | `ES_KIND_HAIR`, `ES_KIND_FACIAL_HAIR`, `ES_KIND_BROWS`, `ES_KIND_MAKEUP`, `ES_KIND_NAILS`, `ES_KIND_TATTOO`, `ES_KIND_GRILLZ`, `ES_KIND_PIERCING` |
| `page` | The style page within the kind, below |
| `name` | The name the shops show: `NPC Hairstyle 17`, `NPC Beard 4`, `White Panels`. A player's `mod_name` setting does not change it |
| `kind_name` | `NPC Hairstyle`, `NPC Hair Color`, `NPC Beard`, `NPC Moustache`, `NPC Beard Color`, `NPC Brows`, `NPC Makeup`, `NPC Nails`, `NPC Face Tattoo`, `NPC Tattoo`, `NPC Grillz`, `NPC Piercing` |
| `flags` | `ES_STYLE_IN_SHOPS`: the shops list it. `ES_STYLE_COPY`: looks the same as `same_as`, which the shops list instead. `ES_STYLE_VARIANT`: a hairstyle with variants on one tile, `same_as` is the tile's kit. `ES_STYLE_MOD_MADE`: a kit ExtendedShops makes itself (grill colours, special hairstyles); it exists only while ExtendedShops runs |
| `same_as` | See the flags; 0 = none |

Pages: 0 hairstyles, 1 hair colours, 3 beards, 4 beard colours, 5 moustaches, 6 moustache colours, 7 brows,
8 brow colours, 9 lashes, 10 brow extras, 11-17 make-up layers (11 face, 12 eyes, 13 lips, 14 cheeks, 15-17 other
layers), 18 nails, 19 nail extras, 20 face tattoos, 21-23 head tattoos by part, 24 tattoos below the head, 45 grillz;
piercings 0.

Names are numbered per kind and keep their number from one version to the next; a style taken out leaves its number
unused. Variants of a hairstyle share the tile's number and add `· Variant N`.

## Versions

- The table starts with `magic`, `version_major`, `version_minor` and `size`. A new function or field only ever comes
  at the end, with a higher minor version; check `api->size` before calling a function past those of 1.0.
- Another major version would be another table; `es_api_get()` gives `NULL` for a major it does not know.

| API | ExtendedShops | What came |
| --- | --- | --- |
| 1.0 | 1.2.2 | The functions above |
