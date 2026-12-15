#!/usr/bin/env python3
"""Finds the mod's NPC styles whose kit data is identical to another style's, byte for byte except the kit's name.

Source: packs/base/data/character_kits_streamed.zmt (PSIN, see gen_hair_duplicates.py for the kit record). Unlike
gen_hair_duplicates.py (same 3D model) and gen_style_check.py (same four asset hashes of one part), this compares
everything the record holds, the way its schema (LSCH) lays it out: every part with all its fields and maps, the
kit's properties with their values, tint and flags, and the base kit it takes its parts from (compared the same
way). Arrays (schema type 92) are count at the member, reference 8 bytes later; maps (type 113) are reference 8
bytes after the member, a 16-bit count 16 bytes after it.

Identical data is not yet proof of an identical look: the game picks some looks by the kit's name (tattoos and
make-up name no texture), and the NPC piercings come in sets of 13 to 15 kits with the same data. So the table only
feeds the ini switch compare_identical, which puts each group side by side in the shops for a look in game. As a
control, no two of the game's own shop items have the same data.

Some copies are proven, and those leave the mod (src/generated/proven_copies.hpp, Nico 2026-12-15: "copies you
are 100% sure of go out"): where the look is in the data, the same data is the same look.
- Hair and beard colours with identical data: the colour is the preset the data names (COLOUR_PROPERTY; two game
  colours of the same name differ in it), and Nico saw every group he checked in game as the same colour.
- Hairstyles whose look is identical: the same parts after the base kits are applied (model, textures, every part
  field), the same tint and the same values of the look properties (LOOK_PROPERTIES: colour, highlight, design).
  They may differ in TAG_PROPERTIES only, the lists the game picks NPC outfits by: of the game's own hairstyles
  with the same parts, every two differ in a look property, none in tags alone (checked below).
The style kept is the game's own when one is in the group (it stays in its shop), else the first NPC style by key
(the lowest number). Make-up, tattoos, nails and piercings stay: their look is picked outside the data (the
piercing sets of 13 to 15 identical kits), so only a look in game can tell (the copy check).

usage: gen_identical_styles.py <character_kits_streamed.zmt> <repo folder>
Writes src/generated/identical_styles.hpp, src/generated/proven_copies.hpp, docs/styles/identical_styles.md and
docs/styles/proven_copies.md.
"""
import csv
import hashlib
import os
import re
import struct
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from psin_reader import Doc  # noqa: E402

KIT_RECORD = 0xF795E8BA
LOOK_PROPERTY = 0x74BDA5D4  # names a tattoo's texture
COLOUR_PROPERTY = 0xB28C2B3F  # hair and beard colours: (slot type, colour preset); the preset is all a beard colour group differs in
HAIR_CATEGORY = 0x864B03AE
# Hairstyle properties that change the look: dye colour, second colour (highlights, ombre), shaved design. Every two
# game hairstyles with the same parts differ in one of them (Rose High Twin Buns, Ear Web Buzz Cut ...).
LOOK_PROPERTIES = (0x3938F375, 0x38A6A44C, 0x81E331B5)
# Properties that only tag a hairstyle for the NPC outfit picker (3A57A0FC is a key of outfittagcatalogue.zmt;
# A752F342 has one value in every kit that has it). Two hairstyles that differ only in these look the same.
TAG_PROPERTIES = (0x3A57A0FC, 0xA752F342)
PROVEN_KINDS = ("Hair colours", "Beard colours", "Hairstyles")

zmt, repo = sys.argv[1], sys.argv[2]
d = open(zmt, "rb").read()
D = Doc(d)


def u32(o):
    return struct.unpack_from("<I", d, o)[0]


def u64(o):
    return struct.unpack_from("<Q", d, o)[0]


def target(r):
    t, at, _ = D.blocks[(r & 0xFFF) - 1]
    return t, at + (r >> 20)


def size_of(t):
    return D.structs[t][0] if t in D.structs else 4


def containers(t):
    """(reference offset, count offset, count bytes) of every array and map of a struct, inline structs included."""
    out = []
    for m in D.structs.get(t, (0, []))[1]:
        if m["name"] == 0x100:
            continue  # an element description, not a member
        if m["ty"] == 92:
            out.append((m["off"] + 8, m["off"], 4))
        elif m["ty"] == 113:
            out.append((m["off"] + 8, m["off"] + 16, 2))
        elif m["ty"] == 5 and m["extra"] in D.structs:
            out += [(a + m["off"], b + m["off"], c) for a, b, c in containers(m["extra"])]
    return out


