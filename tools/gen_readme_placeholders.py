#!/usr/bin/env python3
"""Placeholder pictures for README screenshots and GIFs that are not taken yet.

    python3 tools/gen_readme_placeholders.py      -> docs/screenshots/placeholders/<name>.png

Same look as the installer and the mod's menu: graphite surface, one pink accent. Replace a placeholder by putting
the real picture into docs/screenshots and pointing the README at it. Needs Pillow; Inter when installed."""
import os
from PIL import Image, ImageDraw, ImageFont

OUT = os.path.join(os.path.dirname(__file__), "..", "docs", "screenshots", "placeholders")
BG, FRAME, TEXT, DIM, ACCENT = (25, 25, 27), (52, 52, 56), (237, 237, 237), (133, 133, 139), (219, 39, 119)

# name, kind, title, size
ITEMS = [
    ("random-loop", "GIF", "Random look in a loop", (1600, 680)),
    ("barber-npc-tab", "Screenshot", "Barber: NPCs tab", (1600, 760)),
    ("partner-tab", "Screenshot", "Barber: the other character's tab", (1600, 760)),
    ("tattoo-camera", "Screenshot", "Tattoo studio: NPC tattoo with the camera panel", (1600, 760)),
    ("remove-tiles", "Screenshot", "Tattoo studio: Remove Mod Tattoos", (1600, 760)),
    ("nails", "Screenshot", "Nail salon: NPC nails", (1600, 760)),
    ("piercings-grillz", "Screenshot", "NPC piercings and grillz", (1600, 760)),
    ("fit-before-after", "Screenshot", "Before and after the conversion", (1600, 520)),
    ("random-panel", "Screenshot", "The random look panel", (1600, 680)),
]


def font(weight, size):
    for path in (f"/usr/share/fonts/opentype/inter/Inter-{weight}.otf", "C:/Windows/Fonts/segoeui.ttf",
                 "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def main():
    os.makedirs(OUT, exist_ok=True)
    for name, kind, title, (w, h) in ITEMS:
        im = Image.new("RGB", (w, h), BG)
        d = ImageDraw.Draw(im)
        d.rounded_rectangle((24, 24, w - 25, h - 25), radius=12, outline=FRAME, width=2)
        ft, fs = font("Medium", 44), font("Regular", 26)
        tb = d.textbbox((0, 0), title, font=ft)
        sub = f"{kind} to follow"
        sb = d.textbbox((0, 0), sub, font=fs)
        y = (h - (tb[3] - tb[1]) - 28 - (sb[3] - sb[1])) // 2
        d.text(((w - (tb[2] - tb[0])) // 2, y - tb[1]), title, font=ft, fill=TEXT)
        y += tb[3] - tb[1] + 30
        d.rectangle(((w - 48) // 2, y, (w + 48) // 2, y + 3), fill=ACCENT)
        d.text(((w - (sb[2] - sb[0])) // 2, y + 16 - sb[1]), sub, font=fs, fill=DIM)
        im.save(os.path.join(OUT, name + ".png"), optimize=True)
        print(name)


if __name__ == "__main__":
    main()
