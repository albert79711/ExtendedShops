#include "safe_lock.hpp"
#include <algorithm>
#include <map>
#include "item_tables.hpp"
#include "item_texts.hpp"

#include "appearance_items.hpp"
#include "game_calls.hpp"
#include "mod_actions.hpp"
#include "native_aliases.hpp"
#include "shop_item_kinds.hpp"
#include "virtual_items.hpp"
#include "virtual_styles.hpp"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace extshops {
namespace {

void (*g_log)(const std::string&) = nullptr;

// Item tables keyed by item key (sorted arrays of fixed-size entries, the key in the first 4 bytes, {entries*,
// u16 count}). NPC styles are missing in all of them; extend_tables() adds a copy of each NPC style's template
// entry, with every template key inside the copy changed to the NPC style's key.
//  - object A (pointer at 0xABB9AA8, read at 0x2ED2479): +0x18 items (64-byte entries, transaction lookup
//    0x33397F0), +0x30 item extras (40-byte entries, the purchase step refuses with F535BF14 without one)
//  - object B (pointer at 0xABB75A0, read at 0x20A075A): +0x58 item definitions (0x68-byte entries, lookup
//    0xB1ED80 with 130 callers: the ITEMDATABASE natives, inventory and dressing code), +0x110 item UI data
//    (48-byte entries: name, description and image, read by _ITEMDATABASE_FILLOUT_UI_DATA)
struct DbTable {
    uint32_t global_rva;  // where the pointer to the object is
    uint32_t check_rva;   // an instruction that reads that pointer (checks the game build)
    uint8_t check[7];
    size_t ptr_off;
    size_t count_off;
    size_t stride;
    const char* name;
};
constexpr DbTable kDbTables[] = {
    {0x0ABB9AA8u, 0x02ED2479u, {0x48, 0x8B, 0x0D, 0x28, 0x76, 0xCE, 0x07}, 0x18, 0x20, 64, "A items"},
    {0x0ABB9AA8u, 0x02ED2479u, {0x48, 0x8B, 0x0D, 0x28, 0x76, 0xCE, 0x07}, 0x30, 0x38, 40, "A item extras"},
    {0x0ABB75A0u, 0x020A075Au, {0x48, 0x8B, 0x0D, 0x3F, 0x6E, 0xB1, 0x08}, 0x58, 0x60, 0x68, "B item definitions"},
    {0x0ABB75A0u, 0x020A075Au, {0x48, 0x8B, 0x0D, 0x3F, 0x6E, 0xB1, 0x08}, 0x110, 0x118, 0x30, "B item UI data"},
};
constexpr size_t kUiTable = 3;

struct TableState {
    int verified = 0; // 0 unknown, 1 ok, -1 build mismatch
    const uint8_t* db = nullptr;
    const uint8_t* array = nullptr; // our array (or the game's, when nothing had to be added)
    size_t pairs = 0;               // how many NPC styles with a template were known then
    bool failed = false;
};
TableState g_tables[std::size(kDbTables)];

bool readable(const void* p, size_t n)
{
    auto at = reinterpret_cast<uintptr_t>(p);
    const uintptr_t end = at + n;
    if (!p || end < at)
        return false;
    while (at < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<const void*>(at), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
            (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !mbi.Protect)
            return false;
        at = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

const uint8_t* find_entry(const uint8_t* arr, size_t n, size_t stride, uint32_t key)
{
    size_t lo = 0, hi = n;
    while (lo < hi) {
        const size_t mid = (lo + hi) / 2;
        const uint32_t k = *reinterpret_cast<const uint32_t*>(arr + mid * stride);
        if (k == key)
            return arr + mid * stride;
        if (k < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    return nullptr;
}

bool sorted(const uint8_t* arr, size_t n, size_t stride)
{
    for (size_t i = 1; i < n; ++i)
        if (*reinterpret_cast<const uint32_t*>(arr + (i - 1) * stride) >=
            *reinterpret_cast<const uint32_t*>(arr + i * stride))
            return false;
    return true;
}

// An item's UI data entry: key, 0, key, 0, then {labels*, u16 count, u16 capacity} at +0x10 and the same for images
// at +0x20. A label is {type, 0, u32* values, u16 count, u16 capacity, 0}. Hairstyles and tattoos have 73186832 (the
// name) and 1E32A1BB (the same again); piercings have 00DCA6E6 and 1E32A1BB (the name) and 73186832 (the material).
struct UiLabel {
    uint32_t type;
    uint32_t pad;
    const uint32_t* values;
    uint16_t count;
    uint16_t capacity;
    uint32_t pad2;
};
static_assert(sizeof(UiLabel) == 24);
constexpr uint32_t kUiName = 0x73186832u;
constexpr uint32_t kUiLine = 0x1E32A1BBu;
constexpr uint32_t kUiTitle = 0x00DCA6E6u;

// Gives every NPC style in the (extended) UI table labels of its own instead of its template's: its own name. Memory is never freed: the game keeps reading it.
size_t give_own_labels(uint8_t* arr, size_t n, const std::vector<VirtualPair>& pairs)
{
    size_t done = 0;
    for (const VirtualPair& p : pairs) {
        auto* e = const_cast<uint8_t*>(find_entry(arr, n, 0x30, p.key));
        if (!e)
            continue;
        const auto* labels = *reinterpret_cast<const UiLabel* const*>(e + 0x10);
        const uint16_t count = *reinterpret_cast<const uint16_t*>(e + 0x18);
        if (!labels || !count || count > 8 || !readable(labels, count * sizeof(UiLabel)))
            continue;
        auto* own = static_cast<UiLabel*>(std::malloc(count * sizeof(UiLabel) + count * sizeof(uint32_t)));
        if (!own)
            break;
        auto* values = reinterpret_cast<uint32_t*>(own + count);
        std::memcpy(own, labels, count * sizeof(UiLabel));
        bool has_title = false;
        for (uint16_t i = 0; i < count; ++i)
            has_title = has_title || own[i].type == kUiTitle;
        for (uint16_t i = 0; i < count; ++i) {
            // With a title (piercings: "Nose Ring"), the name label holds the material ("Silver") and stays.
            const bool named = own[i].type == kUiTitle || own[i].type == kUiLine ||
                               (own[i].type == kUiName && !has_title);
            if (!named)
                continue;
            values[i] = name_label_of(p.key);
            own[i].values = &values[i];
            own[i].count = own[i].capacity = 1;
        }
        *reinterpret_cast<const UiLabel**>(e + 0x10) = own;
        ++done;
    }
    return done;
}

std::atomic<bool> g_ui_data_own{false};

// Returns the array in use afterwards (ours or, when nothing was missing, the game's), nullptr on failure.
const uint8_t* extend_table(uint8_t* db, const DbTable& t, const std::vector<VirtualPair>& pairs, std::string& why)
{
    uint8_t*& arr = *reinterpret_cast<uint8_t**>(db + t.ptr_off);
    uint16_t& count = *reinterpret_cast<uint16_t*>(db + t.count_off);
    const size_t n = count;
    if (!arr || !n || !readable(arr, n * t.stride)) {
        why = "table not readable";
        return nullptr;
    }
    if (!sorted(arr, n, t.stride)) {
        why = "table not sorted by key (layout differs)";
        return nullptr;
    }
    // pairs is sorted by key; keep those missing here whose template is here.
    std::vector<VirtualPair> add;
    std::vector<const uint8_t*> src;
    size_t no_template = 0;
    for (const VirtualPair& p : pairs) {
        if (find_entry(arr, n, t.stride, p.key))
            continue;
        const uint8_t* e = find_entry(arr, n, t.stride, p.tmpl);
        if (!e) {
            ++no_template;
            continue;
        }
        add.push_back(p);
        src.push_back(e);
    }
    if (no_template) {
        char w[64];
        std::snprintf(w, sizeof w, "%zu templates not in table", no_template);
        why = w;
    }
    if (add.empty())
        return arr;
    if (n + add.size() > 0xFFFF) {
        why = "table full";
        return nullptr;
    }
    const size_t total = n + add.size();
    auto* out = static_cast<uint8_t*>(_aligned_malloc(total * t.stride, 64)); // never freed: the game keeps it
    if (!out) {
        why = "out of memory";
        return nullptr;
    }
    size_t i = 0, j = 0, o = 0;
    while (i < n || j < add.size()) {
        const uint32_t ki = i < n ? *reinterpret_cast<const uint32_t*>(arr + i * t.stride) : UINT32_MAX;
        uint8_t* e = out + o * t.stride;
        if (j < add.size() && (i >= n || add[j].key < ki)) {
            std::memcpy(e, src[j], t.stride);
            for (size_t b = 0; b + sizeof(uint32_t) <= t.stride; b += sizeof(uint32_t))
                if (std::memcmp(e + b, &add[j].tmpl, sizeof(uint32_t)) == 0)
                    std::memcpy(e + b, &add[j].key, sizeof(uint32_t));
            ++j;
        } else {
            std::memcpy(e, arr + i * t.stride, t.stride);
            ++i;
        }
        ++o;
    }
    // Pointer first, then the larger count: a reader in between sees the old count on the new (longer) array.
    reinterpret_cast<std::atomic<uint8_t*>&>(arr).store(out, std::memory_order_release);
    reinterpret_cast<std::atomic<uint16_t>&>(count).store(static_cast<uint16_t>(total), std::memory_order_release);
    return out;
}

bool g_templates_worked_out = false;
SafeMutex g_extend_mutex;
std::wstring g_kit_dump_path; // empty: no dump
uint64_t g_first_try_ms = 0;

// Developer aid (gen_virtual_styles.py input): every kit in the game's kit store (store 0, the one MISC::_GET_KIT_CATEGORY reads) with its
// category, to find NPC styles the Z-ROX table does not list (e.g. gang face tattoos). Store array at RVA
// 0xAB566C0 (0x30 bytes per store): +0x10 records (0x58 bytes, category at +0x18), +0x18 group count,
// +0x20 groups (0xD0 bytes: 16 control bytes, 16 slots {u32 hash, u32 record index, u32}), +0x28 ready.
constexpr uintptr_t kKitStoresRva = 0xAB566C0;
constexpr uint8_t kKitLookupCheck[] = {0x0F, 0xB6, 0xC1, 0x48, 0x8D, 0x0C, 0x40, 0xC1, 0xE1, 0x04, 0x48, 0x03, 0x0D};
constexpr uintptr_t kKitLookupRva = 0x65FB0;

void dump_kit_store(uintptr_t image_base, const wchar_t* path)
{
    if (std::memcmp(reinterpret_cast<const void*>(image_base + kKitLookupRva), kKitLookupCheck,
                    sizeof kKitLookupCheck) != 0) {
        if (g_log)
            g_log("kit store dump: unknown game build, skipped");
        return;
    }
    auto* stores = *reinterpret_cast<uint8_t**>(image_base + kKitStoresRva);
    if (!stores || !readable(stores, 0x30))
        return;
    const DbTable& t = kDbTables[2];
    auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
    const uint8_t* arr = db ? *reinterpret_cast<uint8_t* const*>(db + t.ptr_off) : nullptr;
    const size_t n = db ? *reinterpret_cast<const uint16_t*>(db + t.count_off) : 0;
    // Categories that hold real style items, by group.
    std::unordered_map<uint32_t, int> style_cat;
    for (const AppearanceItem& a : kAppearanceItems)
        if (const uint32_t c = kit_category(a.hash))
            style_cat.emplace(c, static_cast<int>(a.group));
    for (const AppearanceItem& a : kVirtualStyleKits)
        if (const uint32_t c = kit_category(a.hash))
            style_cat.emplace(c, static_cast<int>(a.group));
    FILE* f = _wfopen(path, L"w");
    if (!f)
        return;
    std::fprintf(f, "# store kit category item known group (group = style group of the category, -1 none)\n");
    size_t kits = 0, unknown_style = 0;
    std::string per_store;
    const uint8_t* region_from = nullptr;
    const uint8_t* region_to = nullptr;
    for (int st = 0; st < 32; ++st) {
        const uint8_t* store = stores + st * 0x30;
        if (!readable(store, 0x30) || store[0x28] != 1)
            break;
        const uint8_t* records = *reinterpret_cast<uint8_t* const*>(store + 0x10);
        const uint32_t groups = *reinterpret_cast<const uint32_t*>(store + 0x18);
        const uint8_t* ctrl = *reinterpret_cast<uint8_t* const*>(store + 0x20);
        if (!records || !ctrl || !groups || groups > (1u << 20) || !readable(ctrl, size_t(groups) * 0xD0))
            break;
        size_t in_store = 0;
        for (uint32_t g = 0; g < groups; ++g) {
            const uint8_t* grp = ctrl + size_t(g) * 0xD0;
            for (int i = 0; i < 16; ++i) {
                if (grp[i] & 0x80)
                    continue;
                const uint8_t* slot = grp + 0x10 + i * 12;
                const uint32_t hash = *reinterpret_cast<const uint32_t*>(slot);
                const uint32_t idx = *reinterpret_cast<const uint32_t*>(slot + 4);
                const uint8_t* rec = records + size_t(idx) * 0x58;
                // One query per memory region, not per record: tens of thousands of queries held the game's
                // thread for many seconds.
                if (rec < region_from || rec + 0x58 > region_to) {
                    MEMORY_BASIC_INFORMATION mbi{};
                    region_from = region_to = nullptr;
                    if (readable(rec, 0x58) && VirtualQuery(rec, &mbi, sizeof mbi)) {
                        region_from = static_cast<const uint8_t*>(mbi.BaseAddress);
                        region_to = region_from + mbi.RegionSize;
                    }
                    if (!region_from)
                        continue;
                }
                const uint32_t cat = *reinterpret_cast<const uint32_t*>(rec + 0x18);
                const bool item = arr && find_entry(arr, n, t.stride, hash);
                const bool known = item || is_virtual_item(hash);
                const auto sc = style_cat.find(cat);
                const int grp_of = sc == style_cat.end() ? -1 : sc->second;
                std::fprintf(f, "%d %08X %08X %d %d %d\n", st, hash, cat, item ? 1 : 0, known ? 1 : 0, grp_of);
                ++kits;
                ++in_store;
                if (!known && grp_of >= 0)
                    ++unknown_style;
            }
        }
        per_store += " " + std::to_string(in_store);
    }
    std::fclose(f);
    if (g_log)
        g_log("kit stores:" + per_store + " = " + std::to_string(kits) + " kits, " + std::to_string(unknown_style) +
              " in style categories without item or NPC entry (ExtendedShops_kits.txt)");
}

// 0.32.149 (Nico 2026-12-12: long grey dreads seen on a street NPC, not in the mod): hairstyle kits (category
// 864B03AE) in the game's kit store 0 that neither the game sells nor the mod lists. The store holds the kits of the
// peds streamed around the player, so a hairstyle from a pack the mod's scan never read shows up here while such
// an NPC is near. Script thread; one memory query per region.
} // namespace

std::vector<uint32_t> unlisted_hair_in_store(uintptr_t image_base)
{
    std::vector<uint32_t> out;
    constexpr uint32_t kHairCategory = 0x864B03AEu;
    if (std::memcmp(reinterpret_cast<const void*>(image_base + kKitLookupRva), kKitLookupCheck,
                    sizeof kKitLookupCheck) != 0)
        return out;
    auto* stores = *reinterpret_cast<uint8_t**>(image_base + kKitStoresRva);
    if (!stores || !readable(stores, 0x30) || stores[0x28] != 1)
        return out;
    const DbTable& t = kDbTables[2];
    auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
    const uint8_t* arr = db ? *reinterpret_cast<uint8_t* const*>(db + t.ptr_off) : nullptr;
    const size_t n = db ? *reinterpret_cast<const uint16_t*>(db + t.count_off) : 0;
    const uint8_t* records = *reinterpret_cast<uint8_t* const*>(stores + 0x10);
    const uint32_t groups = *reinterpret_cast<const uint32_t*>(stores + 0x18);
    const uint8_t* ctrl = *reinterpret_cast<uint8_t* const*>(stores + 0x20);
    if (!records || !ctrl || !groups || groups > (1u << 20) || !readable(ctrl, size_t(groups) * 0xD0))
        return out;
    const uint8_t* region_from = nullptr;
    const uint8_t* region_to = nullptr;
    for (uint32_t g = 0; g < groups; ++g) {
        const uint8_t* grp = ctrl + size_t(g) * 0xD0;
        for (int i = 0; i < 16; ++i) {
            if (grp[i] & 0x80)
                continue;
            const uint8_t* slot = grp + 0x10 + i * 12;
            const uint32_t hash = *reinterpret_cast<const uint32_t*>(slot);
            const uint32_t idx = *reinterpret_cast<const uint32_t*>(slot + 4);
            const uint8_t* rec = records + size_t(idx) * 0x58;
            if (rec < region_from || rec + 0x58 > region_to) {
                MEMORY_BASIC_INFORMATION mbi{};
                region_from = region_to = nullptr;
                if (readable(rec, 0x58) && VirtualQuery(rec, &mbi, sizeof mbi)) {
                    region_from = static_cast<const uint8_t*>(mbi.BaseAddress);
                    region_to = region_from + mbi.RegionSize;
                }
                if (!region_from)
                    continue;
            }
            if (*reinterpret_cast<const uint32_t*>(rec + 0x18) != kHairCategory || is_virtual_item(hash))
                continue;
            if (arr && find_entry(arr, n, t.stride, hash))
                continue;
            out.push_back(hash);
        }
    }
    return out;
}

namespace {

// Picks a real item as template for every NPC style. Best: a real item of the same kit category (same body
// position, so tattoo poses fit). Otherwise one of the same group and page, then of the same group, so every
// NPC style gets an item record and can be bought. Returns how many matched by kit category.
size_t work_out_style_templates(uintptr_t image_base, size_t& total, bool categories)
{
    total = 0;
    const DbTable& t = kDbTables[2]; // B item definitions
    auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
    if (!db || !readable(db, t.count_off + 2))
        return 0;
    const uint8_t* arr = *reinterpret_cast<uint8_t* const*>(db + t.ptr_off);
    const size_t n = *reinterpret_cast<const uint16_t*>(db + t.count_off);
    if (!arr || !n || !readable(arr, n * t.stride))
        return 0;
    std::unordered_map<uint32_t, uint32_t> by_category;
    std::unordered_map<uint32_t, uint32_t> by_page;  // group << 8 | sub_page
    std::unordered_map<uint32_t, uint32_t> by_group;
    std::unordered_map<uint32_t, uint32_t> by_shop_page; // group << 8 | sub_page -> shop item named for that page
    for (const AppearanceItem& a : kExtraTemplateItems) // piercings' extras are one per kit category instead
        if (a.group != StyleGroup::Piercings && find_entry(arr, n, t.stride, a.hash))
            by_shop_page.emplace((static_cast<uint32_t>(a.group) << 8) | a.sub_page, a.hash);
    auto candidates = [](auto&& fn) {
        for (const AppearanceItem& a : kAppearanceItems)
            fn(a);
        for (const AppearanceItem& a : kExtraTemplateItems)
            fn(a);
        // Every tattoo the studios sell (the appearance table only has those of the head): an NPC tattoo gets one of
        // the same body position (kit category) as its template, so the studio's menu shows it in that zone's list.
        for (const ShopItemKind& k : kShopItemKinds)
            if (k.kind == PriceKind::Tattoos)
                fn(AppearanceItem{k.item, StyleGroup::Tattoos, 24});
    };
    candidates([&](const AppearanceItem& a) {
        if (is_virtual_item(a.hash) || !find_entry(arr, n, t.stride, a.hash))
            return;
        const uint32_t g = static_cast<uint32_t>(a.group);
        by_page.emplace((g << 8) | a.sub_page, a.hash);
        by_group.emplace(g, a.hash);
        if (const uint32_t cat = categories ? kit_category(a.hash) : 0)
            by_category.emplace(cat, a.hash);
    });
    if (by_group.empty())
        return 0;
    size_t by_cat = 0;
    for (size_t i = 0; i < std::size(kVirtualStyleKits); ++i) {
        const AppearanceItem& v = kVirtualStyleKits[i];
        const uint32_t g = static_cast<uint32_t>(v.group);
        // A shop item named for the page comes first: the shop menu only shows items whose record belongs to the
        // list (face tattoos, beards).
        // 0.32.269 (log 10:56:34: the purchase of the Clean Shaven tile answered 59CD03F1 "no place" and booked
        // nothing): the tile sits on page 4, the beard COLOURS, so its item entries were copies of a colour's
        // (0DD7D3D0: no beard slot in its definition). It is a beard: the entries of the beards' page 3, like every
        // NPC beard.
        const int page = v.hash == kBeardOffTile ? 3 : v.sub_page;
        const auto sp = by_shop_page.find((g << 8) | page);
        uint32_t tmpl = sp != by_shop_page.end() ? sp->second : 0;
        if (const uint32_t cat = !tmpl && categories ? kit_category(v.hash) : 0) {
            const auto c = by_category.find(cat);
            if (c != by_category.end()) {
                tmpl = c->second;
                ++by_cat;
            }
        }
        if (!tmpl) {
            const auto p = by_page.find((g << 8) | page);
            tmpl = p != by_page.end() ? p->second : 0;
        }
        if (!tmpl) {
            const auto q = by_group.find(g);
            tmpl = q != by_group.end() ? q->second : 0;
        }
        if (tmpl) {
            force_style_template(i, tmpl);
            ++total;
        }
    }
    return by_cat;
}

// Prices. The game reads an item's costs from its "A item extras" entry ({key, ..., costs* at +0x18, u16 count at
// +0x20}; lookup 0x1907320, which also searches a second table of the same layout at +0x48/+0x50). An NPC
// style's entry is a copy of its template's, so natively it costs what the template costs. Answering the cost
// natives for another item (native_aliases) made script and game disagree: the menu showed "Sold Out". Here the
// entry itself gets the costs of the item whose price the style shows, so every reader sees the same.
SafeMutex g_cost_mutex;
std::unordered_map<uint32_t, uint32_t> g_cost_source; // NPC style -> the item whose costs its entry holds now
uintptr_t g_image_for_costs = 0;
std::atomic<size_t> g_own_costs{0};

const uint8_t* extras_entry(const uint8_t* db, uint32_t key)
{
    for (const size_t off : {size_t(0x30), size_t(0x48)}) {
        const uint8_t* arr = *reinterpret_cast<const uint8_t* const*>(db + off);
        const size_t n = *reinterpret_cast<const uint16_t*>(db + off + 8);
        if (!arr || !n || !readable(arr, n * 40))
            continue;
        if (const uint8_t* e = find_entry(arr, n, 40, key))
            return e;
    }
    return nullptr;
}

} // namespace

bool npc_style_has_own_costs(uint32_t key)
{
    if (!g_own_costs.load(std::memory_order_relaxed))
        return false;
    std::lock_guard<SafeMutex> lock(g_cost_mutex);
    return g_cost_source.count(key) != 0;
}

size_t sync_npc_style_costs(bool enabled)
{
    const TableState& st = g_tables[1];
    static bool said = false;
    const auto not_now = [&](const char* why) {
        if (g_log && !said)
            g_log(std::string("prices: the NPC styles' own item entries are not written yet: ") + why);
        said = true;
        return size_t(0);
    };
    if (!g_image_for_costs)
        return not_now("the game image is not known");
    if (st.verified <= 0 || !st.db || !st.array || st.failed)
        return not_now("the item extras table is not extended");
    auto* db = *reinterpret_cast<uint8_t**>(g_image_for_costs + kDbTables[1].global_rva);
    if (db != st.db || !readable(db, 0x58))
        return not_now("the game rebuilt its item database");
    size_t changed = 0, missing = 0, entries = 0, same = 0;
    std::lock_guard<SafeMutex> lock(g_cost_mutex);
    for (const VirtualPair& p : known_virtual_pairs()) {
        // 0.32.263 (log 10:18:07: the beard tile's "put in" record carries the template's cash cost C96FEC6B, an
        // NPC beard's carries 3B79583B, and only the NPC beard is booked): the beard tile gets its costs like any
        // NPC beard.
        if (is_reset_item(p.key) && p.key != kBeardOffTile)
            continue;
        auto* e = const_cast<uint8_t*>(extras_entry(db, p.key));
        if (!e)
            continue;
        ++entries;
        // Switched off: back to the template's costs, and the cost natives are answered for another item again.
        const uint32_t from = enabled ? price_item(p.key, p.tmpl) : p.tmpl;
        const auto known = g_cost_source.find(p.key);
        if (known != g_cost_source.end() ? known->second == from : (!enabled || from == p.tmpl)) {
            if (enabled && known == g_cost_source.end())
                g_cost_source[p.key] = from;
            ++same;
            continue;
        }
        const uint8_t* src = from ? extras_entry(db, from) : nullptr;
        if (!src) {
            ++missing;
            continue;
        }
        // Count 0 first: a reader in between finds no costs rather than a count that does not fit the array.
        *reinterpret_cast<uint16_t*>(e + 0x20) = 0;
        std::memcpy(e + 0x18, src + 0x18, sizeof(void*));
        std::memcpy(e + 0x20, src + 0x20, 8);
        if (enabled)
            g_cost_source[p.key] = from;
        else
            g_cost_source.erase(p.key);
        ++changed;
    }
    g_own_costs = g_cost_source.size();
    static bool first = true;
    if (g_log && (changed || missing || first)) {
        char line[260];
        std::snprintf(line, sizeof line,
                      "prices: %zu NPC styles got their costs written into their own item entry (%zu of %zu entries "
                      "hold their own costs now, %zu unchanged, %zu price items without an entry, %s)",
                      changed, g_cost_source.size(), entries, same, missing, enabled ? "on" : "off");
        g_log(line);
    }
    first = false;
    return changed;
}

namespace {

// Copies the NPC styles into the item tables (see extend_table). Called early by the start thread and from the
// tick; does each table once per session.
bool g_fresh_session = false; // this copy extended the first table itself (no earlier copy did)

bool extend_tables(uintptr_t image_base)
{
    std::lock_guard<SafeMutex> lock(g_extend_mutex);
    bool all_done = true;
    const std::vector<VirtualPair> pairs = known_virtual_pairs();
    if (pairs.empty())
        return false;
    for (size_t k = 0; k < std::size(kDbTables); ++k) {
        const DbTable& t = kDbTables[k];
        TableState& st = g_tables[k];
        if (st.verified == 0)
            st.verified = std::memcmp(reinterpret_cast<const void*>(image_base + t.check_rva), t.check,
                                      sizeof t.check) == 0 ? 1 : -1;
        if (st.verified < 0)
            continue;
        auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
        if (!db || !readable(db, t.count_off + 2))
            continue;
        // Once per session only: inserting entries later, while the game runs, shifts entries that game code may
        // be holding on to (froze the game once). Only a table the game rebuilt itself is done again.
        const uint8_t* now = *reinterpret_cast<uint8_t* const*>(db + t.ptr_off);
        if (db == st.db && (now == st.array || st.failed))
            continue;
        const uint16_t before = *reinterpret_cast<const uint16_t*>(db + t.count_off);
        if (!st.db && now && readable(now, size_t(before) * t.stride)) {
            // A copy of ExtendedShops loaded earlier in this session (before an update) already extended it: leave it.
            bool extended = false;
            for (size_t p = 0; p < pairs.size() && !extended; p += 16)
                extended = find_entry(now, before, t.stride, pairs[p].key) != nullptr;
            if (extended) {
                st.db = db;
                st.array = now;
                st.pairs = pairs.size();
                if (k == kUiTable)
                    g_ui_data_own = true; // an earlier copy named them; its labels are ours too (same hashes)
                if (g_log)
                    g_log(std::string("item database ") + t.name + ": already extended earlier in this session");
                continue;
            }
        }
        if (k == kUiTable && g_tables[0].db && g_tables[0].pairs && !g_fresh_session) {
            // The other tables were extended by a copy loaded earlier (an update while the game runs), this one
            // was not: it waits for the next game start rather than being changed while shops may read it.
            st.db = db;
            st.array = now;
            if (g_log)
                g_log(std::string("item database ") + t.name + ": NPC styles get their own names after a game restart");
            continue;
        }
        std::string why;
        const uint8_t* a = extend_table(db, t, pairs, why);
        if (k == 0 && a)
            g_fresh_session = true;
        if (k == kUiTable && a && a != now) {
            const size_t named = give_own_labels(const_cast<uint8_t*>(a),
                                                 *reinterpret_cast<const uint16_t*>(db + t.count_off), pairs);
            g_ui_data_own = named > 0;
            why += (why.empty() ? "" : ", ") + std::to_string(named) + " NPC styles named";
        }
        st.db = db;
        st.pairs = pairs.size();
        st.array = a;
        st.failed = !a;
        if (g_log) {
            char line[260];
            std::snprintf(line, sizeof line, "item database %s: %u -> %u entries (%zu NPC styles known)%s%s", t.name,
                          before, *reinterpret_cast<const uint16_t*>(db + t.count_off), pairs.size(),
                          a ? (why.empty() ? "" : ", ") : " FAILED: ", why.c_str());
            g_log(line);
        }
    }
    for (const TableState& st : g_tables)
        if (st.verified > 0 && !st.db)
            all_done = false;
    return all_done;
}

// Start thread: a saved game is loaded (and its inventory checked against the item tables) before the first
// plugin tick runs, so bought NPC styles were dropped (bald Jason after loading). This thread extends the tables
// as soon as the game has built them, with templates by group (the kit categories are not loaded yet); the tick
// later refines the templates by kit category, which only the shop preview and pose use.
std::atomic<bool> g_early_stop{false};
HANDLE g_early_thread = nullptr;

DWORD WINAPI early_extension_thread(void* param)
{
    const uintptr_t image_base = reinterpret_cast<uintptr_t>(param);
    const DbTable& t = kDbTables[2];
    if (std::memcmp(reinterpret_cast<const void*>(image_base + t.check_rva), t.check, sizeof t.check) != 0)
        return 0;
    uint16_t last = 0;
    int steady = 0;
    for (int i = 0; i < 1800 && !g_early_stop.load(); ++i, Sleep(100)) { // up to 3 minutes
        auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
        if (!db || !readable(db, t.count_off + 2))
            continue;
        const uint16_t n = *reinterpret_cast<const uint16_t*>(db + t.count_off);
        steady = (n == last && n > 1000) ? steady + 1 : 0;
        last = n;
        if (steady < 5)
            continue;
        size_t total = 0;
        work_out_style_templates(image_base, total, false);
        if (total == 0)
            continue;
        if (g_log)
            g_log("start: NPC style templates by group: " + std::to_string(total) + " of " +
                  std::to_string(std::size(kVirtualStyleKits)));
        extend_tables(image_base);
        return 0;
    }
    return 0;
}

} // namespace

// A saved game can be read before the start thread got to the tables (Vodka 2026-12-12 03:26: the save's NPC
// styles were looked up 1 s before the extension, the hairstyle and the nails were dropped from the inventory).
// Called from the item definition lookup when an NPC style is missing: extends the tables right there, on the
// thread that reads the save, so the lookup can be asked again.
bool extend_tables_on_lookup(uintptr_t image_base, uint32_t key)
{
    if (!image_base || g_tables[2].verified < 0)
        return false;
    std::lock_guard<SafeMutex> lock(g_extend_mutex);
    if (g_tables[2].db)
        return false; // done already: the key is not one the tables can hold
    static ULONGLONG last_try = 0;
    const ULONGLONG now = GetTickCount64();
    if (last_try && now - last_try < 200)
        return false;
    last_try = now;
    const DbTable& t = kDbTables[2];
    if (std::memcmp(reinterpret_cast<const void*>(image_base + t.check_rva), t.check, sizeof t.check) != 0)
        return false;
    auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
    if (!db || !readable(db, t.count_off + 2) || *reinterpret_cast<const uint16_t*>(db + t.count_off) <= 1000)
        return false;
    size_t total = 0;
    work_out_style_templates(image_base, total, false);
    if (total == 0)
        return false;
    if (g_log) {
        char line[200];
        std::snprintf(line, sizeof line,
                      "start: the game asked for NPC style %08X before the item tables were extended (a saved game "
                      "being read?): extended now, templates by group %zu",
                      static_cast<unsigned>(key), total);
        g_log(line);
    }
    extend_tables(image_base);
    return g_tables[2].db != nullptr;
}

void start_item_tables(uintptr_t image_base, void (*log)(const std::string&))
{
    g_log = log;
    if (!image_base || g_early_thread)
        return;
    g_early_stop = false;
    g_early_thread = CreateThread(nullptr, 0, &early_extension_thread, reinterpret_cast<void*>(image_base), 0, nullptr);
}

void stop_item_tables()
{
    if (!g_early_thread)
        return;
    g_early_stop = true;
    WaitForSingleObject(g_early_thread, 3000);
    CloseHandle(g_early_thread);
    g_early_thread = nullptr;
}

bool npc_style_has_own_ui_data(uint32_t key)
{
    if (!g_ui_data_own.load(std::memory_order_relaxed))
        return false;
    const TableState& st = g_tables[kUiTable];
    const DbTable& t = kDbTables[kUiTable];
    if (!st.db)
        return false;
    const uint8_t* arr = *reinterpret_cast<const uint8_t* const*>(st.db + t.ptr_off);
    const size_t n = *reinterpret_cast<const uint16_t*>(st.db + t.count_off);
    return arr && find_entry(arr, n, t.stride, key) != nullptr;
}

bool ui_text_labels(uintptr_t image_base, uint32_t item, uint32_t& name, uint32_t& title)
{
    name = title = 0;
    if (!image_base)
        return false;
    auto* db = *reinterpret_cast<const uint8_t**>(image_base + 0x0ABB75A0u);
    if (!db || !readable(db, 0x120))
        return false;
    const uint8_t* arr = *reinterpret_cast<const uint8_t* const*>(db + 0x110);
    const size_t n = *reinterpret_cast<const uint16_t*>(db + 0x118);
    if (!arr || !n || !readable(arr, n * 0x30))
        return false;
    const uint8_t* e = find_entry(arr, n, 0x30, item);
    if (!e)
        return false;
    const auto* labels = *reinterpret_cast<const UiLabel* const*>(e + 0x10);
    const uint16_t count = *reinterpret_cast<const uint16_t*>(e + 0x18);
    if (!labels || !count || count > 8 || !readable(labels, count * sizeof(UiLabel)))
        return false;
    uint32_t line = 0;
    for (uint16_t i = 0; i < count; ++i) {
        if (!labels[i].values || !labels[i].count || !readable(labels[i].values, 4))
            continue;
        const uint32_t v = labels[i].values[0];
        if (labels[i].type == kUiName)
            name = v;
        else if (labels[i].type == kUiTitle)
            title = v;
        else if (labels[i].type == kUiLine)
            line = v;
    }
    if (!name)
        name = line;
    return name || title;
}

void set_kit_dump_path(const std::wstring& path) { g_kit_dump_path = path; }

// Developer: the UI data of an item (name, image ...) as it lies in object B: +0x110 entries (48 bytes, sorted by
// key), +0x118 u16 count. Logged as hex, with what its pointers point to.
void developer_dump_ui_entry(uintptr_t image_base, uint32_t key)
{
    auto* db = *reinterpret_cast<const uint8_t**>(image_base + 0x0ABB75A0u);
    if (!g_log || !db || !readable(db, 0x120))
        return;
    const uint8_t* arr = *reinterpret_cast<const uint8_t* const*>(db + 0x110);
    const size_t n = *reinterpret_cast<const uint16_t*>(db + 0x118);
    char line[400];
    if (!arr || !n || !readable(arr, n * 0x30)) {
        g_log("dev: item UI data table not readable");
        return;
    }
    auto hex = [&](const char* what, const uint8_t* p, size_t bytes) {
        int at = std::snprintf(line, sizeof line, "dev: UI data %08X %s:", key, what);
        for (size_t i = 0; i < bytes && at < static_cast<int>(sizeof line) - 12; i += 4)
            at += std::snprintf(line + at, sizeof line - at, " %08X", *reinterpret_cast<const uint32_t*>(p + i));
        g_log(line);
    };
    for (size_t i = 0; i < n; ++i) {
        const uint8_t* e = arr + i * 0x30;
        if (*reinterpret_cast<const uint32_t*>(e) != key)
            continue;
        hex("entry", e, 0x30);
        const auto* labels = *reinterpret_cast<const UiLabel* const*>(e + 0x10);
        const uint16_t count = *reinterpret_cast<const uint16_t*>(e + 0x18);
        if (labels && count && count <= 8 && readable(labels, count * sizeof(UiLabel)))
            for (uint16_t l = 0; l < count; ++l) {
                const bool ok = labels[l].values && labels[l].count && readable(labels[l].values, 4);
                std::snprintf(line, sizeof line, "dev: UI data %08X label type %08X = %08X", key, labels[l].type,
                              ok ? labels[l].values[0] : 0);
                g_log(line);
            }
        const uint8_t* images = *reinterpret_cast<const uint8_t* const*>(e + 0x20);
        if (images && readable(images, 0x30))
            hex("image", images, 0x30);
        return;
    }
    std::snprintf(line, sizeof line, "dev: UI data %08X: no entry (%zu entries in the table)", key, n);
    g_log(line);
}

// Developer: which item's UI data holds `key` among its pictures (three 64-bit values each), and in which place.
void developer_find_picture_key(uintptr_t image_base, uint64_t key, uint32_t texture)
{
    auto* db = *reinterpret_cast<const uint8_t**>(image_base + 0x0ABB75A0u);
    if (!g_log || !db || !readable(db, 0x120))
        return;
    const uint8_t* arr = *reinterpret_cast<const uint8_t* const*>(db + 0x110);
    const size_t n = *reinterpret_cast<const uint16_t*>(db + 0x118);
    if (!arr || !n || !readable(arr, n * 0x30))
        return;
    char line[300];
    size_t with_pictures = 0;
    for (size_t i = 0; i < n; ++i) {
        const uint8_t* e = arr + i * 0x30;
        const auto* images = *reinterpret_cast<const uint64_t* const*>(e + 0x20);
        const uint16_t count = *reinterpret_cast<const uint16_t*>(e + 0x28);
        if (!images || !count || count > 16 || !readable(images, count * 24u))
            continue;
        ++with_pictures;
        for (size_t q = 0; q < count * 3u; ++q)
            if (images[q] == key && (!texture || static_cast<uint32_t>(images[q / 3 * 3]) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3 + 1]) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3 + 2]) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3] >> 32) == texture ||
                                     static_cast<uint32_t>(images[q / 3 * 3 + 2] >> 32) == texture)) {
                const uint64_t* im = images + q / 3 * 3;
                std::snprintf(line, sizeof line,
                              "dev: picture key %016llX is value %zu of picture %zu (of %u) of item %08X: %016llX %016llX %016llX",
                              static_cast<unsigned long long>(key), q % 3, q / 3, count,
                              *reinterpret_cast<const uint32_t*>(e), static_cast<unsigned long long>(im[0]),
                              static_cast<unsigned long long>(im[1]), static_cast<unsigned long long>(im[2]));
                g_log(line);
                return;
            }
    }
    std::snprintf(line, sizeof line, "dev: picture key %016llX is in no item's UI data (%zu of %zu items have pictures)",
                  static_cast<unsigned long long>(key), with_pictures, n);
    g_log(line);
}

