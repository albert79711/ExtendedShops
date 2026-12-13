#!/usr/bin/env python3
"""Cuts a person out of a screenshot for the README banner: docs/images/cutouts/<name>.png (no background).
  python3 tools/cut_readme_figures.py <picture> <name> [x0 y0 x1 y1]
x0..y1 = the part of the picture with the person, 0..1 (default: all of it). Keeps the biggest piece only, so
loose bits of plants or cars go. Needs: pip install rembg onnxruntime scipy (the model is fetched on first use)."""
import sys
import numpy as np
from PIL import Image
from rembg import remove, new_session
from scipy import ndimage

picture, name = sys.argv[1], sys.argv[2]
box = [float(v) for v in sys.argv[3:7]] if len(sys.argv) >= 7 else [0, 0, 1, 1]
im = Image.open(picture).convert("RGB")
w, h = im.size
im = im.crop((int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h)))
a = np.array(remove(im, session=new_session("isnet-general-use"), post_process_mask=True))
lab, n = ndimage.label(a[..., 3] > 40)
if n > 1:
    a[..., 3][lab != 1 + np.argmax(ndimage.sum(a[..., 3] > 40, lab, range(1, n + 1)))] = 0
out = Image.fromarray(a)
out = out.crop(out.getbbox())
if out.size[1] > 1240:
    out = out.resize((round(out.size[0] * 1240 / out.size[1]), 1240), Image.LANCZOS)
out.save(f"docs/images/cutouts/{name}.png", optimize=True)
print(f"docs/images/cutouts/{name}.png", out.size)
