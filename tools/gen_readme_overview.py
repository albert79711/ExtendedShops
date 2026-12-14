#!/usr/bin/env python3
"""Pictures for the short README: the download button and the feature overview cards.

    python3 tools/gen_readme_overview.py

Reads tools/readme_overview.json and docs/screenshots, writes docs/images/readme/download(.de).png and
features(.de).jpg. To swap a card picture: change its "shot" [file in docs/screenshots, x, y, zoom] in the json
(x/y = centre of the crop, 0..1 of the shot; zoom = share of the shot's height shown) and run the script again.
"""
import json
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "images", "readme")
SHOTS = os.path.join(ROOT, "docs", "screenshots")
# The look of the installer and the in-game menu: zinc surfaces, hairlines, one pink accent, no glow.
GROUND, CARD, LINE, TEXT, TEXT2, ACCENT = (20, 20, 21), (25, 25, 27), (48, 48, 51), (237, 237, 237), (161, 161, 166), (219, 39, 119)
SS = 2  # drawn at twice the size, scaled down at the end


def font(weight, size, display=False):
    for path in (f"/usr/share/fonts/opentype/inter/Inter{'Display' if display else ''}-{weight}.otf", f"/usr/share/fonts/opentype/inter/Inter-{weight}.otf", f"C:/Windows/Fonts/segoeui{'b' if weight != 'Regular' else ''}.ttf",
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


def glow(size, spots):
    """Soft colour light on the ground: [(x, y, radius, colour, strength)] in picture pixels."""
    layer = Image.new("RGB", size, GROUND)
    for x, y, r, colour, strength in spots:
        spot = Image.new("L", size, 0)
        ImageDraw.Draw(spot).ellipse([x - r, y - r, x + r, y + r], fill=int(255 * strength))
        spot = spot.filter(ImageFilter.GaussianBlur(r * 0.55))
        layer.paste(Image.new("RGB", size, colour), (0, 0), spot)
    return layer


def fade(w, h, start, strength=1.0):
    """A mask that is clear at the top and full at the bottom, from `start` (0..1 of the height) on."""
    col = Image.new("L", (1, h), 0)
    for y in range(h):
        t = max(0.0, (y / h - start) / (1 - start))
        col.putpixel((0, y), int(255 * strength * (t * t * (3 - 2 * t))))
    return col.resize((w, h))


def card(im, shadow, d, box, c, lang, number, hero=False):
    """One feature card: the picture fills it, the text sits on a fade at its lower edge."""
    x, y, w, h = box
    r = 16 * SS
    ImageDraw.Draw(shadow).rounded_rectangle([x, y + 14 * SS, x + w, y + h + 22 * SS], r, fill=150)
    face = Image.new("RGB", (w, h), CARD)
    if hero:
        shot = crop(*c["shot"], int(w * 0.62), h)
        face.paste(shot, (w - shot.width, 0))
        side = Image.new("L", (shot.width, 1), 0)
        for px in range(shot.width):
            t = min(1.0, px / (shot.width * 0.55))
            side.putpixel((px, 0), int(255 * (1 - t * t * (3 - 2 * t))))
        face.paste(Image.new("RGB", (shot.width, h), CARD), (w - shot.width, 0), side.resize((shot.width, h)))
    else:
        ph = int(h * 0.68)
        face.paste(crop(*c["shot"], w, ph), (0, 0))
        face.paste(Image.new("RGB", (w, ph), CARD), (0, 0), fade(w, ph, 0.66))
    return face, (x, y, w, h, r)


def features(cfg, lang, path):
    w, pad, gap = 1600, 40, 26
    head = 170
    heights = {1: 460, 2: 540, 3: 500}
    h = pad + head + sum(heights[n] for n in cfg["rows"]) + gap * (len(cfg["rows"]) - 1) + pad
    W, H = w * SS, h * SS
    im = glow((W, H), [(int(W * 0.08), int(H * 0.04), 520 * SS, (120, 22, 70), 0.55),
                       (int(W * 0.95), int(H * 0.42), 460 * SS, (70, 40, 130), 0.4),
                       (int(W * 0.1), int(H * 0.86), 480 * SS, (110, 24, 72), 0.4)])
    d = ImageDraw.Draw(im)
    # header: title, pink line, one sentence; the logo at the right
    hx, hy = pad * SS, pad * SS
    d.text((hx, hy), cfg["header"]["title_" + lang], font=font("Bold", 64, display=True), fill=TEXT)
    d.rectangle([hx, hy + 88 * SS, hx + 72 * SS, hy + 93 * SS], fill=ACCENT)
    d.text((hx, hy + 108 * SS), cfg["header"]["text_" + lang], font=font("Regular", 28), fill=TEXT2)
    logo = Image.open(os.path.join(ROOT, "assets", "logo", "logo_256.png")).convert("RGBA")
    logo = logo.resize((132 * SS, 132 * SS), Image.LANCZOS)
    im.paste(logo, (W - pad * SS - logo.width, hy), logo)

    shadow = Image.new("L", (W, H), 0)
    faces, i, y = [], 0, (pad + head) * SS
    for n in cfg["rows"]:
        ch = heights[n] * SS
        cw = (W - 2 * pad * SS - (n - 1) * gap * SS) // n
        for k in range(n):
            c = cfg["cards"][i]
            faces.append((c, i) + card(im, shadow, d, (pad * SS + k * (cw + gap * SS), y, cw, ch), c, lang, i + 1, hero=n == 1))
            i += 1
        y += ch + gap * SS
    dark = Image.new("RGB", (W, H), (0, 0, 0))
    im.paste(dark, (0, 0), shadow.filter(ImageFilter.GaussianBlur(22 * SS)))
    d = ImageDraw.Draw(im)
    for c, i, face, (x, y, cw, ch, r) in faces:
        im.paste(face, (x, y), rounded_mask(cw, ch, r))
        d.rounded_rectangle([x, y, x + cw - 1, y + ch - 1], r, outline=LINE, width=SS)
        hero = "big_" + lang in c
        num = f"{i + 1:02d}"
        if hero:
            tx, ty = x + 48 * SS, y + 44 * SS
            d.text((tx, ty), num, font=font("SemiBold", 22), fill=ACCENT)
            d.text((tx - 4 * SS, ty + 34 * SS), c["big_" + lang], font=font("ExtraBold", 132, display=True), fill=TEXT)
            d.text((tx, ty + 190 * SS), c["title_" + lang], font=font("SemiBold", 44, display=True), fill=TEXT)
            d.rectangle([tx, ty + 252 * SS, tx + 64 * SS, ty + 257 * SS], fill=ACCENT)
            ly, fl = ty + 276 * SS, font("Regular", 26)
            for line in wrap(d, c["text_" + lang], fl, int(cw * 0.43))[:3]:
                d.text((tx, ly), line, font=fl, fill=TEXT2)
                ly += 36 * SS
            continue
        small = cw < 600 * SS
        ft = font("SemiBold", 34 if small else 42, display=True)
        fl = font("Regular", 23 if small else 26)
        step = (31 if small else 35) * SS
        lines = wrap(d, c["text_" + lang], fl, cw - 64 * SS)[:3]
        tx = x + 32 * SS
        ty = y + int(ch * 0.68) - (8 if small else 6) * SS
        d.text((tx, ty - 30 * SS), num, font=font("SemiBold", 20), fill=ACCENT)
        d.text((tx, ty), c["title_" + lang], font=ft, fill=TEXT)
        by = ty + (50 if small else 60) * SS
        d.rectangle([tx, by, tx + 48 * SS, by + 4 * SS], fill=ACCENT)
        ly = by + 20 * SS
        for line in lines:
            d.text((tx, ly), line, font=fl, fill=TEXT2)
            ly += step
    im.resize((w, h), Image.LANCZOS).save(path, quality=90, optimize=True)


def main():
    cfg = json.load(open(os.path.join(ROOT, "tools", "readme_overview.json"), encoding="utf-8"))
    for lang, suffix in (("en", ""), ("de", ".de")):
        download_button(cfg["download"], lang, os.path.join(OUT, f"download{suffix}.png"))
        features(cfg, lang, os.path.join(OUT, f"features{suffix}.jpg"))
    print("written to", OUT)


if __name__ == "__main__":
    main()
