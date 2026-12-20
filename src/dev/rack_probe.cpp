#include "dev/rack_probe.hpp"
#include "dev/dev_triggers.hpp"
#include "game/log.hpp"
#include "game/game_call_mark.hpp"
#include "game/mod_files.hpp"
#include "shop/npc_garments.hpp"
#include "shop/rack_overview.hpp"
#include "styles/hair_variants.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace extshops {
namespace {

constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;       // PLAYER::PLAYER_PED_ID() -> Ped
constexpr uint64_t kSetBlackboardHash = 0x30E9A1F2589D3629ull; // PED::_SET_PED_BLACKBOARD_HASH(ped, key, value, -1)
constexpr uint64_t kGetBlackboardHash = 0x6816C417B7191100ull; // PED::_GET_PED_BLACKBOARD_SCRIPT_HASH(ped, key)
constexpr uint32_t kFocusKey = 0xCC31EF4Au;

bool take_request(const wchar_t* name)
{
    const std::wstring path = mod_folder() + name;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return false;
    DeleteFileW(path.c_str());
    return true;
}

void step_focused_colour(const vise::Host& host)
{
    vise::NativeCall p;
    if (invoke_marked(host, "dev", kPlayerPedId, p) != VISE_OK)
        return;
    const vise::NativeHandle ped = p.return_handle();
    vise::NativeCall get;
    get.push_handle(ped);
    get.push_u32(kFocusKey);
    if (invoke_marked(host, "dev", kGetBlackboardHash, get) != VISE_OK)
        return;
    const uint32_t focused = get.return_u32();
    size_t size = 1;
    const uint32_t next = garment_in_group(focused, 1, &size);
    char line[160];
    if (!is_npc_garment(focused) || size < 2) {
        std::snprintf(line, sizeof line, "dev: rack colour: focus key holds %08X, no NPC garment with colours",
                      focused);
        log_text_line(LogArea::Shop, line);
        return;
    }
    vise::NativeCall set;
    set.push_handle(ped);
    set.push_u32(kFocusKey);
    set.push_u32(next);
    set.push_i32(-1);
    const bool written = invoke_marked(host, "dev", kSetBlackboardHash, set) == VISE_OK;
    std::snprintf(line, sizeof line, "dev: rack colour: focus key %08X -> %08X (group of %zu)%s", focused, next, size,
                  written ? "" : ", write failed");
    log_text_line(LogArea::Shop, line);
}

// rack_tiles.request: the store script copies a rack's list into an array of its own when the rack opens
// (shared.cs func_6444CB, p1->f_20, 24-byte entries) and reads the focused tile's item from there for the preview
// and the purchase. The search walks the script's private memory a little per tick for the focused garment with its
// list neighbours beside it, writes the next colour of its cut there and hops the focus to show it again.
struct TileSearch {
    bool active = false;
    uint32_t focused = 0, next = 0, before = 0, after = 0;
    bool has_before = false, has_after = false;
    const std::vector<TabItem>* list = nullptr;
    size_t index = 0;
    uintptr_t at = 0, region_base = 0, region_end = 0;
    uint64_t started = 0, scanned = 0;
    int found = 0;
};
TileSearch g_search;

constexpr uintptr_t kLowestAddress = 0x10000;
constexpr uintptr_t kHighestAddress = 0x7FFFFFFF0000ull;
constexpr size_t kMostCopies = 8;

bool usable_region(const MEMORY_BASIC_INFORMATION& m)
{
    return m.State == MEM_COMMIT && m.Type == MEM_PRIVATE && m.Protect == PAGE_READWRITE;
}

uint32_t u32_at(uintptr_t p) { return *reinterpret_cast<const uint32_t*>(p); }

bool neighbours_match(uintptr_t p, uintptr_t stride)
{
    const TileSearch& s = g_search;
    if (s.has_after && (p + stride + 4 > s.region_end || u32_at(p + stride) != s.after))
        return false;
    if (s.has_before && (p < s.region_base + stride || u32_at(p - stride) != s.before))
        return false;
    return true;
}

void report_copy(uintptr_t p, uintptr_t stride)
{
    TileSearch& s = g_search;
    size_t back = 0; // entries before p that match the list too: where the array starts
    while (back < s.index && p >= s.region_base + (back + 1) * stride &&
           u32_at(p - (back + 1) * stride) == (*s.list)[s.index - back - 1].item)
        ++back;
    const uintptr_t start = p - back * stride;
    uint32_t head[4] = {};
    if (start >= s.region_base + sizeof head)
        std::memcpy(head, reinterpret_cast<const void*>(start - sizeof head), sizeof head);
    *reinterpret_cast<uint32_t*>(p) = s.next;
    char line[260];
    std::snprintf(line, sizeof line,
                  "dev: rack tiles: copy at %llX (stride %u, tile %zu of the list, array from %llX, region %llX +%llX, "
                  "16 bytes before: %08X %08X %08X %08X) now holds %08X",
                  static_cast<unsigned long long>(p), static_cast<unsigned>(stride), back,
                  static_cast<unsigned long long>(start), static_cast<unsigned long long>(s.region_base),
                  static_cast<unsigned long long>(s.region_end - s.region_base), head[0], head[1], head[2], head[3],
                  s.next);
    log_text_line(LogArea::Shop, line);
    ++s.found;
}

void check_hit(uintptr_t p)
{
    const TileSearch& s = g_search;
    const auto own = reinterpret_cast<uintptr_t>(s.list->data());
    if (p >= own && p < own + s.list->size() * sizeof(TabItem))
        return; // the mod's own answer, not the script's copy
    for (const uintptr_t stride : {uintptr_t{24}, uintptr_t{32}})
        if (neighbours_match(p, stride)) {
            report_copy(p, stride);
            return;
        }
}

void finish_tile_search()
{
    TileSearch& s = g_search;
    s.active = false;
    char line[200];
    std::snprintf(line, sizeof line,
                  "dev: rack tiles: %llu MB searched in %llu ms, %d copies of tile %08X changed to %08X",
                  static_cast<unsigned long long>(s.scanned >> 20),
                  static_cast<unsigned long long>(GetTickCount64() - s.started), s.found, s.focused, s.next);
    log_text_line(LogArea::Shop, line);
    if (s.found)
        menu_rehop(true); // the shop reads the focused tile anew
}

// Goes to the next usable region at or after s.at; false at the end of the address space.
bool enter_region()
{
    TileSearch& s = g_search;
    while (s.at < kHighestAddress) {
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(reinterpret_cast<const void*>(s.at), &m, sizeof m))
            return false;
        const auto base = reinterpret_cast<uintptr_t>(m.BaseAddress);
        if (usable_region(m)) {
            s.region_base = base;
            s.region_end = base + m.RegionSize;
            return true;
        }
        s.at = base + m.RegionSize;
    }
    return false;
}

