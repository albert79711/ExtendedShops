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
# The look of the installer and the in-game menu: zinc surfaces, hairlines, one pink accent, no glow.
GROUND, CARD, LINE, TEXT, TEXT2, ACCENT = (20, 20, 21), (25, 25, 27), (48, 48, 51), (237, 237, 237), (161, 161, 166), (219, 39, 119)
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
    d.rounded_rectangle([0, 0, w - 1, h - 1], 16 * SS, fill=ACCENT)
    # arrow icon
    cx, cy = 92 * SS, h // 2
    d.rectangle([cx - 7 * SS, cy - 38 * SS, cx + 7 * SS, cy + 4 * SS], fill="white")
    d.polygon([(cx - 30 * SS, cy - 4 * SS), (cx + 30 * SS, cy - 4 * SS), (cx, cy + 28 * SS)], fill="white")
    d.rectangle([cx - 34 * SS, cy + 36 * SS, cx + 34 * SS, cy + 44 * SS], fill="white")
    d.text((170 * SS, 30 * SS), cfg["title_" + lang], font=ft, fill="white")
    d.text((172 * SS, 92 * SS), cfg["text_" + lang], font=fs, fill=(255, 230, 240))
    im.resize((w // SS, h // SS), Image.LANCZOS).save(path, optimize=True)


def features(cfg, lang, path):
    cols, pad, gap, inset = 2, 32, 24, 14
    w = 1600
    cw = (w - 2 * pad - (cols - 1) * gap) // cols
    pw = cw - 2 * inset
    ph = pw // 2
    th = 176
    ch = inset + ph + th
    rows = (len(cfg["cards"]) + cols - 1) // cols
    h = 2 * pad + rows * ch + (rows - 1) * gap
    im = Image.new("RGB", (w * SS, h * SS), GROUND)
    d = ImageDraw.Draw(im)
    ft, fl = font("SemiBold", 40), font("Regular", 29)
    for i, c in enumerate(cfg["cards"]):
        x = (pad + (i % cols) * (cw + gap)) * SS
        y = (pad + (i // cols) * (ch + gap)) * SS
        d.rounded_rectangle([x, y, x + cw * SS - 1, y + ch * SS - 1], 12 * SS, fill=CARD, outline=LINE, width=SS)
        shot = crop(*c["shot"], pw * SS, ph * SS)
        im.paste(shot, (x + inset * SS, y + inset * SS), rounded_mask(pw * SS, ph * SS, 8 * SS))
        tx, ty = x + (inset + 10) * SS, y + (inset + ph + 22) * SS
        d.text((tx, ty), c["title_" + lang], font=ft, fill=TEXT)
        d.rectangle([tx, ty + 58 * SS, tx + 44 * SS, ty + 61 * SS - 1], fill=ACCENT)
        ly = ty + 76 * SS
        for line in wrap(d, c["text_" + lang], fl, (pw - 20) * SS)[:2]:
            d.text((tx, ly), line, font=fl, fill=TEXT2)
            ly += 38 * SS
    im.resize((w, h), Image.LANCZOS).save(path, quality=88, optimize=True)


def main():
    cfg = json.load(open(os.path.join(ROOT, "tools", "readme_overview.json"), encoding="utf-8"))
    for lang, suffix in (("en", ""), ("de", ".de")):
        download_button(cfg["download"], lang, os.path.join(OUT, f"download{suffix}.png"))
        features(cfg, lang, os.path.join(OUT, f"features{suffix}.jpg"))
    print("written to", OUT)


if __name__ == "__main__":
    main()
