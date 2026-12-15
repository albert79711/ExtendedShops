#!/usr/bin/env python3
"""Pictures of the installer and uninstaller.

    python3 tools/installer/make_images.py <Nico's Screenshots folder> [repo root] [--slides-only] [--sorted=<folder>]

The Screenshots folder is Nico's (C:\\Users\\nisto\\Pictures\\Screenshots): the picture column takes shop close-ups
from its top level (2026-12-15, cut so the shop menu stays outside); the feature shots come from his sorted copy
(--sorted=<its vodka folder>, default <Screenshots>\\vodka: Rethink GitHub, frisuren, bartfarben, bärte, LuciaBart,
makeup). --slides-only makes only s/b.

1. images/banner.jpg: the README's main banner (docs/images/readme/banner.jpg) at the page's size.
2. images/s01..s08.jpg: the picture column (600 x 1104, cut around the face) and images/b01..b08.png (the same
   frames whole and tiny, blurred behind the logo intro). Captions: kSlides in installer.cpp, same order.
3. images/f01..f18.jpg: the overview's feature shots (1.9 : 1, shown whole so the shop menu is visible). Captions: kShopShots in installer.cpp, same order.
"""
import os, sys
from PIL import Image

args = [a for a in sys.argv[1:] if not a.startswith("--")]
slides_only = "--slides-only" in sys.argv
shots = args[0]
root = os.path.abspath(args[1] if len(args) > 1 else os.path.join(os.path.dirname(__file__), "..", ".."))
out = os.path.join(root, "tools", "installer", "images")
V = next((a[9:] for a in sys.argv if a.startswith("--sorted=")), os.path.join(shots, "vodka"))

# (file in the Screenshots folder, x and y of the face 0..1, zoom: >1 cuts more of the edges where the menu is)
kSlides = [
    ("Screenshot 2026-12-15 081258.png", 0.56, 0.5, 1), ("Screenshot 2026-12-15 134626.png", 0.6, 0.5, 1),
    ("Screenshot 2026-12-15 134955.png", 0.6, 0.45, 1.1), ("Screenshot 2026-12-15 142333.png", 0.62, 0.56, 1.15),
    ("Screenshot 2026-12-15 145710.png", 0.58, 0.5, 1), ("Screenshot 2026-12-15 150700.png", 0.56, 0.5, 1.05),
    ("Screenshot 2026-12-15 152432.png", 0.57, 0.5, 1), ("Screenshot 2026-12-15 180546.png", 0.6, 0.5, 1),
]
# file under vodka\ (a pair = before / after side by side)
kShots = [
    "Rethink GitHub/1.jpg", "Rethink GitHub/2.jpg", "Rethink GitHub/3.jpg", "frisuren/vodka_zPLial3VYx.jpg",
    "frisuren/vodka_XRu4SFI98U.jpg", "bartfarben/vodka_cCctjbp6kp.jpg", "bärte/vodka_ZclSs6R7J3.jpg",
    "LuciaBart/vodka_VDyQ7RTIxu.jpg", "makeup/vodka_BIeDVR14nU.jpg", "Rethink GitHub/6.jpg",
    "Rethink GitHub/7piercing.jpg", "Rethink GitHub/7grillz.jpg", "Rethink GitHub/4.jpg", "Rethink GitHub/5.jpg",
    "Rethink GitHub/12.jpg", ("Rethink GitHub/13vorher.jpg", "Rethink GitHub/13nachher.jpg"),
    "Rethink GitHub/10.jpg", "Rethink GitHub/11.jpg",
]

def cover(im, w, h, fx=0.5, fy=0.5, zoom=1.0):
    s = max(w / im.size[0], h / im.size[1]) * zoom
    im = im.resize((round(im.size[0] * s), round(im.size[1] * s)), Image.LANCZOS)
    x = min(max(round(im.size[0] * fx - w / 2), 0), im.size[0] - w)
    y = min(max(round(im.size[1] * fy - h / 2), 0), im.size[1] - h)
    return im.crop((x, y, x + w, y + h))

def load(name):
    return Image.open(os.path.join(V, name)).convert("RGB")

if not slides_only:
    im = Image.open(os.path.join(root, "docs", "images", "readme", "banner.jpg")).convert("RGB")
    im.resize((1032, round(im.size[1] * 1032 / im.size[0])), Image.LANCZOS).save(os.path.join(out, "banner.jpg"), quality=90)

for f in os.listdir(out):
    if f[:1] in ("sb" if slides_only else "sbf") and f[1:3].isdigit():
        os.remove(os.path.join(out, f))
for i, (name, fx, fy, zoom) in enumerate(kSlides, 1):
    pic = Image.open(os.path.join(shots, name)).convert("RGB")
    cover(pic, 600, 1104, fx, fy, zoom).save(os.path.join(out, f"s{i:02d}.jpg"), quality=86)
    small = pic.copy()
    small.thumbnail((168, 98), Image.LANCZOS)
    small.save(os.path.join(out, f"b{i:02d}.png"), optimize=True)
for i, name in enumerate([] if slides_only else kShots, 1):
    if isinstance(name, tuple):
        a, b = (cover(load(n), 640, 674, 0.5, 0.45) for n in name)
        pic = Image.new("RGB", (1280, 674))
        pic.paste(a, (0, 0))
        pic.paste(b, (640, 0))
    else:
        pic = cover(load(name), 1280, 674)
    pic.save(os.path.join(out, f"f{i:02d}.jpg"), quality=86)
print(len(kSlides), "slides" + ("" if slides_only else f", {len(kShots)} feature shots, banner"))