// 0.32.224 research (Nico 2026-12-13: "do exactly what the game does"; the game's own purchase does not un-wear the
// old NPC make-up nor wear the new one, a game make-up's does): every table entry of the make-up template, of game
// make-ups and of NPC make-ups as hex, to see which fields the copies share with the template.
void dump_entry(size_t k, uint32_t key, const char* what)
{
    const TableState& st = g_tables[k];
    const DbTable& t = kDbTables[k];
    if (!st.db || !st.array)
        return;
    const uint16_t n = *reinterpret_cast<const uint16_t*>(st.db + t.count_off);
    const uint8_t* arr = *reinterpret_cast<uint8_t* const*>(st.db + t.ptr_off);
    const uint8_t* e = arr ? find_entry(arr, n, t.stride, key) : nullptr;
    std::string line = std::string("item entry ") + t.name + " " + what + " ";
    char b[16];
    std::snprintf(b, sizeof b, "%08X:", key);
    line += b;
    if (!e) {
        g_log(line + " none");
        return;
    }
    for (size_t i = 0; i + 4 <= t.stride; i += 4) {
        std::snprintf(b, sizeof b, " %08X", *reinterpret_cast<const uint32_t*>(e + i));
        line += b;
    }
    g_log(line);
}

// 0.32.226 (Nico 07:06: record everything in one go): per kind of style (group and page), up to 3 game items of
// that page, the templates the NPC styles of the page use (up to 3) and 3 NPC styles, in all four tables.
void dump_makeup_entries()
{
    const std::vector<VirtualPair> pairs = known_virtual_pairs();
    std::unordered_map<uint32_t, uint32_t> tmpl_of;
    for (const VirtualPair& p : pairs)
        tmpl_of.emplace(p.key, p.tmpl);
    struct Kind {
        std::vector<uint32_t> game, tmpl, npc;
    };
    std::map<uint32_t, Kind> kinds; // group << 8 | sub_page
    auto add = [](std::vector<uint32_t>& v, uint32_t k) {
        if (v.size() < 3 && std::find(v.begin(), v.end(), k) == v.end())
            v.push_back(k);
    };
    auto game_item = [&](const AppearanceItem& a) {
        if (!is_virtual_item(a.hash))
            add(kinds[(static_cast<uint32_t>(a.group) << 8) | a.sub_page].game, a.hash);
    };
    for (const AppearanceItem& a : kAppearanceItems)
        game_item(a);
    for (const AppearanceItem& a : kExtraTemplateItems)
        game_item(a);
    for (const AppearanceItem& v : kVirtualStyleKits) {
        const uint32_t k = (static_cast<uint32_t>(v.group) << 8) | v.sub_page;
        const auto t = tmpl_of.find(v.hash);
        if (t == tmpl_of.end())
            continue;
        add(kinds[k].tmpl, t->second);
        add(kinds[k].npc, v.hash);
    }
    g_log("item entry research: " + std::to_string(kinds.size()) + " kinds of style (group/page)");
    for (const auto& [k, kind] : kinds) {
        if (kind.npc.empty())
            continue;
        char head[96];
        std::snprintf(head, sizeof head, "item entry research: group %u page %u", k >> 8, k & 0xFF);
        g_log(head);
        for (size_t t = 0; t < std::size(kDbTables); ++t) {
            for (uint32_t g : kind.game)
                dump_entry(t, g, "game");
            for (uint32_t g : kind.tmpl)
                dump_entry(t, g, "template");
            for (uint32_t g : kind.npc)
                dump_entry(t, g, "NPC");
        }
    }
}