void tile_search_tick()
{
    TileSearch& s = g_search;
    const uint64_t until = GetTickCount64() + 3;
    if (s.at < s.region_end) { // the region may have gone since the last tick
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(reinterpret_cast<const void*>(s.at), &m, sizeof m) || !usable_region(m))
            s.region_end = s.at;
    }
    while (GetTickCount64() < until && s.found < static_cast<int>(kMostCopies)) {
        if (s.at >= s.region_end && !enter_region())
            break;
        const uintptr_t stop = (std::min)(s.region_end, s.at + (uintptr_t{1} << 20));
        for (uintptr_t p = s.at; p + 4 <= stop; p += 4)
            if (u32_at(p) == s.focused)
                check_hit(p);
        s.scanned += stop - s.at;
        s.at = stop;
    }
    if (s.at >= kHighestAddress || s.found >= static_cast<int>(kMostCopies) ||
        (s.at >= s.region_end && !enter_region()))
        finish_tile_search();
}

uint32_t focused_item(const vise::Host& host)
{
    vise::NativeCall p;
    if (invoke_marked(host, "dev", kPlayerPedId, p) != VISE_OK)
        return 0;
    vise::NativeCall get;
    get.push_handle(p.return_handle());
    get.push_u32(kFocusKey);
    return invoke_marked(host, "dev", kGetBlackboardHash, get) == VISE_OK ? get.return_u32() : 0;
}

void start_tile_search(const vise::Host& host)
{
    TileSearch s;
    s.focused = focused_item(host);
    size_t size = 1;
    s.next = garment_in_group(s.focused, 1, &size);
    s.list = rack_list_holding(s.focused, &s.index);
    char line[200];
    if (!s.list || size < 2 || s.list->size() < 2) {
        std::snprintf(line, sizeof line, "dev: rack tiles: focus %08X is no NPC garment with colours on a rack list",
                      s.focused);
        log_text_line(LogArea::Shop, line);
        return;
    }
    s.has_before = s.index > 0;
    s.has_after = s.index + 1 < s.list->size();
    s.before = s.has_before ? (*s.list)[s.index - 1].item : 0;
    s.after = s.has_after ? (*s.list)[s.index + 1].item : 0;
    s.at = kLowestAddress;
    s.started = GetTickCount64();
    s.active = true;
    g_search = s;
    std::snprintf(line, sizeof line, "dev: rack tiles: searching tile %08X (place %zu of %zu, next colour %08X of %zu)",
                  s.focused, s.index, s.list->size(), s.next, size);
    log_text_line(LogArea::Shop, line);
}

} // namespace

void rack_probe_tick(const vise::Host& host, double dt)
{
    static double since = 0.0;
    since += dt;
    if (g_search.active) {
        tile_search_tick();
        return;
    }
    if (!dev_triggers() || since < 0.25)
        return;
    since = 0.0;
    if (take_request(L"rack_colour.request"))
        step_focused_colour(host);
    if (take_request(L"rack_tiles.request"))
        start_tile_search(host);
    if (!take_request(L"rack_probe.request"))
        return;
    const int mode = (g_rack_probe_mode.load() + 1) % 3;
    g_rack_probe_mode.store(mode);
    log_text_line(LogArea::Shop, mode == 0   ? "dev: rack probe: racks answered as always"
                                 : mode == 1 ? "dev: rack probe: every second NPC garment left out of the racks"
                                             : "dev: rack probe: first and second NPC garment of each rack swapped");
}

} // namespace extshops
