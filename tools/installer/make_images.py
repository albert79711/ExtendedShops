#!/usr/bin/env python3
"""Pictures of the installer and uninstaller that come from the README material.

    python3 tools/installer/make_images.py [repo root]

1. images/banner.png: the README's cut-out figure banner (tools/readme_banners.json, entry "banner": its "figures"
   and "ground") redrawn for the overview page: the people over the blurred picture, no logo or text (the installer
   writes its title over the dark lower part itself). Follows the README: change the figures there and run this again.
2. images/f01.jpg ...: the feature shots of the overview page (kShots below; same order as kShopShots in
   installer.cpp), cropped to the page's 1.9 : 1 and made smaller.
"""
import json, os, sys
from PIL import Image, ImageDraw, ImageFilter

root = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", ".."))
out = os.path.join(root, "tools", "installer", "images")
GROUND, ACCENT = (15, 15, 16), (219, 39, 119)

# Feature shots: (file under docs/, centre x 0..1 of the crop). Captions are in installer.cpp (kShopShots).
kShots = [
    ("screenshots/barber-npc-tab.jpg", 0.5), ("screenshots/partner-tab.jpg", 0.5),
    ("screenshots/hair-variants.jpg", 0.5), ("images/shots/colour-pink-braids.jpg", 0.5),
    ("images/shots/beard-purple.jpg", 0.5), ("images/shots/beard-lucia-red.jpg", 0.5),
    ("images/shots/makeup-1.jpg", 0.5), ("screenshots/nails.jpg", 0.5), ("screenshots/piercings.jpg", 0.5),
    ("screenshots/grillz.jpg", 0.5), ("screenshots/tattoo-camera.jpg", 0.5), ("images/shots/tattoo-back.jpg", 0.5),
    ("images/shots/tattoo-face-afro.jpg", 0.5), ("screenshots/remove-tiles.jpg", 0.5),
    ("screenshots/random-panel.jpg", 0.5), ("screenshots/fit-before-after.jpg", 0.5),
    ("screenshots/menu-help.jpg", 0.5), ("screenshots/pause-menu.jpg", 0.5),
]

def cover(im, w, h, fx=0.5, fy=0.5):
    s = max(w / im.size[0], h / im.size[1])
    im = im.resize((round(im.size[0] * s), round(im.size[1] * s)), Image.LANCZOS)
    x = min(max(round(im.size[0] * fx - w / 2), 0), im.size[0] - w)
    y = min(max(round(im.size[1] * fy - h / 2), 0), im.size[1] - h)
    return im.crop((x, y, x + w, y + h))

def banner():
    cfg = next(b for b in json.load(open(os.path.join(root, "tools", "readme_banners.json")))["banners"] if b["file"] == "banner")
    W, H = 1032, 360  # 2x of the page's 516 x 180
    im = Image.new("RGB", (W, H), GROUND)
    if cfg.get("ground"):
        name, light, blur = (cfg["ground"] + [3])[:3]
        pic = cover(Image.open(os.path.join(root, "docs", "images", "shots", name + ".jpg")).convert("RGB"), W, H)
        im = Image.blend(im, pic.filter(ImageFilter.GaussianBlur(blur * 2)), light)
    glow = Image.new("RGB", (W, H), GROUND)
    d = ImageDraw.Draw(glow)
    d.ellipse([W * 0.35, H * 0.05, W * 0.85, H * 1.3], fill=ACCENT)
    d.ellipse([W * 0.65, -H * 0.3, W * 1.1, H * 0.8], fill=(124, 58, 237))
    im = Image.blend(im, glow.filter(ImageFilter.GaussianBlur(110)), 0.4)
    figs = cfg.get("figures", [])
    present = [f for f in figs if os.path.exists(os.path.join(root, "docs", "images", "cutouts", f[0] + ".png"))]
    if present:
        # README banner pixels (figures between x ~ 560 and 1600) -> this banner, heads near the top
        x0 = min(cx for _, _, cx, _ in present) - 120
        x1 = max(cx for _, _, cx, _ in present) + 120
        s = min(W / (x1 - x0), 1.2 * H / max(fh for _, fh, _, _ in present))
        x0 -= (W / s - (x1 - x0)) / 2  # the group in the middle
        top0 = min(t for _, _, _, t in present)
        for name, fh, cx, top in present:
            f = Image.open(os.path.join(root, "docs", "images", "cutouts", name + ".png")).convert("RGBA")
            h = round(fh * s)
            f = f.resize((round(f.size[0] * h / f.size[1]), h), Image.LANCZOS)
            im.paste(f, (round((cx - x0) * s - f.size[0] / 2), round((top - top0) * s + 14)), f)
    # dark lower part for the title the installer writes there
    fade = 170
    mask = Image.new("L", (1, H), 0)
    mask.putdata([0] * (H - fade) + [round(225 * (y / fade) ** 1.2) for y in range(fade)])
    im.paste(Image.new("RGB", (W, H), GROUND), (0, 0), mask.resize((W, H)))
    im.save(os.path.join(out, "banner.png"), optimize=True)
    print("banner.png:", len(present), "of", len(figs), "figures")

def shots():
    for i, (name, fx) in enumerate(kShots, 1):
        im = Image.open(os.path.join(root, "docs", name)).convert("RGB")
        cover(im, 1280, 674, fx).save(os.path.join(out, f"f{i:02d}.jpg"), quality=86, optimize=True, progressive=False)
    print(len(kShots), "feature shots")

banner()
shots()
