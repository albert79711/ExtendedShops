# Third-party code and data

| Component | Path | License |
|---|---|---|
| MinHook by Tsuda Kageyu | `third_party/minhook/` | BSD-2-Clause (see `LICENSE.txt` there) |
| VISE plugin headers (`vise.h`, `vise.hpp`, `game_ui.hpp` of VISE 0.7.1) by letilav0 | `third_party/vise/` | MIT (see `LICENSE` there) |
| vise-menu extension ABI (mirrored struct) by letilav0 | `src/plugin/vise_menu_ext.hpp` | MIT |
| Kit list with the game's kit categories (`data/item_links/ped_kits.tsv`) of [gta6-runtime-hashes](https://github.com/shyncf-source/gta6-runtime-hashes), read from the running game | generated into `src/generated/appearance_items.hpp` by `tools/gen_appearance_items.py` (which category is which style page: `tools/style_categories.tsv`, the mod's own) | shared for modding research, credit welcome |
| Names of ten of the game's scenarios (`data/scenarios.tsv` of [gta6-runtime-hashes](https://github.com/shyncf-source/gta6-runtime-hashes)); the mod keeps their joaat hashes | the poses of the developer screenshot panel, `src/styles/kept_styles_shots.cpp` | shared for modding research, credit welcome |
| Real piercing item hashes from the Kerosene / VISE wardrobe data, as shipped in Modmee (used to find the piercing kit categories) | `tools/gen_virtual_styles.py` | MIT |

No code or data of the Modmee Character Editor or of the Z-ROX trainer data is used (since 1.2.0; the style tables of
earlier versions came from the Z-ROX data). Its "re-apply the look after loading" idea inspired
`kept_styles.cpp`, which is an own implementation on the game's outfit collection natives.

Methods, hashes and offsets were found with help from:

- [VISE](https://github.com/letilav0/VISE) (MIT): the native map and verified signatures of build 1.0.2.1, and the game function behind `VISE::_LOAD_OUTFIT_COLLECTION` (used in `game_calls.cpp`); how a texture of one's own gets into the game's texture store and is answered as an asset (`picture_load` and the asset override in `core/src/game_ui.cpp`, `docs/ui/pictures.md`; used in `mod_picture.cpp`); how one of the game's message cards is built and posted (`docs/ui/hud.md`, the HUD part of `core/src/game_ui.cpp`; used in `hud_card.cpp`); how a script creates a ped (vise-menu "Spawn Any NPC": script task token, task pin, strong handles; used in `dev/test_peds.cpp`)
- [shyncf-source/gta6-runtime-hashes](https://github.com/shyncf-source/gta6-runtime-hashes) (item and text hashes)
- Modmee (`modmee_core.dll`): the game addresses through which a ped's body controls are found, and the place of a
  ped's height factor (ped object `+0x5C` / `+0x6C`); only the addresses were looked up, no code taken
- the game's own data files (item database, shop menus, character kits), read with the tools in `tools/`

## Anton font

`assets/logo/fonts/Anton-Regular.woff2`, Copyright 2020 The Anton Project Authors, SIL Open Font License 1.1 (`assets/logo/fonts/Anton-OFL.txt`). Used to draw the logo, as a TrueType copy in the Setup, and, built into `ExtendedShops.asi` (`tools/gen_ui_font.py`), for the labels and tabs of the mod's own windows.

## Optional logo fonts

`assets/logo/fonts/alt_Sedgwick.woff2` (Sedgwick Ave Display, The Sedgwick Ave Project Authors), `alt_Yellowtail.woff2` (Yellowtail, Astigmatic), `alt_RubikSprayPaint.woff2` and `alt_RubikWetPaint.woff2` (Rubik Spray Paint / Wet Paint, The Rubik Filtered Project Authors), `alt_Pacifico.woff2` (Pacifico, The Pacifico Project Authors), `alt_Rye.woff2` (Rye, Nicole Fally), `alt_Bungee.woff2` (Bungee, David Jonathan Ross): SIL Open Font License 1.1. `alt_PermanentMarker.woff2` (Permanent Marker, Font Diner): Apache License 2.0. Used for the `{L:alt}` letters in the logo generator; Permanent Marker is also built into `ExtendedShops.asi` (`tools/gen_ui_font.py`) for the titles of the mod's own windows.

## Roboto font

`assets/fonts/Roboto-Regular.ttf`, `Roboto-Medium.ttf`, `Roboto-Bold.ttf`: Roboto, Copyright 2015 Google Inc., Apache License 2.0 (`assets/fonts/Roboto-LICENSE.txt`). The mod's own windows (menu, random look panel, messages) are drawn in Roboto. The files are built into `ExtendedShops.asi` (`tools/gen_ui_font.py` writes `src/generated/ui_font_data.hpp`) and loaded for the game's process only; nothing is installed on the PC. Changed for the mod: a few symbols Roboto does not have (arrows, tick, cross, warning sign, triangles, circle, square) are added from DejaVu Sans, and hinting is added with ttfautohint so that small text is crisp in Windows.

## Fonts of the Setup

`tools/installer/fonts/`: Roboto Regular, Medium and Bold (Apache License 2.0, `Roboto-LICENSE.txt`), Anton (SIL Open
Font License 1.1, `Anton-OFL.txt`) and Permanent Marker (Font Diner, Apache License 2.0, `PermanentMarker-LICENSE.txt`),
cut to Latin letters by `tools/installer/make_look.py`. They are built into the Setup and the uninstaller and read
from there while they run; nothing is installed on the PC.

## DejaVu Sans

`assets/fonts/symbols/DejaVuSans.ttf`, `DejaVuSans-Bold.ttf`: DejaVu fonts, Copyright 2003 Bitstream, Inc. (Bitstream Vera), DejaVu changes in the public domain; licence in `assets/fonts/symbols/DejaVu-LICENSE.txt`. Only the symbols named above are taken from it.
