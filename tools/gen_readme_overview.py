#!/usr/bin/env python3
"""Pictures for the short README: the download button and the feature overview cards.

    python3 tools/gen_readme_overview.py

Reads tools/readme_overview.json and docs/screenshots, writes docs/images/readme/download(.de).png and
features(.de).jpg. To swap a card picture: change its "shot" [file in docs/screenshots, x, y, zoom] in the json
(x/y = centre of the crop, 0..1 of the shot; zoom = share of the shot's height shown) and run the script again.
"""
import json
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "images", "readme")
SHOTS = os.path.join(ROOT, "docs", "screenshots")
GROUND, CARD, TEXT, TEXT2, ACCENT = (15, 15, 16), (27, 27, 31), (237, 237, 237), (171, 171, 176), (219, 39, 119)
SS = 2  # drawn at twice the size, scaled down at the end


def font(weight, size):
    for path in (f"/usr/share/fonts/opentype/inter/Inter-{weight}.otf", f"C:/Windows/Fonts/segoeui{'b' if weight != 'Regular' else ''}.ttf",
                 f"/usr/share/fonts/truetype/dejavu/DejaVuSans{'-Bold' if weight != 'Regular' else ''}.ttf"):
        if os.path.exists(path):
            return ImageFont.truetype(path, size * SS)
    return ImageFont.load_default()


def crop(name, fx, fy, zoom, w, h):
    im = Image.open(os.path.join(SHOTS, name + ".jpg")).convert("RGB")
    ch = im.height * zoom
    cw = ch * w / h
    if cw > im.width:
        cw = im.width
        ch = cw * h / w
    x0 = min(max(fx * im.width - cw / 2, 0), im.width - cw)
    y0 = min(max(fy * im.height - ch / 2, 0), im.height - ch)
    return im.crop((int(x0), int(y0), int(x0 + cw), int(y0 + ch))).resize((w, h), Image.LANCZOS)


def rounded_mask(w, h, r):
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, w - 1, h - 1], r, fill=255)
    return m


def wrap(d, text, f, width):
    lines, line = [], ""
    for word in text.split():
        if line and d.textlength(line + " " + word, font=f) > width:
            lines.append(line)
            line = word
        else:
            line = (line + " " + word).strip()
    return lines + [line]


def download_button(cfg, lang, path):
    ft, fs = font("SemiBold", 46), font("Regular", 26)
    probe = ImageDraw.Draw(Image.new("RGBA", (1, 1)))
    tw = max(probe.textlength(cfg["title_" + lang], font=ft), probe.textlength(cfg["text_" + lang], font=fs))
    w, h = int(tw + 210 * SS), 150 * SS
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, w - 1, h - 1], 26 * SS, fill=ACCENT)
    # arrow icon
    cx, cy = 92 * SS, h // 2
    d.rectangle([cx - 7 * SS, cy - 38 * SS, cx + 7 * SS, cy + 4 * SS], fill="white")
    d.polygon([(cx - 30 * SS, cy - 4 * SS), (cx + 30 * SS, cy - 4 * SS), (cx, cy + 28 * SS)], fill="white")
    d.rectangle([cx - 34 * SS, cy + 36 * SS, cx + 34 * SS, cy + 44 * SS], fill="white")
    d.text((170 * SS, 30 * SS), cfg["title_" + lang], font=ft, fill="white")
    d.text((172 * SS, 92 * SS), cfg["text_" + lang], font=fs, fill=(255, 230, 240))
    im.resize((w // SS, h // SS), Image.LANCZOS).save(path, optimize=True)


def features(cfg, lang, path):
    cols, pad, gap = 2, 40, 28
    w = 1600
    cw = (w - 2 * pad - (cols - 1) * gap) // cols
    ph = cw // 2
    th = 190
    rows = (len(cfg["cards"]) + cols - 1) // cols
    h = 2 * pad + rows * (ph + th) + (rows - 1) * gap
    im = Image.new("RGB", (w * SS, h * SS), GROUND)
    d = ImageDraw.Draw(im)
    ft, fl = font("SemiBold", 46), font("Regular", 32)
    for i, c in enumerate(cfg["cards"]):
        x = (pad + (i % cols) * (cw + gap)) * SS
        y = (pad + (i // cols) * (ph + th + gap)) * SS
        card = Image.new("RGB", (cw * SS, (ph + th) * SS), CARD)
        card.paste(crop(*c["shot"], cw * SS, ph * SS), (0, 0))
        im.paste(card, (x, y), rounded_mask(cw * SS, (ph + th) * SS, 22 * SS))
        ty = y + (ph + 28) * SS
        d.rectangle([x + 34 * SS, ty, x + 34 * SS + 6 * SS, ty + 50 * SS], fill=ACCENT)
        d.text((x + 56 * SS, ty - 2 * SS), c["title_" + lang], font=ft, fill=TEXT)
        ly = ty + 70 * SS
        for line in wrap(d, c["text_" + lang], fl, (cw - 90) * SS)[:2]:
            d.text((x + 56 * SS, ly), line, font=fl, fill=TEXT2)
            ly += 42 * SS
    im.resize((w, h), Image.LANCZOS).save(path, quality=88, optimize=True)


def main():
    cfg = json.load(open(os.path.join(ROOT, "tools", "readme_overview.json"), encoding="utf-8"))
    for lang, suffix in (("en", ""), ("de", ".de")):
        download_button(cfg["download"], lang, os.path.join(OUT, f"download{suffix}.png"))
        features(cfg, lang, os.path.join(OUT, f"features{suffix}.jpg"))
    print("written to", OUT)


if __name__ == "__main__":
    main()