void item_tables_tick(uintptr_t image_base)
{
    if (!image_base)
        return;
    g_image_for_costs = image_base;
    if (!g_templates_worked_out) {
        if (!g_first_try_ms)
            g_first_try_ms = GetTickCount64();
        // The kit data streams in during the first seconds: wait until the kit-category matches stop growing.
        static size_t last_by_cat = SIZE_MAX;
        static int steady = 0;
        size_t total = 0;
        const size_t by_cat = work_out_style_templates(image_base, total, true);
        const bool timed_out = GetTickCount64() - g_first_try_ms >= 30000;
        steady = (by_cat == last_by_cat && by_cat > 0) ? steady + 1 : 0;
        last_by_cat = by_cat;
        if (steady < 3 && !timed_out)
            return;
        g_templates_worked_out = true;
        if (g_log)
            g_log("NPC style templates worked out from the game data: " + std::to_string(total) + " of " +
                  std::to_string(std::size(kVirtualStyleKits)) + " (" + std::to_string(by_cat) +
                  " by kit category)");
        if (!g_kit_dump_path.empty())
            dump_kit_store(image_base, g_kit_dump_path.c_str());
    }
    extend_tables(image_base);
    static bool dumped = false;
    if (!dumped && g_log && g_tables[2].array) {
        dumped = true;
        dump_makeup_entries();
    }
}

