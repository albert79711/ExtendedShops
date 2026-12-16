"""Makes the page's logos as SVG paths (no font needed to show them). The mark is ES drawn on three bars, like the rows
of a shop menu, slanted like the page; the S has the cut corner of the page's panels. Beside it the name in the
page's type, with a pink bar under it (Nico 2026-12-16 picked this out of three concepts):
  docs/images/site/logo-word.svg   the mark and EXTENDED SHOPS in one line (the page's top bar)
  docs/images/site/logo-mark.svg   the mark with the name in two lines and the pink bar (hero, intro, footer)
  docs/images/site/icon.svg        the mark alone on the page's navy (the browser tab)
  docs/images/site/logo-outline.svg the mark as a pink outline (the head of the page's side menu, like the game's "VI")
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


NAVY = "#141a33"


def slanted(points, base):
    """A polygon as path data, slanted around its baseline like the letters."""
    return "M" + " L".join(f"{x + SLANT * (base - y):.2f} {y:.2f}" for x, y in points) + " Z"


def bars_mark(x, y, height):
    """ES on three bars: an E and an S that share the rows of a menu. Parts overlap by a hair so no seam shows."""
    unit = height / 200
    bar, gap, letter, between, hair = 44 * unit, 34 * unit, 92 * unit, 18 * unit, 1.0
    base = y + height
    rows = [y, y + bar + gap, y + 2 * (bar + gap)]

    def box(left, top, width, tall):
        return slanted([(left, top), (left + width, top), (left + width, top + tall), (left, top + tall)], base)

    parts = [box(x, y, bar, height)]  # E: stem and three arms, the middle one shorter
    for row, length in zip(rows, [letter, letter * 0.82, letter]):
        parts.append(box(x + bar - hair, row, length - bar + hair, bar))
    s = x + letter + between  # S: top bar with the panels' cut corner, middle, bottom, two short uprights
    cut = bar * 0.6
    parts.append(slanted([(s, y), (s + letter - cut, y), (s + letter, y + cut), (s + letter, y + bar), (s, y + bar)],
                         base))
    parts += [box(s, rows[1], letter, bar), box(s, rows[2], letter, bar),
              box(s, y + bar - hair, bar, gap + 2 * hair), box(s + letter - bar, y + 2 * bar + gap - hair, bar,
                                                               gap + 2 * hair)]
    width = 2 * letter + between + SLANT * height
    return " ".join(parts), width


def pink_bar(right, top, length, thick):
    """The pink bar under the name, slanted like everything else."""
    shape = slanted([(right - length, top), (right, top), (right, top + thick), (right - length, top + thick)],
                    top + thick)
    return f'<path fill="{PINK}" d="{shape}"/>'


def main():
    os.makedirs(OUT, exist_ok=True)
    pad = 8

    # hero, intro, footer: the mark, the name in two lines, the pink bar right under SHOPS
    mark, mark_w = bars_mark(pad, pad, 200)
    top = Word("InterDisplay-Black.otf", "EXTENDED", 92)
    low = Word("InterDisplay-Black.otf", "SHOPS", 92)
    nx = pad + mark_w + 26
    name_w = max(top.bounds[2], low.bounds[2])
    bar_top = pad + 212
    svg("logo-mark.svg", nx + name_w + 2 * pad, bar_top + 12 + pad, [
        f'<path fill="{WHITE}" d="{mark}"/>', top.path(nx, pad + 92, WHITE), low.path(nx, pad + 200, WHITE),
        pink_bar(nx + low.bounds[2] - SLANT * 12, bar_top, low.bounds[2] - low.bounds[0] - SLANT * 12, 12)])

    # top bar: the mark and the name in one line
    small, small_w = bars_mark(pad, pad, 100)
    line = Word("InterDisplay-Black.otf", "EXTENDED SHOPS", 74)
    lx = pad + small_w + 18
    svg("logo-word.svg", lx + line.bounds[2] + pad, 100 + 2 * pad, [
        f'<path fill="{WHITE}" d="{small}"/>', line.path(lx, pad + 100 - (100 + line.bounds[1]) / 2, WHITE)])

    # browser tab: the mark alone on navy
    tab, tab_w = bars_mark(0, 0, 160)
    side = 256
    shift_x, shift_y = (side - tab_w) / 2, (side - 160) / 2
    svg("icon.svg", side, side, [f'<rect width="{side}" height="{side}" rx="36" fill="{NAVY}"/>',
                                 f'<path transform="translate({shift_x:.1f} {shift_y:.1f})" fill="{WHITE}" d="{tab}"/>'])
    # the side menu's head: the mark drawn as a pink outline, like the "VI" over the game's pause menu. The parts overlap,
    # so each is stroked twice as wide and a mask keeps only the half outside the filled mark: one line around the whole
    line = 7
    outline, outline_w = bars_mark(2 * line, 2 * line, 200)
    width, height = outline_w + 4 * line, 200 + 4 * line
    svg("logo-outline.svg", width, height, [
        f'<mask id="outside"><rect width="{width:.0f}" height="{height:.0f}" fill="#fff"/><path fill="#000" d="{outline}"/></mask>',
        f'<path mask="url(#outside)" fill="none" stroke="{PINK}" stroke-width="{2 * line}" stroke-linejoin="miter" d="{outline}"/>'])
    print("logos written to", OUT)


if __name__ == "__main__":
    main()
