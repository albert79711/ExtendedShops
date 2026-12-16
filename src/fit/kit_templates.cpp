// The game's grill templates as wearable kits (fit/kit_templates.hpp).
#include "fit/kit_templates.hpp"

#include "fit/body_fit.hpp"
#include "game/game_image.hpp"
#include "game/log.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace extshops {

namespace {

// A kit record's properties (character_kits_streamed.zmt, the same in the store): +0x30 a pointer to entries of 24
// bytes sorted by key (key, 0, u32 count, u32 count, pointer to u32 values), +0x38 two u16 counts.
// The 103 templates the game's own kits are made from have kittype (2D497CDB, joaat "kittype") F68E1EC3 and no
// 1C65C1AA, the list of the part slots a kit shows (5E8B3D38, the first kit made from 3B367C8F, lists the five
// slots of the template's five parts). The look build leaves a template out on every ped: the copies loop test of
// 2026-12-16 12:18 put 3B367C8F and 9CB0EAB2 on Jason and four NPCs of both bodies, all MISSING, while 2D949F89 and
// 052BB0D0 made from them stayed on; with kittype "garment" alone (dev.406) they still went missing.
constexpr uint32_t kKitTypeKey = 0x2D497CDBu;
constexpr uint32_t kKitTypeGarment = 0x3AA5D196u; // joaat "garment"
constexpr uint32_t kShownSlotsKey = 0x1C65C1AAu;
constexpr size_t kEntrySize = 24, kPartSize = 184, kMaxEntries = 16, kMaxParts = 32;
// Only these two templates are in the mod's style tables. Their records leave the colour unset (+0x1C 0, tints
// FF FF FF at +0x20); they get those of the game's grill made from them (2D949F89, 052BB0D0), as every ped wears them,
// not only the player's kits that body_fit colours (dev.407: kittype and slots alone, still missing on NPCs).
struct TemplateKit {
    uint32_t kit;
    uint32_t colour_field; // record +0x1C
    uint32_t tints;        // record +0x20, three bytes
};
constexpr TemplateKit kTemplateKits[] = {{0x3B367C8Fu, 0x2071BB12u, 0x003B1D3Bu},
                                         {0x9CB0EAB2u, 0x2071BB12u, 0x003F1D3Bu}};

bool read(uintptr_t at, void* out, size_t n)
{
    SIZE_T got = 0;
    return at && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), out, n, &got) && got == n;
}

// Never freed: after a hot reload the game's records still point here.
uint8_t* lasting(size_t size)
{
    return static_cast<uint8_t*>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
}

void put_entry(uint8_t* at, uint32_t key, const uint32_t* values, uint32_t count)
{
    std::memset(at, 0, kEntrySize);
    std::memcpy(at, &key, 4);
    std::memcpy(at + 8, &count, 4);
    std::memcpy(at + 12, &count, 4);
    const uint64_t pointer = reinterpret_cast<uintptr_t>(values);
    std::memcpy(at + 16, &pointer, 8);
}

struct Template {
    uint8_t* entries = nullptr; // the template's own properties, made once
    uint16_t count = 0;
    uint32_t slots = 0; // part slots it shows
    bool told = false;
};

