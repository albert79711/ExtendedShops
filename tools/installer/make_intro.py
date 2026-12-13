#!/usr/bin/env python3
"""Turn a short video into the installer's intro clip: intro/intro.bin (needs ffmpeg).

    python3 make_intro.py <video> [--start S] [--length S] [--fps 30]

intro.bin = b"ESIV", u32 frame count, u32 fps, then per frame u32 size + JPEG bytes (1200x700, cover crop).
The installer plays it after the logo and keeps the last frame, blurred and dark, behind the window.
"""
import argparse, os, struct, subprocess, sys, tempfile

ap = argparse.ArgumentParser()
ap.add_argument("video")
ap.add_argument("--start", type=float, default=0)
ap.add_argument("--length", type=float, default=5)
ap.add_argument("--fps", type=int, default=30)
ap.add_argument("--quality", type=int, default=5, help="ffmpeg -q:v, 2 (best) .. 31")
a = ap.parse_args()
here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, "intro", "intro.bin")
os.makedirs(os.path.dirname(out), exist_ok=True)
with tempfile.TemporaryDirectory() as tmp:
    vf = f"fps={a.fps},scale=1200:700:force_original_aspect_ratio=increase:flags=lanczos,crop=1200:700"
    subprocess.run(["ffmpeg", "-v", "error", "-ss", str(a.start), "-t", str(a.length), "-i", a.video, "-vf", vf,
                    "-q:v", str(a.quality), os.path.join(tmp, "f%04d.jpg")], check=True)
    frames = sorted(f for f in os.listdir(tmp) if f.endswith(".jpg"))
    if not frames:
        sys.exit("no frames")
    with open(out, "wb") as f:
        f.write(b"ESIV" + struct.pack("<II", len(frames), a.fps))
        for name in frames:
            data = open(os.path.join(tmp, name), "rb").read()
            f.write(struct.pack("<I", len(data)) + data)
print(f"{out}: {len(frames)} frames at {a.fps} fps, {os.path.getsize(out) // 1024} KB")