layouts = {}


def serialize(o, t, without_name=False):
    """The struct at o with every array and map replaced by its content."""
    if t not in layouts:
        layouts[t] = containers(t)
    refs = {a: (b, c) for a, b, c in layouts[t]}
    blob = bytearray(d[o:o + size_of(t)])
    for a in refs:
        blob[a:a + 8] = bytes(8)
    if without_name:
        blob[0:8] = bytes(8)  # kit name and base kit (the base is compared by its own data)
    out = [bytes(blob)]
    for a, (b, c) in sorted(refs.items()):
        r = u64(o + a)
        if not r:
            out.append(None)
            continue
        bt, p = target(r)
        n = u32(o + b) & (0xFFFF if c == 2 else 0xFFFFFFFF)
        s = size_of(bt)
        if bt in D.structs:
            out.append((bt, tuple(serialize(p + i * s, bt) for i in range(n))))
        else:
            out.append((bt, d[p:p + n * s]))
    return tuple(out)


records = {}
for t, at, n in D.blocks:
    if t == KIT_RECORD:
        for o in range(at, at + n - 0x57, 0x58):
            records.setdefault(u32(o), o)

fingerprints = {}


def fingerprint(k):
    if k not in fingerprints:
        o = records[k]
        base = u32(o + 4)
        b = fingerprint(base) if base in records else ("no base", base)
        fingerprints[k] = hashlib.sha1(repr((serialize(o, KIT_RECORD, True), b)).encode()).hexdigest()
    return fingerprints[k]


def names_look(k):
    """Does the data (of the kit or its base kits) name a model, a texture or a tattoo texture?"""
    for _ in range(6):
        if k not in records:
            break
        o = records[k]
        count, r = u32(o + 8), u64(o + 0x10)
        if count and r:
            _, p = target(r)
            if any(u64(p + i * 184 + 8) or u64(p + i * 184 + 16) for i in range(count)):
                return True
        r = u64(o + 0x30)
        if r:
            _, p = target(r)
            if any(u32(p + i * 24) == LOOK_PROPERTY for i in range(u32(o + 0x38) & 0xFFFF)):
                return True
        k = u32(o + 4)
    return False


def colour_of(k):
    """The colour preset a kit names (second value of COLOUR_PROPERTY), looked for in the kit and its base kits."""
    for _ in range(6):
        if k not in records:
            break
        o = records[k]
        r = u64(o + 0x30)
        if r:
            _, p = target(r)
            for i in range(u32(o + 0x38) & 0xFFFF):
                e = p + i * 24
                if u32(e) == COLOUR_PROPERTY and u32(e + 8) >= 2:
                    _, v = target(u64(e + 16))
                    return u32(v + 4)
        k = u32(o + 4)
    return None


src = os.path.join(repo, "src/generated")
listing = open(os.path.join(src, "virtual_styles.hpp")).read().split("kVirtualStyleKits[] = {", 1)[1].split("};", 1)[0]
npc = {int(k, 16): (g, int(p)) for k, g, p in re.findall(r"\{0x([0-9A-F]{8})u, StyleGroup::(\w+), (\d+)\}", listing)}
for k in re.findall(r"0x([0-9A-F]{8})u", open(os.path.join(src, "virtual_hair.hpp")).read().split("{", 1)[1]):
    npc[int(k, 16)] = ("Hair", 0)
shop = {}
for r in csv.DictReader(open(os.path.join(repo, "docs/styles/shop_items.csv"))):
    shop.setdefault(int(r["item"], 16), re.sub(r"~[a-z_]+~", "", r["name"]).strip())
npc = {k: v for k, v in npc.items() if k not in shop}  # reset tiles and the like

KINDS = {("Hair", 0): "Hairstyles", ("Hair", 1): "Hair colours", "Makeup": "Make-up", "Nails": "Nails",
         "Piercings": "Piercings", "Tattoos": "Tattoos", "Grills": "Grillz", "Brows": "Brows"}


def kind(k):
    g, p = npc[k]
    if g == "FacialHair":
        return "Beards" if p in (3, 5) else "Beard colours"
    if g == "Tattoos" and p == 20:
        return "Gang face tattoos"
    return KINDS.get((g, p)) or KINDS.get(g, g)


