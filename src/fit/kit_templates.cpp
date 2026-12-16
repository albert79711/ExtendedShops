// The game's grill templates as wearable kits (fit/kit_templates.hpp).
#include "fit/kit_templates.hpp"

#include "fit/body_fit.hpp"
#include "game/game_image.hpp"
#include "game/log.hpp"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace extshops {

namespace {

// Kit property "kittype" (joaat): "garment" for the kits the game puts on, F68E1EC3 for the 103 templates its own
// kits are made from (character_kits_streamed.zmt). The look build leaves a template out: the copies loop test of
// 2026-12-16 12:18 put 3B367C8F and 9CB0EAB2 on Jason and four NPCs of both bodies, all MISSING, while the game's
// grills made from them (2D949F89, 052BB0D0) stayed on. Only these two templates are in the mod's style tables.
constexpr uint32_t kKitTypeKey = 0x2D497CDBu;
constexpr uint32_t kKitTypeGarment = 0x3AA5D196u;
constexpr uint32_t kKitTypeTemplate = 0xF68E1EC3u;
constexpr uint32_t kTemplateKits[] = {0x3B367C8Fu, 0x9CB0EAB2u};

bool read(uintptr_t at, void* out, size_t n)
{
    SIZE_T got = 0;
    return at && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), out, n, &got) && got == n;
}

// The value the templates' entries point at: one u32 "garment" the game keeps. Never freed: a hot reload leaves the
// game's entries pointing here.
uintptr_t garment_value()
{
    static uintptr_t value = 0;
    if (!value)
        if (void* at = VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) {
            std::memcpy(at, &kKitTypeGarment, sizeof kKitTypeGarment);
            value = reinterpret_cast<uintptr_t>(at);
        }
    return value;
}

// true when the kit is wearable now (changed here or before), false while it is not in the store
bool make_kit_wearable(uint32_t kit)
{
    const uintptr_t entry = body_fit_kit_property_entry(kit, kKitTypeKey);
    uint32_t count = 0, kind = 0;
    uintptr_t values = 0;
    if (!entry || !read(entry + 8, &count, 4) || !read(entry + 16, &values, 8) || !count || !read(values, &kind, 4))
        return false;
    if (kind != kKitTypeTemplate)
        return true;
    // The entry gets its own value: the game's value array may be shared with other templates.
    const uintptr_t mine = garment_value();
    if (!mine || !write_game_memory(reinterpret_cast<void*>(entry + 16), &mine, sizeof mine))
        return false;
    char line[160];
    std::snprintf(line, sizeof line, "kit %08X is a template the game leaves off every ped: marked as a garment", kit);
    log_write(LogLevel::Info, LogArea::Fit, nullptr, line);
    return true;
}

} // namespace

void make_template_kits_wearable()
{
    constexpr size_t kCount = sizeof kTemplateKits / sizeof kTemplateKits[0];
    static bool done[kCount] = {};
    static size_t left = kCount;
    static uint64_t next_ms = 0;
    if (!left)
        return;
    const uint64_t now = GetTickCount64();
    if (now < next_ms)
        return;
    next_ms = now + 2000; // a kit not in the store yet is asked for again in 2 s
    for (size_t i = 0; i < kCount; ++i)
        if (!done[i] && make_kit_wearable(kTemplateKits[i])) {
            done[i] = true;
            --left;
        }
}

} // namespace extshops
