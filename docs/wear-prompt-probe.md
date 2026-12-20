# Wear prompt probe (developer)

With `developer=1` the mod looks for the clothing racks' wear-style prompt in the key bar ("SHOW TANK TOP (1/2)"
with the F key on a denim shirt): when the store makes its text (labels DE0AEB07 / 1F0A02D6, A6082603 / 1C9F5A83)
and tells the UI about the field holding it, `logs\shop.log` gets

- `dev: wear prompt: label L put in, text field F, 8-byte words from -0xC0: ...` (the bytes around the field), and
- `dev: wear prompt: field +N notified, holds V` for every later notice of a field near it (80 lines at most).

Look at a denim shirt tile, then at a tile without wear styles, press F twice on the shirt: the lines show which
bytes show or hide the prompt. The aim is to show the colour step of the mod's garments there.