// The template's properties with kittype "garment" and the slots of all its parts shown; false when the record
// cannot be read or shows slots already.
bool make_entries(uintptr_t rec, Template& t)
{
    uint64_t props = 0, parts = 0;
    uint16_t n = 0;
    uint32_t part_count = 0;
    if (!read(rec + 0x30, &props, 8) || !read(rec + 0x38, &n, 2) || !read(rec + 8, &part_count, 4) ||
        !read(rec + 0x10, &parts, 8) || !props || !n || n >= kMaxEntries || !parts || !part_count ||
        part_count > kMaxParts)
        return false;
    std::vector<uint8_t> old(size_t(n) * kEntrySize);
    if (!read(props, old.data(), old.size()))
        return false;
    uint8_t* const block = lasting(4096);
    if (!block)
        return false;
    // values first: kittype, then the part slots
    auto* const values = reinterpret_cast<uint32_t*>(block + kMaxEntries * kEntrySize);
    values[0] = kKitTypeGarment;
    uint32_t slots = 0;
    for (uint32_t i = 0; i < part_count; ++i)
        if (read(parts + size_t(i) * kPartSize, &values[1 + slots], 4) && values[1 + slots])
            ++slots;
    std::vector<std::pair<uint32_t, const uint8_t*>> keys; // key -> its old entry (nullptr: a new one)
    for (uint16_t i = 0; i < n; ++i) {
        uint32_t key = 0;
        std::memcpy(&key, old.data() + size_t(i) * kEntrySize, 4);
        if (key == kShownSlotsKey)
            return false; // shown slots of its own already: nothing to add
        keys.push_back({key, old.data() + size_t(i) * kEntrySize});
    }
    keys.push_back({kShownSlotsKey, nullptr});
    std::sort(keys.begin(), keys.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (size_t i = 0; i < keys.size(); ++i) {
        uint8_t* const at = block + i * kEntrySize;
        if (keys[i].first == kShownSlotsKey)
            put_entry(at, kShownSlotsKey, values + 1, slots);
        else if (keys[i].first == kKitTypeKey)
            put_entry(at, kKitTypeKey, values, 1);
        else
            std::memcpy(at, keys[i].second, kEntrySize);
    }
    t.entries = block;
    t.count = uint16_t(keys.size());
    t.slots = slots;
    return true;
}

// The record points at the template's own properties (again): the pointer first, then the counts, so that a
// reader never counts past the entries it reads.
void point_record_at(uintptr_t rec, const Template& t)
{
    const uint64_t pointer = reinterpret_cast<uintptr_t>(t.entries);
    const uint16_t counts[2] = {t.count, t.count};
    write_game_memory(reinterpret_cast<void*>(rec + 0x30), &pointer, sizeof pointer);
    write_game_memory(reinterpret_cast<void*>(rec + 0x38), counts, sizeof counts);
}

// The colour of the game's grill made from it, where the record leaves it unset
void colour_template(uintptr_t rec, const TemplateKit& k)
{
    uint32_t colour[2] = {};
    if (!read(rec + 0x1C, colour, sizeof colour) || (colour[1] & 0xFFFFFFu) != 0xFFFFFFu)
        return;
    colour[0] = k.colour_field;
    colour[1] = (colour[1] & 0xFF000000u) | k.tints;
    if (!write_game_memory(reinterpret_cast<void*>(rec + 0x1C), colour, sizeof colour))
        return;
    // once per record: the store writes its records anew when NPC outfits come and go
    static uintptr_t told[2] = {};
    if (told[0] == rec || told[1] == rec)
        return;
    told[k.kit == kTemplateKits[0].kit ? 0 : 1] = rec;
    char line[160];
    std::snprintf(line, sizeof line, "kit %08X (template): colour of the game's grill made from it, tints %06X", k.kit,
                  k.tints);
    log_write(LogLevel::Info, LogArea::Fit, nullptr, line);
}

void keep_template_wearable(const TemplateKit& k, Template& t)
{
    const uint32_t kit = k.kit;
    const uintptr_t rec = body_fit_kit_store_record(kit);
    uint64_t props = 0;
    if (!rec || !read(rec + 0x30, &props, 8))
        return;
    colour_template(rec, k);
    if (t.entries && props == reinterpret_cast<uintptr_t>(t.entries))
        return;
    if (!t.entries && !make_entries(rec, t))
        return; // not readable, or wearable already (a hot reload: the old copy's entries)
    point_record_at(rec, t);
    if (!t.told) {
        t.told = true;
        char line[256];
        std::snprintf(line, sizeof line,
                      "kit %08X is a template the game leaves off every ped: given kittype garment and %u shown "
                      "part slots (%u properties)",
                      kit, unsigned(t.slots), unsigned(t.count));
        log_write(LogLevel::Info, LogArea::Fit, nullptr, line);
    }
}

} // namespace

void make_template_kits_wearable()
{
    static Template templates[sizeof kTemplateKits / sizeof kTemplateKits[0]];
    static uint64_t next_ms = 0;
    const uint64_t now = GetTickCount64();
    if (now < next_ms)
        return;
    next_ms = now + 2000;
    for (size_t i = 0; i < sizeof kTemplateKits / sizeof kTemplateKits[0]; ++i)
        keep_template_wearable(kTemplateKits[i], templates[i]);
}

} // namespace extshops
