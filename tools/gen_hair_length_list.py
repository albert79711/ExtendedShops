#!/usr/bin/env python3
"""docs/styles/hair_length_list.csv: every hairstyle the mod offers with its random-look hair length.
Kit -> model: docs/styles/style_rigs.csv, then docs/styles/hair_kit_models.txt (written by the mod in game);
length: src/generated/hair_types.hpp (tools/gen_hair_types.py). usage: gen_hair_length_list.py <repo folder>   (needs mmh3)"""
import csv, os, re, sys, collections
import mmh3
repo = sys.argv[1]
j = lambda *p: os.path.join(repo, *p)
a, b = open(j("src/generated/hair_types.hpp")).read().split("kHairKitTypes")
M = {int(h, 16): int(v) for h, v in re.findall(r"\{0x([0-9A-F]{16})ull, (\d+)\}", a)}
names = {}
for l in open(j("docs/styles/hair_lengths.txt")):
    p = l.split()
    if not l.startswith("#") and len(p) > 2:
        names[int(p[0], 16)] = p[1]
km = collections.defaultdict(list)
for r in csv.DictReader(open(j("docs/styles/style_rigs.csv"))):
    if r["kind"] == "Hairstyles" and r["model name"]:
        h = mmh3.hash64(r["model name"].lower(), 0, signed=False)[0]
        km[int(r["kit"], 16)].append(h)
        names[h] = r["model name"].lower()
for l in open(j("docs/styles/hair_kit_models.txt")):
    p = l.split()
    if len(p) == 2:
        km[int(p[0], 16)].append(int(p[1], 16))
shop = {}
for r in csv.DictReader(open(j("docs/styles/shop_items.csv"))):
    if r["kind"] == "hairstyles":
        shop.setdefault(int(r["item"], 16), re.sub(r"~[a-z_]+~", "", r["name"]).strip())
npc = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{8})u", open(j("src/generated/virtual_hair.hpp")).read().split("{", 1)[1])]
L = {1: "short", 2: "medium", 3: "long"}
rows, c = [], collections.Counter()
for k in npc + [k for k in shop if k not in npc]:
    label = shop[k] if k in shop else "NPC Hairstyle %d" % (npc.index(k) + 1)
    t = next((M[m] for m in km.get(k, []) if m in M), 0)
    model = next((names[m] for m in km.get(k, []) if m in names), "")
    length = L.get(t & 3, "hair accessory (no hair of its own)" if k in shop else "not loaded by the game yet")
    c[length] += 1
    rows.append(("%08X" % k, label, length, "yes" if t & 4 else "", model))
with open(j("docs/styles/hair_length_list.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["kit", "name in the shop", "hair length (random look)", "dreads", "hair model"])
    w.writerows(rows)
print(dict(c))
