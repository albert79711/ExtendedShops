#!/usr/bin/env python3
"""Makes the page's logos as SVG paths (no font needed to show them), in the plain style of the game's sports brands:
capitals, slanted, nothing else.
  docs/images/site/logo-word.svg   EXTENDEDSHOPS in one line (the page's top bar)
  docs/images/site/logo-stack.svg  EXTENDED / SHOPS on two lines with a pink dot (the first view, banners)
  docs/images/site/logo-mark.svg   ES in a slanted frame with the name beside it (the footer)
  docs/images/site/icon.svg        ES in its frame alone (the browser tab)
Font: Inter Display (SIL Open Font License), from the system or the folder given:
  python3 tools/gen_site_logos.py [font_folder]   (Debian/Ubuntu: apt install fonts-inter)"""
import os
import sys

from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "images", "site")
FONTS = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/opentype/inter"
SLANT = 0.21  # tan(12 degrees), the slant of every logo
WHITE, PINK = "#ffffff", "#db2777"


class Word:
    """One line of text as SVG path data, at a size, from a baseline."""

    def __init__(self, font_file, text, size, tracking=0.0):
        font = TTFont(os.path.join(FONTS, font_file))
        glyphs, cmap = font.getGlyphSet(), font.getBestCmap()
        scale = size / font["head"].unitsPerEm
        self.pen = SVGPathPen(glyphs)
        bounds = BoundsPen(glyphs)
        x = 0.0
        for char in text:
            name = cmap[ord(char)]
            # y flipped (SVG grows downwards) and slanted: x' = x + SLANT * height
            matrix = (scale, 0, SLANT * scale, -scale, x, 0)
            glyphs[name].draw(TransformPen(self.pen, matrix))
            glyphs[name].draw(TransformPen(bounds, matrix))
            x += glyphs[name].width * scale + tracking * size
        self.width = x - tracking * size
        self.bounds = bounds.bounds  # (x0, y0, x1, y1), y0 is the top (negative: above the baseline)

    def path(self, dx, dy, fill):
        return f'<path transform="translate({dx:.1f} {dy:.1f})" fill="{fill}" d="{self.pen.getCommands()}"/>'


def svg(name, width, height, parts):
    with open(os.path.join(OUT, name), "w", encoding="utf-8") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width:.0f} {height:.0f}">'
                + "".join(parts) + "</svg>\n")


def frame(x, y, w, h, stroke, colour):
    """A parallelogram outline slanted like the letters."""
    s = SLANT * h
    points = f"{x + s},{y} {x + w + s},{y} {x + w},{y + h} {x},{y + h}"
    return (f'<polygon points="{points}" fill="none" stroke="{colour}" stroke-width="{stroke}" '
            f'stroke-linejoin="miter"/>')


def main():
    os.makedirs(OUT, exist_ok=True)
    pad = 8

    word = Word("InterDisplay-ExtraBold.otf", "EXTENDEDSHOPS", 100)
    x0, y0, x1, y1 = word.bounds
    svg("logo-word.svg", x1 - x0 + 2 * pad, y1 - y0 + 2 * pad, [word.path(pad - x0, pad - y0, WHITE)])

    top = Word("InterDisplay-Black.otf", "EXTENDED", 100)
    low = Word("InterDisplay-Black.otf", "SHOPS", 100)
    line = 86  # tight lines, like a sports print
    shift = SLANT * line  # the second line starts further left, under the slant
    left = min(top.bounds[0] + shift, low.bounds[0])
    dot = 15
    dot_x = low.bounds[2] + 10 + dot
    width = max(top.bounds[2] + shift, dot_x + dot) - left + 2 * pad
    height = line + low.bounds[3] - top.bounds[1] + 2 * pad
    base = pad - top.bounds[1]
    svg("logo-stack.svg", width, height, [
        top.path(pad - left + shift, base, WHITE), low.path(pad - left, base + line, WHITE),
        f'<circle cx="{pad - left + dot_x:.1f}" cy="{base + line - dot:.1f}" r="{dot}" fill="{PINK}"/>'])

    letters = Word("InterDisplay-Black.otf", "ES", 120)
    lx0, ly0, lx1, ly1 = letters.bounds
    stroke, inner = 10, 18
    box_h = ly1 - ly0 + 2 * inner + 2 * stroke
    box_w = lx1 - lx0 + 2 * inner + 2 * stroke + SLANT * 10
    mark = [frame(pad + stroke / 2, pad + stroke / 2, box_w - stroke, box_h - stroke, stroke, WHITE),
            letters.path(pad + stroke + inner - lx0 + SLANT * (inner + stroke) * 0.5, pad + stroke + inner - ly0, WHITE)]
    svg("icon.svg", box_w + SLANT * box_h + 2 * pad, box_h + 2 * pad,
        [f'<rect width="100%" height="100%" rx="18" fill="#1f2029"/>'] + [p.replace(WHITE, PINK) if "polygon" in p
                                                                         else p for p in mark])
    name_top = Word("InterDisplay-Bold.otf", "EXTENDED", 52, tracking=0.14)
    name_low = Word("InterDisplay-Bold.otf", "SHOPS", 52, tracking=0.14)
    gap = 26
    nx = pad + box_w + SLANT * box_h * 0.5 + gap
    mid = pad + box_h / 2
    name_line = 60
    svg("logo-mark.svg", nx + name_top.bounds[2] + SLANT * name_line + pad, box_h + 2 * pad, mark + [
        name_top.path(nx + SLANT * name_line * 0.5, mid - 6, WHITE),
        name_low.path(nx - SLANT * name_line * 0.5, mid - 6 + name_line, WHITE)])
    print("logos written to", OUT)


if __name__ == "__main__":
    main()