shop_fingerprints = Counter(fingerprint(k) for k in shop if k in records)
assert max(shop_fingerprints.values()) == 1, "two game items with the same data: the compare is not sharp enough"

by_data = defaultdict(list)
for k in list(npc) + list(shop):
    if k in records:
        by_data[fingerprint(k)].append(k)
groups = []
for members in by_data.values():
    styles = sorted(k for k in members if k in npc)
    game = [k for k in members if k in shop]
    if len(styles) + len(game) > 1 and styles:
        groups.append((kind(styles[0]), styles[0], styles, game[0] if game else None))
groups.sort()

sold_colours = {colour_of(k) for k in shop} - {None}
unsold = [gi for gi, (kd, _, styles, game) in enumerate(groups, 1)
          if kd == "Beard colours" and not game and colour_of(styles[0]) not in sold_colours]

with open(os.path.join(src, "identical_styles.hpp"), "w") as f:
    f.write("// GENERATED by tools/gen_identical_styles.py from character_kits_streamed.zmt (1.0.2.1) - do not edit.\n")
    f.write("// NPC styles whose kit data is identical to another style's (all but the kit name), for ini\n")
    f.write("// compare_identical. Identical data does not prove an identical look: a look in game decides.\n")
    f.write("#pragma once\n\n#include <cstdint>\n\nnamespace extshops {\n\n")
    f.write("struct IdenticalStyle {\n    uint32_t kit;\n    uint16_t group; // 1..: the same data\n"
            "    uint32_t game_item;    // the game's style with the same data, or 0\n"
            "    const char* game_name; // its name, or nullptr\n};\n\n")
    f.write("// In group order, so a list built from it puts every group together.\n")
    f.write("inline constexpr IdenticalStyle kIdenticalStyles[] = {\n")
    for gi, (_, _, styles, game) in enumerate(groups, 1):
        name = '"%s"' % shop[game].replace("\\", "\\\\").replace('"', '\\"') if game else "nullptr"
        for k in styles:
            f.write("    {0x%08Xu, %d, 0x%08Xu, %s},\n" % (k, gi, game or 0, name))
    f.write("};\n\n")
    f.write("// Beard colour groups whose colour preset no item the game sells uses (Nico 2026-12-15: whole groups\n")
    f.write("// look the same). The copy check shows them as one list to compare across groups.\n")
    f.write("inline constexpr uint16_t kUnsoldColourBeardGroups[] = {\n")
    for i in range(0, len(unsold), 16):
        f.write("    " + " ".join("%d," % g for g in unsold[i:i + 16]) + "\n")
    f.write("};\n\n} // namespace extshops\n")

compared = Counter(kind(k) for k in npc if k in records)
total = Counter(kind(k) for k in npc)
copies, with_game = Counter(), Counter()
for kd, _, styles, game in groups:
    copies[kd] += len(styles) if game else len(styles) - 1
    with_game[kd] += len(styles) if game else 0
with open(os.path.join(repo, "docs/styles/identical_styles.md"), "w") as f:
    f.write("# NPC styles with identical kit data\n\n")
    f.write("Generated by `tools/gen_identical_styles.py` from `character_kits_streamed.zmt`: every field of the kit "
            "record, its parts, properties with their values and its base kit, all but the kit's name. No two of the "
            "game's own items are the same in this sense.\n\n")
    f.write("Identical data is **not** proof of an identical look: the game picks some looks by the kit's name. With "
            "`compare_identical=1` in the ini the NPC tabs put each group together and the tiles carry the group "
            "(`NPC Nails 104 · D12 = Cherry Red Gel`), so a look in game decides what is a real copy.\n\n")
    f.write("| Kind | NPC styles | compared | in a group | extra copies | of them copy a game style | look named in data |\n")
    f.write("|---|---:|---:|---:|---:|---:|---|\n")
    in_group = Counter(kd for kd, _, styles, _ in groups for _ in styles)
    for kd in sorted(total, key=lambda x: -total[x]):
        look = {names_look(s[0]) for k2, _, s, _ in groups if k2 == kd}
        f.write("| %s | %d | %d | %d | %d | %d | %s |\n" % (
            kd, total[kd], compared[kd], in_group[kd], copies[kd], with_game[kd],
            "/".join(sorted("yes" if x else "no" for x in look)) or ""))
    f.write("\nBeard colour groups differ from each other only in the colour preset they name. %d of them name a "
            "preset no item the game sells uses: the copy check shows those as one list (U1) to compare across "
            "groups.\n" % len(unsold))
    f.write("\n| Group | Kind | Kit | Same data as the game's |\n|---|---|---|---|\n")
    for gi, (kd, _, styles, game) in enumerate(groups, 1):
        for k in styles:
            f.write("| D%d | %s | %08X | %s |\n" % (gi, kd, k, shop[game] if game else ""))
