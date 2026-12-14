# Third-party code and data

| Component | Path | License |
|---|---|---|
| MinHook by Tsuda Kageyu | `third_party/minhook/` | BSD-2-Clause (see `LICENSE.txt` there) |
| VISE plugin header (`vise.h`, `vise.hpp`) by letilav0 | `third_party/vise/` | MIT (see `LICENSE` there) |
| vise-menu extension ABI (mirrored struct) by letilav0 | `src/plugin/vise_menu_ext.hpp` | MIT |
| Z-ROX appearance table by KLVS and the Z-ROX contributors, as shipped in the Modmee Character Editor | generated into `src/generated/appearance_items.hpp`, `src/generated/virtual_hair.hpp`, `src/generated/virtual_styles.hpp` | GPL-3.0-or-later |
| Real piercing item hashes from the Kerosene / VISE wardrobe data, as shipped in Modmee (used to find the piercing kit categories) | `tools/gen_virtual_styles.py` | MIT |

No code of the Modmee Character Editor is used. Its "re-apply the look after loading" idea inspired
`kept_styles.cpp`, which is an own implementation on the game's outfit collection natives.

Methods, hashes and offsets were found with help from:

- [VISE](https://github.com/letilav0/VISE) (MIT): the native map and verified signatures of build 1.0.2.1, and the game function behind `VISE::_LOAD_OUTFIT_COLLECTION` (used in `game_calls.cpp`); how a texture of one's own gets into the game's texture store and is answered as an asset (`picture_load` and the asset override in `core/src/game_ui.cpp`, `docs/ui/pictures.md`; used in `mod_picture.cpp`); how one of the game's message cards is built and posted (`docs/ui/hud.md`, the HUD part of `core/src/game_ui.cpp`; used in `hud_card.cpp`)
- [shyncf-source/gta6-runtime-hashes](https://github.com/shyncf-source/gta6-runtime-hashes) (item and text hashes)
- the game's own data files (item database, shop menus, character kits), read with the tools in `tools/`

## Anton font

`assets/logo/fonts/Anton-Regular.woff2`, Copyright 2020 The Anton Project Authors, SIL Open Font License 1.1 (`assets/logo/fonts/Anton-OFL.txt`). Used only to draw the logo.

## Optional logo fonts

`assets/logo/fonts/alt_Sedgwick.woff2` (Sedgwick Ave Display, The Sedgwick Ave Project Authors), `alt_Yellowtail.woff2` (Yellowtail, Astigmatic), `alt_RubikSprayPaint.woff2` and `alt_RubikWetPaint.woff2` (Rubik Spray Paint / Wet Paint, The Rubik Filtered Project Authors), `alt_Pacifico.woff2` (Pacifico, The Pacifico Project Authors), `alt_Rye.woff2` (Rye, Nicole Fally), `alt_Bungee.woff2` (Bungee, David Jonathan Ross): SIL Open Font License 1.1. `alt_PermanentMarker.woff2` (Permanent Marker, Font Diner): Apache License 2.0. Used only for the `{L:alt}` letters in the logo generator.