size_t give_npc_piercings_material(uintptr_t image_base, uint32_t material, size_t* in_store)
{
    if (in_store)
        *in_store = 0;
    if (!material || std::memcmp(reinterpret_cast<const void*>(image_base + kKitLookupRva), kKitLookupCheck,
                                 sizeof kKitLookupCheck) != 0)
        return 0;
    static std::unordered_set<uint32_t> piercings;
    if (piercings.empty())
        for (const AppearanceItem& a : kVirtualStyleKits)
            if (a.group == StyleGroup::Piercings && !is_reset_item(a.hash))
                piercings.insert(a.hash);
    auto* stores = *reinterpret_cast<uint8_t**>(image_base + kKitStoresRva);
    if (!stores || !readable(stores, 0x30))
        return 0;
    size_t changed = 0, found = 0;
    uint8_t* region_from = nullptr;
    uint8_t* region_to = nullptr;
    for (int st = 0; st < 32; ++st) {
        const uint8_t* store = stores + st * 0x30;
        if (!readable(store, 0x30) || store[0x28] != 1)
            break;
        uint8_t* records = *reinterpret_cast<uint8_t* const*>(store + 0x10);
        const uint32_t groups = *reinterpret_cast<const uint32_t*>(store + 0x18);
        const uint8_t* ctrl = *reinterpret_cast<uint8_t* const*>(store + 0x20);
        if (!records || !ctrl || !groups || groups > (1u << 20) || !readable(ctrl, size_t(groups) * 0xD0))
            break;
        for (uint32_t g = 0; g < groups; ++g) {
            const uint8_t* grp = ctrl + size_t(g) * 0xD0;
            for (int i = 0; i < 16; ++i) {
                if (grp[i] & 0x80)
                    continue;
                const uint8_t* slot = grp + 0x10 + i * 12;
                const uint32_t hash = *reinterpret_cast<const uint32_t*>(slot);
                if (!piercings.count(hash))
                    continue;
                uint8_t* rec = records + size_t(*reinterpret_cast<const uint32_t*>(slot + 4)) * 0x58;
                if (rec < region_from || rec + 0x58 > region_to) {
                    MEMORY_BASIC_INFORMATION mbi{};
                    region_from = region_to = nullptr;
                    if (readable(rec, 0x58) && VirtualQuery(rec, &mbi, sizeof mbi) &&
                        (mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE))) {
                        region_from = static_cast<uint8_t*>(mbi.BaseAddress);
                        region_to = region_from + mbi.RegionSize;
                    }
                    if (!region_from)
                        continue;
                }
                if (*reinterpret_cast<const uint32_t*>(rec) != hash)
                    continue; // not the record layout this was made for
                ++found;
                auto* mat = reinterpret_cast<uint32_t*>(rec + 0x24);
                if (*mat == 0) {
                    *mat = material;
                    ++changed;
                }
            }
        }
    }
    if (in_store)
        *in_store = found;
    return changed;
}

} // namespace extshops