print("beard colour groups with an unsold colour", len(unsold))
print("groups", len(groups), "styles", sum(in_group.values()), "extra copies", sum(copies.values()))


# ---- proven copies -------------------------------------------------------------------------------------------------


def chain(k):
    """The kit and its base kits, the kit first."""
    out = []
    while k in records and k not in out and len(out) < 6:
        out.append(k)
        k = u32(records[k] + 4)
    return out


def own_parts(k):
    o = records[k]
    count, r = u32(o + 8), u64(o + 0x10)
    if not (count and r):
        return {}
    _, p = target(r)
    return {u32(p + i * 184): bytearray(d[p + i * 184:p + i * 184 + 184]) for i in range(count)}


def worn_parts(k):
    """The parts as worn: the base kit's, overridden by the kit's own (an asset hash of 0 keeps the base's)."""
    out = {}
    for kk in reversed(chain(k)):
        for slot, b in own_parts(kk).items():
            if slot in out:
                for f in range(8, 40, 8):
                    if b[f:f + 8] == bytes(8):
                        b[f:f + 8] = out[slot][f:f + 8]
            out[slot] = b
    return tuple(sorted((slot, bytes(b)) for slot, b in out.items()))


def worn_properties(k):
    """key -> serialized property (values included), the kit's own over its base kits'."""
    out = {}
    for kk in reversed(chain(k)):
        o = records[kk]
        r = u64(o + 0x30)
        if not r:
            continue
        t, p = target(r)
        for i in range(u32(o + 0x38) & 0xFFFF):
            e = p + i * size_of(t)
            out[u32(e)] = serialize(e, t)
    return out


def first_set(k, at):
    for kk in chain(k):
        if u32(records[kk] + at):
            return u32(records[kk] + at)
    return 0


def hair_look(k):
    props = worn_properties(k)
    o = records[k]
    return (worn_parts(k), d[o + 0x20:o + 0x28], first_set(k, 0x1C), tuple(props.get(p) for p in LOOK_PROPERTIES))


def hair_tags_only(members):
    """Do the hairstyles differ in tag properties only (their look already being equal)?"""
    props = [worn_properties(k) for k in members]
    keys = set().union(*props)
    return all(len({repr(p.get(x)) for p in props}) == 1 for x in keys if x not in TAG_PROPERTIES)


shop_hair = [k for k in shop if k in records and first_set(k, 0x18) == HAIR_CATEGORY]
npc_hair = [k for k in npc if kind(k) == "Hairstyles" and k in records]
by_look = defaultdict(list)
for k in shop_hair:
    by_look[hair_look(k)].append(k)
assert all(len(v) == 1 or not hair_tags_only(v) for v in by_look.values()), \
    "two game hairstyles differ in tags alone: the hair compare is not sharp enough"
for k in npc_hair:
    by_look[hair_look(k)].append(k)

copy_of = {}  # copy -> the style kept
reason = {}


def keep_one(members, why):
    game = sorted(k for k in members if k in shop)
    keeper = game[0] if game else min(members)
    keeper = copy_of.get(keeper, keeper)
    for k in members:
        if k != keeper and k in npc and k not in copy_of:
            copy_of[k] = keeper
            reason[k] = why


for kd, _, styles, game in groups:
    if kd in PROVEN_KINDS:
        keep_one(styles + ([game] if game else []), "same data")
for members in by_look.values():
    if len(members) > 1 and any(k in npc for k in members) and hair_tags_only(members):
        keep_one(members, "same look, tags differ")

with open(os.path.join(src, "proven_copies.hpp"), "w") as f:
    f.write("// GENERATED by tools/gen_identical_styles.py from character_kits_streamed.zmt (1.0.2.1) - do not edit.\n")
    f.write("// NPC styles proven to look exactly like another style (see the script): the mod leaves them out\n")
    f.write("// everywhere and treats one bought or kept as the style it copies (shop/style_copies.hpp).\n")
    f.write("#pragma once\n\n#include <cstdint>\n\nnamespace extshops {\n\n")
    f.write("struct ProvenCopy {\n    uint32_t kit;\n    uint32_t original; // the style kept: the game's own or "
            "the first NPC style of the group\n};\n\n")
    f.write("// Sorted by kit.\ninline constexpr ProvenCopy kProvenCopies[] = {\n")
    for k in sorted(copy_of):
        f.write("    {0x%08Xu, 0x%08Xu},\n" % (k, copy_of[k]))
    f.write("};\n\n} // namespace extshops\n")

