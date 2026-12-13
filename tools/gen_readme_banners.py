#!/usr/bin/env python3
"""Makes the README banners (docs/images/readme/*.jpg) from tools/readme_banners.json, in the look of the installer
and the in-game menu: graphite ground, one pink accent, in-game shots as slanted slices edge to edge.
  main banner  1600 x 560: logo, headline, the slices
  per feature  1600 x 360: title and one line on the left, four slices on the right
  per chapter  1600 x 180: logo and the chapter's title on the left, one shot on the right fading into the ground; English and German
Swap a picture: put the shot into docs/images/shots, change its name (and face position) in the json, run this again.
Needs Pillow; the text uses Inter (SIL OFL) when installed, else DejaVu Sans."""
import json, os
from PIL import Image, ImageDraw, ImageFont

SS = 2  # drawn at 2x, scaled down for smooth slanted edges
GROUND, TEXT, TEXT2, MUTED, ACCENT = (15, 15, 16), (237, 237, 237), (161, 161, 166), (133, 133, 139), (219, 39, 119)
SHOTS, OUT = "docs/images/shots", "docs/images/readme"

def font(weight, size):
    for path in (f"/usr/share/fonts/opentype/inter/Inter-{weight}.otf", f"C:/Windows/Fonts/segoeui{'b' if weight != 'Regular' else ''}.ttf",
                 f"/usr/share/fonts/truetype/dejavu/DejaVuSans{'-Bold' if weight != 'Regular' else ''}.ttf"):
        if os.path.exists(path):
            return ImageFont.truetype(path, size * SS)
    return ImageFont.load_default()

def slices(im, shots, left, slant):
    """The shots as slanted slices from x = left to the right edge; a shot = [name, x, y, zoom]."""
    w, h = im.size
    n = len(shots)
    sw = (w - left) / n
    for i, (name, fx, fy, zoom) in enumerate(shots):
        span = int(sw + slant) + 2
        path = f"{SHOTS}/{name}.jpg"
        if not os.path.exists(path):
            continue  # an empty slice: the shot is still to come
        pic = Image.open(path).convert("RGB")
        ch = pic.size[1] * zoom
        cw = ch * span / h
        if cw > pic.size[0]:
            cw, ch = pic.size[0], pic.size[0] * h / span
        x0 = min(max(pic.size[0] * fx - cw / 2, 0), pic.size[0] - cw)
        y0 = min(max(pic.size[1] * fy - ch / 2, 0), pic.size[1] - ch)
        pic = pic.crop((round(x0), round(y0), round(x0 + cw), round(y0 + ch))).resize((span, h), Image.LANCZOS)
        mask = Image.new("L", (span, h), 0)
        right = span if i < n - 1 else span + slant
        ImageDraw.Draw(mask).polygon([(slant, 0), (right, 0), (right - slant, h), (0, h)], fill=255)
        im.paste(pic, (int(left + i * sw - slant / 2), 0), mask)
    d = ImageDraw.Draw(im)
    for i in range(n):
        x = left + i * sw
        d.line([(x + slant / 2, 0), (x - slant / 2, h)], fill=GROUND, width=3 * SS)

