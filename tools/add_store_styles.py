#!/usr/bin/env python3
"""Adds style kits that the game keeps in its kit store by itself (no shop item, in no character kit file) to the
mod's tables.

These kits were found by comparing kit store dumps of several sessions with the shop items and the character kit
files; the kit probe (self-test 13) put samples of each group on the player. Only kits that were in the store in
every given dump are taken, minus the ones the probe saw fail. No NPC model has to be loaded for them.

usage: add_store_styles.py <src folder> <character_kits.txt> <failed kits, comma separated> <kits dump>...
Writes docs/styles/store_styles.txt (kit, category, group, page) and merges the kits into src/generated/virtual_hair.hpp,
src/generated/virtual_styles.hpp and src/generated/npc_kit_categories.hpp (all stay sorted by kit).
"""
from collections import Counter, defaultdict
import os
import re
import sys

CATEGORIES = ["864B03AE", "83BC550A", "435C1AA9", "9B1A6338", "1B2AE76C", "B7F3ECA1", "B1B19590"]
HAIR = "864B03AE"
# The 4 beard ids of the barber's beard list in character_kits_streamed.zmt that no shop sells (31F5D82C 9A47AA0A
# A8EF5701 DE1AC157) were taken out in 0.32.211: no kit record and no model in any game file, so nothing can load them.
EXTRA_BEARDS = []

src, scan, failed = sys.argv[1], sys.argv[2], set(x.strip().upper() for x in sys.argv[3].split(",") if x.strip())
failed.add("5EA5E8E8")  # 0.32.313: the green iguana's back crest in the hair category, not a hairstyle
dumps = []
for path in sys.argv[4:]:
    d = {}
    for line in open(path):
        p = line.split()
        if line.startswith("#") or len(p) < 6:
            continue
        d[p[1]] = (p[2], p[3])
    dumps.append(d)
in_files = set()
for line in open(scan, errors="replace"):
    p = line.split()
    if p and p[0] != "@":
        in_files.add(p[0].upper())

styles_path, hair_path, cat_path = (os.path.join(src, n) for n in ("virtual_styles.hpp", "virtual_hair.hpp", "npc_kit_categories.hpp"))
styles_text, hair_text, cat_text = (open(p).read() for p in (styles_path, hair_path, cat_path))
# Only the NPC style list: the real items in kExtraTemplateItems below it are shop items, not NPC styles (0.29.7
# took them in by mistake, so Pale Brown Gel, Smoke & Gloss, Wasted ... were treated as NPC styles).
styles_list = styles_text.split("kVirtualStyleKits[] = {", 1)[1].split("};", 1)[0]
styles = {k: (g, int(pg)) for k, g, pg in re.findall(r"\{0x([0-9A-F]{8})u, StyleGroup::(\w+), (\d+)\}", styles_list)}
hair = set(re.findall(r"0x([0-9A-F]{8})u", hair_text.split("{", 1)[1]))
cats = dict(re.findall(r"\{0x([0-9A-F]{8})u, 0x([0-9A-F]{8})u\}", cat_text))
known = set(styles) | hair | set(cats)

vote = defaultdict(Counter)
for k, gp in styles.items():
    if k in cats:
        vote[cats[k]][gp] += 1

new = []
first = dumps[0]
for kit, (cat, item) in sorted(first.items()):
    if cat not in CATEGORIES or item != "0" or kit in in_files or kit in known or kit in failed:
        continue
    if not all(kit in d and d[kit][0] == cat for d in dumps[1:]):
        continue
    if cat == HAIR:
        new.append((kit, cat, "Hair", 0))  # the hairstyle list (kVirtualHairKits)
    elif vote[cat]:
        g, pg = vote[cat].most_common(1)[0][0]
        new.append((kit, cat, g, pg))
for kit in EXTRA_BEARDS:
    if kit not in known and kit not in failed:
        new.append((kit, None, "FacialHair", 3))

os.makedirs("docs/styles", exist_ok=True)
with open("docs/styles/store_styles.txt", "w") as f:
    f.write("# kit category group page - styles the game keeps in its kit store by itself (tools/add_store_styles.py)\n")
    for kit, cat, g, pg in new:
        f.write(f"{kit} {cat or '-'} {g} {pg}\n")

for kit, cat, g, pg in new:
    if cat == HAIR:
        hair.add(kit)
    else:
        styles[kit] = (g, pg)
    if cat:
        cats[kit] = cat

def body(lines):
    return "\n".join(lines)

head, rest = styles_text.split("inline constexpr AppearanceItem kVirtualStyleKits[] = {\n", 1)
tail = rest[rest.index("};"):]
lines = [f"    {{0x{k}u, StyleGroup::{g}, {pg}}}," for k, (g, pg) in sorted(styles.items())]
open(styles_path, "w").write(head + "inline constexpr AppearanceItem kVirtualStyleKits[] = {\n" + body(lines) + "\n" + tail)

head, rest = hair_text.split("inline constexpr uint32_t kVirtualHairKits[] = {\n", 1)
tail = rest[rest.index("};"):]
ks = sorted(hair)
lines = ["    " + " ".join(f"0x{k}u," for k in ks[i:i + 8]) for i in range(0, len(ks), 8)]
open(hair_path, "w").write(head + "inline constexpr uint32_t kVirtualHairKits[] = {\n" + body(lines) + "\n" + tail)

m = re.search(r"(inline constexpr NpcKitCategory kNpcKitCategories\[\] = \{\n)(.*?)(\n\};)", cat_text, re.S)
lines = [f"    {{0x{k}u, 0x{c}u}}," for k, c in sorted(cats.items())]
open(cat_path, "w").write(cat_text[:m.start(2)] + body(lines) + cat_text[m.end(2):])

print(f"{len(new)} store styles added:", dict(Counter((g, pg) for _, _, g, pg in new)))