proven = Counter(kind(k) for k in copy_of)
with open(os.path.join(repo, "docs/styles/proven_copies.md"), "w") as f:
    f.write("# NPC styles left out as proven copies\n\n")
    f.write("Generated by `tools/gen_identical_styles.py` from `character_kits_streamed.zmt` (the rules are in the "
            "script's header). The mod does not offer these styles; one bought or kept before counts as the style "
            "it copies. Copies that only a look in game can tell are marked by players with the copy check and "
            "are hidden the same way.\n\n")
    f.write("| Kind | NPC styles | left out |\n|---|---:|---:|\n")
    for kd in sorted(proven, key=lambda x: -proven[x]):
        f.write("| %s | %d | %d |\n" % (kd, total[kd], proven[kd]))
    f.write("\n| Kit | Kind | Copy of | Game style | Proof |\n|---|---|---|---|---|\n")
    for k in sorted(copy_of):
        o = copy_of[k]
        f.write("| %08X | %s | %08X | %s | %s |\n" % (k, kind(k), o, shop.get(o, ""), reason[k]))
print("proven copies", dict(proven))


# ---- beard and moustache colours by the game's colour of the same preset -------------------------------------------
# The kinds of Fix categories for facial hair colours (shop/category_fixes.cpp kFacialColourNames).
FACIAL_COLOURS = ("Not sorted", "Black", "Brown", "Blonde", "Red", "Grey & White", "Green", "Blue", "Other")
# Words of the game's colour names, first match wins: two colours in one name are "Other" (as the kind says).
COLOUR_WORDS = (
    (("&", "ombr", "-"), "Other"),
    (("green",), "Green"),
    (("blue", "denim"), "Blue"),
    (("pink", "lilac", "magenta", "rose", "purple", "violet"), "Other"),
    (("red", "copper", "orange", "strawberry", "ginger", "auburn"), "Red"),
    (("platinum", "silver", "grey", "gray", "white"), "Grey & White"),
    (("blonde",), "Blonde"),
    (("brown", "chestnut", "mousy", "ash"), "Brown"),
    (("black",), "Black"),
)


def family_of_name(name):
    low = name.lower()
    for words, family in COLOUR_WORDS:
        if any(w in low for w in words):
            return family
    return None


names_of_colour = defaultdict(set)
for k in shop:
    if k in records and colour_of(k):
        names_of_colour[colour_of(k)].add(shop[k])
facial = {}
for k in npc:
    if kind(k) != "Beard colours" or k in copy_of or k not in records:
        continue
    found = {family_of_name(n) for n in names_of_colour.get(colour_of(k), ())} - {None}
    if len(found) == 1:  # game colours of that preset that disagree leave it unsorted
        facial[k] = (FACIAL_COLOURS.index(found.pop()), sorted(names_of_colour[colour_of(k)])[0])

with open(os.path.join(src, "facial_colour_families.hpp"), "w") as f:
    f.write("// GENERATED by tools/gen_identical_styles.py from character_kits_streamed.zmt (1.0.2.1) - do not edit.\n")
    f.write("// NPC beard and moustache colours that name the colour preset of a colour the game sells: filed by\n")
    f.write("// that colour's name (shop/category_fixes.cpp, MoustacheColour / BeardColour; a fix by hand wins).\n")
    f.write("#pragma once\n\n#include <cstdint>\n\nnamespace extshops {\n\n")
    f.write("struct FacialColourFamily {\n    uint32_t kit;\n    uint8_t family; // 1 black ... 8 other, as "
            "Fix categories counts them\n};\n\n")
    f.write("// Sorted by kit.\ninline constexpr FacialColourFamily kFacialColourFamilies[] = {\n")
    for k in sorted(facial):
        f.write("    {0x%08Xu, %d}, // %s\n" % (k, facial[k][0], facial[k][1]))
    f.write("};\n\n} // namespace extshops\n")
print("beard and moustache colours sorted by a game colour", len(facial), dict(Counter(FACIAL_COLOURS[v[0]] for v in facial.values())))
