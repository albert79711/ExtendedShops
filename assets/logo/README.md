# ExtendedShops logo

Shown in the barber and tattoo shop menus for NPC style items instead of the empty "no image" icon.

| File | Use |
|---|---|
| `logo.json` | Text lines (with `{L:alt}` graffiti letters), Vice City extras (`decor`), gradient colours, outline colour and width, PNG sizes |
| `logo.svg` | Source, generated from `logo.json` (font embedded) |
| `logo_256.png`, `logo_128.png`, `logo_64.png` | Transparent PNGs (installer icon, README) |
| `tile_256.png` | The picture on the mod's shop tiles, shipped as `plugins\ExtendedShops\logo.png` (written by `tools/gen_gui_art.py`) |
| `fonts/Anton-Regular.woff2` | Font (Anton, SIL Open Font License, see `fonts/Anton-OFL.txt`) |
| `fonts/alt_PermanentMarker.woff2` | Font (Permanent Marker, Apache License 2.0, see `fonts/PermanentMarker-LICENSE.txt`): the mod page's section titles |

**Rename the mod:** change `lines` (and `name`) in `logo.json` and run `node tools/logo/make_logo.js` (needs Node + Playwright with Chromium). Every line is scaled to the full width, so longer or shorter names fit.

**Own artwork:** replace the PNG files (keep the names and a transparent, square image). The mod only uses the PNGs.
