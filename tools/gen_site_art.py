#!/usr/bin/env python3
"""Makes the pictures of the mod's page (docs/site) in the look of GTA VI's loading screens: a painted, sunset-toned
background with the person of the same screenshot standing in front of it in full colour.

For every scene in SCENES, from one screenshot in docs/images/shots:
  docs/images/site/<name>-bg.webp      the screenshot without its person (filled in), flattened into few colours,
                                       mapped onto the scene's sunset colours, with soft ink lines
  docs/images/site/<name>-figure.webp  the person, cut out, in its own colours
  docs/images/site/figures.json        where each person stood (left edge and width, 0..1 of the background's width):
                                       the page stands the cut-out exactly there, over the filled-in place
Needs: pip install rembg onnxruntime scipy opencv-python-headless (the cut-out model is fetched on first use).
  python3 tools/gen_site_art.py [name ...]"""
import json
import os
import sys

import cv2
import numpy as np
from PIL import Image, ImageEnhance, ImageFilter, ImageOps
from rembg import new_session, remove
from scipy import ndimage

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHOTS = os.path.join(ROOT, "docs", "images", "shots")
OUT = os.path.join(ROOT, "docs", "images", "site")

# Colour stops from dark to light, like the loading screens: violet shadows, pink and peach light, pale sky.
SUNSET = [(0.0, (82, 58, 138)), (0.3, (152, 112, 196)), (0.55, (226, 146, 188)), (0.78, (247, 182, 146)),
          (1.0, (252, 232, 178))]
LIME = [(0.0, (92, 80, 150)), (0.3, (170, 140, 205)), (0.55, (222, 170, 200)), (0.78, (214, 220, 160)),
        (1.0, (246, 240, 186))]
DUSK = [(0.0, (60, 46, 110)), (0.3, (120, 84, 170)), (0.55, (204, 110, 170)), (0.78, (244, 150, 120)),
        (1.0, (254, 214, 160))]

# name: (screenshot, colour stops, part of the screenshot kept (x0, y0, x1, y1), 0..1: no HUD, no logo corner)
SCENES = {
    "hero": ("sec-orange-dreads.jpg", SUNSET, (0.0, 0.0, 0.92, 1.0)),
    "features": ("new-jason-orange.jpg", DUSK, (0.0, 0.0, 0.92, 1.0)),
    "screenshots": ("sec-lucia-curls.jpg", LIME, (0.0, 0.0, 0.92, 1.0)),
    "presets": ("sec-lucia-orange.jpg", SUNSET, (0.0, 0.0, 0.92, 1.0)),
    "install": ("feat-jason-braids.jpg", LIME, (0.0, 0.0, 0.92, 1.0)),
    "help": ("sec-lucia-dreads.jpg", DUSK, (0.0, 0.0, 0.92, 1.0)),
}


def person_mask(picture, session):
    """The biggest piece rembg finds: the person in front."""
    alpha = np.array(remove(picture, session=session, only_mask=True, post_process_mask=True))
    labels, count = ndimage.label(alpha > 40)
    if count > 1:
        sizes = ndimage.sum(alpha > 40, labels, range(1, count + 1))
        alpha[labels != 1 + int(np.argmax(sizes))] = 0
    return alpha


def without_person(picture, alpha):
    """Fills the person's place from the surroundings; the cut-out stands over it, so it only has to be plausible."""
    hole = cv2.dilate((alpha > 20).astype(np.uint8) * 255, np.ones((31, 31), np.uint8))
    image = cv2.cvtColor(np.array(picture), cv2.COLOR_RGB2BGR)
    half = cv2.inpaint(cv2.resize(image, None, fx=0.5, fy=0.5), cv2.resize(hole, None, fx=0.5, fy=0.5), 14,
                       cv2.INPAINT_TELEA)
    filled = cv2.resize(half, (image.shape[1], image.shape[0]))
    image[hole > 0] = filled[hole > 0]
    return Image.fromarray(cv2.cvtColor(image, cv2.COLOR_BGR2RGB))


def painted(picture, stops):
    """Flat areas, few colours, mapped onto the colour stops, soft violet ink lines."""
    smooth = picture.filter(ImageFilter.MedianFilter(7)).filter(ImageFilter.ModeFilter(9))
    flat = smooth.quantize(colors=10, method=Image.Quantize.MEDIANCUT).convert("RGB")
    # spread the light evenly first, so a dark shop and a sunny street both end up pastel like the loading screens
    light = np.asarray(ImageOps.equalize(ImageOps.grayscale(flat))).astype(np.float32) / 255
    light = np.clip(light, 0, 1) ** 0.8
    where = [s[0] for s in stops]
    colours = np.array([s[1] for s in stops], np.float32)
    mapped = np.stack([np.interp(light, where, colours[:, c]) for c in range(3)], -1)
    mixed = mapped * 0.84 + np.asarray(flat).astype(np.float32) * 0.16
    out = Image.fromarray(np.clip(mixed, 0, 255).astype(np.uint8))
    edges = ImageOps.grayscale(smooth).filter(ImageFilter.FIND_EDGES).point(lambda v: 255 if v > 30 else 0)
    ink = Image.new("RGB", out.size, tuple(int(v * 1.1) for v in stops[0][1]))
    out = Image.composite(ink, out, edges.filter(ImageFilter.MaxFilter(3)).point(lambda v: int(v * 0.4)))
    return ImageEnhance.Contrast(out).enhance(0.92)


FIGURE_PLACE = 0.64  # like the loading screens: the person stands right of the middle


def person_right_of_centre(picture, alpha):
    """Cuts the right side off so the person stands at FIGURE_PLACE of the width (the band crops the height)."""
    box = Image.fromarray(alpha).getbbox()
    centre = (box[0] + box[2]) / 2
    width = min(picture.size[0], int(centre / FIGURE_PLACE))
    return picture.crop((0, 0, width, picture.size[1])), alpha[:, :width]


def make_scene(name, session):
    shot, stops, keep = SCENES[name]
    picture = Image.open(os.path.join(SHOTS, shot)).convert("RGB")
    w, h = picture.size
    picture = picture.crop((int(keep[0] * w), int(keep[1] * h), int(keep[2] * w), int(keep[3] * h)))
    alpha = person_mask(picture, session)
    picture, alpha = person_right_of_centre(picture, alpha)
    painted(without_person(picture, alpha), stops).save(os.path.join(OUT, f"{name}-bg.webp"), quality=82)
    figure = picture.copy()
    figure.putalpha(Image.fromarray(alpha))
    box = figure.getbbox()
    figure.crop(box).save(os.path.join(OUT, f"{name}-figure.webp"), quality=88)
    print(f"{name}: {shot}, figure {box}")
    width = picture.size[0]
    return {"left": round(box[0] / width, 4), "width": round((box[2] - box[0]) / width, 4)}


def main():
    os.makedirs(OUT, exist_ok=True)
    session = new_session("isnet-general-use")
    places = os.path.join(OUT, "figures.json")
    centres = json.load(open(places)) if os.path.isfile(places) else {}
    for name in sys.argv[1:] or SCENES:
        centres[name] = make_scene(name, session)
    with open(places, "w") as f:
        json.dump({n: centres[n] for n in SCENES if n in centres}, f, indent=2)
        f.write("\n")


if __name__ == "__main__":
    main()