def section(b, title, name):
    """A chapter banner: the logo and the title on the left, one shot on the right that fades into the ground."""
    W, H = 1600, 180
    w, h = W * SS, H * SS
    im = Image.new("RGB", (w, h), GROUND)
    px, pw, fade = 760 * SS, 840 * SS, 420 * SS  # where the shot starts, its width, the fade's length
    shot, fx, fy = b["shot"]
    path = f"{SHOTS}/{shot}.jpg"
    if os.path.exists(path):
        pic = Image.open(path).convert("RGB")
        cw = pic.size[0] * 0.62
        ch = cw * h / pw
        x0 = min(max(pic.size[0] * fx - cw * 0.38, 0), pic.size[0] - cw)  # the face right of the fade
        y0 = min(max(pic.size[1] * fy - ch / 2, 0), pic.size[1] - ch)
        pic = pic.crop((round(x0), round(y0), round(x0 + cw), round(y0 + ch))).resize((pw, h), Image.LANCZOS)
        mask = Image.new("L", (pw, 1))
        mask.putdata([round(255 * min(1.0, x / fade) ** 1.6) for x in range(pw)])
        im.paste(pic, (px, 0), mask.resize((pw, h)))
    d = ImageDraw.Draw(im)
    pad = 48 * SS
    logo = Image.open("docs/images/banner_src/logo.png").convert("RGBA")
    logo = logo.crop(logo.getbbox())
    lh = 124 * SS
    logo = logo.resize((round(logo.size[0] * lh / logo.size[1]), lh), Image.LANCZOS)
    im.paste(logo, (pad, (h - lh) // 2), logo)
    tx = pad + logo.size[0] + 40 * SS
    f = font("SemiBold", 46)
    box = d.textbbox((0, 0), title, font=f)
    y = (h - (box[3] - box[1])) // 2 - box[1] - 8 * SS
    d.text((tx, y), title, font=f, fill=TEXT)
    d.rectangle([tx, y + box[3] + 16 * SS, tx + 56 * SS, y + box[3] + 19 * SS], fill=ACCENT)
    os.makedirs(OUT, exist_ok=True)
    im.resize((W, H), Image.LANCZOS).save(f"{OUT}/{name}.jpg", quality=90, optimize=True)
    print(f"{OUT}/{name}.jpg")

def make(b):
    if b.get("kind") == "section":
        section(b, b["title"], f"section-{b['file']}")
        if b.get("title_de"):
            section(b, b["title_de"], f"section-{b['file']}.de")
        return
    main = b.get("kind") == "main"
    W, H = (1600, 560) if main else (1600, 360)
    w, h = W * SS, H * SS
    im = Image.new("RGB", (w, h), GROUND)
    left = (600 if main else 620) * SS
    slices(im, b["shots"], left, (90 if main else 58) * SS)
    d = ImageDraw.Draw(im)
    pad = 64 * SS
    if main:
        logo = Image.open("docs/images/banner_src/logo.png").convert("RGBA")
        logo = logo.crop(logo.getbbox())
        lh = 300 * SS
        logo = logo.resize((round(logo.size[0] * lh / logo.size[1]), lh), Image.LANCZOS)
        im.paste(logo, (pad, 48 * SS), logo)
        y = 48 * SS + lh + 36 * SS
        d.text((pad, y), b["title"], font=font("SemiBold", 34), fill=TEXT)
        y += 50 * SS
        f2 = font("Regular", 19)
        # the line wraps before the slices
        words, line = b["text"].split(), ""
        for word in words:
            if d.textlength(line + " " + word, font=f2) > left - pad - 110 * SS and line:
                d.text((pad, y), line, font=f2, fill=TEXT2)
                y += 28 * SS
                line = word
            else:
                line = (line + " " + word).strip()
        d.text((pad, y), line, font=f2, fill=TEXT2)
    else:
        y = 96 * SS
        d.text((pad, y), "ExtendedShops", font=font("Medium", 17), fill=MUTED)
        y += 34 * SS
        d.text((pad, y), b["title"], font=font("SemiBold", 54), fill=TEXT)
        y += 78 * SS
        d.rectangle([pad, y, pad + 56 * SS, y + 3 * SS], fill=ACCENT)
        y += 24 * SS
        f2 = font("Regular", 20)
        words, line = b["text"].split(), ""
        for word in words:
            if d.textlength(line + " " + word, font=f2) > left - pad - 70 * SS and line:
                d.text((pad, y), line, font=f2, fill=TEXT2)
                y += 30 * SS
                line = word
            else:
                line = (line + " " + word).strip()
        d.text((pad, y), line, font=f2, fill=TEXT2)
    os.makedirs(OUT, exist_ok=True)
    im.resize((W, H), Image.LANCZOS).save(f"{OUT}/{b['file']}.jpg", quality=90, optimize=True)
    print(f"{OUT}/{b['file']}.jpg")

for b in json.load(open("tools/readme_banners.json"))["banners"]:
    make(b)
