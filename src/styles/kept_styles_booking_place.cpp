// Where booked styles go in the inventory (dev.75): the shops' appearance slot under the inventory's parent instance,
// like the game's own purchases, so the worn mark sticks and the save holds them as worn. Plus the developer's test
// of a refused tattoo put on alone (tattoo_alone.request).
#include "styles/kept_styles_internal.hpp"
#include "game/game_call_mark.hpp"
#include "dev/dev_triggers.hpp"

#include <windows.h>

namespace extshops {

namespace {

constexpr uint32_t kAppearanceSlot = 0x05A6C39Du; // the slot every purchase record of the shops names

struct KnownPlace {
    uint32_t inventory = 0;
    uint32_t from_item = 0;
    BookPlace place;
};

KnownPlace g_place; // the parent found last (one per inventory: the appearance wrapper's parent)

std::string guid_text(const uint64_t (&g)[2])
{
    char b[48];
    std::snprintf(b, sizeof b, "%llX:%llX", static_cast<unsigned long long>(g[0]),
                  static_cast<unsigned long long>(g[1]));
    return b;
}

// The parent instance of a game item the player wears that sits in the appearance slot: the game put it there with
// its own purchase or dressing, so it is the place the shops use.
bool find_place_from_worn_game_item(uint32_t inventory, KnownPlace& found)
{
    const EntityHandle ped{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    std::vector<uint32_t> on, parts;
    if (!ped.valid() || !ped_worn_kits(ped, on, parts))
        return false;
    for (const uint32_t kit : on) {
        if (is_virtual_item(kit))
            continue;
        uint64_t guid[2], parent[2];
        if (inventory_guid_and_parent(inventory, kit, kAppearanceSlot, guid, parent) && (parent[0] || parent[1])) {
            found.inventory = inventory;
            found.from_item = kit;
            found.place.parent[0] = parent[0];
            found.place.parent[1] = parent[1];
            found.place.slot = kAppearanceSlot;
            return true;
        }
    }
    return false;
}

} // namespace

const BookPlace* appearance_place(uint32_t inventory)
{
    if (!g_options.developer || !inventory)
        return nullptr; // dev.75: the new place only with developer=1 until a test proved it
    if (g_place.inventory != inventory) {
        KnownPlace found;
        if (!find_place_from_worn_game_item(inventory, found)) {
            log("booking: no worn game item of inventory %08X sits in the appearance slot %08X: booked by pathset",
                inventory, kAppearanceSlot);
            return nullptr;
        }
        g_place = found;
        log("booking: appearance parent of inventory %08X is %s (read from the worn game item %08X, slot %08X)",
            inventory, guid_text(g_place.place.parent).c_str(), g_place.from_item, kAppearanceSlot);
    }
    return &g_place.place;
}

void forget_appearance_place() { g_place = KnownPlace{}; }

void log_item_places(uint32_t inventory, const std::vector<uint32_t>& items)
{
    for (const uint32_t item : items) {
        uint64_t guid[2], parent[2];
        std::string where;
        for (const uint32_t slot : {kAppearanceSlot, 0u}) {
            const bool found = inventory_guid_and_parent(inventory, item, slot, guid, parent);
            where += slot ? " | appearance slot: " : " | any slot: ";
            where += found ? "guid " + guid_text(guid) + " parent " + guid_text(parent) : std::string("not found");
        }
        log("booking: place of %08X in inventory %08X: count %u, equipped %d%s", item, inventory,
            inventory_item_count(inventory, item), inventory_item_equipped(inventory, item), where.c_str());
    }
}

namespace {

// Developer: plugins\ExtendedShops\tattoo_alone.request with kit keys (hex): every other NPC tattoo comes off the
// player's look and only these go on, 3 s later the log says whether the game kept them. Answers whether the game
// refuses a kit as such or only beside the other tattoos (Lucia's 3 refused tattoos, 2026-12-15). The look check
// puts the kept look back afterwards as usual.
struct TattooTest {
    std::vector<uint32_t> kits;
    uint64_t check_at = 0;
};

TattooTest g_tattoo_test;

std::vector<uint32_t> read_request_kits(const wchar_t* name)
{
    const size_t slash = g_file.find_last_of(L"\\/");
    const std::wstring path = (slash == std::wstring::npos ? std::wstring() : g_file.substr(0, slash + 1)) + name;
    std::vector<uint32_t> kits;
    std::FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return kits;
    unsigned v = 0;
    while (std::fscanf(f, "%x", &v) == 1)
        if (v)
            kits.push_back(v);
    std::fclose(f);
    DeleteFileW(path.c_str());
    return kits;
}

void start_tattoo_test(const std::vector<uint32_t>& kits)
{
    const EntityHandle ped{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    std::vector<uint32_t> on, parts;
    if (!ped.valid() || !ped_worn_kits(ped, on, parts)) {
        log("tattoo test: the player cannot be read");
        return;
    }
    const uint32_t coll = request_outfit_collection();
    if (!coll || !copy_ped_to_collection(ped, coll)) {
        log("tattoo test: no outfit collection");
        if (coll)
            release_outfit_collection(coll);
        return;
    }
    size_t taken = 0;
    for (const uint32_t k : on)
        if (is_virtual_tattoo(k) && std::find(kits.begin(), kits.end(), k) == kits.end() &&
            remove_collection_item(coll, k))
            ++taken;
    std::string in;
    for (const uint32_t k : kits) {
        char b[24];
        std::snprintf(b, sizeof b, " %08X:%s", k, insert_kit(coll, k) ? "in" : "NOT in");
        in += b;
    }
    if (!load_outfit_collection(coll)) {
        release_outfit_collection(coll);
        log("tattoo test: the game did not take the look");
        return;
    }
    log("tattoo test: %zu other NPC tattoos taken off, put on alone:%s", taken, in.c_str());
    g_tattoo_test.kits = kits;
    g_tattoo_test.check_at = GetTickCount64() + 3000;
}

void finish_tattoo_test()
{
    const EntityHandle ped{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    std::vector<uint32_t> on, parts;
    std::string line;
    size_t tattoos = 0;
    if (ped.valid() && ped_worn_kits(ped, on, parts)) {
        for (const uint32_t k : on)
            tattoos += is_virtual_tattoo(k) ? 1 : 0;
        for (const uint32_t k : g_tattoo_test.kits) {
            char b[40];
            std::snprintf(b, sizeof b, " %08X:%s", k,
                          std::find(on.begin(), on.end(), k) != on.end() ? "worn" : "NOT worn");
            line += b;
        }
    }
    log("tattoo test after 3 s (%zu NPC tattoos on the player):%s", tattoos, line.c_str());
    g_tattoo_test = TattooTest{};
}

} // namespace

void tattoo_alone_tick()
{
    if (g_tattoo_test.check_at) {
        if (GetTickCount64() >= g_tattoo_test.check_at)
            finish_tattoo_test();
        return;
    }
    static uint64_t last = 0;
    const uint64_t now = GetTickCount64();
    if (!dev_triggers() || now - last < 2000)
        return;
    last = now;
    const std::vector<uint32_t> kits = read_request_kits(L"tattoo_alone.request");
    if (!kits.empty()) {
        const GameCallMark mark("styles", "tattoo test");
        start_tattoo_test(kits);
    }
}

} // namespace extshops
