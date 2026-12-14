#include "safe_lock.hpp"
#include "kept_styles.hpp"
#include "wide_trace.hpp"
#include "hair_variants.hpp"
#include "mod_gui.hpp"
#include "input_device.hpp"
#include "body_fit.hpp"
#include "sound_cue.hpp"
#include "notify.hpp"
#include "overlay_toast.hpp"
#include "shop_item_kinds.hpp"
#include "npc_outfits.hpp"
#include "item_tables.hpp"
#include "alert_dialog.hpp"
#include "game_image.hpp"
#include "mod_actions.hpp"
#include "native_hooks.hpp"
#include "style_themes.hpp"
#include "hair_types.hpp"
#include "hair_duplicates.hpp"
#include "hair_colour_families.hpp"
#include "native_aliases.hpp"
#include "start_message.hpp"
#include "portrait_refresh.hpp"

#include "appearance_items.hpp"
#include "game_calls.hpp"
#include "virtual_hair.hpp"
#include "virtual_items.hpp"
#include "virtual_styles.hpp"
#include "kit_probe_samples.hpp"
#include "npc_kit_categories.hpp"
#include "style_rigs.hpp"

#include <vise.hpp>
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <map>
#include <optional>
#include <random>
#include <thread>
#include <intrin.h>
#include <mutex>
#include <vector>

namespace extshops {
bool shop_menu_open();
bool tied_hair_blocks_store(EntityHandle ped, uint32_t model);
EntityHandle shop_ped();
namespace {

// 0.32.222: the looks the game builds behind a loading screen are no shop previews (2026-12-13 06:26: they made
// the wheel-portrait check think a shop menu was open, so neither character's portrait was redrawn: both bald)
std::atomic<bool> g_loading_now{false};
constexpr uint64_t kPurchaseWindowMs = 120000; // a purchase belongs to the preview at most this long before it
constexpr double kSettleSeconds = 4.0;         // after a load, the game dresses the player from the inventory first
constexpr double kLoadGiveUpSeconds = 5.0;
constexpr double kRetrySeconds = 15.0; // a kit that was not streamed in yet (face tattoos come with their NPCs)
constexpr int kMaxRetries = 3;
constexpr double kAfterDressSeconds = 2.0;   // the game dressed the player: wait this long, then put kept styles on
constexpr uint64_t kShopQuietMs = 8000;      // ... and only once no shop has previewed anything for this long
constexpr double kSecondRefreshSeconds = 15.0; // after a load: once more, for kits that were streamed in late
constexpr double kLookCheckSeconds = 2.0;    // how often the player's look is checked for the kept styles
constexpr int kLookCheckStrikes = 4;         // a check that still misses a style right after dressing is not trusted
constexpr size_t kMaxKeptPerCharacter = 64;

// Natives asked through VISE (simple answers; the outfit calls go straight to the handlers, game_calls.cpp).
constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;   // PLAYER::PLAYER_PED_ID() -> Ped
constexpr uint64_t kGetEntityModel = 0x6DEF2C9A2589560Cull; // ENTITY::GET_ENTITY_MODEL(Entity) -> u32
constexpr uint64_t kLoadingScreen = 0x6F9A64F38E2B40A7ull;  // DLC::GET_IS_LOADING_SCREEN_ACTIVE() -> bool
constexpr uint64_t kInventoryOfPed = 0x5C09919CEC2DCB5Dull; // INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(Ped) -> i32
constexpr uint64_t kItemQuantity = 0x0368842118780FA2ull;   // INVENTORY::_INVENTORY_GET_ITEM_QUANTITY_WITH_ITEMID(inv, item, bool) -> i32

KeptStylesOptions g_options;
std::wstring g_file;
void (*g_log)(const std::string&) = nullptr;

std::atomic<uint32_t> g_last_kit{0};
std::atomic<uint64_t> g_last_kit_ms{0};
// The NPC make-up and the NPC nails bought last in the open shop menu: the menu builds its tiles again at the
// purchase, before the shop's ped wears the new style, so its tick would stay one purchase behind.
std::atomic<uint32_t> g_bought_makeup{0}, g_bought_nails{0};
std::atomic<uint64_t> g_bought_look_ms{0}; // when one of them was bought last (research: what the menu asks then)
std::atomic<bool> g_dressing{false}; // our own collection calls are running (the preview observer ignores them)
std::atomic<bool> g_other_char_dressing{false}; // 0.32.364: the mod dresses the other character's ped (no body fit for the played body)
std::atomic<bool> g_npc_guard_dressing{false}; // 0.32.334: the NPC guard's own collection calls (no body fit, no preview)

SafeMutex g_mutex;
std::map<uint32_t, std::vector<uint32_t>> g_kept; // ped model -> bought NPC style kits, oldest first
// Kept styles the random look gave (not bought, so no inventory holds them): per_save never leaves them out.
std::map<uint32_t, std::vector<uint32_t>> g_free; // guarded by g_mutex like g_kept
// ped model -> styles a remove tile took off the character although the inventory holds them (the game never gives
// a style up, and dresses the player from the inventory): the mod takes them off the look whenever they are back
// on it. Buying one again takes it off this list. Guarded by g_mutex.
std::map<uint32_t, std::vector<uint32_t>> g_off;
uint32_t g_pending_kit = 0;                       // passed the purchase check, waiting for the apply
uint64_t g_pending_ms = 0;
std::atomic<uint32_t> g_booked_kit{0};   // NPC style the transaction code looked up last (the item being bought)
std::atomic<uint64_t> g_booked_ms{0};
std::atomic<uint32_t> g_player_model{0};
std::atomic<uint64_t> g_player_lo{0}, g_player_hi{0}; // player ped handle, for the dressing observer
std::atomic<bool> g_player_dressed{false};            // the game put a look on the player since the last check
bool g_dirty = false;

template <typename... A>
void log(const char* fmt, A... a)
{
    if (!g_log)
        return;
    char line[200];
    std::snprintf(line, sizeof line, fmt, a...);
    g_log(line);
}

// ---- what a style replaces --------------------------------------------------------------------------------------

const AppearanceItem* find_in(const AppearanceItem* begin, const AppearanceItem* end, uint32_t kit)
{
    const auto* it = std::lower_bound(begin, end, kit, [](const AppearanceItem& a, uint32_t k) { return a.hash < k; });
    return it != end && it->hash == kit ? it : nullptr;
}

// Group and Z-ROX page of a style, nullptr when unknown.
bool describe(uint32_t kit, AppearanceItem& out)
{
    if (is_virtual_hair(kit)) {
        out = {kit, StyleGroup::Hair, 0};
        return true;
    }
    if (const AppearanceItem* a = find_in(std::begin(kVirtualStyleKits), std::end(kVirtualStyleKits), kit)) {
        out = *a;
        return true;
    }
    if (const AppearanceItem* a = find_in(std::begin(kAppearanceItems), std::end(kAppearanceItems), kit)) {
        out = *a;
        return true;
    }
    return false;
}

// Styles that sit in the same place on the body replace each other: one hairstyle, one beard, one hair colour ...
// Tattoos and piercings go by their kit category (the exact body position), the rest by Z-ROX group and page.
uint64_t slot_of(uint32_t kit)
{
    AppearanceItem a{};
    if (!describe(kit, a))
        return 0;
    if (a.group == StyleGroup::Tattoos || a.group == StyleGroup::Piercings) {
        const uint32_t cat = kit_category(kit);
        return cat ? (1ull << 40) | cat : 0;
    }
    return (2ull << 40) | (uint64_t(a.group) << 8) | a.sub_page;
}

// While a random look is on, the file keeps the look before it (0.32.22): what the random look gave never reaches
// the file, so neither a game start nor a save loaded later brings it back.
bool backup_lists_of(uint32_t model, std::vector<uint32_t>& kept, std::vector<uint32_t>& off);

std::unordered_set<uint32_t> g_rolled; // every NPC style a random look gave this session (never put back)
std::map<uint32_t, std::vector<uint32_t>> g_dropped_free; // "free" kits dropped at load: taken off the ped at a restore

void save_locked()
{
    std::string text = "; ExtendedShops: NPC styles bought per character (ped model, then style kit). Written by the mod.\n"
                       "; Delete the file to start over.\n";
    char line[40];
    std::map<uint32_t, std::vector<uint32_t>> kept_out = g_kept, off_out = g_off;
    for (const auto* m : {&g_kept, &g_off})
        for (const auto& [model, kits] : *m) {
            std::vector<uint32_t> k, o;
            if (backup_lists_of(model, k, o)) {
                kept_out[model] = k;
                off_out[model] = o;
            }
        }
    for (const auto& [model, kits] : kept_out)
        for (uint32_t k : kits) {
            std::snprintf(line, sizeof line, "%08X %08X\n", model, k);
            text += line;
        }
    if (!off_out.empty())
        text += "; \"off\": styles a remove tile took off the character (bought again = worn again).\n";
    for (const auto& [model, kits] : off_out)
        for (uint32_t k : kits) {
            std::snprintf(line, sizeof line, "off %08X %08X\n", model, k);
            text += line;
        }
    const std::wstring tmp = g_file + L".tmp";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    const BOOL ok = WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    CloseHandle(f);
    if (ok)
        MoveFileExW(tmp.c_str(), g_file.c_str(), MOVEFILE_REPLACE_EXISTING);
}

void load_locked()
{
    g_kept.clear();
    g_off.clear();
    g_free.clear();
    FILE* f = _wfopen(g_file.c_str(), L"r");
    if (!f)
        return;
    char line[128];
    while (std::fgets(line, sizeof line, f)) {
        unsigned model = 0, kit = 0;
        if (std::sscanf(line, "free %x %x", &model, &kit) == 2 && model && kit) {
            auto& kits = g_free[model];
            if (kits.size() < kMaxKeptPerCharacter && std::find(kits.begin(), kits.end(), kit) == kits.end())
                kits.push_back(kit);
            continue;
        }
        if (std::sscanf(line, "off %x %x", &model, &kit) == 2 && model && kit) {
            auto& kits = g_off[model];
            if (kits.size() < 4 * kMaxKeptPerCharacter && std::find(kits.begin(), kits.end(), kit) == kits.end())
                kits.push_back(kit);
            continue;
        }
        if (line[0] != ';' && std::sscanf(line, "%x %x", &model, &kit) == 2 && model && is_virtual_item(kit)) {
            auto& kits = g_kept[model];
            if (kits.size() < kMaxKeptPerCharacter && std::find(kits.begin(), kits.end(), kit) == kits.end())
                kits.push_back(kit);
        }
    }
    std::fclose(f);
    // "free" lines (0.32.13 to 0.32.19): styles a random look gave. They are no purchase: dropped (0.32.22).
    size_t dropped = 0;
    for (const auto& [model, kits] : g_free)
        if (const auto it = g_kept.find(model); it != g_kept.end())
            for (uint32_t kit : kits)
                if (const auto at = std::find(it->second.begin(), it->second.end(), kit); at != it->second.end()) {
                    it->second.erase(at);
                    g_dropped_free[model].push_back(kit);
                    g_rolled.insert(kit);
                    ++dropped;
                }
    if (!g_free.empty()) {
        g_free.clear();
        g_dirty = true;
        if (g_log)
            g_log("kept NPC styles: " + std::to_string(dropped) + " styles of an earlier random look dropped");
    }
}

// The NPC make-up / NPC nails bought last: the tick marks it worn in the inventory and the others of its kind not
// worn (the shop's tick on a tile is the inventory's worn mark; the game's own purchase takes the first owned
// style of the kind out, which for NPC styles is not the one worn; log of 2026-12-11 22:03). Guarded by g_mutex.
std::vector<uint32_t> g_used_up; // NPC styles the game used up (the shop's remove): the tick clears the shop's looks
uint32_t g_mark_kit = 0, g_mark_model = 0;
uint64_t g_mark_ms = 0;
int g_mark_pass = 0;
std::vector<uint32_t> g_use_up; // NPC make-ups and nails a newer one replaced (guarded by g_mutex)
uint32_t g_use_up_model = 0;
uint64_t g_use_up_ms = 0;

// A style was bought for the character: it replaces kept NPC styles of its slot, and is kept if it is one itself.
void note_bought(uint32_t model, uint32_t kit, bool rolled = false)
{
    const uint64_t slot = slot_of(kit);
    const bool npc = is_virtual_item(kit);
    std::lock_guard<SafeMutex> g(g_mutex);
    if (const auto off = g_off.find(model); off != g_off.end()) {
        const auto at = std::find(off->second.begin(), off->second.end(), kit);
        if (at != off->second.end()) {
            off->second.erase(at); // bought again: worn again
            g_dirty = true;
        }
    }
    auto& kits = g_kept[model];
    const size_t before = kits.size();
    // The game does not take an NPC make-up out of the inventory when another is bought (trace of 2026-12-11
    // 21:36: two held at once, the barber's "remove" then used up the older one): the tick does that.
    if (AppearanceItem a{}; slot && g_options.makeup_replace && describe(kit, a) &&
        (a.group == StyleGroup::Makeup || a.group == StyleGroup::Nails)) // nails stack the same way (Nico, 21:38)
    {
        // A game style bought after an NPC one: no NPC tile of that kind keeps the tick.
        // 0.32.278 (Nico: his own NPC make-up 160 was gone / came back during random): a random roll is no
        // purchase - no tick passes, nothing owned is used up (log 12:53:32: the roll's 8C73BF94 had the game use
        // up his bought C1F078D6), only the kept list changes (the backup puts it back)
        if (!rolled) {
            (a.group == StyleGroup::Makeup ? g_bought_makeup : g_bought_nails).store(npc ? kit : 0xFFFFFFFFu);
            g_bought_look_ms = GetTickCount64();
        }
        if (npc && !rolled) {
            g_mark_kit = kit;
            g_mark_model = model;
            g_mark_ms = GetTickCount64() + 1500;
            g_mark_pass = 0;
        }
        // One make-up, one set of nails at a time (Nico, 2026-12-11): the kept ones of the KIND go, whatever slot
        // their kits name. They stayed on the kept list before, so every look check put all of them back on
        // (log 22:17:41: four make-ups dressed again, and the shop's tick jumped back).
        const StyleGroup kind = a.group;
        for (uint32_t k : kits)
            if (AppearanceItem o{}; !rolled && k != kit && (slot_of(k) == slot || (describe(k, o) && o.group == kind))) {
                g_use_up.push_back(k);
                g_use_up_model = model;
                g_use_up_ms = GetTickCount64() + 1500;
            }
        kits.erase(std::remove_if(kits.begin(), kits.end(),
                                  [&](uint32_t k) {
                                      AppearanceItem o{};
                                      return k != kit && describe(k, o) && o.group == kind;
                                  }),
                   kits.end());
    }
    if (slot)
        kits.erase(std::remove_if(kits.begin(), kits.end(),
                                  [&](uint32_t k) { return k != kit && slot_of(k) == slot; }),
                   kits.end());
    if (npc && std::find(kits.begin(), kits.end(), kit) == kits.end() && kits.size() < kMaxKeptPerCharacter)
        kits.push_back(kit);
    if (kits.size() != before || npc) {
        g_dirty = true;
        log("bought %s style %08X for model %08X: %zu NPC styles kept", npc ? "NPC" : "real", kit, model, kits.size());
    }
    if (kits.empty())
        g_kept.erase(model);
}

EntityHandle player_ped(const vise::Host& host)
{
    vise::NativeCall c;
    if (host.invoke_native(kPlayerPedId, c) != VISE_OK)
        return {};
    const vise::NativeHandle h = c.return_handle();
    return {h.lo, h.hi};
}

uint32_t entity_model(const vise::Host& host, EntityHandle e)
{
    vise::NativeCall c;
    c.push_handle({e.lo, e.hi});
    return host.invoke_native(kGetEntityModel, c) == VISE_OK ? static_cast<uint32_t>(c.return_u64()) : 0;
}

bool loading_screen_active(const vise::Host& host)
{
    vise::NativeCall c;
    return host.invoke_native(kLoadingScreen, c) == VISE_OK && c.return_bool();
}

// Developer: names a part of the tick that took long.
struct SlowPart {
    const char* name;
    LARGE_INTEGER from;
    explicit SlowPart(const char* n) : name(n) { QueryPerformanceCounter(&from); tick_step(n); }
    ~SlowPart()
    {
        if (!g_options.developer)
            return;
        LARGE_INTEGER to, f;
        QueryPerformanceCounter(&to);
        QueryPerformanceFrequency(&f);
        const double ms = 1000.0 * static_cast<double>(to.QuadPart - from.QuadPart) / static_cast<double>(f.QuadPart);
        static int logged = 0;
        if (ms > 50.0 && logged < 60 && ++logged)
            log("dev: slow part of the tick: %s took %.0f ms", name, ms);
    }
};

// Developer diagnostics: how many of each kept style the player's inventory holds, logged when it changes. Shows
// whether a bought NPC style is in the inventory before saving and after loading.
void developer_watch_inventory(const vise::Host& host, EntityHandle ped, uint32_t model, bool loading)
{
    static std::map<uint32_t, int64_t> last;
    static int64_t last_inventory = -1;
    static bool was_loading = false;
    if (loading != was_loading) {
        was_loading = loading;
        log("dev: loading screen %s", loading ? "on" : "off");
        if (loading)
            developer_log_again();
    }
    if (!ped.valid() || !model)
        return;
    // 0.32.181: the first inventory questions right after the game is entered held the tick 5 s (HANG WATCH 18:10
    // and 19:02 local, step "inventory watch", Nico: freeze when entering the game): wait until the game has run
    // 30 s without a loading screen.
    {
        static uint64_t ready_since = 0;
        const uint64_t now_ms = GetTickCount64();
        if (loading) {
            ready_since = 0;
            return;
        }
        if (!ready_since)
            ready_since = now_ms;
        if (now_ms - ready_since < 30000)
            return;
    }
    std::vector<uint32_t> kits;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        const auto it = g_kept.find(model);
        if (it != g_kept.end())
            kits = it->second;
    }
    vise::NativeCall inv;
    inv.push_handle({ped.lo, ped.hi});
    if (host.invoke_native(kInventoryOfPed, inv) != VISE_OK)
        return;
    const int64_t inventory = inv.return_i32();
    if (inventory != last_inventory) {
        last_inventory = inventory;
        last.clear();
        log("dev: player inventory id %lld", static_cast<long long>(inventory));
    }
    {
        // The player's cash is an inventory item: a line whenever it changes tells what a purchase cost.
        static int64_t cash = -1;
        const int64_t now = inventory_item_count(static_cast<uint32_t>(inventory), 0x7C407083u);
        if (now != cash) {
            if (cash >= 0)
                log("dev: cash %lld -> %lld (%+lld)", static_cast<long long>(cash), static_cast<long long>(now),
                    static_cast<long long>(now - cash));
            else
                log("dev: cash %lld", static_cast<long long>(now));
            cash = now;
        }
    }
    for (uint32_t kit : kits) {
        vise::NativeCall q;
        q.push_i32(static_cast<int32_t>(inventory));
        q.push_u32(kit);
        q.push_bool(false);
        if (host.invoke_native(kItemQuantity, q) != VISE_OK)
            continue;
        const int64_t n = q.return_i32();
        const auto it = last.find(kit);
        if (it == last.end() || it->second != n) {
            last[kit] = n;
            log("dev: inventory %lld holds %lld of kept NPC style %08X", static_cast<long long>(inventory),
                static_cast<long long>(n), kit);
        }
    }
}

// ---- dressing the player ----------------------------------------------------------------------------------------

// Every style of the slot of a non-tattoo style (the real ones the game may have put on, other NPC ones).
void remove_slot_rivals(uint32_t coll, uint32_t kit, std::vector<uint32_t>* removed = nullptr)
{
    AppearanceItem a{};
    if (!describe(kit, a) || a.group == StyleGroup::Tattoos || a.group == StyleGroup::Piercings)
        return;
    auto take = [&](uint32_t other) {
        if (remove_collection_item(coll, other) && removed)
            removed->push_back(other);
    };
    auto rival = [&](const AppearanceItem& b) {
        if (b.hash != kit && b.group == a.group && b.sub_page == a.sub_page)
            take(b.hash);
    };
    for (const AppearanceItem& b : kAppearanceItems)
        rival(b);
    for (const AppearanceItem& b : kVirtualStyleKits)
        rival(b);
    if (a.group == StyleGroup::Hair && a.sub_page == 0)
        for (uint32_t h : kVirtualHairKits)
            if (h != kit)
                take(h);
}

enum class Dress { Idle, Settling, Loading };
Dress g_state = Dress::Idle;
double g_waited = 0.0;
uint32_t g_coll = 0;
OutfitRequest g_request{};
bool g_have_request = false;
EntityHandle g_dress_ped{};
EntityHandle g_last_ped{};
double g_since_watch = 0.0;
double g_since_save = 0.0;
std::atomic<bool> g_redress_asked{false};
std::atomic<bool> g_random_asked{false}; // the menu's random look
std::atomic<uint32_t> g_clear_asked{0}; // 0.32.161: style groups to take off (panel, X on a category)
std::atomic<uint32_t> g_clear_zone{0};   // ... only this tattoo zone (0 = all)
std::atomic<int> g_cam_preset{0}; // 0.32.141: index into kCamPresets
std::atomic<bool> g_loop_armed{false}; // 0.32.134 (Nico): the Loop row only sets the time, Randomize starts / stops
std::atomic<bool> g_random_loop{false};  // ... again every loop_seconds until switched off
RandomLookOptions g_random;
// 0.32.17: random mode (menu toggle "Random look"): the look before it is kept in a backup and comes back when the
// mode is switched off. The backup is in RandomLookBackup.txt too, so a game start or hot reload brings it back.
std::atomic<bool> g_random_on{false};
std::atomic<int> g_random_what{0}; // RandomWhat
std::atomic<bool> g_restore_asked{false};
void (*g_random_state_changed)(bool on, bool loop) = nullptr; // the menu's toggles follow the controller
int g_retries_left = 0;  // more tries after a dressing that could not take every kept style
double g_retry_at = 0.0; // seconds until that try, 0 = none
double g_refresh_at = 0.0; // seconds until the look is loaded again, 0 = none
bool g_tidied = false; // the once-per-session tidy of older NPC make-ups and nails
double g_tidy_wait = 0.0;
int g_start_refresh = 0; // 0 = no load seen, 1 = waiting for the NPC outfits after the first load, 2 = done
double g_start_wait = 0.0;
bool g_after_load = false; // the settling follows a loading screen or a new player ped
std::vector<uint32_t> g_not_streamed; // kept styles the last dressing could not insert (the check skips them)
double g_since_look_check = 0.0;
// 0.32.196 (Nico 20:26: bald in the barber chair after Remove Makeup): after the shop's remove or a purchase the
// game dresses the player again from the inventory, without NPC styles the mod keeps on; checked once, in the menu.
std::atomic<uint64_t> g_chair_check_at{0};
bool g_kit_probe_running = false; // self-test 13 dresses the player: the look check waits
bool g_just_dressed = false; // the next look check follows our own dressing
int g_look_strikes = 0;
bool g_look_check_off = false;

// Styles the next dressing takes out of the look (the shops' "remove the mod's styles" tile). Script thread only.
std::vector<uint32_t> g_take_off;
// 0.32.360: kept styles parked off a ped (per ped model) until their slots took the fitted file: every "which kept
// styles should the ped wear" answer leaves them out (filter_by_save). Before, the dressing that followed the
// take-off put the kept style straight back into the same look, so the parking never took anything off.
SafeMutex g_parked_mutex;
std::unordered_map<uint32_t, std::vector<uint32_t>> g_parked_now;
void set_parked(uint32_t model, const std::vector<uint32_t>& kits)
{
    std::lock_guard<SafeMutex> g(g_parked_mutex);
    if (kits.empty())
        g_parked_now.erase(model);
    else
        g_parked_now[model] = kits;
}
// Kits the next dressing puts into the look besides the kept styles (the player's own hair back after the tied-back
// hair of the studio's Head & Neck reached the player). Script thread only.
std::vector<uint32_t> g_put_on_extra;
// 0.32.67: while underwear only (or the random look) is on, the look is not written into the game's stored outfit
// (it went into the save stripped once).
std::atomic<bool> g_no_store{false};
std::atomic<int> g_random_include_gen{0}; // bumps when a kind is switched in or out of "Everything"
constexpr wchar_t kUnderwearMark[] = L"EXTSHOPS_UNDERWEAR_COLL";
std::atomic<int> g_underwear_want{-1}; // -1 nothing asked, 0 off, 1 on
bool g_underwear_on = false;            // script thread
uint32_t g_underwear_coll = 0;

std::atomic<uint32_t> g_remove_asked{0}; // the tile bought (mod_actions.hpp), 0 = none
std::atomic<uint32_t> g_inventory{0}; // the inventory id of the last purchase check

void finish_dressing()
{
    if (g_coll)
        release_outfit_collection(g_coll);
    g_coll = 0;
    g_have_request = false;
    g_state = Dress::Idle;
}

// Puts the kept styles of the player's character into a copy of their look and asks the game to load it.
bool wears(const std::vector<uint32_t>& on, const std::vector<uint32_t>& parts, uint32_t kit);
std::vector<uint32_t> g_test_styles; // developer self-test: put on like kept styles while it runs

// The list of kept styles is one per model, not per save: a style this save's inventory does not hold is another
// save's and is left out ([Developer] per_save=1). What the inventory says about each style is logged whenever it
// changes (`tell`). Everything that asks "which kept styles should the ped wear" goes through here, the look check
// too: it took a left-out style for one "taken off" and raised a false "another mod" alarm (2026-12-11 20:31).
// A grill of the studio's list was shown in this shop visit (set by the previews), and the first dressing of the
// player after the menu closed is to check whether a kept NPC grill was taken off there.
std::atomic<bool> g_grill_previewed{false};
std::atomic<bool> g_grill_check_due{false};
SafeMutex g_not_held_mutex;
std::unordered_map<uint32_t, std::vector<uint32_t>> g_not_held; // per model: kept styles this save does not hold

void filter_by_save(uint32_t model, std::vector<uint32_t>& kits, bool tell)
{
    {
        std::lock_guard<SafeMutex> g(g_parked_mutex);
        if (const auto it = g_parked_now.find(model); it != g_parked_now.end())
            std::erase_if(kits, [&](uint32_t k) { return std::find(it->second.begin(), it->second.end(), k) != it->second.end(); });
    }
    const uint32_t inv = model == 0x1545B75Du ? 0xC0000003u : model == 0x3F959856u ? 0xC0000002u : 0;
    if (!inv || kits.empty())
        return;
    static std::string last;
    std::string line;
    std::vector<uint32_t> held;
    std::vector<uint32_t> free;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        if (const auto it = g_free.find(model); it != g_free.end())
            free = it->second;
    }
    // Right after a shop menu in which grills were shown closed, the inventory tells what the player chose there: the
    // studio takes an owned grill off by unequipping it, and the ped loses it. The worn mark follows the ped, so it
    // reads "worn" again as soon as the mod puts the grill back on: this is the only moment it can be read (log of
    // 2026-12-12 10:32:08: grill F7B9C418 "1" after the studio, "1w" after the dressing; the 20 s rule of 0.32.9
    // never fired). [Developer] unworn_grillz=0 off.
    const bool grill_check = tell && g_options.unworn_grillz && model == g_player_model.load(std::memory_order_relaxed) &&
                             g_grill_check_due.exchange(false);
    std::vector<uint32_t> grill_off;
    for (uint32_t kit : kits) {
        const uint32_t n = inventory_item_count(inv, kit);
        if (AppearanceItem a{}; grill_check && n && describe(kit, a) && a.group == StyleGroup::Grills &&
                                !inventory_item_worn(inv, kit)) {
            grill_off.push_back(kit);
            continue;
        }
        const bool is_free = std::find(free.begin(), free.end(), kit) != free.end();
        if (tell) {
            char part[40];
            std::snprintf(part, sizeof part, " %08X:%u%s%s", kit, n, n && inventory_item_worn(inv, kit) ? "w" : "", is_free ? "f" : "");
            line += part;
        }
        if (n || is_free)
            held.push_back(kit);
    }
    if (tell && line != last) {
        last = line;
        log("kept styles of model %08X against this save's inventory %08X (style:count, w = worn there):%s%s", model,
            inv, line.c_str(), g_options.per_save ? " -- styles with count 0 are not put on" : "");
    }
    {
        std::lock_guard<SafeMutex> g(g_not_held_mutex);
        std::vector<uint32_t>& gone = g_not_held[model];
        gone.clear();
        for (uint32_t kit : kits)
            if (std::find(held.begin(), held.end(), kit) == held.end())
                gone.push_back(kit);
    }
    if (!grill_off.empty()) {
        std::lock_guard<SafeMutex> g(g_mutex);
        if (const auto it = g_kept.find(model); it != g_kept.end()) {
            std::erase_if(it->second, [&](uint32_t k) { return std::find(grill_off.begin(), grill_off.end(), k) != grill_off.end(); });
            if (it->second.empty())
                g_kept.erase(it);
        }
        g_dirty = true;
    }
    for (uint32_t kit : grill_off) {
        std::erase(kits, kit);
        log("kept NPC grill %08X: not worn in the inventory after the studio (the player took it off): taken off the "
            "kept list, not put on again", kit);
    }
    if (g_options.per_save)
        kits = held;
}

// The same from what the last look check found, without asking the game: for places inside one of the game's own
// calls (a collection being filled), where another call into the game can wait for ever (freeze of 21:02, 0.27.48).
void filter_by_last_check(uint32_t model, std::vector<uint32_t>& kits)
{
    if (!g_options.per_save)
        return;
    std::lock_guard<SafeMutex> g(g_not_held_mutex);
    const auto it = g_not_held.find(model);
    if (it == g_not_held.end())
        return;
    std::erase_if(kits, [&](uint32_t kit) { return std::find(it->second.begin(), it->second.end(), kit) != it->second.end(); });
}

// The character wheel draws its portraits from the outfit the game stores per character (PERSCHAR). The game's
// scripts fill it from a copy of the ped's look after a change (_COPY_OUTFIT_COLLECTION_TO_PERSCHAR_OUTFIT), and the
// mod does the same for the played character a moment after its kept styles went on: single styles inserted into
// the stored outfit (0.27.46) left the portrait bald. The other character's stored outfit is not touched. Done once
// per character and list of styles in a game session; the stored outfit is part of the save.
// [Developer] wheel_look=0 switches it off.
uint64_t g_store_due = 0;
uint32_t g_store_model = 0;

void sync_stored_outfit(uint32_t model, const std::vector<uint32_t>& kits)
{
    if (!g_options.wheel_look || model != g_player_model.load(std::memory_order_relaxed))
        return;
    // Again whenever the list or the character changed, else once a minute at most (the game's scripts overwrite
    // the stored appearance after a switch of characters).
    static std::vector<uint32_t> last_kits;
    static uint32_t last_model = 0;
    static uint64_t last_ms = 0;
    const uint64_t now = GetTickCount64();
    if (model == last_model && kits == last_kits && now - last_ms < 60000)
        return;
    last_kits = kits;
    last_model = model;
    last_ms = now;
    g_store_model = model;
    g_store_due = GetTickCount64() + 3000;
}

void store_players_look(EntityHandle ped, uint32_t model)
{
    if (tied_hair_blocks_store(ped, model))
        return;
    if (g_no_store.load()) {
        log("stored outfit: not written while underwear only or the random look is on");
        return;
    }
    uint32_t who = 0, outfit = 0;
    const uint32_t stored = stored_outfit_of_player(&who, &outfit);
    if (model != g_store_model || !stored) {
        log("stored outfit: not written (model %08X, asked for %08X, character %08X, outfit %08X)", model,
            g_store_model, who, outfit);
        return;
    }
    const bool was_dressing = g_dressing.exchange(true);
    const uint32_t coll = request_outfit_collection();
    const bool copied = coll && copy_ped_to_collection(ped, coll);
    const bool written = copied && copy_collection_to_stored_outfit(who, coll, outfit);
    if (coll)
        release_outfit_collection(coll);
    // The appearance (hair, beard, tattoos ...) has a stored outfit of its own: after a switch of characters the
    // game's scripts fill it the same way (wheel trace of 2026-12-11 21:17:24), which is before the mod has put
    // the kept styles back on.
    const uint32_t looks = request_outfit_collection();
    const bool looks_copied = looks && copy_appearance_to_collection(ped, looks);
    const bool looks_written = looks_copied && copy_collection_to_stored_outfit(who, looks, kAppearanceOutfit);
    if (looks)
        release_outfit_collection(looks);
    g_dressing = was_dressing;
    log("stored outfit of character %08X (model %08X, outfit %08X): the player's look as worn now %s; appearance %s",
        who, model, outfit, written ? "written into it, for the wheel's portrait" : copied ? "could not be written" : "could not be copied",
        looks_written ? "written" : looks_copied ? "could not be written" : "could not be copied");
}

// Developer trace of the dressing, one line per step: after a freeze the last line names the step that never
// came back (freeze of 21:02 on 2026-12-11, right after a shop's menu closed).
template <typename... A>
void step(const char* fmt, A... a)
{
    if (!g_options.developer)
        return;
    char text[160];
    std::snprintf(text, sizeof text, fmt, a...);
    log("dev: dressing step: %s", text);
}

// 0.32.18: why the dressing that is running was started, for the player's message when it is done (nullptr: no
// message), and how many kept styles it puts on.
const char* g_dress_why = nullptr;
bool g_dress_quiet = false; // 0.32.213: the dressing running is the tied-hair swap (no kept-style checks after it)
size_t g_dress_put_on = 0;

bool is_base_lash_kit(uint32_t k) { return k == 0x1C25D5E8 || k == 0x5D08BCE5 || k == 0x5305781B || k == 0xD76E68C3; }
bool is_base_brow_kit(uint32_t k) { return k == 0xF63C8256 || k == 0x025F155A || k == 0x2E50B2E8 || k == 0xAACA11B0; }
// 1 = some kit of the list other than a base kit brings lashes, 2 = brows
uint8_t style_face_parts(const std::vector<uint32_t>& kits)
{
    std::vector<uint32_t> ask;
    for (uint32_t k : kits)
        if (!is_base_lash_kit(k) && !is_base_brow_kit(k))
            ask.push_back(k);
    uint8_t f = 0;
    for (uint8_t x : body_fit_face_parts(ask))
        f |= x;
    return f;
}

void start_dressing(EntityHandle ped, uint32_t model, bool refresh = false)
{
    const char* why = g_dress_why; // only for this dressing, and only once it really runs
    g_dress_why = nullptr;
    std::vector<uint32_t> kits;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        const auto it = g_kept.find(model);
        if (it != g_kept.end())
            kits = it->second;
    }
    step("start (model %08X)", model);
    filter_by_save(model, kits, true);
    step("inventory asked, %zu styles", kits.size());
    if (outfit_calls_ready())
        sync_stored_outfit(model, kits);
    kits.insert(kits.end(), g_test_styles.begin(), g_test_styles.end());
    if ((kits.empty() && !refresh) || !outfit_calls_ready())
        return;
    const std::vector<uint32_t> take_off = std::move(g_take_off);
    g_take_off.clear();
    const std::vector<uint32_t> put_extra = std::move(g_put_on_extra);
    g_put_on_extra.clear();
    size_t taken_off = 0;
    g_dressing = true;
    struct OtherChar {
        bool on;
        explicit OtherChar(bool o) : on(o) { if (on) g_other_char_dressing = true; }
        ~OtherChar() { if (on) g_other_char_dressing = false; }
    } other_char(model && g_player_model.load(std::memory_order_relaxed) && model != g_player_model.load(std::memory_order_relaxed));
    const uint32_t coll = request_outfit_collection();
    step("collection %08X", coll);
    size_t put_on = 0; // kept styles the player did not wear
    size_t worn = 0;
    bool copied = false;
    g_not_streamed.clear();
    // What the ped itself wears decides whether a style is on: the copy of the look can still list a style that
    // was taken off the ped.
    std::vector<uint32_t> on_ped, ped_parts;
    const bool ped_read = ped_worn_kits(ped, on_ped, ped_parts);
    step("ped read (%d)", int(ped_read));
    if (coll && copy_ped_to_collection(ped, coll)) {
        copied = true;
        step("ped copied");
        for (uint32_t kit : take_off)
            taken_off += remove_collection_item(coll, kit) ? 1 : 0;
        for (uint32_t kit : put_extra)
            if (!insert_kit(coll, kit)) {
                // 0.32.134: the studio bikini bottom (t9) never went on: a kit in its slot blocks it, that one goes
                remove_slot_rivals(coll, kit);
                const bool in2 = insert_kit(coll, kit);
                log("dressing: kit %08X did not go into the look, %s", kit, in2 ? "in after its slot was cleared" : "still not in (not loaded?)");
            }
        for (uint32_t kit : kits) {
            step("style %08X", kit);
            // Taking a style out tells whether the look held it (an insert of a style that is there fails too).
            const bool was_on = remove_collection_item(coll, kit) && (!ped_read || wears(on_ped, ped_parts, kit));
            if (!was_on)
                remove_slot_rivals(coll, kit);
            if (!insert_kit(coll, kit))
                g_not_streamed.push_back(kit);
            else if (was_on)
                ++worn;
            else
                ++put_on;
        }
    }
    // 0.32.344: a style of the new look that brings its own lashes/brows (NPC or game make-up): the base lash/brow
    // kits leave the look in this same load. base_face_tick did it afterwards, at most 3 times in 2 minutes: a few
    // random rolls in a row used that up and the double rows stayed (Nico 2026-12-13 21:13)
    size_t face_out = 0;
    if (copied) {
        std::vector<uint32_t> look = on_ped;
        look.insert(look.end(), kits.begin(), kits.end());
        look.insert(look.end(), put_extra.begin(), put_extra.end());
        std::erase_if(look, [&](uint32_t k) { return std::find(take_off.begin(), take_off.end(), k) != take_off.end(); });
        if (const uint8_t face = style_face_parts(look)) {
            for (uint32_t b : {0x1C25D5E8u, 0x5D08BCE5u, 0x5305781Bu, 0xD76E68C3u, 0xF63C8256u, 0x025F155Au, 0x2E50B2E8u, 0xAACA11B0u})
                if ((((face & 1) && is_base_lash_kit(b)) || ((face & 2) && is_base_brow_kit(b))) && remove_collection_item(coll, b))
                    ++face_out;
            if (face_out)
                log("dressing: the look has a style with its own %s: %zu base kits left out", face == 3 ? "lashes and brows" : face & 1 ? "lashes" : "brows", face_out);
        }
    }
    step("styles in, load asked");
    const bool taken = (put_on || face_out || (refresh && copied)) && load_outfit_collection(coll);
    step("load %s", taken ? "taken" : "not needed or refused");
    g_dressing = false;
    // Kits the game has not streamed in yet cannot be inserted: try again a little later.
    if (!g_not_streamed.empty() && g_retries_left > 0) {
        --g_retries_left;
        g_retry_at = kRetrySeconds;
    }
    if (!taken) {
        if (coll)
            release_outfit_collection(coll);
        if (put_on || !g_not_streamed.empty())
            log("dressing again: %zu of %zu kept NPC styles to put on, %zu not loaded by the game yet%s", put_on,
                kits.size() - worn, g_not_streamed.size(), put_on ? ", the game did not take the look" : "");
        return;
    }
    g_coll = coll;
    g_dress_ped = ped;
    g_waited = 0.0;
    g_state = Dress::Loading;
    log("%s: %zu kept NPC styles put on for model %08X (%zu already on)", refresh ? "look loaded again" : "dressing again",
        put_on, model, worn);
    g_dress_put_on = put_on;
    g_dress_why = why;
}

std::vector<uint32_t> g_seen_on; // kept styles the ped was seen wearing in this session (they can go on)

// The first kept style the player does not wear right now, 0 when all are on (or it cannot be told). The game
// dresses the player from the inventory in many places (after a purchase, a cut-scene, the wardrobe) without any
// script call to watch, so the ped itself is checked: its kit list must hold every kept style.
uint32_t missing_kept_style(EntityHandle ped, uint32_t model)
{
    std::vector<uint32_t> kits;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        const auto it = g_kept.find(model);
        if (it != g_kept.end())
            kits = it->second;
    }
    filter_by_save(model, kits, false);
    std::vector<uint32_t> on, parts;
    if (kits.empty() || !ped_worn_kits(ped, on, parts))
        return 0;
    uint32_t missing = 0;
    for (uint32_t kit : kits) {
        if (std::find(g_not_streamed.begin(), g_not_streamed.end(), kit) != g_not_streamed.end())
            continue;
        if (std::find(on.begin(), on.end(), kit) == on.end() && std::find(parts.begin(), parts.end(), kit) == parts.end()) {
            if (!missing)
                missing = kit;
        } else if (std::find(g_seen_on.begin(), g_seen_on.end(), kit) == g_seen_on.end()) {
            g_seen_on.push_back(kit);
        }
    }
    return missing;
}

// A style comes off the ped by its kits; for a real shop item those are not the item's key.
void take_style_off_ped(EntityHandle ped, uint32_t item)
{
    remove_kit_from_ped(ped, item);
    for (uint32_t kit : kits_of_item(item))
        if (kit != item)
            remove_kit_from_ped(ped, kit);
}

bool wears(const std::vector<uint32_t>& on, const std::vector<uint32_t>& parts, uint32_t kit)
{
    return kit && (std::find(on.begin(), on.end(), kit) != on.end() ||
                   std::find(parts.begin(), parts.end(), kit) != parts.end());
}

// The styles of the character's "off" list the player wears right now (the game dressed them from the inventory).
std::vector<uint32_t> off_styles_worn(EntityHandle ped, uint32_t model)
{
    std::vector<uint32_t> kits, worn;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        const auto it = g_off.find(model);
        if (it != g_off.end())
            kits = it->second;
    }
    std::vector<uint32_t> on, parts;
    if (kits.empty() || !ped_worn_kits(ped, on, parts))
        return worn;
    for (uint32_t kit : kits)
    {
        bool is_on = wears(on, parts, kit);
        for (uint32_t real : kits_of_item(kit))
            is_on = is_on || wears(on, parts, real);
        if (is_on)
            worn.push_back(kit);
    }
    return worn;
}

// Developer self-test ([Developer] self_test=1): one style of each kind is put on the player the way kept styles
// are, read back from the ped, taken off the way the shops' remove tiles do it, read back again, and the look from
// before is loaded again. Everything is logged; nothing is noted or booked.
bool style_on_ped(EntityHandle ped, uint32_t style)
{
    std::vector<uint32_t> on, parts;
    if (!ped_worn_kits(ped, on, parts))
        return false;
    bool is_on = wears(on, parts, style);
    for (uint32_t kit : kits_of_item(style))
        is_on = is_on || wears(on, parts, kit);
    return is_on;
}

// Self-test 13 (kit probe): kits of the game's kit store that are neither shop items nor known to the mod are put
// on the player one by one (kKitProbeSamples), each for kKitProbeHold seconds, with the player turned towards the
// camera and a hint naming the sample, so that a screenshot shows what each one is. Each sample replaces what the
// player wears of the same kit category. The log says whether the kit was in the store, went into the look and is
// on the ped. At the end the look from before is loaded again. Nothing is noted or booked.
void face_camera(const vise::Host& host, EntityHandle ped)
{
    static uint64_t rot = 0, heading = 0;
    if (!rot && (host.resolve_native_name("CAMERA::GET_GAMEPLAY_CAM_ROT", &rot) != VISE_OK || !rot))
        return;
    if (!heading && (host.resolve_native_name("ENTITY::SET_ENTITY_HEADING", &heading) != VISE_OK || !heading))
        return;
    vise::NativeCall r;
    r.push_i32(2);
    if (host.invoke_native(rot, r) != VISE_OK)
        return;
    const float yaw = r.return_vec3().z; // radians in this game
    vise::NativeCall h;
    h.push_handle(vise::NativeHandle{ped.lo, ped.hi});
    h.push_f32(yaw + 3.14159265f);
    host.invoke_native(heading, h);
}

void run_kit_probe(const vise::Host& host, EntityHandle ped)
{
    constexpr double kKitProbeHold = 6.0, kReadAfter = 3.0;
    constexpr size_t kCount = std::size(kKitProbeSamples);
    static int phase = 0; // 0 waiting, 1 samples, 2 look restored, 3 done
    static size_t next = 0;
    static double wait = 0.0;
    static uint32_t saved = 0, last_kit = 0;
    static bool read_back = true;
    if (phase == 3 || g_state != Dress::Idle || ms_since_last_preview() < kShopQuietMs || shop_menu_open())
        return;
    wait += 0.5;
    if (phase == 0) {
        if (wait < 20.0)
            return;
        saved = request_outfit_collection();
        if (!saved || !copy_ped_to_collection(ped, saved)) {
            log("kit probe: the look could not be saved, not run");
            phase = 3;
            return;
        }
        g_kit_probe_running = true;
        log("kit probe: %zu samples, %.0f s each; the player's look was saved", kCount, kKitProbeHold);
        phase = 1;
        wait = kKitProbeHold;
        return;
    }
    if (phase == 2) {
        if (wait >= 20.0) {
            g_kit_probe_running = false;
            phase = 3;
            log("kit probe: done");
        }
        return;
    }
    if (!read_back && wait >= kReadAfter) {
        read_back = true;
        std::vector<uint32_t> on, parts;
        const bool ok = ped_worn_kits(ped, on, parts);
        const KitProbeSample& s = kKitProbeSamples[next - 1];
        log("kit probe %zu/%zu: %08X (%s) on the player: %s (ped kit store knows it: %d; ped %s, %zu kits, %zu parts)",
            next, kCount, s.kit, s.group, ok && wears(on, parts, s.kit) ? "YES" : "no", kit_known_for_ped(ped, s.kit),
            ok ? "read" : "NOT readable", on.size(), parts.size());
    }
    if (wait < kKitProbeHold)
        return;
    wait = 0.0;
    if (next >= kCount) {
        g_dressing = true;
        const bool taken = load_outfit_collection(saved);
        g_dressing = false;
        if (taken) {
            g_coll = saved;
            g_dress_ped = ped;
            g_waited = 0.0;
            g_state = Dress::Loading;
        } else {
            release_outfit_collection(saved);
        }
        saved = 0;
        log("kit probe: all samples shown, the look from before %s", taken ? "is loaded again" : "could NOT be loaded");
        show_message(host, "ExtendedShops", "Kit test finished", 5.0f);
        phase = 2;
        return;
    }
    const KitProbeSample& s = kKitProbeSamples[next++];
    read_back = false;
    face_camera(host, ped);
    const bool in_store = kit_in_store_now(s.kit);
    const uint32_t category = kit_category(s.kit);
    int rivals = 0, removed = 0;
    bool inserted = false, taken = false;
    const uint32_t coll = request_outfit_collection();
    if (coll && copy_ped_to_collection(ped, coll)) {
        if (last_kit)
            remove_collection_item(coll, last_kit);
        std::vector<uint32_t> on, parts;
        if (category && ped_worn_kits(ped, on, parts))
            for (uint32_t kit : on)
                if (kit != s.kit && kit_category(kit) == category) {
                    ++rivals;
                    removed += remove_collection_item(coll, kit) ? 1 : 0;
                }
        inserted = insert_kit(coll, s.kit);
        g_dressing = true;
        taken = load_outfit_collection(coll);
        g_dressing = false;
    }
    if (taken) {
        g_coll = coll;
        g_dress_ped = ped;
        g_waited = 0.0;
        g_state = Dress::Loading;
    } else if (coll) {
        release_outfit_collection(coll);
    }
    last_kit = s.kit;
    log("kit probe %zu/%zu: %08X (%s): in the kit store %s, category %08X, %d worn kits of that category (%d taken out), "
        "put into the look %s, look %s",
        next, kCount, s.kit, s.group, in_store ? "yes" : "NO", category, rivals, removed, inserted ? "yes" : "NO",
        taken ? "handed to the game" : "NOT taken");
    char body[96];
    std::snprintf(body, sizeof body, "%zu/%zu  %08X  %s", next, kCount, s.kit, s.group);
    show_message(host, "Kit test", body, static_cast<float>(kKitProbeHold - 1.0));
}

void run_self_test(const vise::Host& host, EntityHandle ped, uint32_t model)
{
    struct TestStyle {
        uint32_t style;
        const char* what;
    };
    static const TestStyle kStyles[] = {
        {0x00F9E728u, "NPC nails"},        {0x5A5DFD5Bu, "NPC hairstyle"}, {0x01D2E4C8u, "NPC tattoo"},
        {0x8B570C29u, "Jason's beard item"}, {0x8FFBF352u, "salon nails item"},
    };
    if (g_options.self_test == 13) {
        run_kit_probe(host, ped);
        return;
    }
    if (g_options.self_test == 14) {
        // The random look without the menu: 15 s after the mod started, again at 55 s; each time the ped is read 6 s
        // later and every pick is checked on the player.
        static uint64_t started = 0;
        static int phase = 0;
        static std::vector<uint32_t> before;
        const uint64_t now = GetTickCount64();
        if (!started)
            started = now;
        const uint64_t t = (now - started) / 1000;
        if ((phase == 0 && t >= 15) || (phase == 2 && t >= 55)) {
            ++phase;
            {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (const auto it = g_kept.find(model); it != g_kept.end())
                    before = it->second;
            }
            log("self-test 14: t=%llu s: random look asked", static_cast<unsigned long long>(t));
            g_random_asked = true;
        } else if ((phase == 1 && t >= 21) || (phase == 3 && t >= 61)) {
            ++phase;
            std::vector<uint32_t> kept;
            {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (const auto it = g_kept.find(model); it != g_kept.end())
                    kept = it->second;
            }
            std::string line;
            size_t on = 0, all = 0;
            for (uint32_t kit : kept) {
                if (std::find(before.begin(), before.end(), kit) != before.end())
                    continue;
                ++all;
                const bool is_on = style_on_ped(ped, kit);
                on += is_on ? 1 : 0;
                char word[32];
                std::snprintf(word, sizeof word, " %08X:%s", kit, is_on ? "on" : "NOT ON");
                line += word;
            }
            std::vector<uint32_t> worn, parts;
            ped_worn_kits(ped, worn, parts);
            size_t old_on = 0;
            for (uint32_t kit : before)
                if (std::find(kept.begin(), kept.end(), kit) == kept.end() && style_on_ped(ped, kit))
                    ++old_on;
            log("self-test 14: t=%llu s: %zu of %zu new kept NPC styles on the player:%s; %zu replaced kept styles still "
                "on; the ped wears %zu kits", static_cast<unsigned long long>(t), on, all, line.c_str(), old_on, worn.size());
            if (phase == 4)
                log("self-test 14: done");
        }
        return;
    }
    if (g_options.self_test == 4) {
        // Which part of the mod's styles two shops at different places sell, asked twice each.
        static bool done = false;
        if (done)
            return;
        done = true;
        const uint32_t lists[][2] = {{0x1546FB62u, 0xE57D5A20u}, {0x1546FB62u, 0x7A9FF002u}, {0x50D3744Eu, 0xE57D5A20u}};
        const uint32_t places[] = {0x11111111u, 0x22222222u, 0x11111111u, 0u};
        for (const auto& l : lists)
            for (uint32_t place : places) {
                uint32_t sum = 0;
                const size_t n = styles_listed_at(l[0], l[1], place, &sum);
                log("self-test: list %08X of shop kind %08X at place %08X: %zu items, sum %08X", l[1], l[0], place, n, sum);
            }
        return;
    }
    if (g_options.self_test == 6) {
        // How many of the NPC styles the mod knows are in the game's kit store right now, by group (every 60 s).
        static uint64_t last = 0;
        if (last && GetTickCount64() - last < 60000)
            return;
        last = GetTickCount64();
        std::map<uint32_t, std::pair<uint32_t, uint32_t>> groups; // group -> there, all
        auto note = [&](uint32_t key, uint32_t group) {
            auto& g = groups[group];
            g.first += kit_in_store_now(key) ? 1 : 0;
            ++g.second;
        };
        for (uint32_t key : kVirtualHairKits)
            note(key, static_cast<uint32_t>(StyleGroup::Hair));
        for (const AppearanceItem& a : kVirtualStyleKits)
            note(a.hash, (static_cast<uint32_t>(a.group) << 8) | a.sub_page);
        uint32_t there = 0, all = 0;
        for (const auto& [group, g] : groups) {
            log("self-test 6: NPC styles of group %u page %u: %u of %u in the kit store", group >> 8, group & 0xFF, g.first, g.second);
            there += g.first;
            all += g.second;
        }
        log("self-test 6: %u of %u NPC styles are in the kit store now", there, all);
        return;
    }
    if (g_options.self_test == 10) {
        // Research: what the shop script's cost reader gets for an NPC style in both price modes, beside a game item.
        static bool done = false;
        if (done)
            return;
        done = true;
        const bool was_on = npc_style_prices_on(), was_range = npc_style_price_range_on();
        for (int pass = 0; pass < 2; ++pass) {
            set_npc_style_prices(true, pass == 0);
            log("self-test 10: %s", pass == 0 ? "prices from the range" : "prices of the style's own item");
            for (uint32_t item : {0x024914B8u, 0x024CF158u, 0x01D2E4C8u, 0x00F9E728u, 0x52459A07u, 0x1D013211u}) {
                uint64_t array = 0, buyable = 0;
                bool valid = false;
                const bool ok = buy_award_costs(item, &array, &valid, &buyable);
                uint64_t q[14] = {};
                SIZE_T got = 0;
                if (array > 0x10000)
                    ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(array), q, sizeof q, &got);
                std::string line;
                char word[20];
                for (uint64_t v : q) {
                    std::snprintf(word, sizeof word, " %llX", static_cast<unsigned long long>(v));
                    line += word;
                }
                log("self-test 10:   %08X award valid %d, buyable %llX, costs %s, array %llX ->%s", item, valid ? 1 : 0,
                    static_cast<unsigned long long>(buyable), ok ? "filled" : "NOT filled",
                    static_cast<unsigned long long>(array), line.c_str());
                // Each cost is four cells; cells 2 and 3 point at arrays (amounts, unlocks).
                for (int k = 0; k < 14; ++k) {
                    if (q[k] < 0x100000000ull || q[k] > 0x7FFFFFFFFFFFull)
                        continue;
                    uint64_t r[6] = {};
                    if (ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(q[k]), r, sizeof r, &got))
                        log("self-test 10:     [%d] %llX -> %llX %llX %llX %llX %llX %llX", k,
                            static_cast<unsigned long long>(q[k]), static_cast<unsigned long long>(r[0]),
                            static_cast<unsigned long long>(r[1]), static_cast<unsigned long long>(r[2]),
                            static_cast<unsigned long long>(r[3]), static_cast<unsigned long long>(r[4]),
                            static_cast<unsigned long long>(r[5]));
                }
            }
        }
        set_npc_style_prices(was_on, was_range);
        return;
    }
    if (g_options.self_test == 9) {
        // A purchase and a removal without a shop: an NPC hairstyle the inventory holds is put on and noted the way
        // a purchase does it, 25 s later the barber's remove tile is "bought". Every 3 s for two minutes: is the
        // style on the player, does the inventory hold it as worn (from that a barber builds its main menu's look).
        static uint64_t started = 0, last_line = 0;
        static uint32_t style = 0;
        static int phase = 0;
        const uint64_t now = GetTickCount64();
        if (!started)
            started = now;
        const uint64_t t = (now - started) / 1000;
        uint32_t inventory = g_inventory.load(std::memory_order_relaxed);
        if (!inventory)
            inventory = 0xC0000002u; // the player's, as every purchase check so far named it
        if (phase == 0 && t >= 10) {
            phase = 1;
            for (uint32_t s : {0x85A8FB3Cu, 0x15BE4B4Au})
                if (!style && inventory_item_count(inventory, s))
                    style = s;
            if (!style) {
                log("self-test 9: the inventory holds neither test hairstyle: nothing done");
                phase = 3;
                return;
            }
            int64_t answer = -1;
            const bool asked = put_on_inventory_item(inventory, style, &answer);
            note_bought(model, style);
            g_redress_asked = true;
            log("self-test 9: t=%llu s: NPC hairstyle %08X put on like a purchase (inventory %08X, equip %s, request %lld)",
                static_cast<unsigned long long>(t), style, inventory, asked ? "asked" : "not asked",
                static_cast<long long>(answer));
        }
        if (phase == 1 && t >= 35) {
            phase = 2;
            g_inventory.store(inventory, std::memory_order_relaxed);
            g_remove_asked = kResetActions[0].item;
            log("self-test 9: t=%llu s: the barber's remove tile %08X bought", static_cast<unsigned long long>(t),
                kResetActions[0].item);
        }
        if (phase >= 1 && phase < 3 && style && now - last_line >= 3000) {
            last_line = now;
            constexpr uint32_t kBuzzCut = 0x1D013211u;
            log("self-test 9: t=%llu s: %08X on the player %s, inventory holds %u, worn %s | buzz cut: on the player %s, inventory holds %u, worn %s",
                static_cast<unsigned long long>(t), style, style_on_ped(ped, style) ? "YES" : "no",
                inventory_item_count(inventory, style), inventory_item_worn(inventory, style) ? "YES" : "no",
                style_on_ped(ped, kBuzzCut) ? "YES" : "no", inventory_item_count(inventory, kBuzzCut),
                inventory_item_worn(inventory, kBuzzCut) ? "YES" : "no");
            if (t >= 150) {
                phase = 3;
                log("self-test 9: done");
            }
        }
        return;
    }
    if (g_options.self_test == 8) {
        // Research: what else a price carries. Each price's cell 3 names unlocks the shop script wants unlocked
        // before it counts the price (shared.cs func_378B5E); a style whose only price fails that cannot be bought.
        static bool done = false;
        if (done)
            return;
        done = true;
        const bool was_on = npc_style_prices_on(), was_range = npc_style_price_range_on();
        for (int pass = 0; pass < 2; ++pass) {
            set_npc_style_prices(true, pass == 0);
            uint32_t styles = 0, with_unlocks = 0, no_price = 0, shown = 0;
            auto look = [&](uint32_t key) {
                ++styles;
                const int n = item_cost_count(key);
                if (n <= 0) {
                    ++no_price;
                    return;
                }
                bool any = false;
                for (int i = 0; i < n && i < 3; ++i) {
                    uint64_t c[4] = {};
                    if (!item_shop_cost(key, i, c))
                        continue;
                    uint64_t q[6] = {};
                    SIZE_T got = 0;
                    if (c[3] > 0x10000)
                        ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(c[3]), q, sizeof q, &got);
                    const bool has = c[3] > 0x10000 && static_cast<uint32_t>(q[1]) != 0;
                    any = any || has;
                    if ((has && shown < 12) || styles <= 3) {
                        if (has)
                            ++shown;
                        log("self-test 8:   style %08X price %d of %d: %llX %llX %llX %llX | cell 3 -> %llX %llX %llX %llX %llX %llX",
                            key, i, n, static_cast<unsigned long long>(c[0]), static_cast<unsigned long long>(c[1]),
                            static_cast<unsigned long long>(c[2]), static_cast<unsigned long long>(c[3]),
                            static_cast<unsigned long long>(q[0]), static_cast<unsigned long long>(q[1]),
                            static_cast<unsigned long long>(q[2]), static_cast<unsigned long long>(q[3]),
                            static_cast<unsigned long long>(q[4]), static_cast<unsigned long long>(q[5]));
                    }
                }
                if (any)
                    ++with_unlocks;
            };
            for (uint32_t key : kVirtualHairKits)
                look(key);
            for (const AppearanceItem& a : kVirtualStyleKits)
                look(a.hash);
            log("self-test 8: %s: %u NPC styles, %u without a price, %u whose price names unlocks",
                pass == 0 ? "prices from the range" : "prices of the style's own item", styles, no_price, with_unlocks);
        }
        set_npc_style_prices(was_on, was_range);
        return;
    }
    if (g_options.self_test == 5) {
        // What the NPC styles cost, by group: number, lowest, highest, how many different prices, and a few of them.
        static bool done = false;
        if (done)
            return;
        done = true;
        struct Seen {
            uint32_t n = 0, none = 0, low = UINT32_MAX, high = 0;
            std::map<uint32_t, uint32_t> prices;
            std::string first;
        };
        std::map<uint32_t, Seen> groups;
        auto note = [&](uint32_t key, uint32_t group) {
            Seen& g = groups[group];
            const uint32_t price = shown_cash_price(key);
            ++g.n;
            if (!price) {
                ++g.none;
                return;
            }
            g.low = std::min(g.low, price);
            g.high = std::max(g.high, price);
            ++g.prices[price];
            if (g.prices.size() <= 8 && g.prices[price] == 1)
                g.first += " $" + std::to_string(price);
        };
        for (uint32_t key : kVirtualHairKits)
            note(key, static_cast<uint32_t>(StyleGroup::Hair));
        for (const AppearanceItem& a : kVirtualStyleKits)
            note(a.hash, static_cast<uint32_t>(a.group));
        for (const auto& [group, g] : groups)
            log("self-test 5: NPC styles of group %u: %u styles, %u without a price, $%u to $%u, %zu different prices, e.g.%s",
                group, g.n, g.none, g.low, g.high, g.prices.size(), g.first.c_str());
        return;
    }
    if (g_options.self_test == 3) {
        // Research: what the mod's items and the game's own cost.
        static bool done = false;
        if (done)
            return;
        done = true;
        for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) {
            set_npc_style_prices(false);
            log("self-test 3: the same with NPC style prices switched off");
        }
        for (uint32_t item : {0x5A5DFD5Bu, 0x01D2E4C8u, 0x00F9E728u, 0x8B570C29u}) {
            const int n = item_cost_count(item);
            log("self-test 3: item %08X has %d prices", item, n);
            for (int i = 0; i < n && i < 3; ++i) {
                uint64_t c[4];
                const bool ok = item_shop_cost(item, i, c);
                log("self-test 3:   price %d %s: %llX %llX %llX %llX", i, ok ? "read" : "not read",
                    static_cast<unsigned long long>(c[0]), static_cast<unsigned long long>(c[1]),
                    static_cast<unsigned long long>(c[2]), static_cast<unsigned long long>(c[3]));
                for (int k = 2; k < 4; ++k) {
                    uint64_t q[6] = {};
                    SIZE_T got = 0;
                    if (c[k] > 0x10000 &&
                        ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(c[k]), q, sizeof q, &got))
                        log("self-test 3:     cell %d -> %llX %llX %llX %llX %llX %llX", k,
                            static_cast<unsigned long long>(q[0]), static_cast<unsigned long long>(q[1]),
                            static_cast<unsigned long long>(q[2]), static_cast<unsigned long long>(q[3]),
                            static_cast<unsigned long long>(q[4]), static_cast<unsigned long long>(q[5]));
                }
            }
        }
        }
        set_npc_style_prices(true);
        return;
    }
    if (g_options.self_test == 2) {
        // Plays a mod that wants a kept style gone: takes the first kept style off whenever it is on.
        static uint64_t until = 0, last = 0;
        static int taken = 0;
        const uint64_t now = GetTickCount64();
        if (!until) {
            until = now + 120000;
            log("self-test 2: taking the first kept style off the player whenever it is on, for two minutes");
        }
        if (now > until || now - last < 1000 || g_state != Dress::Idle)
            return;
        last = now;
        uint32_t kit = 0;
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            const auto it = g_kept.find(model);
            if (it != g_kept.end() && !it->second.empty())
                kit = it->second[0];
        }
        if (kit && style_on_ped(ped, kit)) {
            remove_kit_from_ped(ped, kit);
            log("self-test 2: kept style %08X taken off (%d)", kit, ++taken);
        }
        return;
    }
    static int phase = 0;
    static double wait = 0.0;
    static uint32_t saved = 0;
    static bool before[std::size(kStyles)], put_on[std::size(kStyles)];
    if (phase > 3 || g_state != Dress::Idle || ms_since_last_preview() < kShopQuietMs)
        return;
    wait += 0.5;
    if (phase == 0 && wait >= 15.0) {
        saved = request_outfit_collection();
        if (!saved || !copy_ped_to_collection(ped, saved)) {
            log("self-test: the look could not be saved, not run");
            phase = 4;
            return;
        }
        g_dressing = true;
        const uint32_t coll = request_outfit_collection();
        const bool copied = coll && copy_ped_to_collection(ped, coll);
        for (size_t i = 0; copied && i < std::size(kStyles); ++i) {
            before[i] = style_on_ped(ped, kStyles[i].style);
            if (before[i])
                continue;
            int in = 0, of = 0;
            for (uint32_t kit : kits_of_item(kStyles[i].style)) {
                ++of;
                remove_slot_rivals(coll, kit);
                in += insert_kit(coll, kit) ? 1 : 0;
            }
            log("self-test: %s %08X: %d of %d kits put into the look", kStyles[i].what, kStyles[i].style, in, of);
        }
        const bool taken = copied && load_outfit_collection(coll);
        g_dressing = false;
        if (taken) {
            g_coll = coll;
            g_dress_ped = ped;
            g_waited = 0.0;
            g_state = Dress::Loading;
        } else if (coll) {
            release_outfit_collection(coll);
        }
        log("self-test: test styles %s", taken ? "handed to the game" : "NOT taken by the game");
        phase = 1;
        wait = 0.0;
    } else if (phase == 1 && wait >= 10.0) {
        g_dressing = true;
        for (size_t i = 0; i < std::size(kStyles); ++i) {
            put_on[i] = !before[i] && style_on_ped(ped, kStyles[i].style);
            const std::vector<uint32_t> kits = kits_of_item(kStyles[i].style);
            log("self-test: %s %08X (%zu kits, first %08X): %s", kStyles[i].what, kStyles[i].style, kits.size(),
                kits.empty() ? 0 : kits[0], before[i] ? "worn before the test, left alone" : put_on[i] ? "is on" : "did NOT go on");
            if (put_on[i])
                take_style_off_ped(ped, kStyles[i].style);
        }
        g_dressing = false;
        phase = 2;
        wait = 0.0;
    } else if (phase == 2 && wait >= 5.0) {
        int on = 0, off = 0;
        for (size_t i = 0; i < std::size(kStyles); ++i) {
            if (!put_on[i])
                continue;
            ++on;
            const bool still = style_on_ped(ped, kStyles[i].style);
            off += still ? 0 : 1;
            log("self-test: %s %08X after the removal: %s", kStyles[i].what, kStyles[i].style, still ? "STILL ON" : "off");
        }
        log("self-test: %d styles went on, %d of them came off again; loading the look from before", on, off);
        log("self-test: hint box %s", show_shop_hint(host, g_options.mod_name, "Self-test finished", 5.0f) ? "shown" : "NOT shown");
        g_dressing = true;
        const bool taken = load_outfit_collection(saved);
        g_dressing = false;
        if (taken) {
            g_coll = saved;
            g_dress_ped = ped;
            g_waited = 0.0;
            g_state = Dress::Loading;
        } else {
            release_outfit_collection(saved);
        }
        saved = 0;
        phase = 4;
    }
}

uint64_t g_verify_at = 0; // a moment after the mod dressed the player: note which kept styles did go on

void poll_dressing(double dt)
{
    g_waited += dt;
    if (!g_have_request) {
        g_request = outfit_request(g_coll);
        g_have_request = g_request.lo != 0 || g_request.hi != 0;
    }
    if (g_have_request && outfit_request_loaded(g_request)) {
        g_dressing = true;
        const bool ok = apply_outfit_request(g_dress_ped, g_request);
        g_dressing = false;
        if (g_dress_quiet) {
            g_dress_quiet = false;
            finish_dressing();
            return; // 0.32.213: the hair swap, no kept-style checks
        }
        log("kept NPC styles %s", ok ? "put back on" : "could not be put on");
        if (g_dress_why && !ok)
            notify(Notice::Problem, "dress-failed", "Your bought NPC styles could not be put back on");
        else if (g_dress_why && g_dress_put_on) {
            const std::string n = std::to_string(g_dress_put_on);
            const std::string why = g_dress_why;
            notify(Notice::Action, why.c_str(),
                   why == "after-load"  ? n + " NPC styles were set after loading"
                   : why == "companion" ? n + " styles of the other character were set"
                                        : n + " NPC styles were taken off by the game and put back on");
        }
        g_dress_why = nullptr;
        g_just_dressed = ok;
        g_verify_at = ok ? GetTickCount64() + 400 : 0;
        g_since_look_check = 0.0;
        finish_dressing();
        return;
    }
    if (g_waited > kLoadGiveUpSeconds) {
        g_dress_quiet = false;
        log("kept NPC styles: the look did not load in time");
        if (g_dress_why)
            notify(Notice::Problem, "dress-failed", "Your bought NPC styles did not load in time, trying again later");
        g_dress_why = nullptr;
        finish_dressing();
    }
}

} // namespace

void load_backup_file();

void kept_styles_configure(const KeptStylesOptions& o, const std::wstring& file, void (*log_fn)(const std::string&))
{
    std::lock_guard<SafeMutex> g(g_mutex);
    g_options = o;
    g_file = file;
    g_log = log_fn;
    load_locked();
    load_backup_file();
    size_t n = 0;
    for (const auto& [model, kits] : g_kept)
        n += kits.size();
    if (g_log)
        g_log("kept NPC styles: " + std::to_string(n) + " for " + std::to_string(g_kept.size()) + " characters");
}

void kept_styles_set_options(const KeptStylesOptions& o)
{
    std::lock_guard<SafeMutex> g(g_mutex);
    g_options = o;
}

SafeMutex g_preview_mutex;
std::atomic<uint32_t> g_switches{0}; // 0.32.292: character switches seen this session
constexpr uint32_t kWatchedStyle = 0x024CF158u; // "NPC Hairstyle 2"
std::string g_preview_line;
uint64_t g_preview_line_ms = 0;
std::unordered_map<uint32_t, uint64_t> g_previewed_ms; // style -> when a shop last put it into a preview

constexpr uint64_t kTileShownLongestMs = 10 * 60 * 1000;
// A shop put this style into a preview since the last removal (a removal erases the marks of what it removed).
bool previewed_since_removal(uint32_t kit)
{
    std::lock_guard<SafeMutex> g(g_preview_mutex);
    return g_previewed_ms.count(kit) != 0;
}
bool g_preview_line_has_tile = false;
// When a remove tile was last part of the shop's preview; 0 once a preview without one followed. While it is
// shown the tile's preview keeps the kept styles off the player, so the look check must not put them back on.
std::atomic<uint64_t> g_tile_shown_ms{0};

bool remove_tile_shown()
{
    const uint64_t at = g_tile_shown_ms.load(std::memory_order_relaxed);
    return at && GetTickCount64() - at < kTileShownLongestMs;
}

void on_preview_kit(uint32_t kit)
{
    // 0.32.334: the NPC guard's stand-in is for an NPC: as a "preview" it got the player's converted files
    // and clashed itself (live 19:53 local 12-13: one NPC went through 10 stand-ins in 10 s)
    if (g_npc_guard_dressing.load(std::memory_order_relaxed))
        return;
    // 0.32.364: the other character's own styles put on their ped standing by are no preview of the played
    // character: they made the played body's fitted file wanted for the model (log 01:35:59 "kit A844FF1E shown",
    // Jason's beard while Lucia is played) and took it out of the companion set
    if (g_other_char_dressing.load(std::memory_order_relaxed))
        return;
    body_fit_on_preview(kit);
    if (g_dressing.load(std::memory_order_relaxed) || !kit)
        return;
    body_fit_note_shop_preview(kit);
    // One line per style looked at: after a crash in a menu the log's last one names the style that was shown.
    // The shop puts the whole look into its preview, the style looked at last: gathered here, written as one line
    // by the tick once the burst is over. After a crash in a menu the last such line names what was shown.
    {
        std::lock_guard<SafeMutex> g(g_preview_mutex);
        char word[12];
        std::snprintf(word, sizeof word, " %s%08X", is_virtual_item(kit) ? "+" : "", kit);
        if (g_preview_line.size() < 900)
            g_preview_line += word;
        g_preview_line_ms = GetTickCount64();
        g_previewed_ms[kit] = g_preview_line_ms;
        if (is_reset_item(kit)) {
            g_preview_line_has_tile = true;
            if (!g_tile_shown_ms.exchange(GetTickCount64(), std::memory_order_relaxed))
                log("a remove tile is shown: the look check waits until the shop previews something else");
        }
    }
    // Research while the price range is on (native_aliases.cpp): the texts the menu fetches while the watched
    // style is looked at.
    if (kit == kWatchedStyle && g_options.developer && npc_style_price_range_on())
        watch_item_texts();
    if (g_options.developer && kit == watched_item())
        watch_item_texts(); // research: the NPC beard colour the tab code watches ("Applied" on every tile)
    if (g_loading_now.load(std::memory_order_relaxed))
        return; // behind a loading screen: the game dresses the characters, no shop previews anything
    g_last_kit.store(kit, std::memory_order_relaxed);
    g_last_kit_ms.store(GetTickCount64(), std::memory_order_relaxed);
}

uint32_t last_previewed_kit(uint64_t* at_ms)
{
    if (at_ms)
        *at_ms = g_last_kit_ms.load(std::memory_order_relaxed);
    return g_last_kit.load(std::memory_order_relaxed);
}

void flush_preview_line()
{
    std::string line;
    {
        std::lock_guard<SafeMutex> g(g_preview_mutex);
        if (g_preview_line.empty() || GetTickCount64() - g_preview_line_ms < 100)
            return;
        line.swap(g_preview_line);
        if (!g_preview_line_has_tile && g_tile_shown_ms.exchange(0, std::memory_order_relaxed))
            log("the remove tile is no longer shown: the look check runs again");
        g_preview_line_has_tile = false;
    }
    log("shop preview (+ = the mod's style, last = looked at):%s", line.c_str());
}

// The shop builds the look for a preview from the items the game holds as worn, which leaves the kept NPC styles
// out: the hair colour and the face tattoos would vanish while another style is tried on. After each kit the shop
// puts into its preview collection, the kept styles are put in as well, and those the previewed style replaces are
// taken out (the shop keeps one collection for all its previews).
std::atomic<uint64_t> g_shop_list_ms{0}; // when a style shop last asked for one of its lists

// Whether the player is in a style shop's menu: one of its lists was asked for lately and the shop's own ped has
// not gone since. Outside, the game fills outfit collections for other things (the portraits of the character
// wheel, cutscenes), which are not the mod's to change.
extern std::atomic<uint64_t> g_shop_ped_gone_ms;
bool in_style_shop()
{
    constexpr uint64_t kListWithinMs = 3 * 60 * 1000;
    const uint64_t at = g_shop_list_ms.load(std::memory_order_relaxed);
    return at && GetTickCount64() - at < kListWithinMs && g_shop_ped_gone_ms.load(std::memory_order_relaxed) < at;
}

// What the mod did to an outfit collection the game is filling, so that it can be undone: a shop's preview holds
// styles only, a whole look (the other character standing by, a portrait, a cutscene) holds clothes too and is
// not the mod's to change.
struct FilledCollection {
    int others = 0;                // kits put in that are no styles
    bool whole_look = false;
    std::vector<uint32_t> put_in;  // kept styles the mod put in that were not there
    std::vector<uint32_t> taken;   // kits of the game's the mod took out for them
    std::vector<uint32_t> npc_one_of_a_kind; // NPC make-up / nails the shop put into this preview
    bool tied_hair = false;                  // the tied-back hair of Head & Neck is in this preview
    std::vector<uint32_t> hair_taken;        // the hair kits it replaced (back in when the player leaves Head & Neck)
    uint32_t kind_tile = 0;                  // 0.32.230: a game item / remove tile put in, and its kind
    uint32_t kind_groups = 0;
    int kind_sub = -1;
    int inserts = 0;                         // 0.32.232: style kits put in so far (the first is the one looked at)
    std::vector<uint32_t> worn_out;          // 0.32.232: kits of the worn game item an NPC style looked at replaces
    bool beard_off = false;                  // 0.32.269: the look of the Clean Shaven tile: no beard goes in
};
SafeMutex g_filled_mutex;
std::unordered_map<uint32_t, FilledCollection> g_filled;
// 0.32.232 (Nico 07:57: make-up removed, scrolled through others, "suddenly I have make-up again"; log 07:56:47: the
// shop's own ped wore E3ACEF9D again, the player did not): NPC styles the shop's own remove used up. The shop keeps
// filling its looks with them; they stay out unless they are the style looked at, until they are bought again.
SafeMutex g_removed_mutex;
std::unordered_set<uint32_t> g_removed_in_shop;

// ---- the hair tied back in the tattoo studios' Head & Neck (ini tattoo_hair) ----------------------------------
// Head and neck tattoos were hidden under long hair (Nico 2026-12-12): while a list of Head & Neck (or Back, for the
// nape) is open, every
// preview the studio fills gets a short hairstyle (Lucia a sleek bun, Jason a buzz cut; ini tattoo_hair_lucia /
// tattoo_hair_jason) in place of the hair the look holds, and the hair comes back with the first preview outside
// Head & Neck. Only the studio's preview collection is changed: the studio shows its menu on a ped of its own, which
// is gone when the player stands up, so nothing reaches the player's look, the inventory or the save. Should the
// short hair show on the player all the same (a purchase that puts the preview on the player), the tick takes it
// off again and puts the player's own hair back; the stored outfit is not written while the player wears it.
constexpr uint64_t kTiedVisitMs = 60000; // the tied hair counts as "in use" this long after its last preview
SafeMutex g_tied_mutex;
std::unordered_set<uint32_t> g_hair_kit_set; // every kit of a hairstyle (the game's items and the NPC ones)
bool g_hair_kit_set_made = false;
std::vector<uint32_t> g_real_hair;           // the hair kits the player wore when the visit began
uint32_t g_real_hair_model = 0;
std::atomic<uint64_t> g_tied_ms{0};          // when the tied hair last went into a preview

// Script thread: kits_of_item reads the game's outfit records (cached there).
bool is_hair_kit(uint32_t kit)
{
    std::lock_guard<SafeMutex> g(g_tied_mutex);
    if (!g_hair_kit_set_made && outfit_calls_ready()) {
        g_hair_kit_set_made = true;
        for (const AppearanceItem& a : kAppearanceItems)
            if (a.group == StyleGroup::Hair && a.sub_page == 0) {
                g_hair_kit_set.insert(a.hash);
                for (uint32_t k : kits_of_item(a.hash))
                    g_hair_kit_set.insert(k);
            }
        for (uint32_t h : kVirtualHairKits)
            g_hair_kit_set.insert(h);
        // 0.32.325: the tied hairstyles of the ini always count as hair
        for (uint32_t item : {g_options.tattoo_hair_lucia, g_options.tattoo_hair_jason})
            if (item) {
                g_hair_kit_set.insert(item);
                for (uint32_t k : kits_of_item(item))
                    g_hair_kit_set.insert(k);
            }
        log("tied-back hair for Head & Neck: %zu hair kits known", g_hair_kit_set.size());
    }
    return g_hair_kit_set.count(kit) != 0;
}

// 0.32.154 (Nico 17:13): switched in the studio panel (T / R3); -1 = the ini's tattoo_hair
std::atomic<int> g_tie_hair_switch{-1};
std::atomic<bool> g_tie_hair_keys{false};
bool g_hair_off_player = false; // 0.32.182: the mod took the own hair off the player for a studio preview

uint32_t tied_hair_item(uint32_t model)
{
    const int sw = g_tie_hair_switch.load(std::memory_order_relaxed);
    if (sw == 0 || (sw < 0 && !g_options.tattoo_hair))
        return 0;
    return model == 0x3F959856u ? g_options.tattoo_hair_lucia : model == 0x1545B75Du ? g_options.tattoo_hair_jason : 0;
}

std::vector<uint32_t> tied_hair_kits(uint32_t model)
{
    const uint32_t item = tied_hair_item(model);
    if (!item)
        return {};
    std::vector<uint32_t> kits = kits_of_item(item);
    if (kits.empty())
        kits.push_back(item);
    return kits;
}

bool tied_hair_in_use()
{
    const uint64_t at = g_tied_ms.load(std::memory_order_relaxed);
    return at && GetTickCount64() - at < kTiedVisitMs;
}

// The kits of the tied hair the ped wears that are not the player's own hair.
std::vector<uint32_t> tied_hair_worn(EntityHandle ped, uint32_t model)
{
    std::vector<uint32_t> out, on, parts;
    if (!ped.valid() || !ped_worn_kits(ped, on, parts))
        return out;
    std::vector<uint32_t> real;
    {
        std::lock_guard<SafeMutex> g(g_tied_mutex);
        if (g_real_hair_model == model)
            real = g_real_hair;
    }
    for (uint32_t k : tied_hair_kits(model))
        if (wears(on, parts, k) && std::find(real.begin(), real.end(), k) == real.end())
            out.push_back(k);
    return out;
}


// 0.32.189: the kits of the model's tied hairstyle the ped wears, whether the switch is on or not.
std::vector<uint32_t> tied_hair_worn_any(EntityHandle ped, uint32_t model)
{
    std::vector<uint32_t> out, on, parts;
    const uint32_t item = model == 0x3F959856u ? g_options.tattoo_hair_lucia
                        : model == 0x1545B75Du ? g_options.tattoo_hair_jason : 0;
    if (!item || !ped.valid() || !ped_worn_kits(ped, on, parts))
        return out;
    std::vector<uint32_t> kits = kits_of_item(item);
    if (kits.empty())
        kits.push_back(item);
    std::vector<uint32_t> real;
    {
        std::lock_guard<SafeMutex> g(g_tied_mutex);
        if (g_real_hair_model == model)
            real = g_real_hair;
    }
    for (uint32_t k : kits)
        if (wears(on, parts, k) && std::find(real.begin(), real.end(), k) == real.end())
            out.push_back(k);
    return out;
}

// The stored outfit (wheel portrait, part of the save) is not written while the player wears the tied hair.
bool tied_hair_blocks_store(EntityHandle ped, uint32_t model)
{
    if (!tied_hair_item(model) || !g_tied_ms.load(std::memory_order_relaxed))
        return false;
    if (tied_hair_worn(ped, model).empty())
        return false;
    log("stored outfit: not written, the player wears the tied-back hair of Head & Neck (own hair goes back on first)");
    g_store_due = GetTickCount64() + 5000; // again once the own hair is back
    return true;
}

// 0.32.213 (Nico 22:42: "hair tied back" still not switchable, unpredictable). Log 22:40-22:42 (Lucia): the
// studio's preview collections never take hair OFF its ped (applying a look only puts kits on), so after "off" the
// tied bun stayed ~7 s, after "on" it came ~6 s later, and a purchase put the bun on the player while the studio's
// ped showed the own hair. So the hair is no longer left to the previews: while Head & Neck / Back / Piercings are
// open, the ped that shows the preview wears exactly the wanted hair (tied kits when on, the own hair when off),
// checked every 150 ms and corrected at once with a look of its own; the player (when the studio has a ped of its
// own) always keeps the own hair.

std::vector<uint32_t> tied_kits_configured(uint32_t model)
{
    const uint32_t item = model == 0x3F959856u ? g_options.tattoo_hair_lucia
                        : model == 0x1545B75Du ? g_options.tattoo_hair_jason : 0;
    if (!item)
        return {};
    std::vector<uint32_t> kits = kits_of_item(item);
    if (kits.empty())
        kits.push_back(item);
    return kits;
}

// Puts exactly the hair kits `want` on `who`: every other hair kit off (on the ped and in the look), `want` in.
bool hair_swap(EntityHandle who, const std::vector<uint32_t>& want, const std::vector<uint32_t>& off)
{
    const uint32_t coll = request_outfit_collection();
    if (!coll || !copy_ped_to_collection(who, coll)) {
        if (coll)
            release_outfit_collection(coll);
        return false;
    }
    const bool was = g_dressing.exchange(true);
    for (uint32_t k : off) {
        remove_collection_item(coll, k);
        remove_kit_from_ped(who, k);
    }
    for (uint32_t k : want)
        insert_kit(coll, k);
    const bool taken = load_outfit_collection(coll);
    g_dressing = was;
    if (!taken) {
        release_outfit_collection(coll);
        return false;
    }
    g_coll = coll;
    g_dress_ped = who;
    g_waited = 0.0;
    g_dress_quiet = true;
    g_state = Dress::Loading;
    return true;
}

void hair_ensure(EntityHandle ped, uint32_t model)
{
    if (g_state != Dress::Idle)
        return;
    static uint64_t checked = 0;
    const uint64_t now = GetTickCount64();
    if (now - checked < 150)
        return;
    checked = now;
    const std::vector<uint32_t> tied_kits = tied_kits_configured(model);
    if (tied_kits.empty())
        return;
    const bool tied = tied_hair_item(model) != 0;
    auto is_tied = [&](uint32_t k) { return std::find(tied_kits.begin(), tied_kits.end(), k) != tied_kits.end(); };
    // the own hair: what the player wears that is not the tied hair, else what it wore when the visit began
    std::vector<uint32_t> own;
    {
        std::vector<uint32_t> on, parts;
        if (ped_worn_kits(ped, on, parts))
            for (uint32_t k : on)
                if (is_hair_kit(k) && !is_tied(k) && std::find(own.begin(), own.end(), k) == own.end())
                    own.push_back(k);
    }
    static std::vector<uint32_t> last_own;
    if (own.empty())
        own = last_own;
    if (own.empty()) {
        std::lock_guard<SafeMutex> g(g_tied_mutex);
        if (g_real_hair_model == model)
            own = g_real_hair;
    }
    if (!own.empty())
        last_own = own;
    const EntityHandle other = shop_ped();
    const bool own_ped = other.valid() && !(other == ped);
    struct Target {
        EntityHandle who;
        const std::vector<uint32_t>* want;
        const char* name;
    };
    Target targets[2] = {{own_ped ? other : ped, tied ? &tied_kits : &own, own_ped ? "studio's ped" : "player"},
                         // 0.32.303 (Nico 17:47: own hair flashes for a moment at each piercing): the studio
                         // copies the player's look to its ped before each preview, so the player wears the
                         // wanted hair too; the own hair comes back when the visit ends (tick below)
                         {ped, tied ? &tied_kits : &own, "player"}};
    const int count = own_ped ? 2 : 1;
    static uint64_t blind_at[2] = {0, 0};
    static int last_state = -1;
    const int state = tied ? 1 : 0;
    if (state != last_state) {
        last_state = state;
        blind_at[0] = blind_at[1] = 0;
    }
    for (int i = 0; i < count; ++i) {
        const Target& t = targets[i];
        if (!t.who.valid() || t.want->empty())
            continue;
        std::vector<uint32_t> on, parts;
        std::vector<uint32_t> off;
        bool missing = false;
        if (ped_worn_kits(t.who, on, parts)) {
            on.insert(on.end(), parts.begin(), parts.end());
            for (uint32_t k : *t.want)
                missing = missing || std::find(on.begin(), on.end(), k) == on.end();
            for (uint32_t k : on)
                // 0.32.325: the tied hairstyle counts as hair even where the hair list lacks it (Lucia's Sleek Bun
                // BF6FF707 was never taken off on "off": 19:21:27 "player gets 321BAC2E, off: none")
                if ((is_hair_kit(k) || is_tied(k)) && std::find(t.want->begin(), t.want->end(), k) == t.want->end() &&
                    std::find(off.begin(), off.end(), k) == off.end())
                    off.push_back(k);
            if (!missing && off.empty())
                continue;
        } else {
            // not readable (seen at Jason's studio): swap without looking, once per switch and then every 2 s
            if (blind_at[i] && now - blind_at[i] < 2000)
                continue;
            blind_at[i] = now;
            const std::vector<uint32_t>& other_kits = t.want == &tied_kits ? own : tied_kits;
            off = other_kits;
            missing = true;
        }
        static uint64_t last_swap[2] = {0, 0};
        if (now - last_swap[i] < 400)
            continue; // the look of the last swap may still be loading on that ped
        last_swap[i] = now;
        std::string a, b;
        for (uint32_t k : *t.want) {
            char w[12];
            std::snprintf(w, sizeof w, " %08X", k);
            a += w;
        }
        for (uint32_t k : off) {
            char w[12];
            std::snprintf(w, sizeof w, " %08X", k);
            b += w;
        }
        const bool ok = hair_swap(t.who, *t.want, off);
        log("tied-back hair %s: %s gets%s%s, off:%s (%s)", tied ? "on" : "off", t.name, a.c_str(),
            missing ? "" : " (already on)", b.empty() ? " none" : b.c_str(), ok ? "look handed to the game" : "FAILED");
        if (ok)
            return; // one look at a time
    }
}

// Tick, every half second: the tied hair belongs on the studio's preview only. Should it be on the player (outside
// Head & Neck, or the studio previews on the player itself and the menu is closed), it comes off and the player's
// own hair goes back on.
void tied_hair_tick(EntityHandle ped, uint32_t model)
{
    // Once per model and session: whether the short hairstyle can go on at all (its kits loaded), and the hair worn.
    if (static std::unordered_set<uint32_t> told; tied_hair_item(model) && outfit_calls_ready() && told.insert(model).second) {
        std::string kits, hair;
        for (uint32_t k : tied_hair_kits(model)) {
            char w[24];
            std::snprintf(w, sizeof w, " %08X%s", k, kit_in_store_now(k) ? "" : "(not loaded)");
            kits += w;
        }
        std::vector<uint32_t> on, parts;
        if (ped_worn_kits(ped, on, parts))
            for (uint32_t k : on)
                if (is_hair_kit(k)) {
                    char w[12];
                    std::snprintf(w, sizeof w, " %08X", k);
                    hair += w;
                }
        log("tied-back hair for Head & Neck of model %08X: item %08X, kits%s; the player's hair kits now:%s", model,
            tied_hair_item(model), kits.c_str(), hair.empty() ? " none read" : hair.c_str());
    }
    if (g_hair_off_player && g_state == Dress::Idle &&
        (!tied_hair_item(model) || !studio_head_neck_open() || !shop_menu_open())) {
        // 0.32.182: the visit is over (or the hair untied): the own hair back on the player
        g_hair_off_player = false;
        std::vector<uint32_t> real;
        {
            std::lock_guard<SafeMutex> g(g_tied_mutex);
            if (g_real_hair_model == model)
                real = g_real_hair;
        }
        g_put_on_extra = real;
        log("tied-back hair: own hair (%zu kits) back on the player", real.size());
        start_dressing(ped, model, true);
        return;
    }
    if (studio_head_neck_open() && shop_menu_open()) {
        hair_ensure(ped, model);
        return;
    }
    if (!g_tied_ms.load(std::memory_order_relaxed) || g_state != Dress::Idle)
        return;
    static uint64_t checked = 0;
    const uint64_t now = GetTickCount64();
    if (now - checked < 500)
        return;
    checked = now;
    const std::vector<uint32_t> worn = tied_hair_worn_any(ped, model);
    if (worn.empty()) {
        if (!tied_hair_in_use() && !shop_menu_open())
            g_tied_ms = 0; // visit over, nothing left on the player
        return;
    }
    std::vector<uint32_t> real;
    {
        std::lock_guard<SafeMutex> g(g_tied_mutex);
        if (g_real_hair_model == model)
            real = g_real_hair;
    }
    static int tries = 0;
    static uint64_t first_try = 0;
    if (!first_try || now - first_try > 120000) {
        first_try = now;
        tries = 0;
    }
    if (++tries > 4) {
        if (tries == 5)
            log("tied-back hair still on the player after 4 tries: left as it is (a game restart or the barber helps)");
        return;
    }
    const bool was = g_dressing.exchange(true);
    for (uint32_t k : worn)
        remove_kit_from_ped(ped, k);
    g_dressing = was;
    g_take_off.insert(g_take_off.end(), worn.begin(), worn.end());
    g_put_on_extra = real;
    log("tied-back hair of Head & Neck was on the player (%zu kits): taken off, %zu kits of the own hair put back on",
        worn.size(), real.size());
    start_dressing(ped, model, true);
}

// 0.32.317: the characters' base face kits (Jason, Lucia). A style kit that brings its own lashes or brows (NPC
// make-ups in categories 637BC818 / 0242A48F carry lashes*/brows* models) is the face look on NPCs; worn over the
// base kit both were drawn: two rows of lashes, two pairs of brows (Nico 2026-12-13 18:14 / 18:55, shop and random
// look alike). Like the game's own lash make-ups, which take the place of the base lash kit, the base kit goes out
// while such a style is worn and comes back when it is gone.
// 0.32.174: Jason wore Lucia's base brows (2E50B2E8) and lashes (5305781B) while his own brows were on the mod's
// "off" list: female lash strands hung 9 cm low across his cheeks (Nico 2026-12-12 18:17). The base face kits of
// one character never stay on the other: taken off, the own base brows + lashes put back, the own ones leave "off".
void base_face_tick(EntityHandle ped, uint32_t model)
{
    // only the base kits (they carry the hidden head poly B7D41D28): the game's make-ups preview Lucia's lash kits
    // (A544DE32 ...) on Jason too, those are shop previews, not a mix-up (0.32.184)
    static const uint32_t kLucia[] = {0xAACA11B0, 0xD76E68C3, 0x2E50B2E8, 0x5305781B};
    static const uint32_t kJason[] = {0xF63C8256, 0x1C25D5E8, 0x025F155A, 0x5D08BCE5};
    const bool jason = model == 0x1545B75D, lucia = model == 0x3F959856;
    if ((!jason && !lucia) || g_state != Dress::Idle || shop_menu_open())
        return;
    // 0.32.184: never in or right after a shop - a re-dress copies the ped, a make-up preview still on it stayed
    // for good (Nico 2026-12-12 19:11)
    if (in_style_shop() || ms_since_last_preview() < 30000)
        return;
    static uint64_t checked = 0;
    static int tries = 0;
    const uint64_t now = GetTickCount64();
    if (now - checked < 3000 || tries >= 3)
        return;
    checked = now;
    std::vector<uint32_t> on, parts;
    if (!ped_worn_kits(ped, on, parts))
        return;
    const auto has = [&](uint32_t k) { return std::find(on.begin(), on.end(), k) != on.end(); };
    std::vector<uint32_t> foreign, own_all;
    const std::vector<uint32_t> lucia_kits(std::begin(kLucia), std::end(kLucia)), jason_kits(std::begin(kJason), std::end(kJason));
    for (uint32_t k : jason ? lucia_kits : jason_kits)
        if (has(k))
            foreign.push_back(k);
    if (jason)
        own_all.assign(std::begin(kJason), std::end(kJason));
    else
        own_all.assign(std::begin(kLucia), std::end(kLucia));
    if (foreign.empty()) {
        // 0.32.317: a worn style with lashes/brows of its own: the base kit of that part goes out
        const uint8_t face = style_face_parts(on);
        // 0.32.344: the try limits count per look: every random roll is a new look
        static std::vector<uint32_t> last_look;
        std::vector<uint32_t> look = on;
        std::sort(look.begin(), look.end());
        const bool new_look = look != last_look;
        last_look = std::move(look);
        {
            static int face_tries = 0;
            static uint64_t face_first = 0;
            if (new_look)
                face_tries = 0;
            if (!face_first || now - face_first > 120000) {
                face_first = now;
                face_tries = 0;
            }
            std::vector<uint32_t> out;
            for (uint32_t k : on)
                if (((face & 1) && is_base_lash_kit(k)) || ((face & 2) && is_base_brow_kit(k)))
                    out.push_back(k);
            if (!out.empty() && face_tries < 3) {
                ++face_tries;
                for (uint32_t k : out)
                    take_style_off_ped(ped, k);
                g_take_off.insert(g_take_off.end(), out.begin(), out.end());
                log("base face: a worn style brings its own %s%s%s: %zu base kits of %s taken off (no double rows)",
                    face & 1 ? "lashes" : "", face == 3 ? " and " : "", face & 2 ? "brows" : "", out.size(), jason ? "Jason" : "Lucia");
                start_dressing(ped, model, true);
                return;
            }
        }
        // 0.32.215 (Nico 23:14: Lucia without eyebrows with many make-ups): after a make-up purchase the game dressed
        // her again from the inventory and her base brows + lashes kits (2E50B2E8, 5305781B) were gone (worn list
        // 23:12:56). The game sells no brows: no own base brows kit and no NPC brows on = the own base brows back.
        static int brow_tries = 0;
        static uint64_t brow_first = 0;
        if (new_look)
            brow_tries = 0;
        if (!brow_first || now - brow_first > 120000) {
            brow_first = now;
            brow_tries = 0;
        }
        const uint32_t brows_a = jason ? 0xF63C8256u : 0x2E50B2E8u, brows_b = jason ? 0x025F155Au : 0xAACA11B0u;
        const uint32_t lash_a = jason ? 0x1C25D5E8u : 0x5305781Bu, lash_b = jason ? 0x5D08BCE5u : 0xD76E68C3u;
        bool brows_on = has(brows_a) || has(brows_b) || (face & 2);
        for (uint32_t k : on) {
            AppearanceItem a{};
            if (!brows_on && describe(k, a) && a.group == StyleGroup::Brows)
                brows_on = true;
        }
        // 0.32.317: lashes too (a lash make-up taken off left the character without lashes)
        const bool lashes_on = has(lash_a) || has(lash_b) || (face & 1);
        if ((brows_on && lashes_on) || brow_tries >= 3)
            return;
        ++brow_tries;
        std::vector<uint32_t> put;
        if (!brows_on)
            put.push_back(jason ? 0x025F155Au : 0x2E50B2E8u);
        if (!lashes_on)
            put.push_back(lash_a == 0x1C25D5E8u ? 0x5D08BCE5u : 0x5305781Bu);
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            auto& off = g_off[model];
            const size_t before = off.size();
            off.erase(std::remove_if(off.begin(), off.end(), [&](uint32_t k) { return std::find(own_all.begin(), own_all.end(), k) != own_all.end(); }), off.end());
            if (off.size() != before)
                g_dirty = true;
        }
        g_put_on_extra.insert(g_put_on_extra.end(), put.begin(), put.end());
        log("base face: %s wore no %s (own base kit gone, no style brings them): %zu own base kits put back on",
            jason ? "Jason" : "Lucia", !brows_on && !lashes_on ? "eyebrows and lashes" : !brows_on ? "eyebrows" : "lashes", put.size());
        start_dressing(ped, model, true);
        return;
    }
    ++tries;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        auto& off = g_off[model];
        const size_t before = off.size();
        off.erase(std::remove_if(off.begin(), off.end(), [&](uint32_t k) { return std::find(own_all.begin(), own_all.end(), k) != own_all.end(); }), off.end());
        if (off.size() != before)
            g_dirty = true;
    }
    bool own_on = false;
    for (uint32_t k : own_all)
        own_on = own_on || has(k);
    const std::vector<uint32_t> put = own_on ? std::vector<uint32_t>{}
                                             : jason ? std::vector<uint32_t>{0x025F155A, 0x5D08BCE5}
                                                     : std::vector<uint32_t>{0x2E50B2E8, 0x5305781B};
    for (uint32_t k : foreign)
        take_style_off_ped(ped, k);
    g_take_off.insert(g_take_off.end(), foreign.begin(), foreign.end());
    g_put_on_extra.insert(g_put_on_extra.end(), put.begin(), put.end());
    log("base face: %zu brows/lash kits of the other character were on %s: taken off, %zu own put back on",
        foreign.size(), jason ? "Jason" : "Lucia", put.size());
    start_dressing(ped, model, true);
}

void untie_hair(uint32_t coll, FilledCollection& filled, uint32_t model)
{
    if (!filled.tied_hair)
        return;
    const bool was = g_dressing.exchange(true);
    for (uint32_t k : tied_hair_kits(model))
        if (std::find(filled.hair_taken.begin(), filled.hair_taken.end(), k) == filled.hair_taken.end())
            remove_collection_item(coll, k);
    size_t back = 0;
    for (uint32_t k : filled.hair_taken)
        back += insert_kit(coll, k) ? 1 : 0;
    g_dressing = was;
    log("tied-back hair out of preview %08X again (left Head & Neck): %zu of %zu hair kits back in", coll, back,
        filled.hair_taken.size());
    filled.tied_hair = false;
    filled.hair_taken.clear();
}

// After the studio (and the kept styles) filled a preview: the tied hair in while Head & Neck is open, out after.
void tie_hair_in_preview(uint32_t coll, FilledCollection& filled)
{
    const uint32_t model = g_player_model.load(std::memory_order_relaxed);
    if (!studio_head_neck_open() || !tied_hair_item(model)) {
        untie_hair(coll, filled, model);
        return;
    }
    const std::vector<uint32_t> tied = tied_hair_kits(model);
    const bool was = g_dressing.exchange(true);
    if (!filled.tied_hair) {
        const uint64_t now = GetTickCount64();
        const uint64_t last = g_tied_ms.load(std::memory_order_relaxed);
        if (!last || now - last >= kTiedVisitMs) {
            // A new visit: the player's own hair, to tell it from the tied hair later.
            std::vector<uint32_t> on, parts, real;
            const EntityHandle player{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
            if (ped_worn_kits(player, on, parts)) {
                for (uint32_t k : on)
                    if (is_hair_kit(k))
                        real.push_back(k);
                for (uint32_t k : parts)
                    if (is_hair_kit(k) && std::find(real.begin(), real.end(), k) == real.end())
                        real.push_back(k);
            }
            // 0.32.303: the player may wear the tied hair itself now (hair_ensure): never take that for the own hair
            real.erase(std::remove_if(real.begin(), real.end(),
                                      [&](uint32_t k) { return std::find(tied.begin(), tied.end(), k) != tied.end(); }),
                       real.end());
            std::lock_guard<SafeMutex> g(g_tied_mutex);
            if (!real.empty() || g_real_hair_model != model) {
                g_real_hair = real;
                g_real_hair_model = model;
            }
        }
        // Every hair kit the look holds comes out (game hairstyles name outfits of several kits, NPC ones are kits).
        is_hair_kit(0); // makes the list once
        std::vector<uint32_t> all;
        {
            std::lock_guard<SafeMutex> g(g_tied_mutex);
            all.assign(g_hair_kit_set.begin(), g_hair_kit_set.end());
        }
        // The removal answers true for kits the look does not hold too (seen 2026-12-12: hundreds "taken"), so only
        // the hair the preview ped, the player or the kept list really wear counts as taken (back in later).
        std::vector<uint32_t> worn_hair;
        {
            std::lock_guard<SafeMutex> g(g_tied_mutex);
            worn_hair = g_real_hair;
        }
        {
            std::vector<uint32_t> on, parts;
            if (const EntityHandle other = shop_ped(); other.valid() && ped_worn_kits(other, on, parts)) {
                on.insert(on.end(), parts.begin(), parts.end());
                for (uint32_t k : on)
                    if (is_hair_kit(k))
                        worn_hair.push_back(k);
            }
            std::lock_guard<SafeMutex> g(g_mutex);
            if (const auto it = g_kept.find(model); it != g_kept.end())
                worn_hair.insert(worn_hair.end(), it->second.begin(), it->second.end());
        }
        std::vector<uint32_t> taken;
        for (uint32_t k : all)
            if (std::find(tied.begin(), tied.end(), k) == tied.end() && remove_collection_item(coll, k) &&
                std::find(worn_hair.begin(), worn_hair.end(), k) != worn_hair.end() &&
                std::find(taken.begin(), taken.end(), k) == taken.end())
                taken.push_back(k);
        size_t in = 0;
        for (uint32_t k : tied)
            in += insert_kit(coll, k) ? 1 : 0;
        if (!in && !taken.empty()) {
            // The short hair is not loaded: the look keeps its own hair.
            for (uint32_t k : taken)
                insert_kit(coll, k);
            static int lines = 0;
            if (lines < 10 && ++lines)
                log("tied-back hair %08X could not go into preview %08X (kits %zu, not loaded?): the hair stays",
                    tied_hair_item(model), coll, tied.size());
            g_dressing = was;
            return;
        }
        filled.tied_hair = true;
        filled.hair_taken = std::move(taken);
        std::string words;
        for (uint32_t k : filled.hair_taken) {
            char w[12];
            std::snprintf(w, sizeof w, " %08X", k);
            words += w;
        }
        log("Head & Neck: tied-back hair %08X (%zu of %zu kits) in preview %08X, hair kits taken out:%s",
            tied_hair_item(model), in, tied.size(), coll, words.empty() ? " none" : words.c_str());
    } else {
        // The kept styles went in again above (a kept NPC hairstyle among them): out again, the short hair stays.
        std::vector<uint32_t> kept;
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            if (const auto it = g_kept.find(model); it != g_kept.end())
                kept = it->second;
        }
        for (uint32_t k : kept)
            if (is_hair_kit(k) && std::find(tied.begin(), tied.end(), k) == tied.end() && remove_collection_item(coll, k) &&
                std::find(filled.hair_taken.begin(), filled.hair_taken.end(), k) == filled.hair_taken.end())
                filled.hair_taken.push_back(k);
        for (uint32_t k : tied)
            insert_kit(coll, k);
    }
    g_tied_ms.store(GetTickCount64(), std::memory_order_relaxed);
    g_dressing = was;
}


// 0.32.215: the tile the player is on in a style shop = the first style kit of a new preview collection (the shop
// builds a new collection per highlighted tile, the looked-at style first, the worn look after it; log 23:10).
namespace {
std::atomic<uint32_t> g_focus_kit{0};
std::atomic<uint64_t> g_focus_ms{0};
void note_focus_kit(uint32_t coll, uint32_t kit)
{
    static SafeMutex m;
    static uint32_t recent[32] = {};
    static unsigned at = 0;
    std::lock_guard<SafeMutex> g(m);
    for (uint32_t c : recent)
        if (c == coll)
            return;
    recent[at++ % 32] = coll;
    AppearanceItem a{};
    if (is_reset_item(kit) || is_virtual_item(kit) || describe(kit, a)) {
        g_focus_kit.store(kit, std::memory_order_relaxed);
        g_focus_ms.store(GetTickCount64(), std::memory_order_relaxed);
    }
}
} // namespace

// 0.32.230: the kind of a game shop item (price table) or a remove tile, as StyleGroup bits (+ sub page for hair and
// beards). 0 = not such an item, or a kind the mod leaves to slots / categories (colours, tattoos, piercings).
std::atomic<uint32_t> g_beard_off_item{0};
void set_beard_off_item(uint32_t item) { g_beard_off_item.store(item, std::memory_order_relaxed); }

bool game_item_kind(uint32_t kit, uint32_t& groups, int& sub)
{
    groups = 0;
    sub = -1;
    if (kit && kit == g_beard_off_item.load(std::memory_order_relaxed)) {
        groups = group_bit(StyleGroup::FacialHair); // the game's shave item: a beard like any other
        sub = 3;
        return true;
    }
    if (const ResetAction* r = reset_action_of_item(kit)) {
        groups = r->groups;
        return true;
    }
    AppearanceItem known{};
    if (is_virtual_item(kit) || describe(kit, known))
        return false;
    const auto* k = std::lower_bound(std::begin(kShopItemKinds), std::end(kShopItemKinds), kit,
                                     [](const ShopItemKind& e, uint32_t v) { return e.item < v; });
    if (k == std::end(kShopItemKinds) || k->item != kit)
        return false;
    switch (k->kind) {
    // 0.32.234: not hair - the price table lists the game's beard colours as kind 0 too, and their looks lost the
    // kept NPC hairstyle (Nico 08:22: bald in Facial Hair Color).
    case PriceKind::FacialHair: groups = group_bit(StyleGroup::FacialHair); sub = 3; break;
    case PriceKind::MakeUp: groups = group_bit(StyleGroup::Makeup); break;
    case PriceKind::Nails: groups = group_bit(StyleGroup::Nails); break;
    case PriceKind::Grillz: groups = group_bit(StyleGroup::Grills); break;
    default: break;
    }
    return groups != 0;
}

// An NPC style of that kind.
bool style_of_kind(uint32_t kit, uint32_t groups, int sub)
{
    AppearanceItem a{};
    if (!groups || !is_virtual_item(kit) || is_reset_item(kit) || !describe(kit, a) || !(groups & group_bit(a.group)))
        return false;
    return sub < 0 || a.sub_page == sub;
}

// 0.32.232 (Nico 07:52: going through the NPC beards, the beard worn so far showed together with the new one): the
// other direction of 0.32.230. The game item of that kind the player wears (asked of the inventory, kept 2 s) and
// the kits its outfit names.
std::vector<uint32_t> worn_game_kits_of_kind(StyleGroup group)
{
    static SafeMutex m;
    static std::map<int, std::pair<uint64_t, std::vector<uint32_t>>> cache;
    PriceKind want;
    switch (group) {
    case StyleGroup::FacialHair: want = PriceKind::FacialHair; break;
    case StyleGroup::Makeup: want = PriceKind::MakeUp; break;
    case StyleGroup::Nails: want = PriceKind::Nails; break;
    case StyleGroup::Grills: want = PriceKind::Grillz; break;
    default: return {};
    }
    const uint32_t inventory = g_inventory.load(std::memory_order_relaxed);
    if (!inventory || !inventory_calls_ready())
        return {};
    const uint64_t now = GetTickCount64();
    std::lock_guard<SafeMutex> g(m);
    auto& slot = cache[static_cast<int>(group)];
    if (slot.first && now - slot.first < 2000)
        return slot.second;
    slot.first = now;
    slot.second.clear();
    for (const ShopItemKind& k : kShopItemKinds) {
        if (k.kind != want || is_virtual_item(k.item) || !inventory_item_worn(inventory, k.item))
            continue;
        slot.second.push_back(k.item);
        for (uint32_t real : kits_of_item(k.item))
            if (real != k.item)
                slot.second.push_back(real);
    }
    return slot.second;
}

void on_preview_collection(uint32_t coll, uint32_t kit)
{
    if (coll && kit && in_style_shop())
        note_focus_kit(coll, kit);
    if (AppearanceItem g{}; kit && describe(kit, g) && g.group == StyleGroup::Grills) {
        g_grill_previewed = true;
    } else if (kit && !is_virtual_item(kit)) {
        const auto* k = std::lower_bound(std::begin(kShopItemKinds), std::end(kShopItemKinds), kit,
                                         [](const ShopItemKind& e, uint32_t v) { return e.item < v; });
        if (k != std::end(kShopItemKinds) && k->item == kit && k->kind == PriceKind::Grillz)
            g_grill_previewed = true;
    }
    if (kit && is_virtual_item(kit) && !is_reset_item(kit))
        npc_outfit_wanted(kit);
    if (g_dressing.load(std::memory_order_relaxed) || !coll || !kit || !outfit_calls_ready())
        return;
    if (!in_style_shop()) {
        static std::atomic<int> lines{0};
        if (lines.fetch_add(1) < 10)
            log("the game fills an outfit collection outside a style shop (collection %08X, item %08X): left as it is", coll, kit);
        return;
    }
    constexpr int kOthersOfAWholeLook = 3;
    std::lock_guard<SafeMutex> fg(g_filled_mutex);
    if (g_filled.size() > 64)
        g_filled.clear();
    FilledCollection& filled = g_filled[coll];
    // 0.32.230 (Nico 07:37, log 07:34:38 / 07:35:23): a game beard bought over a worn NPC beard never stayed. The game
    // fills the shop's look with the item looked at, then the worn look; its own worn item of the same kind stays out
    // (same kit category), a worn NPC style does not (NPC kits have categories of their own) - so the NPC beard went
    // into the look the shop puts on after the purchase and took the bought beard's place again. The mod does what
    // the game does for its own items: an NPC style of the kind of the game item (or remove tile) looked at stays out.
    // 0.32.269 (Nico 10:57: with a normal beard worn, Clean Shaven in the NPC tab showed that beard): the tile has no
    // kit, so the game sees nothing of the worn beard's kind in the look and puts the worn beard in after it. In the
    // tile's look the worn game beard's kits and every NPC beard stay out.
    if (filled.beard_off && kit != kBeardOffTile) {
        AppearanceItem b{};
        const bool npc_beard = is_virtual_item(kit) && !is_reset_item(kit) && describe(kit, b) &&
                               b.group == StyleGroup::FacialHair && b.sub_page == 3;
        if (npc_beard || std::find(filled.worn_out.begin(), filled.worn_out.end(), kit) != filled.worn_out.end()) {
            g_dressing = true;
            remove_collection_item(coll, kit);
            g_dressing = false;
            static std::atomic<int> lines{0};
            if (lines.fetch_add(1) < 20)
                log("shop look %08X of the Clean Shaven tile: worn beard kit %08X left out", coll, kit);
            return;
        }
    }
    const bool first_style = filled.inserts++ == 0;
    if (!first_style && is_virtual_item(kit)) {
        bool gone;
        {
            std::lock_guard<SafeMutex> g(g_removed_mutex);
            gone = g_removed_in_shop.count(kit) != 0;
        }
        if (gone) {
            g_dressing = true;
            remove_collection_item(coll, kit);
            g_dressing = false;
            static std::atomic<int> lines{0};
            if (lines.fetch_add(1) < 20)
                log("shop look %08X: NPC style %08X was removed by the shop and is not the style looked at: left out",
                    coll, kit);
            return;
        }
    }
    if (uint32_t gk = 0; true) {
        int sub = -1;
        if (game_item_kind(kit, gk, sub)) {
            filled.kind_tile = kit;
            filled.kind_groups = gk;
            filled.kind_sub = sub;
            std::vector<uint32_t> kept;
            {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (const auto it = g_kept.find(g_player_model.load(std::memory_order_relaxed)); it != g_kept.end())
                    kept = it->second;
            }
            g_dressing = true;
            for (uint32_t k : kept)
                if (style_of_kind(k, gk, sub))
                    remove_collection_item(coll, k);
            g_dressing = false;
        } else if (filled.kind_tile && style_of_kind(kit, filled.kind_groups, filled.kind_sub)) {
            g_dressing = true;
            remove_collection_item(coll, kit);
            g_dressing = false;
            static std::atomic<int> lines{0};
            if (lines.fetch_add(1) < 40)
                log("shop look %08X: worn NPC style %08X left out, the shop shows %08X of the same kind (the game does "
                    "the same with its own worn item)", coll, kit, filled.kind_tile);
            return;
        } else if (!filled.worn_out.empty() &&
                   std::find(filled.worn_out.begin(), filled.worn_out.end(), kit) != filled.worn_out.end()) {
            g_dressing = true;
            remove_collection_item(coll, kit);
            g_dressing = false;
            return;
        } else if (AppearanceItem a{}; is_virtual_item(kit) && !is_reset_item(kit) && describe(kit, a) &&
                                       (a.group != StyleGroup::FacialHair || a.sub_page == 3)) {
            // An NPC style the player does not wear = the one looked at: the worn game item of its kind stays out.
            bool kept_one = false;
            std::vector<uint32_t> kept;
            {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (const auto it = g_kept.find(g_player_model.load(std::memory_order_relaxed)); it != g_kept.end())
                    kept = it->second;
            }
            kept_one = std::find(kept.begin(), kept.end(), kit) != kept.end();
            if (!kept_one && a.group != StyleGroup::Tattoos && a.group != StyleGroup::Piercings) {
                filled.worn_out = worn_game_kits_of_kind(a.group);
                // and the worn NPC style of its kind (log 07:51:30: the kept NPC beard stood in every NPC beard's look)
                const bool by_sub = a.group == StyleGroup::Hair || a.group == StyleGroup::FacialHair;
                for (uint32_t k : kept) {
                    AppearanceItem b{};
                    if (k != kit && describe(k, b) && b.group == a.group && (!by_sub || b.sub_page == a.sub_page))
                        filled.worn_out.push_back(k);
                }
                if (!filled.worn_out.empty()) {
                    g_dressing = true;
                    for (uint32_t k : filled.worn_out)
                        remove_collection_item(coll, k);
                    g_dressing = false;
                    static std::unordered_set<uint32_t> told;
                    if (told.size() < 60 && told.insert(coll).second)
                        log("shop look %08X: NPC style %08X looked at, the worn style of its kind (%08X, %zu kits) "
                            "left out", coll, kit, filled.worn_out[0], filled.worn_out.size());
                }
            }
        }
    }
    AppearanceItem known{};
    if (!is_reset_item(kit) && !is_virtual_item(kit) && !describe(kit, known) && !filled.whole_look &&
        ++filled.others >= kOthersOfAWholeLook) {
        filled.whole_look = true;
        g_dressing = true;
        for (uint32_t ours : filled.put_in)
            remove_collection_item(coll, ours);
        for (uint32_t theirs : filled.taken)
            insert_kit(coll, theirs);
        g_dressing = false;
        log("the game fills collection %08X with a whole look (clothes too), not a shop preview: left as it is, %zu "
            "kept styles taken out again, %zu of its kits put back", coll, filled.put_in.size(), filled.taken.size());
        filled.put_in.clear();
        filled.taken.clear();
        untie_hair(coll, filled, g_player_model.load(std::memory_order_relaxed));
    }
    if (filled.whole_look)
        return;
    // Scrolling through NPC make-up (or nails): the game takes the style shown before out of its preview by kit
    // category, but NPC make-ups have categories of their own, so they piled up on the preview ped (Nico
    // 2026-12-12). Only one of a kind is worn: the one shown before goes out. Switch: [Developer] makeup_replace.
    if (AppearanceItem shown{}; g_options.makeup_replace && is_virtual_item(kit) && !is_reset_item(kit) &&
                                describe(kit, shown) &&
                                (shown.group == StyleGroup::Makeup || shown.group == StyleGroup::Nails)) {
        g_dressing = true;
        size_t out = 0;
        for (uint32_t before : filled.npc_one_of_a_kind) {
            AppearanceItem b{};
            if (before != kit && describe(before, b) && b.group == shown.group && remove_collection_item(coll, before))
                ++out;
        }
        g_dressing = false;
        filled.npc_one_of_a_kind.assign(1, kit);
        static std::atomic<int> lines{0};
        if (out && lines.fetch_add(1) < 20)
            log("shop preview %08X: NPC %s %08X shown, %zu shown before taken out of the preview", coll,
                shown.group == StyleGroup::Makeup ? "make-up" : "nails", kit, out);
    }
    // 0.32.317: a previewed style with lashes/brows of its own: the base lash/brow kits leave the preview (the shop
    // look is what a purchase puts on), as the game's own lash make-ups take the base lash kit's place
    const uint8_t preview_face = is_reset_item(kit) ? 0 : style_face_parts(std::vector<uint32_t>{kit});
    if (preview_face) {
        g_dressing = true;
        size_t out = 0;
        for (uint32_t b : {0x1C25D5E8u, 0x5D08BCE5u, 0x5305781Bu, 0xD76E68C3u, 0xF63C8256u, 0x025F155Au, 0x2E50B2E8u, 0xAACA11B0u}) {
            if (!(((preview_face & 1) && is_base_lash_kit(b)) || ((preview_face & 2) && is_base_brow_kit(b))))
                continue;
            if (remove_collection_item(coll, b)) {
                ++out;
                if (std::find(filled.taken.begin(), filled.taken.end(), b) == filled.taken.end())
                    filled.taken.push_back(b);
            }
        }
        g_dressing = false;
        static std::atomic<int> lines{0};
        if (out && lines.fetch_add(1) < 30)
            log("shop preview %08X: %08X brings its own %s: %zu base kits out of the preview", coll, kit,
                preview_face == 3 ? "lashes and brows" : preview_face & 1 ? "lashes" : "brows", out);
    }
    [&] {
        std::vector<uint32_t> kits;
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            if (!g_options.redress_after_load)
                return;
            const auto it = g_kept.find(g_player_model.load(std::memory_order_relaxed));
            if (it != g_kept.end())
                kits = it->second;
        }
        filter_by_last_check(g_player_model.load(std::memory_order_relaxed), kits);
        if (kits.empty())
            return;
        const uint64_t previewed = slot_of(kit);
        const uint32_t category = previewed ? 0 : kit_category(kit); // a style the lists do not know
        // 0.32.230 (Nico 07:37: a game beard bought over an NPC beard never stays, the NPC beard comes back; log
        // 07:34:38 / 07:35:23: the game's purchase took the NPC beard out, then dressed the player from the shop's
        // look, which still held it). The game's own items are mostly not in the mod's lists: slot_of() was 0, the
        // kit categories of game and NPC beards differ, so the kept NPC beard went into the game beard's preview and
        // so into what the shop puts on after the purchase. The game takes the worn item of the same kind out of its
        // preview: the mod does the same, with the kind of the shop item (price table) or of the remove tile.
        uint32_t kind_groups = 0;
        int kind_sub = -1;
        if (!previewed)
            game_item_kind(kit, kind_groups, kind_sub);
        auto same_kind = [&](uint32_t kept) { return style_of_kind(kept, kind_groups, kind_sub); };
        g_dressing = true;
        size_t kind_out = 0;
        for (uint32_t kept : kits) {
            if (kept == kit)
                continue;
            const bool by_kind = same_kind(kept) || ((preview_face & 1) && is_base_lash_kit(kept)) ||
                                 ((preview_face & 2) && is_base_brow_kit(kept));
            kind_out += by_kind ? 1 : 0;
            const bool replaced = by_kind || (previewed ? slot_of(kept) == previewed
                                                        : category && kit_category(kept) == category);
            const bool was_on = remove_collection_item(coll, kept);
            const bool ours = std::find(filled.put_in.begin(), filled.put_in.end(), kept) != filled.put_in.end();
            if (replaced) {
                if (was_on && !ours)
                    filled.taken.push_back(kept);
                continue;
            }
            if (!was_on)
                remove_slot_rivals(coll, kept, &filled.taken);
            if (insert_kit(coll, kept) && !was_on && !ours)
                filled.put_in.push_back(kept);
        }
        g_dressing = false;
        if (kind_out) {
            static std::unordered_set<uint32_t> told_kind;
            if (told_kind.size() < 400 && told_kind.insert(coll).second)
                log("shop preview %08X of %08X (a game item or remove tile): %zu kept NPC styles of the same kind left "
                    "out, like the game does with its own worn item", coll, kit, kind_out);
        }
        // Once per collection: what the mod added to it (to tell a preview from a look that is not the player's).
        static std::unordered_set<uint32_t> told;
        if (!filled.put_in.empty() && told.size() < 400 && told.insert(coll).second)
            log("collection %08X the game fills in a style shop (first seen with item %08X): %zu kept styles of model %08X "
                "added, %zu kits taken out for them", coll, kit, filled.put_in.size(),
                g_player_model.load(std::memory_order_relaxed), filled.taken.size());
    }();
    tie_hair_in_preview(coll, filled);
}

uint32_t last_previewed_kit() { return g_last_kit.load(std::memory_order_relaxed); }

uint64_t ms_since_last_preview()
{
    const uint64_t at = g_last_kit_ms.load(std::memory_order_relaxed);
    return at ? GetTickCount64() - at : UINT64_MAX;
}

void on_purchase_checked(uint32_t error)
{
    // Research (NPC make-up, 2026-12-11: a second purchase stacks on the first, no tick): what the shop's script
    // changes in the inventory at a purchase, and every item call about a make-up being bought.
    if (g_options.developer) {
        trace_item_natives(20000);
        const uint32_t kit = last_previewed_kit();
        if (const size_t v = virtual_style_index(kit); v != SIZE_MAX && kVirtualStyleKits[v].group == StyleGroup::Makeup) {
            watch_item_calls(kit);
            log("watch %08X: NPC make-up at the purchase check (answer %08X), the calls about it are written down", kit, error);
        }
    }
    std::lock_guard<SafeMutex> g(g_mutex);
    g_pending_kit = error == 0 && ms_since_last_preview() <= kPurchaseWindowMs ? last_previewed_kit() : 0;
    g_pending_ms = GetTickCount64();
}

// The purchase code looks the bought NPC style up itself. Barbers go on to _INVENTORY_APPLY_ITEM_COLLECTION, tattoo
// studios do not, so the purchase is noted from here: by the tick, not inside the game's lookup.
void on_purchase_item_lookup(uint32_t kit)
{
    if (is_reset_item(kit))
        return;
    g_booked_kit.store(kit, std::memory_order_relaxed);
    g_booked_ms.store(GetTickCount64(), std::memory_order_relaxed);
}

// 0.32.198 (Nico 20:39, bald Lucia): a purchase is booked into the inventory the shop checked (C0000002 Lucia,
// C0000003 Jason); around a character switch the played model can already be the other one (20:32:01: Lucia's
// hair bought into her inventory, noted for Jason). The inventory decides whose purchase it is.
uint32_t purchase_model()
{
    const uint32_t played = g_player_model.load(std::memory_order_relaxed);
    const uint32_t inv = g_inventory.load(std::memory_order_relaxed);
    const uint32_t owner = inv == 0xC0000002u ? 0x3F959856u : inv == 0xC0000003u ? 0x1545B75Du : 0;
    if (owner && owner != played) {
        static std::atomic<uint64_t> last_said{0};
        const uint64_t now = GetTickCount64();
        if (now - last_said.exchange(now) > 2000) // 0.32.369: once per purchase, not per caller
            log("purchase in inventory %08X belongs to model %08X (played model %08X): noted for %08X", inv, owner, played,
            owner);
        return owner;
    }
    return played;
}

// 0.32.221 (log 2026-12-12 23:30:29 / 23:36:23: "bought NPC style 10A25D66" = the last previewed make-up, while
// the game bought hairstyle 00CFFADC): what a purchase buys is read from the game's own "put in" record, which the
// transaction hands to INVENTORY_COMPARE_GUIDS before _INVENTORY_APPLY_ITEM_COLLECTION. No guess from previews.
std::atomic<uint32_t> g_record_item{0};
std::atomic<uint64_t> g_record_ms{0};
std::atomic<uint32_t> g_record_booked{0};  // booked from the record: the later item lookup must not book it again
std::atomic<uint64_t> g_record_booked_ms{0};

// The kind a bought item replaces (beards, make-up, nails, grills): StyleGroup bits + sub page, 0 = none of those.
bool bought_kind(uint32_t in, uint32_t& groups, int& sub)
{
    groups = 0;
    sub = -1;
    AppearanceItem a{};
    if (is_reset_item(in))
        return false;
    if (is_virtual_item(in) && describe(in, a)) {
        if (a.group == StyleGroup::FacialHair && a.sub_page == 3) {
            groups = group_bit(a.group);
            sub = 3;
        } else if (a.group == StyleGroup::Makeup || a.group == StyleGroup::Nails || a.group == StyleGroup::Grills) {
            groups = group_bit(a.group);
        }
    } else if (!game_item_kind(in, groups, sub)) {
        groups = 0;
    }
    return groups != 0;
}

// 0.32.234 (Nico 08:07 / 08:23: the tick comes and goes, also among the game's own make-ups; log 08:22:45: after a
// game make-up was bought the inventory showed NPC make-up 18C412D7 worn and DC1FC815 held, both on the ped, neither
// on the kept list). NPC make-ups left on the ped from earlier purchases: an NPC style's kit is its item, so each
// time the shop dresses the player from her look the engine puts those items back and one of them takes the single
// make-up slot's "worn" from the item just bought. The game's own flow leaves nothing of the old item behind: at a
// purchase every other NPC style of the bought kind leaves the ped, the shop's ped, the stored outfit and the list.
std::atomic<uint32_t> g_clean_in{0};
void clean_kind_leftovers(EntityHandle ped, uint32_t model)
{
    const uint32_t in = g_clean_in.exchange(0, std::memory_order_relaxed);
    uint32_t groups = 0;
    int sub = -1;
    if (!in || !ped.valid() || !bought_kind(in, groups, sub) || !outfit_calls_ready())
        return;
    std::vector<uint32_t> on, parts, off;
    const EntityHandle other = shop_ped();
    if (ped_worn_kits(ped, on, parts))
        for (uint32_t kit : on)
            if (kit != in && style_of_kind(kit, groups, sub))
                off.push_back(kit);
    // 0.32.236 (log 08:36:29: the shop's own ped still wore 09423A3B, the player did not, and the next dressing
    // brought it back): the shop's ped is looked at as well.
    on.clear();
    parts.clear();
    if (other.valid() && !(other == ped) && ped_worn_kits(other, on, parts))
        for (uint32_t kit : on)
            if (kit != in && style_of_kind(kit, groups, sub) && std::find(off.begin(), off.end(), kit) == off.end())
                off.push_back(kit);
    const bool was = g_dressing.exchange(true);
    for (uint32_t kit : off) {
        take_style_off_ped(ped, kit);
        if (other.valid() && !(other == ped))
            take_style_off_ped(other, kit);
    }
    uint32_t who = 0, outfit = 0;
    const uint32_t stored = stored_outfit_of_player(&who, &outfit);
    size_t kept_out = 0;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        if (const auto it = g_kept.find(model); it != g_kept.end()) {
            const size_t before = it->second.size();
            std::erase_if(it->second, [&](uint32_t k) { return k != in && style_of_kind(k, groups, sub); });
            kept_out = before - it->second.size();
            if (kept_out)
                g_dirty = true;
        }
    }
    if (stored)
        for (const AppearanceItem& k : kVirtualStyleKits)
            if (k.hash != in && (groups & group_bit(k.group)) && (sub < 0 || k.sub_page == sub))
                remove_collection_item(stored, k.hash);
    g_dressing = was;
    std::string words;
    for (uint32_t kit : off) {
        char w[12];
        std::snprintf(w, sizeof w, " %08X", kit);
        if (words.size() < 90)
            words += w;
    }
    log("purchase of %08X: %zu other NPC styles of its kind were still on the player or the shop's ped:%s; taken off, %zu left the kept "
        "list, stored outfit %08X cleared of the kind", in, off.size(), words.empty() ? " none" : words.c_str(), kept_out,
        stored);
}

// 0.32.232 (log 07:54:44 / 07:54:53: the game booked each make-up right - new one worn, old one out - and half a
// second later the shop dressed the player from its look, which held another NPC make-up (01BD932C, DC1FC815). An
// NPC style's kit is its item, so the engine put that item into the single make-up slot again and the bought one
// was no longer worn = no tick). A game item's look never holds a second item of the bought kind: for five seconds
// after a purchase the look the game puts on the player holds no other NPC style of the kind just bought.
// 0.32.236 (log 08:36:21-08:36:30, script func at shared.cs 1367474): the shop script first reads the look's kits
// into a list (_FETCH_OUTFIT_COLLECTION_KITS_ASYNC) and hands THAT list to _ADD_INVENTORY_ITEM_TO_PED, so taking
// the other NPC styles out of the look right before the dressing (0.32.232) came too late: the list still named
// them, the engine put their items back and one took the slot's "worn" until the mod's passes 2 s later (Nico
// 08:36: the tick jumps, lag). Now the look loses them before its kits are read.
static size_t strip_others_of_bought_kind(uint32_t coll, uint32_t& in, uint64_t& age)
{
    in = g_record_booked.load(std::memory_order_relaxed);
    age = GetTickCount64() - g_record_booked_ms.load(std::memory_order_relaxed);
    if (g_dressing.load(std::memory_order_relaxed) || !coll || !in || age > 5000 || !outfit_calls_ready())
        return 0;
    uint32_t groups = 0;
    int sub = -1;
    bought_kind(in, groups, sub);
    if (!groups)
        return 0;
    g_dressing = true;
    size_t n = 0;
    for (const AppearanceItem& k : kVirtualStyleKits)
        if (k.hash != in && !is_reset_item(k.hash) && (groups & group_bit(k.group)) && (sub < 0 || k.sub_page == sub)) {
            remove_collection_item(coll, k.hash);
            ++n;
        }
    g_dressing = false;
    return n;
}

void before_look_kits_fetched(uint32_t coll)
{
    uint32_t in = 0;
    uint64_t age = 0;
    const size_t n = strip_others_of_bought_kind(coll, in, age);
    static std::atomic<int> lines{0};
    if (in && age < 15000 && lines.fetch_add(1) < 60)
        log("look %08X: its kits are read %llu ms after the purchase of %08X: %s (%zu looked for)", coll,
            static_cast<unsigned long long>(age), in,
            n ? "no other NPC style of its kind in it" : "left as it is", n);
}

void before_player_dressed(uint64_t ped_lo, uint64_t ped_hi, uint32_t coll)
{
    if (ped_lo != g_player_lo.load(std::memory_order_relaxed) || ped_hi != g_player_hi.load(std::memory_order_relaxed))
        return;
    uint32_t in = 0;
    uint64_t age = 0;
    const size_t n = strip_others_of_bought_kind(coll, in, age);
    static std::atomic<int> lines{0};
    if (n && lines.fetch_add(1) < 40)
        log("look %08X the game puts on the player %llu ms after the purchase of %08X: no other NPC style of its kind "
            "in it (%zu looked for)", coll, static_cast<unsigned long long>(age), in, n);
}

// 0.32.226 research: right after a purchase (first tick, before the mod's own make-up passes), whether the game
// itself un-wore the item it took out and wore the one it put in. Compare a game item's purchase with an NPC one's.
std::atomic<uint32_t> g_after_in{0}, g_after_out{0}, g_record_out{0};
std::atomic<uint64_t> g_record_out_ms{0};

void on_purchase_out_record(uint32_t item)
{
    g_record_out.store(item, std::memory_order_relaxed);
    g_record_out_ms.store(GetTickCount64(), std::memory_order_relaxed);
}

// 0.32.227 research: the item a purchase took out (count 0 right after) is back a second later, worn (07:17:45 ->
// 07:17:46, NPC make-up 061AD6FE), so the next NPC make-up cannot be worn. For 8 s after a purchase the item taken out
// and the one put in are read every script tick; the moment either changes, it is logged with the black box (the
// game's native events of the 5 s before), to find what brings it back.
uint32_t g_wo_inv = 0, g_wo_out = 0, g_wo_in = 0;
uint64_t g_wo_until = 0;
std::string g_wo_last;

std::string wo_state()
{
    char b[160];
    std::snprintf(b, sizeof b, "out %08X count %u %s, in %08X count %u %s", g_wo_out, inventory_item_count(g_wo_inv, g_wo_out),
                  inventory_item_worn(g_wo_inv, g_wo_out) ? "worn" : "not worn", g_wo_in,
                  inventory_item_count(g_wo_inv, g_wo_in), inventory_item_worn(g_wo_inv, g_wo_in) ? "worn" : "not worn");
    return b;
}

std::atomic<uint32_t> g_wo_pending_in{0}, g_wo_pending_out{0};

// 0.32.233 (Nico 08:07: the tick is unreliable even among the game's own make-ups; log 08:07:11: a bought game
// make-up is "not worn" right after the shop dresses the player): everything of the bought item's kind the
// inventory holds (w = worn there, p = its kits on the player's ped), game items and NPC styles.
std::string wo_kind_text()
{
    StyleGroup group;
    PriceKind price;
    AppearanceItem a{};
    const auto* k = std::lower_bound(std::begin(kShopItemKinds), std::end(kShopItemKinds), g_wo_in,
                                     [](const ShopItemKind& e, uint32_t v) { return e.item < v; });
    if (is_virtual_item(g_wo_in) && describe(g_wo_in, a)) {
        group = a.group;
    } else if (k != std::end(kShopItemKinds) && k->item == g_wo_in) {
        switch (k->kind) {
        case PriceKind::FacialHair: group = StyleGroup::FacialHair; break;
        case PriceKind::MakeUp: group = StyleGroup::Makeup; break;
        case PriceKind::Nails: group = StyleGroup::Nails; break;
        default: return "";
        }
    } else {
        return "";
    }
    switch (group) {
    case StyleGroup::FacialHair: price = PriceKind::FacialHair; break;
    case StyleGroup::Makeup: price = PriceKind::MakeUp; break;
    case StyleGroup::Nails: price = PriceKind::Nails; break;
    default: return "";
    }
    std::vector<uint32_t> on, parts;
    const EntityHandle player{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    const bool read = player.valid() && ped_worn_kits(player, on, parts);
    std::string text;
    auto add = [&](uint32_t item, bool npc) {
        const uint32_t n = inventory_item_count(g_wo_inv, item);
        bool ped = false;
        if (read)
            for (uint32_t kit : kits_of_item(item))
                ped = ped || std::find(on.begin(), on.end(), kit) != on.end();
        if (read && npc)
            ped = ped || std::find(on.begin(), on.end(), item) != on.end();
        if (!n && !ped)
            return;
        char b[40];
        std::snprintf(b, sizeof b, " %s%08X:%u%s%s", npc ? "+" : "", item, n, inventory_item_worn(g_wo_inv, item) ? "w" : "",
                      ped ? "p" : "");
        if (text.size() < 900)
            text += b;
    };
    for (const ShopItemKind& e : kShopItemKinds)
        if (e.kind == price && !is_virtual_item(e.item))
            add(e.item, false);
    for (const AppearanceItem& v : kVirtualStyleKits)
        if (v.group == group && !is_reset_item(v.hash))
            add(v.hash, true);
    return " | of its kind (+ NPC, item:count, w worn, p on the ped" + std::string(read ? "" : ", ped not read") + "):" +
           (text.empty() ? " none" : text);
}

void wo_kind_log()
{
    const std::string t = wo_kind_text();
    if (g_log && !t.empty())
        g_log(("after the purchase" + t).c_str());
}

void watch_out_item_tick()
{
    // 0.32.229: the watch starts at the first script tick after the purchase (not at the 0.5 s check): the item taken
    // out came back within a second, before the old start.
    if (const uint32_t in = g_wo_pending_in.exchange(0, std::memory_order_relaxed)) {
        g_wo_inv = g_inventory.load(std::memory_order_relaxed);
        g_wo_in = in;
        g_wo_out = g_wo_pending_out.exchange(0, std::memory_order_relaxed);
        g_wo_until = GetTickCount64() + 8000;
        g_wo_last = wo_state();
        log("after the purchase, first tick: %s", g_wo_last.c_str());
        wo_kind_log();
        return;
    }
    if (!g_wo_until)
        return;
    if (GetTickCount64() > g_wo_until) {
        log("after the purchase, 8 s later: %s", wo_state().c_str());
        wo_kind_log();
        g_wo_until = 0;
        return;
    }
    const std::string now = wo_state();
    if (now == g_wo_last)
        return;
    log("after the purchase, it changed: %s (was %s)", now.c_str(), g_wo_last.c_str());
    wo_kind_log();
    wide_trace_purchase_started("the marks changed after a purchase: " + now);
    g_wo_last = now;
}

void log_state_after_purchase()
{
    const uint32_t in = g_after_in.exchange(0, std::memory_order_relaxed);
    const uint32_t out = g_after_out.exchange(0, std::memory_order_relaxed);
    if (!in)
        return;
    const uint32_t inv = g_inventory.load(std::memory_order_relaxed);

    auto state = [&](uint32_t item) {
        if (!item)
            return std::string("-");
        char b[96];
        std::snprintf(b, sizeof b, "%08X (%s) count %u, %s", item, is_virtual_item(item) ? "NPC" : "game",
                      inventory_item_count(inv, item), inventory_item_worn(inv, item) ? "worn" : "NOT worn");
        return std::string(b);
    };
    log("after the purchase, the game's own marks: put in %s; taken out %s", state(in).c_str(), state(out).c_str());
}

void on_purchase_add_record(uint32_t item)
{
    g_record_item.store(item, std::memory_order_relaxed);
    g_record_ms.store(GetTickCount64(), std::memory_order_relaxed);
}

void note_booked_purchase()
{
    log_state_after_purchase();
    const uint32_t kit = g_booked_kit.exchange(0, std::memory_order_relaxed);
    if (kit && kit == g_record_booked.load(std::memory_order_relaxed) &&
        GetTickCount64() - g_record_booked_ms.load(std::memory_order_relaxed) < 10000)
        return; // already booked from the purchase's own record
    // 0.32.369 (log 23:39-23:42, converter thread: "purchases booked into Jason's inventory while Lucia was played"):
    // this runs every 0.5 s; asking purchase_model() without a booked kit only wrote its "purchase in inventory ..."
    // line twice a second (the shop had last checked Jason's inventory while the game dressed his ped) - nothing was
    // booked. The owner is asked only for a real booking now.
    if (!kit)
        return;
    const uint32_t model = purchase_model();
    if (model && g_options.remember)
        note_bought(model, hair_variant_chosen(kit)); // 0.32.149: the variant the hair tile showed
}

void on_purchase_applied(bool ok)
{
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        g_pending_kit = 0; // 0.32.221: the previewed kit is no longer used to book a purchase
    }
    const uint32_t item = g_record_item.exchange(0, std::memory_order_relaxed);
    const bool fresh = item && GetTickCount64() - g_record_ms.load(std::memory_order_relaxed) < 3000;
    if (!ok || !fresh) {
        if (ok)
            log("purchase applied, but the game's put-in record was not seen: nothing booked by the mod here");
        return;
    }
    if (is_reset_item(item)) {
        if (item == kBeardOffTile) {
            // 0.32.233: bought for real; the mod's own lists follow (kept list, stored outfit, the shop's own ped)
            log("purchase applied: the game put in the beard remove tile %08X, the mod's lists follow", item);
            g_wo_pending_out.store(GetTickCount64() - g_record_out_ms.load(std::memory_order_relaxed) < 3000
                                       ? g_record_out.exchange(0, std::memory_order_relaxed) : 0,
                                   std::memory_order_relaxed);
            g_wo_pending_in.store(item, std::memory_order_relaxed);
            kept_styles_remove_all(item);
        }
        return;
    }
    const uint32_t model = purchase_model();
    log("purchase applied: the game put in item %08X (%s)", item, is_virtual_item(item) ? "NPC style" : "game item");
    {
        std::lock_guard<SafeMutex> g(g_removed_mutex);
        g_removed_in_shop.erase(item);
    }
    g_after_in.store(item, std::memory_order_relaxed);
    g_after_out.store(GetTickCount64() - g_record_out_ms.load(std::memory_order_relaxed) < 3000
                          ? g_record_out.exchange(0, std::memory_order_relaxed) : 0,
                      std::memory_order_relaxed);
    g_wo_pending_out.store(g_after_out.load(std::memory_order_relaxed), std::memory_order_relaxed);
    g_wo_pending_in.store(item, std::memory_order_relaxed);
    if (model && g_options.remember)
        note_bought(model, hair_variant_chosen(item));
    g_record_booked.store(item, std::memory_order_relaxed);
    g_record_booked_ms.store(GetTickCount64(), std::memory_order_relaxed);
    g_clean_in.store(item, std::memory_order_relaxed);
}

// Another mod puts looks on the player (a character editor, a trainer's wardrobe ...): from then on the mod leaves
// the player's look alone for the rest of the game session, so the two do not undo each other's work.
std::atomic<bool> g_other_mod{false};
std::atomic<uint64_t> g_script_dress_ms{0}; // the game's scripts (or a mod through them) last dressed the player
std::atomic<bool> g_shop_visited{false};
char g_other_mod_name[64] = ""; // written once, before g_other_mod is set

// A ped the game's scripts dress that is not the player: a shop may show its menu's look on a ped of its own. A
// removal has to take its styles off that ped too, or the menu keeps showing them.
std::atomic<uint64_t> g_other_ped_lo{0}, g_other_ped_hi{0}, g_other_ped_ms{0};

EntityHandle shop_ped()
{
    constexpr uint64_t kSeenWithinMs = 10 * 60 * 1000;
    const uint64_t at = g_other_ped_ms.load(std::memory_order_relaxed);
    if (!at || GetTickCount64() - at > kSeenWithinMs)
        return {};
    return {g_other_ped_lo.load(std::memory_order_relaxed), g_other_ped_hi.load(std::memory_order_relaxed)};
}

// A barber shows its menu on a ped of its own, which is gone the moment the player stands up: the menu is closed
// then, although the last preview is not long ago. Asked every tick while a preview was lately.
std::atomic<uint64_t> g_shop_ped_alive_ms{0};
std::atomic<uint64_t> g_shop_ped_gone_ms{0};

void watch_shop_ped()
{
    if (ms_since_last_preview() >= kShopQuietMs)
        return;
    const EntityHandle other = shop_ped();
    if (!other.valid())
        return;
    std::vector<uint32_t> on, parts;
    const uint64_t now = GetTickCount64();
    if (ped_worn_kits(other, on, parts)) {
        g_shop_ped_alive_ms = now;
    } else if (const uint64_t alive = g_shop_ped_alive_ms.exchange(0)) {
        g_shop_ped_gone_ms = now;
        g_bought_makeup = 0;
        g_bought_nails = 0;
        if (g_grill_previewed.exchange(false))
            g_grill_check_due = true;
        log("the shop's own ped is gone (seen %llu ms ago): the shop's menu is closed, the look check need not wait",
            static_cast<unsigned long long>(now - alive));
    }
}

// Whether a shop menu is probably open: a preview lately, and the shop's own ped not gone since.
// 0.32.177: the shop's own ped vanished after its last preview = the menu was closed (no quiet time: the studio
// panels stay while the player sits on one tile).
bool shop_closed_since_preview()
{
    return g_shop_ped_gone_ms.load(std::memory_order_relaxed) >= g_last_kit_ms.load(std::memory_order_relaxed);
}

// 0.32.220: for the purchase guard - the shop's ped is still there since the last preview (any time in the last
// 15 min). shop_menu_open() wants a preview in the last 8 s: the game bought NPC beard 00CFFADC at 23:30:29 with no
// press, 11 s after the last preview (Nico stood on the tile), and the guard did not look.
bool shop_menu_open_for_guard()
{
    const uint64_t at = g_last_kit_ms.load(std::memory_order_relaxed);
    return at && GetTickCount64() - at < 15 * 60 * 1000 && g_shop_ped_gone_ms.load(std::memory_order_relaxed) < at;
}

bool shop_menu_open()
{
    if (ms_since_last_preview() >= kShopQuietMs)
        return false;
    return g_shop_ped_gone_ms.load(std::memory_order_relaxed) < g_last_kit_ms.load(std::memory_order_relaxed);
}

void on_ped_dressed(uint64_t ped_lo, uint64_t ped_hi, const char* other_mod)
{
    if (g_dressing.load(std::memory_order_relaxed))
        return;
    const bool player = ped_lo == g_player_lo.load(std::memory_order_relaxed) &&
                        ped_hi == g_player_hi.load(std::memory_order_relaxed);
    {
        static std::atomic<int> lines{0};
        if (!player && (ped_lo || ped_hi)) {
            const bool fresh = g_other_ped_lo.exchange(ped_lo) != ped_lo;
            g_other_ped_hi.store(ped_hi, std::memory_order_relaxed);
            g_other_ped_ms.store(GetTickCount64(), std::memory_order_relaxed);
            if (fresh && lines.fetch_add(1) < 20)
                log("the game's scripts dress a ped that is not the player (%016llX %016llX; the player is %016llX %016llX)",
                    static_cast<unsigned long long>(ped_lo), static_cast<unsigned long long>(ped_hi),
                    static_cast<unsigned long long>(g_player_lo.load(std::memory_order_relaxed)),
                    static_cast<unsigned long long>(g_player_hi.load(std::memory_order_relaxed)));
        } else if (player && lines.load() < 20 && ms_since_last_preview() < kShopQuietMs) {
            static std::atomic<int> player_lines{0};
            if (player_lines.fetch_add(1) < 5)
                log("the game's scripts dress the player in a shop menu");
        }
    }
    if (other_mod && player && !g_other_mod.load(std::memory_order_relaxed)) {
        std::snprintf(g_other_mod_name, sizeof g_other_mod_name, "%s", other_mod);
        g_other_mod.store(true, std::memory_order_release);
        log("another mod (%s) put a look on the player%s", other_mod,
            g_options.yield_to_other_mods ? ": bought NPC styles are no longer put back on in this game session"
                                          : " (other_look_mods=0: the mod carries on)");
    }
    if (player) {
        g_player_dressed.store(true, std::memory_order_relaxed);
        g_script_dress_ms.store(GetTickCount64(), std::memory_order_relaxed);
    }
}

// Not every mod dresses the player through the script calls watched above (a character editor may hook the game's
// own dressing code). What shows then is the outcome: a kept style the mod put back on is gone again, over and over,
// with no shop open and no dressing by the game's scripts in between. After the third time within a minute the mod
// takes it that another mod wants the look its way and yields like above.
bool g_went_on = true; // the styles were on, or the mod put them on, since the last loss counted
constexpr int kLookFights = 3;
constexpr uint64_t kLookFightWindowMs = 60000;

bool note_look_fight(uint32_t kit)
{
    static uint64_t lost[kLookFights] = {};
    const uint64_t now = GetTickCount64();
    if (now - g_script_dress_ms.load(std::memory_order_relaxed) < 10000)
        return false; // the game dressed the player just now: its doing, not a fight
    if (tied_hair_in_use())
        return false; // the studio's Head & Neck had the hair tied back lately: not another mod
    if (std::find(g_seen_on.begin(), g_seen_on.end(), kit) == g_seen_on.end())
        return false; // never seen on the player: it may simply not go on
    if (!g_went_on)
        return false; // still the same loss as last time
    g_went_on = false;
    std::copy(std::begin(lost) + 1, std::end(lost), std::begin(lost));
    lost[kLookFights - 1] = now;
    if (!lost[0] || now - lost[0] > kLookFightWindowMs || g_other_mod.load(std::memory_order_relaxed))
        return false;
    std::snprintf(g_other_mod_name, sizeof g_other_mod_name, "%s", "a mod that does not use the game's script calls");
    g_other_mod.store(true, std::memory_order_release);
    log("kept NPC style %08X was taken off the player %d times within a minute: another mod changes the look%s", kit,
        kLookFights,
        g_options.yield_to_other_mods ? "; bought NPC styles are no longer put back on in this game session"
                                      : " (other_look_mods=0: the mod carries on)");
    return g_options.yield_to_other_mods;
}

bool other_mod_changes_look() { return g_options.yield_to_other_mods && g_other_mod.load(std::memory_order_acquire); }

void on_style_shop_visit()
{
    g_shop_list_ms.store(GetTickCount64(), std::memory_order_relaxed);
    if (other_mod_changes_look())
        g_shop_visited.store(true, std::memory_order_relaxed);
}

// Items the game was asked to unequip. The game works such a request off later, and not while a shop holds the
// inventory: each is looked at every two seconds and asked for again every ten until it is no longer worn (two
// minutes at most), and every change is logged.
struct TakeOffWatch {
    uint32_t item;
    uint64_t asked_at;
    uint64_t last_ask;
    int asks;
};
std::vector<TakeOffWatch> g_removal_check;
bool g_take_off_now = false; // g_take_off holds styles to take off the player's look at the next tick
uint64_t g_removal_check_at = 0;

void check_removals()
{
    if (!g_removal_check_at || GetTickCount64() < g_removal_check_at)
        return;
    const uint64_t now = GetTickCount64();
    g_removal_check_at = now + 2000;
    const uint32_t inventory = g_inventory.load(std::memory_order_relaxed);
    const bool mirroring = inventory_mirrors_transactions();
    for (auto it = g_removal_check.begin(); it != g_removal_check.end();) {
        const double since = static_cast<double>(now - it->asked_at) / 1000.0;
        const uint32_t held = inventory_item_count(inventory, it->item);
        if (!held || !inventory_item_worn(inventory, it->item)) {
            log("the mod's styles removed in a shop: item %08X: no longer worn %.0f s after the first of %d requests "
                "(the inventory holds %u, mirroring %s)",
                it->item, since, it->asks, held, mirroring ? "on" : "off");
            // The player still shows it until someone dresses them again: taken off the look by the mod.
            g_take_off.push_back(it->item);
            g_take_off_now = true;
            it = g_removal_check.erase(it);
            continue;
        }
        if (since > 120.0) {
            log("the mod's styles removed in a shop: item %08X: STILL WORN after %.0f s and %d requests, given up",
                it->item, since, it->asks);
            notify(Notice::Problem, "remove-failed", "A style could not be removed. Try again or reload the save.");
            it = g_removal_check.erase(it);
            continue;
        }
        if (now - it->last_ask >= 10000) {
            int64_t answer = -1;
            const TakeOff step = take_off_inventory_item(inventory, it->item, &answer);
            it->last_ask = now;
            ++it->asks;
            log("the mod's styles removed in a shop: item %08X: still worn after %.0f s, asked again (%s, request "
                "%lld, mirroring %s)",
                it->item, since, step == TakeOff::Asked ? "taken" : "not taken", static_cast<long long>(answer),
                mirroring ? "on" : "off");
        }
        ++it;
    }
    if (g_removal_check.empty())
        g_removal_check_at = 0;
}

bool style_is_of(uint32_t key, uint32_t groups)
{
    StyleGroup group{};
    return style_group_of(key, group) && (groups & group_bit(group)) != 0;
}

// One of the shops' tiles that take the mod's styles off was bought: the character's styles of the tile's kinds
// leave the mod's list, worn items of those kinds are unequipped, and the player is dressed again without them.
// Their real styles (the hair the inventory holds ...) come back when the game next dresses the player, at the latest on leaving the shop.
std::vector<uint32_t> g_worn_at_removal, g_left_at_removal, g_removed_styles;
uint64_t g_compare_removal_at = 0, g_watch_removed_until = 0;

// Log only: the kits that left the player with a removal, and whether one of them is back on later (the shop's
// menu puts its look from before the visit back on when a list is left).
void watch_removal(EntityHandle ped)
{
    const uint64_t now = GetTickCount64();
    if (g_compare_removal_at && now >= g_compare_removal_at) {
        g_compare_removal_at = 0;
        std::vector<uint32_t> on, parts;
        if (!ped_worn_kits(ped, on, parts))
            return;
        g_left_at_removal.clear();
        std::string line;
        char word[12];
        for (uint32_t kit : g_worn_at_removal)
            if (std::find(on.begin(), on.end(), kit) == on.end()) {
                g_left_at_removal.push_back(kit);
                std::snprintf(word, sizeof word, " %08X", kit);
                line += word;
            }
        log("the mod's styles removed in a shop: kits that left the player:%s", line.empty() ? " none" : line.c_str());
        g_watch_removed_until = now + 120000;
        return;
    }
    // For two minutes after a removal every change of what the player wears is written down: it names the kit a
    // shop menu shows again and when.
    static uint64_t checked = 0;
    static std::vector<uint32_t> last;
    static bool have_last = false;
    if (now >= g_watch_removed_until) {
        have_last = false;
        return;
    }
    if (now - checked < 300)
        return;
    checked = now;
    std::vector<uint32_t> on, parts;
    if (!ped_worn_kits(ped, on, parts))
        return;
    if (have_last) {
        std::string line;
        char word[12];
        for (uint32_t kit : on)
            if (std::find(last.begin(), last.end(), kit) == last.end()) {
                std::snprintf(word, sizeof word, " +%08X", kit);
                line += word;
            }
        for (uint32_t kit : last)
            if (std::find(on.begin(), on.end(), kit) == on.end()) {
                std::snprintf(word, sizeof word, " -%08X", kit);
                line += word;
            }
        if (!line.empty())
            log("after the removal, the player's kits changed (%s, %zu worn):%s",
                ms_since_last_preview() < kShopQuietMs ? "in a shop menu" : "outside a menu", on.size(), line.c_str());
    }
    static uint64_t told = 0;
    if (now - told >= 5000 && !g_removed_styles.empty()) {
        told = now;
        std::string line;
        char word[16];
        for (uint32_t style : g_removed_styles) {
            bool is_on = wears(on, parts, style);
            for (uint32_t kit : kits_of_item(style))
                is_on = is_on || wears(on, parts, kit);
            std::snprintf(word, sizeof word, " %08X %s", style, is_on ? "ON" : "off");
            line += word;
        }
        log("after the removal (%s, %zu kits, %zu parts): removed styles on the player:%s",
            ms_since_last_preview() < kShopQuietMs ? "in a shop menu" : "outside a menu", on.size(), parts.size(),
            line.c_str());
        if (const EntityHandle other = shop_ped(); other.valid() && !(other == ped)) {
            std::vector<uint32_t> their, their_parts;
            const bool read = ped_worn_kits(other, their, their_parts);
            std::string theirs;
            for (uint32_t style : g_removed_styles) {
                bool is_on = wears(their, their_parts, style);
                for (uint32_t kit : kits_of_item(style))
                    is_on = is_on || wears(their, their_parts, kit);
                std::snprintf(word, sizeof word, " %08X %s", style, is_on ? "ON" : "off");
                theirs += word;
            }
            log("after the removal: the shop's own ped (%s, %zu kits, %zu parts):%s", read ? "read" : "NOT readable",
                their.size(), their_parts.size(), theirs.c_str());
        }
    }
    last = std::move(on);
    have_last = true;
}

// 0.32.241: which styles a removal takes: a shop tile's kinds, or the kinds the mod window's Help page names.
struct RemoveFilter {
    uint32_t groups = 0;
    int hair_sub = -1;   // -1 every hair item, 0 hairstyles only, 1 hair colours only
    bool all = false;    // the game's own styles of those kinds too
    bool barber_all = true; // every style the other character's barber sells (a tile for all barber kinds)
    int who = 0;         // 0 by the shop the player is in, 1 Jason, 2 Lucia
    bool match(uint32_t key) const
    {
        AppearanceItem a{};
        if (!describe(key, a) || !(groups & group_bit(a.group)))
            return false;
        return a.group != StyleGroup::Hair || hair_sub < 0 || (a.sub_page == 1) == (hair_sub == 1);
    }
    bool hairstyles() const { return (groups & group_bit(StyleGroup::Hair)) && hair_sub != 1; }
    bool match_barber(uint32_t key) const
    {
        AppearanceItem a{};
        return barber_all || match(key) || (!describe(key, a) && hairstyles());
    }
};

void remove_styles_of(const vise::Host& host, EntityHandle ped, uint32_t model, const ResetAction& act,
                      const RemoveFilter& f, uint32_t tile, uint32_t inventory_in, bool quiet)
{
    const ResetAction* action = &act;
    {
        // What the player wears now: compared a moment later, it shows which kits the removal really took off.
        std::vector<uint32_t> parts;
        ped_worn_kits(ped, g_worn_at_removal, parts);
        g_compare_removal_at = GetTickCount64() + 2500;
        g_watch_removed_until = GetTickCount64() + 120000;
    }
    std::vector<uint32_t> kept; // the NPC styles taken off the list
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        const auto it = g_kept.find(model);
        if (it != g_kept.end()) {
            std::vector<uint32_t> stay;
            for (uint32_t kit : it->second)
                (f.match(kit) ? kept : stay).push_back(kit);
            if (!kept.empty()) {
                if (stay.empty())
                    g_kept.erase(it);
                else
                    it->second = std::move(stay);
                g_dirty = true;
            }
        }
    }
    g_take_off = kept;
    // Worn items in the inventory would be put back on by the game: the other character's styles (real items), NPC
    // styles the mod booked (book_npc_styles), and the tile itself, should the game have booked it.
    size_t owned = 0, removed = 0;
    const uint32_t inventory = inventory_in ? inventory_in : g_inventory.load(std::memory_order_relaxed);
    if (inventory && inventory_calls_ready()) {
        std::vector<uint32_t> items;
        // The barbers' own items are in no table of kinds: there every style of the other character's barber
        // counts. A studio's are sorted by kind.
        const std::vector<uint32_t> partner = other_characters_styles_of_this_character(action->shop, f.who);
        for (uint32_t item : partner)
            if (action->shop == ResetShop::Barber ? f.match_barber(item) : f.match(item))
                items.push_back(item);
        if (g_options.developer) {
            // What of the tile's kinds the inventory holds at all: the other character's styles the shop lists, and
            // every style the mod knows a kind of.
            size_t held = 0;
            const auto look = [&](uint32_t item, const char* what) {
                const uint32_t n = inventory_item_count(inventory, item);
                if (n && held++ < 80)
                    log("dev: remove tile: inventory holds %u of %08X (%s), %s", n, item, what,
                        inventory_item_worn(inventory, item) ? "WORN" : "not worn");
            };
            for (uint32_t item : partner)
                look(item, "the other character's, listed by this kind of shop");
            for (const AppearanceItem& a : kAppearanceItems)
                if (action->groups & group_bit(a.group))
                    look(a.hash, "shop item of the tile's kinds");
            for (const AppearanceItem& a : kVirtualStyleKits)
                if (action->groups & group_bit(a.group))
                    look(a.hash, "NPC style of the tile's kinds");
            log("dev: remove tile: %zu styles of the other character listed by this kind of shop", partner.size());
        }
        // The tile for every style of its kinds: the character's own styles of the game as well. They stay owned and
        // are not put on the off list (the game itself no longer wears what it unequipped).
        std::unordered_set<uint32_t> own_styles;
        if (f.all) {
            std::unordered_set<uint32_t> listed(items.begin(), items.end());
            for (const AppearanceItem& a : kAppearanceItems)
                if (f.match(a.hash) && listed.insert(a.hash).second) {
                    items.push_back(a.hash);
                    own_styles.insert(a.hash);
                }
        }
        const size_t others = items.size();
        // NPC styles of the tile's kinds: those on the mod's list, and any other the inventory still holds from an
        // earlier purchase (booked like a real item, so the game keeps wearing it).
        {
            std::unordered_set<uint32_t> have(items.begin(), items.end());
            const auto add = [&](uint32_t kit) {
                if (!is_reset_item(kit) && have.insert(kit).second)
                    items.push_back(kit);
            };
            for (uint32_t kit : kept)
                add(kit);
            if (f.hairstyles())
                for (uint32_t kit : kVirtualHairKits)
                    add(kit);
            for (const AppearanceItem& a : kVirtualStyleKits)
                if (f.match(a.hash))
                    add(a.hash);
        }
        // 0.32.261: the beard tile stays booked and worn - that is its tick ("Applied") in the barber's list.
        if (tile && tile != kBeardOffTile)
            items.push_back(tile);
        for (size_t i = 0; i < items.size(); ++i) {
            const uint32_t item = items[i];
            if (inventory_item_count(inventory, item) == 0)
                continue;
            ++owned;
            int64_t answer = -1;
            // The shop's menu asks what is equipped right after the purchase, before the game has worked the
            // unequip request off: for a while that question is answered for the item (native_aliases.cpp).
            uint64_t guid[2];
            if (g_options.menu_look_fix && inventory_guid_of_item(inventory, item, guid))
                answer_as_unworn(guid, 20000);
            const TakeOff step = take_off_inventory_item(inventory, item, &answer);
            // The game unequips an item by a request it works off later (its answer is the request's number).
            log("the mod's styles removed in a shop: %s %08X: %s (request %lld)",
                own_styles.count(item) ? "the game's own style" : i < others ? "the other character's style" : item == tile ? "the tile" : "booked NPC style", item,
                step == TakeOff::Asked ? "worn, the game was asked to take it off" :
                step == TakeOff::NotWorn ? "in the inventory, not worn" :
                step == TakeOff::NotFound ? "not found in the inventory" : "inventory calls missing",
                static_cast<long long>(answer));
            if (step == TakeOff::Asked) {
                ++removed;
                const uint64_t now = GetTickCount64();
                bool watched = false;
                for (const TakeOffWatch& w : g_removal_check)
                    watched = watched || w.item == item;
                if (!watched)
                    g_removal_check.push_back({item, now, now, 1});
            }
            g_take_off.push_back(item); // an item's kit has the item's key
            if (item != tile && !own_styles.count(item)) {
                std::lock_guard<SafeMutex> g(g_mutex);
                auto& off = g_off[model];
                if (std::find(off.begin(), off.end(), item) == off.end()) {
                    off.push_back(item);
                    g_dirty = true;
                }
            }
        }
        // A hairstyle of the mod's took the place of the character's own: without it one of the game's own must
        // be worn again, or the head stays bare. The first own hairstyle the inventory holds is put on.
        if (action->shop == ResetShop::Barber && removed && (tile || f.hairstyles())) {
            uint32_t own_hair = 0;
            bool wears_own = false;
            for (uint32_t item : own_styles_of_this_character(action->shop, f.who)) {
                const AppearanceItem* a = nullptr;
                for (const AppearanceItem& known : kAppearanceItems)
                    if (known.hash == item) {
                        a = &known;
                        break;
                    }
                const bool hairstyle = a && a->group == StyleGroup::Hair && a->sub_page == 0;
                const uint32_t n = inventory_item_count(inventory, item);
                const bool worn = n && inventory_item_worn(inventory, item);
                if (n && g_options.developer)
                    log("dev: remove tile: own style %08X (%s): held, %s", item,
                        hairstyle ? "hairstyle" : a ? "other kind" : "kind unknown", worn ? "WORN" : "not worn");
                if (!n || !hairstyle)
                    continue;
                if (worn)
                    wears_own = true;
                else if (!own_hair)
                    own_hair = item;
            }
            if (!wears_own && own_hair) {
                int64_t answer = -1;
                const bool asked = put_on_inventory_item(inventory, own_hair, &answer);
                log("the mod's styles removed in a shop: no own hairstyle worn, own hairstyle %08X: %s (request %lld)",
                    own_hair, asked ? "the game was asked to put it on" : "could not be put on",
                    static_cast<long long>(answer));
            } else {
                log("the mod's styles removed in a shop: own hairstyle: %s",
                    wears_own ? "one is worn" : "the inventory holds none");
            }
        }
    }
    if (!g_removal_check.empty() && !g_removal_check_at)
        g_removal_check_at = GetTickCount64() + 2000;
    if (g_options.developer)
        log("dev: remove tile: the inventory mirrors transactions: %s", inventory_mirrors_transactions() ? "yes" : "no");
    log("the mod's styles removed in a shop (tile %08X): %zu kept NPC styles of model %08X taken off; items of the "
        "mod: taking off asked for %zu of %zu held in inventory %08X%s",
        tile, kept.size(), model, removed, owned, inventory,
        !inventory ? " (no purchase seen yet, inventory not known)" : inventory_calls_ready() ? "" : " (inventory calls missing)");
    // An NPC style of the tile's kinds the ped wears without the list or the inventory knowing it (put on by an
    // older version of the mod, or bought while the inventory did not book it) comes off as well.
    {
        std::vector<uint32_t> on, parts;
        if (ped_worn_kits(ped, on, parts)) {
            const std::unordered_set<uint32_t> worn(on.begin(), on.end());
            const auto add = [&](uint32_t kit) {
                if (is_reset_item(kit) || !worn.count(kit) ||
                    std::find(g_take_off.begin(), g_take_off.end(), kit) != g_take_off.end())
                    return;
                g_take_off.push_back(kit);
                log("the mod's styles removed in a shop: NPC style %08X is on the player without being on the mod's "
                    "list or worn in the inventory: taken off as well", kit);
                std::lock_guard<SafeMutex> g(g_mutex);
                auto& off = g_off[model];
                if (std::find(off.begin(), off.end(), kit) == off.end()) {
                    off.push_back(kit);
                    g_dirty = true;
                }
            };
            if (f.hairstyles())
                for (uint32_t kit : kVirtualHairKits)
                    add(kit);
            for (const AppearanceItem& a : kVirtualStyleKits)
                if (f.match(a.hash))
                    add(a.hash);
        }
    }
    // Off the player at once. Dressing a look only puts kits on, so each is taken off the ped by the game's own call.
    g_dressing = true;
    for (uint32_t kit : g_take_off)
        take_style_off_ped(ped, kit);
    {
        // A removed style is no longer one the shop previews, however lately it was bought.
        std::lock_guard<SafeMutex> g(g_preview_mutex);
        for (uint32_t kit : g_take_off)
            g_previewed_ms.erase(kit);
    }
    if (const EntityHandle other = shop_ped(); g_options.menu_look_fix && other.valid() && !(other == ped)) {
        for (uint32_t kit : g_take_off)
            take_style_off_ped(other, kit);
        log("the mod's styles removed in a shop: taken off the shop's own ped too");
    }
    // The shop's script puts the character's stored outfit back on after its next purchase and reads from it what
    // is applied: the removed styles leave it too.
    if (g_options.menu_look_fix) {
        uint32_t who = 0, outfit = 0;
        if (const uint32_t stored = stored_outfit_of_player(&who, &outfit)) {
            size_t asked = 0;
            for (uint32_t kit : g_take_off) {
                remove_collection_item(stored, kit);
                ++asked;
                for (uint32_t real : kits_of_item(kit))
                    if (real != kit)
                        remove_collection_item(stored, real);
            }
            log("the mod's styles removed in a shop: %zu styles taken out of the character's stored outfit (character "
                "%08X, outfit %08X, collection %08X)", asked, who, outfit, stored);
        } else {
            log("the mod's styles removed in a shop: the character's stored outfit is not known (character %08X, "
                "outfit %08X): the shop may put the styles back on", who, outfit);
        }
    }
    g_dressing = false;
    {
        // 0.32.240 (log 09:01:35: after Clean Shaven the shop's script put the NPC beard 0054A8C3 into its looks
        // again - the item stays in the inventory at count 1 - so the shop's ped wore it and its tile kept
        // "Applied"): a removed NPC style stays out of the looks until it is bought again, like a used-up make-up.
        std::lock_guard<SafeMutex> g(g_removed_mutex);
        for (uint32_t kit : g_take_off)
            if (is_virtual_item(kit) && !is_reset_item(kit))
                g_removed_in_shop.insert(kit);
    }
    g_removed_styles = g_take_off;
    if (!quiet)
        trace_item_natives(45000);
    log("the mod's styles removed in a shop: %zu styles taken off the player", g_take_off.size());
    g_take_off.clear();
    if (quiet)
        return;
    if (!g_options.removed_text.empty() &&
        !(g_options.removed_alert && !overlay_ready() && show_alert(find_game_image(), g_options.removed_text, g_log)) &&
        !show_shop_hint(host, g_options.mod_name, g_options.removed_text, 6.0f))
        show_message(host, g_options.mod_name, g_options.removed_text, 7.0f, g_log);
    else if (!g_options.removed_text.empty() && !g_options.removed_alert)
        log("the mod's styles removed in a shop: message shown in the hint box");
}

void remove_styles(const vise::Host& host, EntityHandle ped, uint32_t model, uint32_t tile, bool quiet = false)
{
    const ResetAction* action = reset_action_of_item(tile);
    if (!action)
        return;
    RemoveFilter f;
    f.groups = action->groups;
    f.all = reset_item_takes_all(tile);
    remove_styles_of(host, ped, model, *action, f, tile, 0, quiet);
}

// 0.32.241 (Nico): the mod window's Help page takes the mod's styles off the current character at once, by the same
// steps a shop's remove tile takes (kept list, off list, inventory unequip, ped, stored outfit); one pass per kind of
// shop the kinds belong to. Bits 0-7 StyleGroup, bit 8 hairstyles only, bit 9 hair colours only.
std::atomic<uint32_t> g_help_remove_asked{0};
uint32_t inventory_of_model(uint32_t model);

void help_remove_styles(const vise::Host& host, EntityHandle ped, uint32_t model, uint32_t ask)
{
    const uint32_t groups = ask & 0xFFu;
    RemoveFilter f;
    f.hair_sub = (ask & 0x100u) ? 0 : (ask & 0x200u) ? 1 : -1;
    f.who = model == 0x1545B75Du ? 1 : model == 0x3F959856u ? 2 : 0;
    uint32_t inventory = inventory_of_model(model);
    if (!inventory)
        inventory = g_inventory.load(std::memory_order_relaxed);
    constexpr uint32_t kBarber = group_bit(StyleGroup::Hair) | group_bit(StyleGroup::FacialHair) |
                                 group_bit(StyleGroup::Brows) | group_bit(StyleGroup::Makeup);
    constexpr uint32_t kStudio = group_bit(StyleGroup::Tattoos) | group_bit(StyleGroup::Piercings) |
                                 group_bit(StyleGroup::Grills);
    const struct {
        uint32_t mask;
        const ResetAction* action;
    } passes[] = {{kBarber, &kResetActions[0]}, {kStudio, &kResetActions[1]}, {group_bit(StyleGroup::Nails), &kResetActions[4]}};
    size_t done = 0;
    for (const auto& p : passes) {
        if (!(groups & p.mask))
            continue;
        f.groups = groups & p.mask;
        f.barber_all = p.action->shop == ResetShop::Barber && f.groups == kBarber && f.hair_sub < 0;
        log("help page: removing the mod's styles (groups %X, hair %d, character %d, inventory %08X)", f.groups,
            f.hair_sub, f.who, inventory);
        remove_styles_of(host, ped, model, *p.action, f, 0, inventory, true);
        ++done;
    }
    g_redress_asked = true;
    if (done)
        show_message(host, g_options.mod_name, "The mod's styles were taken off. The game's own styles you own stay.",
                     6.0f, g_log);
}

void kept_styles_help_remove(uint32_t ask) { g_help_remove_asked.fetch_or(ask | 0x80000000u); }

// ---- the random look ------------------------------------------------------------------------------------------

constexpr uint32_t kJasonModel = 0x1545B75Du, kLuciaModel = 0x3F959856u;

uint32_t inventory_of_model(uint32_t model)
{
    return model == kJasonModel ? 0xC0000003u : model == kLuciaModel ? 0xC0000002u : 0;
}

struct RandomPools {
    std::vector<uint32_t> npc, game;
};

// 0.32.15: NPC styles whose outfit is not loaded can be rolled too (their model is asked for as for any kept style);
// the ped is dressed again once all of them are in the kit store, at most kRandomWaitMs after the roll.
constexpr uint64_t kRandomWaitMs = 10000;
SafeMutex g_random_wait_mutex;
std::vector<uint32_t> g_random_wait_kits;
uint64_t g_random_wait_since = 0;

bool random_style_usable(uint32_t kit)
{
    return kit_in_store_now(kit) || (npc_tiles_always() && npc_kit_has_model(kit));
}

// From the dressing tick: asks for a new dressing once the rolled styles have come.
void check_random_wait()
{
    std::lock_guard<SafeMutex> g(g_random_wait_mutex);
    if (g_random_wait_kits.empty())
        return;
    size_t missing = 0;
    for (uint32_t kit : g_random_wait_kits)
        missing += kit_in_store_now(kit) ? 0 : 1;
    const uint64_t waited = GetTickCount64() - g_random_wait_since;
    if (missing && waited < kRandomWaitMs)
        return;
    log("random look: %zu of %zu rolled NPC styles came after %llu ms, dressed again", g_random_wait_kits.size() - missing,
        g_random_wait_kits.size(), static_cast<unsigned long long>(waited));
    g_random_wait_kits.clear();
    g_redress_asked = true;
}

// ---- random mode: backup of the look before it, put back when the mode is switched off --------------------------

constexpr uint32_t kRandomGroups = group_bit(StyleGroup::Hair) | group_bit(StyleGroup::FacialHair) |
                                   group_bit(StyleGroup::Makeup) | group_bit(StyleGroup::Tattoos) |
                                   group_bit(StyleGroup::Piercings) | group_bit(StyleGroup::Nails) |
                                   group_bit(StyleGroup::Grills);
// What the random look strips before a roll (0.32.36): everything but hair, beard and brows.
constexpr uint32_t kStripGroups = group_bit(StyleGroup::Makeup) | group_bit(StyleGroup::Tattoos) |
                                  group_bit(StyleGroup::Piercings) | group_bit(StyleGroup::Nails) |
                                  group_bit(StyleGroup::Grills);

// The style a worn kit belongs to: an NPC style is its own item; a game item through its kits (map built once the
// game's tables answer).
bool style_of_kit(uint32_t kit, uint32_t& item, StyleGroup& group)
{
    AppearanceItem a;
    if (is_virtual_item(kit) && describe(kit, a)) {
        item = kit;
        group = a.group;
        return true;
    }
    static std::unordered_map<uint32_t, std::pair<uint32_t, StyleGroup>> map;
    static size_t built_kits = 0;
    if (map.empty() || built_kits < 50) {
        map.clear();
        built_kits = 0;
        for (const AppearanceItem& g : kAppearanceItems) {
            map[g.hash] = {g.hash, g.group};
            for (uint32_t k : kits_of_item(g.hash))
                if (k != g.hash) {
                    map[k] = {g.hash, g.group};
                    ++built_kits;
                }
        }
    }
    const auto it = map.find(kit);
    if (it == map.end()) {
        // 0.32.237 (Nico: the random look left original tattoos and make-up on): kits of no shop item (the
        // character's own tattoos, nails ... from its base look) by their kit category, learnt from the NPC styles of
        // that category. Not hair (the base hair is no style to strip).
        static const std::unordered_map<uint32_t, StyleGroup> by_category = [] {
            std::unordered_map<uint32_t, StyleGroup> m;
            for (const NpcKitCategory& c : kNpcKitCategories) {
                AppearanceItem d{};
                if (describe_style(c.kit, d) && d.group != StyleGroup::Hair && d.group != StyleGroup::Brows)
                    m.emplace(c.category, d.group);
            }
            return m;
        }();
        const uint32_t cat = kit_category(kit);
        const auto c = cat ? by_category.find(cat) : by_category.end();
        if (c == by_category.end())
            return false;
        item = kit;
        group = c->second;
        return true;
    }
    item = it->second.first;
    group = it->second.second;
    return true;
}

// Style kits (NPC and game) the ped wears now, of `groups`.
// 0.32.274 (Nico: lag in the random look): what a worn kit is, remembered (the lookup walks the item tables;
// the random look's watch asks for every worn kit each 1.5 s). Per thread, emptied every 2 minutes.
bool style_of_kit_cached(uint32_t kit, uint32_t& item, StyleGroup& group)
{
    struct Known {
        bool style;
        uint32_t item;
        StyleGroup group;
    };
    thread_local std::unordered_map<uint32_t, Known> cache;
    thread_local uint64_t since = 0;
    const uint64_t now = GetTickCount64();
    if (now - since > 120000) {
        cache.clear();
        since = now;
    }
    if (const auto it = cache.find(kit); it != cache.end()) {
        item = it->second.item;
        group = it->second.group;
        return it->second.style;
    }
    const bool style = style_of_kit(kit, item, group);
    cache[kit] = {style, item, group};
    return style;
}

std::vector<uint32_t> worn_style_kits(EntityHandle ped, uint32_t groups)
{
    std::vector<uint32_t> kits, parts, out;
    if (!ped_worn_kits(ped, kits, parts))
        return out;
    for (uint32_t k : kits) {
        uint32_t item = 0;
        StyleGroup g{};
        if (style_of_kit_cached(k, item, g) && (groups & group_bit(g)))
            out.push_back(k);
    }
    return out;
}

// Items of `groups` the inventory marks worn (the game's own and NPC styles).
std::vector<uint32_t> inventory_worn_styles(uint32_t inventory, uint32_t groups)
{
    std::vector<uint32_t> out;
    if (!inventory || !inventory_calls_ready())
        return out;
    const auto look = [&](uint32_t k) {
        if (inventory_item_count(inventory, k) > 0 && inventory_item_worn(inventory, k))
            out.push_back(k);
    };
    for (const AppearanceItem& a : kAppearanceItems)
        if (groups & group_bit(a.group))
            look(a.hash);
    if (groups & group_bit(StyleGroup::Hair))
        for (uint32_t k : kVirtualHairKits)
            look(k);
    for (const AppearanceItem& a : kVirtualStyleKits)
        if (groups & group_bit(a.group))
            look(a.hash);
    return out;
}

struct LookBackup {
    uint32_t model = 0;
    std::vector<uint32_t> kept, free, off; // the mod's lists of that character
    std::vector<uint32_t> own_worn;        // the game's own styles of kRandomGroups the inventory wore
    bool own_known = true;                 // a file without an "own" line leaves the game's own styles alone
    // 0.32.30: NPC styles the ped wore (also those the inventory wore but no kept list holds) and NPC styles the
    // inventory marked worn: the random look's reset takes the latter off through the inventory.
    std::vector<uint32_t> ped_npc, inv_npc;
};
SafeMutex g_backup_mutex;
std::optional<LookBackup> g_backup;
bool g_backup_from_file = false; // read at start: put back once the player is in game
std::optional<LookBackup> g_verify_backup; // 0.32.69: the backup just put back, checked again at g_restore_check_at
uint64_t g_restore_check_at = 0;
bool g_restore_check_again = false;
// 0.32.61: this instance came by a hot reload (the marker stays in the process environment from the instance before)
const bool g_hot_reload = [] {
    constexpr wchar_t kMark[] = L"EXTSHOPS_LOADED_ONCE";
    const bool again = GetEnvironmentVariableW(kMark, nullptr, 0) != 0;
    SetEnvironmentVariableW(kMark, L"1");
    return again;
}();
bool g_restore_after_reload = false;

std::wstring backup_file()
{
    const size_t slash = g_file.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? std::wstring() : g_file.substr(0, slash + 1)) + L"RandomLookBackup.txt";
}

void write_list(std::FILE* f, const char* name, const std::vector<uint32_t>& list)
{
    std::fprintf(f, "%s", name);
    for (uint32_t k : list)
        std::fprintf(f, " %08X", k);
    std::fprintf(f, "\n");
}

// A file of the mod that must not be lost is written beside itself (.tmp) and then put in the old one's place, so
// a crash in the middle of the write leaves the old file whole (as KeptStyles.txt is saved).
std::FILE* open_new_version(const std::wstring& path) { return _wfopen((path + L".tmp").c_str(), L"w"); }
void put_new_version(std::FILE* f, const std::wstring& path)
{
    const bool ok = !std::ferror(f);
    if (std::fclose(f) == 0 && ok)
        MoveFileExW((path + L".tmp").c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

void save_backup_file(const LookBackup& b)
{
    std::FILE* f = open_new_version(backup_file());
    if (!f)
        return;
    std::fprintf(f, "# ExtendedShops: the look before the random look (put back when it is switched off)\n");
    std::fprintf(f, "model %08X\n", b.model);
    write_list(f, "kept", b.kept);
    write_list(f, "free", b.free);
    write_list(f, "off", b.off);
    write_list(f, "own", b.own_worn);
    write_list(f, "ped", b.ped_npc);
    write_list(f, "invnpc", b.inv_npc);
    put_new_version(f, backup_file());
}

void load_backup_file()
{
    std::FILE* f = _wfopen(backup_file().c_str(), L"r");
    if (!f)
        return;
    LookBackup b;
    b.own_known = false;
    char line[8192];
    while (std::fgets(line, sizeof line, f)) {
        char name[16] = {};
        int used = 0;
        if (std::sscanf(line, "%15s%n", name, &used) != 1 || name[0] == '#')
            continue;
        std::vector<uint32_t> list;
        const char* p = line + used;
        unsigned v = 0;
        int n = 0;
        while (std::sscanf(p, " %x%n", &v, &n) == 1) {
            list.push_back(v);
            p += n;
        }
        const std::string key = name;
        if (key == "model" && !list.empty())
            b.model = list[0];
        else if (key == "kept")
            b.kept = list;
        else if (key == "free")
            b.free = list;
        else if (key == "off")
            b.off = list;
        else if (key == "ped")
            b.ped_npc = list;
        else if (key == "invnpc")
            b.inv_npc = list;
        else if (key == "own") {
            b.own_worn = list;
            b.own_known = true;
        } else if (key == "rolled") // 0.32.61: what the rolls gave, so a restore after a reload knows it
            g_rolled.insert(list.begin(), list.end());
    }
    std::fclose(f);
    if (!b.model)
        return;
    std::lock_guard<SafeMutex> g(g_backup_mutex);
    g_backup = std::move(b);
    g_backup_from_file = true;
    g_restore_asked = true;
    g_restore_after_reload = g_hot_reload;
    log("random look: a backup of the look before it was found (model %08X), it is put back once in game", g_backup->model);
}

std::vector<uint32_t> list_of(const std::map<uint32_t, std::vector<uint32_t>>& m, uint32_t model)
{
    const auto it = m.find(model);
    return it == m.end() ? std::vector<uint32_t>{} : it->second;
}

void set_list(std::map<uint32_t, std::vector<uint32_t>>& m, uint32_t model, const std::vector<uint32_t>& list)
{
    if (list.empty())
        m.erase(model);
    else
        m[model] = list;
}

// Once per random mode, before its first roll.
void take_look_backup(EntityHandle ped, uint32_t model, uint32_t inventory)
{
    {
        std::lock_guard<SafeMutex> g(g_backup_mutex);
        if (g_backup)
            return;
    }
    // 0.32.69: a new random session starts from what is worn now. Styles an EARLIER session rolled (and that were
    // kept or bought since) are part of this look: they were left out of the backup and taken off at the restore,
    // so a kept rolled hairstyle went away after the next random session (Nico 12:57).
    g_rolled.clear();
    LookBackup b;
    b.model = model;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        b.kept = list_of(g_kept, model);
        b.free = list_of(g_free, model);
        b.off = list_of(g_off, model);
    }
    if (inventory && inventory_calls_ready())
        for (const AppearanceItem& a : kAppearanceItems)
            if ((kRandomGroups & group_bit(a.group)) && inventory_item_count(inventory, a.hash) > 0 &&
                inventory_item_worn(inventory, a.hash))
                b.own_worn.push_back(a.hash);
    // 0.32.36: every style kit the ped wears (game and NPC) and every NPC style item the inventory wears.
    for (uint32_t k : worn_style_kits(ped, kRandomGroups))
        if (!g_rolled.count(k))
            b.ped_npc.push_back(k);
    for (uint32_t k : inventory_worn_styles(inventory, kRandomGroups))
        if (is_virtual_item(k) && !g_rolled.count(k))
            b.inv_npc.push_back(k);
    save_backup_file(b);
    log("random look: backup of the look of model %08X: %zu kept NPC styles, %zu free, %zu off, %zu own styles worn, "
        "%zu NPC styles on the ped, %zu worn in the inventory",
        model, b.kept.size(), b.free.size(), b.off.size(), b.own_worn.size(), b.ped_npc.size(), b.inv_npc.size());
    std::lock_guard<SafeMutex> g(g_backup_mutex);
    g_backup = std::move(b);
}

// Takes the styles of `groups` off: kept NPC styles leave the list, the game's own worn ones are taken off through
// the inventory. `keep`: styles that stay (the new roll).
bool category_in_zone(uint32_t category, uint32_t zone);
void reset_style_groups(EntityHandle ped, uint32_t model, uint32_t inventory, uint32_t groups, const std::vector<uint32_t>& keep,
                        uint32_t zone = 0)
{
    if (!groups)
        return;
    // 0.32.161: zone != 0 = only tattoos of that zone count (the rest counts as kept back)
    const auto in_zone = [&](uint32_t key) {
        if (!zone)
            return true;
        if (category_in_zone(kit_category(key), zone))
            return true;
        for (uint32_t k : kits_of_item(key))
            if (category_in_zone(kit_category(k), zone))
                return true;
        return false;
    };
    const auto kept_back = [&](uint32_t k) { return std::find(keep.begin(), keep.end(), k) != keep.end() || !in_zone(k); };
    std::vector<uint32_t> off;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        for (auto* m : {&g_kept, &g_free}) {
            const auto it = m->find(model);
            if (it == m->end())
                continue;
            std::vector<uint32_t> stay;
            for (uint32_t kit : it->second)
                (style_is_of(kit, groups) && !kept_back(kit) ? off : stay).push_back(kit);
            it->second = std::move(stay);
        }
        g_dirty = true;
    }
    // The inventory: every worn item of the groups (the game dresses the player from it, so it would come back).
    size_t inv = 0;
    for (uint32_t item : inventory_worn_styles(inventory, groups))
        if (!kept_back(item) && take_off_inventory_item(inventory, item) == TakeOff::Asked)
            ++inv;
    // The ped: every style kit of the groups it wears, whatever put it there.
    size_t ped_kits = 0;
    g_dressing = true;
    for (uint32_t kit : off)
        take_style_off_ped(ped, kit);
    for (uint32_t kit : worn_style_kits(ped, groups)) {
        uint32_t item = 0;
        StyleGroup grp{};
        if (style_of_kit(kit, item, grp) && kept_back(item))
            continue;
        if (zone && !category_in_zone(kit_category(kit), zone))
            continue;
        remove_kit_from_ped(ped, kit);
        if (std::find(g_take_off.begin(), g_take_off.end(), kit) == g_take_off.end())
            g_take_off.push_back(kit); // also out of the copy the next dressing makes
        ++ped_kits;
    }
    g_dressing = false;
    log("random look: reset (groups %X): %zu kept NPC styles, %zu worn inventory items, %zu kits on the ped taken off",
        groups, off.size(), inv, ped_kits);
}

// Random mode off: the look of the backup again.
std::vector<uint32_t> worn_style_kits_of(const std::vector<uint32_t>& kits, uint32_t groups);

std::vector<uint32_t> g_restore_inv_off; // 0.32.82: rolled inventory items to unequip after the put-back's load
uint32_t g_restore_inv_inventory = 0;

// 0.32.161 (Nico): take only one kind off (all make-up, all tattoos ...), the rest stays.
void clear_style_groups(EntityHandle ped, uint32_t model, uint32_t groups)
{
    uint32_t inventory = inventory_of_model(model);
    if (!inventory)
        inventory = g_inventory.load(std::memory_order_relaxed);
    const uint32_t zone = g_clear_zone.exchange(0);
    reset_style_groups(ped, model, inventory, groups, {}, zone);
    g_redress_asked = true; // 0.32.202: dressed again at once (the change showed only ~5 s later before)
    log("random look: groups %X taken off (panel, zone %08X)", groups, zone);
}

bool restore_look(EntityHandle ped, uint32_t model)
{
    LookBackup b;
    {
        std::lock_guard<SafeMutex> g(g_backup_mutex);
        if (!g_backup) {
            log("random look: switched off, no backup to put back");
            return true;
        }
        if (g_backup->model != model) {
            static uint32_t told = 0;
            if (told == model)
                return false;
            told = model;
            log("random look: the backup is of model %08X, the player is %08X: kept until that character is played",
                g_backup->model, model);
            return false;
        }
        b = *g_backup;
        if (g_backup_from_file) {
            // After a game start: not before the game has settled and reads the inventory. 0.32.61 (Nico): after a
            // hot reload in game the mode ends and the look comes back right away.
            static uint64_t first = 0;
            if (!first)
                first = GetTickCount64();
            if (g_hot_reload ? (GetTickCount64() - first < 1500 || g_state == Dress::Loading)
                             : (GetTickCount64() - first < 15000 || g_state != Dress::Idle))
                return false;
        }
    }
    uint32_t inventory = inventory_of_model(model);
    if (!inventory)
        inventory = g_inventory.load(std::memory_order_relaxed);
    if (b.own_known && !b.own_worn.empty() && !(inventory && inventory_calls_ready()))
        return false;
    {
        std::lock_guard<SafeMutex> g(g_random_wait_mutex);
        g_random_wait_kits.clear();
    }
    // The mod's lists as they were; NPC styles the random look added come off the ped.
    std::vector<uint32_t> now;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        now = list_of(g_kept, model);
        const std::vector<uint32_t> f = list_of(g_free, model);
        now.insert(now.end(), f.begin(), f.end());
        const std::vector<uint32_t> d = list_of(g_dropped_free, model);
        now.insert(now.end(), d.begin(), d.end());
        g_dropped_free.erase(model);
        // Styles bought while the random look was on (the inventory holds them, no roll gave them) stay kept.
        if (inventory && inventory_calls_ready())
            for (uint32_t k : list_of(g_kept, model))
                if (!g_rolled.count(k) && std::find(b.kept.begin(), b.kept.end(), k) == b.kept.end() &&
                    inventory_item_count(inventory, k) > 0)
                    b.kept.push_back(k);
        set_list(g_kept, model, b.kept);
        set_list(g_free, model, b.free);
        set_list(g_off, model, b.off);
        g_dirty = true;
    }
    const auto in = [](const std::vector<uint32_t>& v, uint32_t k) { return std::find(v.begin(), v.end(), k) != v.end(); };
    g_dressing = true;
    size_t npc_off = 0;
    for (uint32_t kit : now)
        if (!in(b.kept, kit) && !in(b.free, kit)) {
            take_style_off_ped(ped, kit);
            ++npc_off;
        }
    g_dressing = false;
    // The game's own styles: off what the roll put on, on again what was worn.
    size_t own_off = 0, own_on = 0;
    if (b.own_known && inventory && inventory_calls_ready()) {
        for (const AppearanceItem& a : kAppearanceItems)
            if ((kRandomGroups & group_bit(a.group)) && !in(b.own_worn, a.hash) &&
                inventory_item_count(inventory, a.hash) > 0 && inventory_item_worn(inventory, a.hash) &&
                take_off_inventory_item(inventory, a.hash) == TakeOff::Asked)
                ++own_off;
        for (uint32_t item : b.own_worn)
            if (inventory_item_count(inventory, item) > 0 && !inventory_item_worn(inventory, item) &&
                put_on_inventory_item(inventory, item))
                ++own_on;
    }
    // NPC style items: the inventory wears what it wore before, and nothing a roll gave (the game books a style the
    // mod dresses into the inventory, and dresses the player from there: the rolled hair stayed, 0.32.33).
    size_t inv_on = 0, inv_off = 0, extra = 0, ped_off = 0;
    if (inventory && inventory_calls_ready()) {
        // 0.32.82: taken off the inventory only once the outfit load below is through: the game takes the hair off
        // the ped at once when its item is unequipped (the bald moment).
        g_restore_inv_off.clear();
        for (uint32_t k : inventory_worn_styles(inventory, kRandomGroups))
            if (is_virtual_item(k) && !in(b.inv_npc, k) && !in(b.kept, k)) {
                g_restore_inv_off.push_back(k);
                ++inv_off;
            }
        g_restore_inv_inventory = inventory;
        for (uint32_t k : b.inv_npc)
            if (inventory_item_count(inventory, k) > 0 && !inventory_item_worn(inventory, k) &&
                put_on_inventory_item(inventory, k))
                ++inv_on;
    }
    // The ped: style kits it did not wear before come off, the ones it wore come back.
    g_dressing = true;
    // 0.32.75: a rolled hairstyle stays on until the dressing puts the old one over it (no bald moment); the check
    // after the put-back takes it off if it is still there.
    // 0.32.82 (Nico: still no hair, then the random hair, then the right one): the rolled hair comes out of the same
    // outfit load that puts the old hair on (one swap), not off the ped before it.
    const std::vector<uint32_t> snapshot_hair = worn_style_kits_of(b.ped_npc, group_bit(StyleGroup::Hair));
    for (uint32_t k : worn_style_kits(ped, kRandomGroups))
        if (!in(b.ped_npc, k) && !in(b.kept, k) && (b.own_known || g_rolled.count(k) || is_virtual_item(k))) {
            if (!snapshot_hair.empty() && !worn_style_kits_of({k}, group_bit(StyleGroup::Hair)).empty()) {
                if (!in(g_take_off, k))
                    g_take_off.push_back(k);
                ++ped_off;
                continue;
            }
            remove_kit_from_ped(ped, k);
            if (!in(g_take_off, k))
                g_take_off.push_back(k);
            ++ped_off;
        }
    g_dressing = false;
    {
        std::vector<uint32_t> on, parts;
        ped_worn_kits(ped, on, parts);
        // 0.32.82: kept styles too: a look kept from the random look has no inventory count, so the dressing of the
        // kept list skips it (per_save) and only the check 2 s later put it on (the flicker Nico saw).
        for (uint32_t k : b.ped_npc)
            if (!wears(on, parts, k) && !in(g_put_on_extra, k)) {
                g_put_on_extra.push_back(k);
                ++extra;
            }
    }
    log("random look: put back: inventory %zu NPC styles worn again, %zu rolled ones taken off; ped %zu kits off, "
        "%zu kits on again", inv_on, inv_off, ped_off, extra);
    // Kept NPC styles whose outfit is not loaded: asked for, the ped is dressed again when they come.
    {
        std::lock_guard<SafeMutex> g(g_random_wait_mutex);
        for (const auto* list : {&b.kept, &b.free})
            for (uint32_t kit : *list)
                if (is_virtual_item(kit) && !kit_in_store_now(kit)) {
                    npc_outfit_wanted(kit);
                    g_random_wait_kits.push_back(kit);
                }
        g_random_wait_since = GetTickCount64();
    }
    start_dressing(ped, model, true);
    // 0.32.69: 4 s later the look is checked against the backup once more (the game re-dresses from its inventory and
    // can undo a put-back): what is still missing is put on again.
    g_verify_backup = b;
    g_restore_check_at = GetTickCount64() + 1200;
    g_restore_check_again = true;
    {
        std::lock_guard<SafeMutex> g(g_backup_mutex);
        g_backup.reset();
        g_backup_from_file = false;
    }
    DeleteFileW(backup_file().c_str());
    g_no_store = g_underwear_on;
    if (g_restore_after_reload) {
        g_restore_after_reload = false;
        notify(Notice::Action, "random-reload", "Random look ended by the mod's reload: your look is back");
    }
    log("random look: look before it put back on model %08X: %zu rolled NPC styles off, %zu own styles off, %zu own "
        "styles on again, %zu kept NPC styles",
        model, npc_off, own_off, own_on, b.kept.size() + b.free.size());
    return true;
}

namespace { // declared beside save_locked
bool backup_lists_of(uint32_t model, std::vector<uint32_t>& kept, std::vector<uint32_t>& off)
{
    std::lock_guard<SafeMutex> g(g_backup_mutex);
    if (!g_backup || g_backup->model != model)
        return false;
    kept = g_backup->kept;
    off = g_backup->off;
    return true;
}
} // namespace

// A loading screen while a random look is on (a save loaded, a mission start): the mod's lists go back to the look
// before it at once, and random mode ends; the game dresses the player from the save it loads.
void random_look_end_at_loading()
{
    LookBackup b;
    {
        std::lock_guard<SafeMutex> g(g_backup_mutex);
        if (!g_backup || g_backup_from_file)
            return;
        b = *g_backup;
        g_backup.reset();
    }
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        set_list(g_kept, b.model, b.kept);
        set_list(g_free, b.model, b.free);
        set_list(g_off, b.model, b.off);
        g_dirty = true;
    }
    {
        std::lock_guard<SafeMutex> g(g_random_wait_mutex);
        g_random_wait_kits.clear();
    }
    DeleteFileW(backup_file().c_str());
    g_random_on = false;
    g_random_loop = false;
    g_random_asked = false;
    g_restore_asked = false;
    if (g_random_state_changed)
        g_random_state_changed(false, false);
    log("random look: loading screen, random look ended and the kept lists of model %08X put back as before it", b.model);
}

// 0.32.63: the looks of this random session, to go back (R3 + left); a forced entry is put on again as it was.
struct RolledLook {
    RandomWhat what;
    bool beard;
    std::vector<uint32_t> picks;
};
double g_loop_since = 1e9;             // script thread: seconds since the loop's last look
std::atomic<int> g_loop_left_ms{0};    // 0.32.65: the panel's countdown
std::vector<RolledLook> g_history;      // script thread
size_t g_history_pos = 0;               // the look on now (index into g_history)
std::optional<RolledLook> g_forced;     // the next roll puts this on instead of rolling
std::atomic<int> g_random_style{2};     // RandomStyle (Balanced)

// 0.32.102 (Nico: the same categories as the shops, switched in an own menu in the panel): the tags of
// "Everything". Tattoos by the studio's zones (kit category, the zone tabs' categories).
struct RandomTag {
    const char* title;
    const char* key;
    uint32_t zone; // tattoo zone category, 0 for no zone
};
constexpr RandomTag kRandomTags[kRandomTagCount] = {
    {"Hairstyle", "hair", 0},
    {"Hair color", "hair_colour", 0},
    {"Beard", "beard", 0},
    {"Beard color", "beard_colour", 0},
    {"Makeup", "makeup", 0},
    {"Head & neck tattoos", "tattoo_head", 0x3F83FAF0u},
    {"Chest & stomach tattoos", "tattoo_torso", 0x70A61001u},
    {"Back tattoos", "tattoo_back", 0x12D4399Au},
    {"Left arm tattoos", "tattoo_left_arm", 0x0B11EA18u},
    {"Right arm tattoos", "tattoo_right_arm", 0xD3205979u},
    {"Front of legs tattoos", "tattoo_legs_front", 0x1EDAB085u},
    {"Back of legs tattoos", "tattoo_legs_back", 0x46FFBF1Eu},
    {"Left leg tattoos", "tattoo_left_leg", 0xEFDD9DB8u},
    {"Right leg tattoos", "tattoo_right_leg", 0x362DF68Bu},
    {"Left calf (back) tattoos", "tattoo_left_leg_back", 0xB4A6AD3Eu},
    {"Right calf (back) tattoos", "tattoo_right_leg_back", 0x04E63643u},
    {"Piercings", "piercings", 0},
    {"Grillz", "grillz", 0},
};
constexpr int kTagBeard = 2, kTagBeardColour = 3, kTagZoneFirst = 5, kTagZoneLast = 15;
const char* random_tag_title(int i) { return i >= 0 && i < kRandomTagCount ? kRandomTags[i].title : "?"; }
const char* random_tag_key(int i) { return i >= 0 && i < kRandomTagCount ? kRandomTags[i].key : ""; }
// 0.32.253 (Nico: beard off by default for Lucia, on for Jason): the beard tags are kept per character.
bool lucia_played();
bool tag_on(int i)
{
    if ((i == 2 || i == 3) && lucia_played())
        return (g_random.lucia_beard >> (i - 2)) & 1u;
    return (g_random.tags >> i) & 1u;
}
// The old kind switches follow the tags.
void sync_inc_from_tags()
{
    RandomLookOptions& o = g_random;
    o.inc_hair = tag_on(0);
    o.inc_hair_colour = tag_on(1);
    o.inc_makeup = tag_on(4);
    o.inc_tattoos = false;
    for (int i = kTagZoneFirst; i <= kTagZoneLast; ++i)
        o.inc_tattoos = o.inc_tattoos || tag_on(i);
    o.inc_piercings = tag_on(16);
    o.inc_grillz = tag_on(17);
    o.beard = tag_on(kTagBeard) || tag_on(kTagBeardColour);
}
// 0.32.202: the zone tag of a tattoo's kit category (the tags name studio rows, see studio_row_categories), -1 when
// no zone knows it, -2 while no zone row is known yet (tree not loaded).
int tattoo_zone_tag(uint32_t category)
{
    bool any = false;
    for (int i = kTagZoneFirst; i <= kTagZoneLast; ++i) {
        const std::vector<uint32_t> cats = studio_row_categories(kRandomTags[i].zone);
        any = any || !cats.empty();
        if (kRandomTags[i].zone == category || std::find(cats.begin(), cats.end(), category) != cats.end())
            return i;
    }
    return any ? -1 : -2;
}
// A tattoo of this kit category may be rolled: its zone's tag is on; a tattoo of no studio zone only while every
// zone is on (any zone while the studio rows are not known yet).
bool tattoo_zone_allowed(uint32_t category)
{
    const int t = tattoo_zone_tag(category);
    if (t >= 0)
        return tag_on(t);
    bool all = true, any = false;
    for (int i = kTagZoneFirst; i <= kTagZoneLast; ++i) {
        all = all && tag_on(i);
        any = any || tag_on(i);
    }
    return t == -2 ? any : all;
}
// The kit category belongs to the zone row `zone` (a zone tag's value).
bool category_in_zone(uint32_t category, uint32_t zone)
{
    const int t = tattoo_zone_tag(category);
    return t >= 0 && kRandomTags[t].zone == zone;
}
std::atomic<int> g_tag_change{-1};
std::atomic<int> g_better_change{-1};
std::atomic<int> g_only_es_change{-1};
std::atomic<int> g_hair_pref_change{-1};
// 0.32.340 (Nico): Hair colour row = the game's colour families (kit property 7B0E292D)
std::atomic<int> g_hair_colour_change{-1};
constexpr const char* kHairColourNames[] = {"Any", "Blonde", "Brown", "Black", "Platinum", "Bleach blonde", "Red & fantasy", "Other"};
constexpr int kHairColourCount = static_cast<int>(std::size(kHairColourNames));
// family of a hair colour key: the generated table, else the kit store's property (kits not in the offline files);
// a kit not in the store now is asked again after a minute
uint8_t hair_colour_family(uint32_t key)
{
    {
        const HairColourFamily* const end = std::end(kHairColourFamilies);
        const HairColourFamily* const it = std::lower_bound(std::begin(kHairColourFamilies), end, key,
                                            [](const HairColourFamily& c, uint32_t k) { return c.kit < k; });
        if (it != end && it->kit == key)
            return it->family;
    }
    static std::unordered_map<uint32_t, uint8_t> cache;
    static std::unordered_map<uint32_t, uint64_t> retry_at;
    if (const auto it = cache.find(key); it != cache.end())
        return it->second;
    const uint64_t now = GetTickCount64();
    if (const auto it = retry_at.find(key); it != retry_at.end() && now < it->second)
        return 0;
    std::vector<uint32_t> kits = kits_of_item(key);
    if (std::find(kits.begin(), kits.end(), key) == kits.end())
        kits.insert(kits.begin(), key);
    for (uint32_t k : kits) {
        uint32_t v = 0;
        if (body_fit_kit_property(k, 0x7B0E292Du, v)) {
            const uint8_t f = hair_colour_family_of_value(v);
            cache[key] = f;
            log("random look: hair color %08X: family %08X read from the kit store (%s)", key, v, f ? kHairColourNames[f] : "unknown");
            return f;
        }
    }
    retry_at[key] = now + 60000;
    return 0;
}
std::atomic<int> g_lucia_beard_change{-1};
// 0.32.202 (Nico, "Verbesserter Zufall"): rolled styles and how many rolls each still sits out.
std::unordered_map<uint32_t, int> g_sit_out;
// 0.32.339 (Nico: variants of a style that sits out must sit out too): hairstyles of one 3D model (the barber's
// variants, tied / untied ...) share one key here, everything else is its own key.
uint32_t sit_out_key(uint32_t k)
{
    static const std::unordered_map<uint32_t, uint16_t> group = [] {
        std::unordered_map<uint32_t, uint16_t> m;
        for (const HairDuplicate& h : kHairDuplicates)
            m[h.kit] = h.group;
        return m;
    }();
    const auto it = group.find(k);
    return it == group.end() ? k : 0xF0000000u | it->second;
}

// 0.32.65: the styles (Nico: more of them); low = two rolls, the lower one counts (fewer more often).
// 0.32.205 (Nico: more styles, e.g. Gang fully tattooed with the whole face, 80s ...): a theme (bits of
// kStyleThemes, tools/gen_style_themes.py: hair type from the model name, the NPCs wearing a style, piercing type)
// makes its styles come first (theme_share percent of the picks while the pool has any), head = tattoos of the Head &
// neck zone before the others, grill = chance of grillz in "Everything".
enum : uint8_t { kThGang = 1, kTh80s = 2, kThPunk = 4, kThHipHop = 8, kThRockabilly = 16, kThRaver = 32, kThBiker = 64,
                 kThGlam = 128 };
struct StyleRecipe {
    const char* title;
    int tat_lo, tat_hi;
    bool tat_low;
    int pie_lo, pie_hi;
    bool pie_low;
    int makeup; // percent, -1 = the ini's makeup_chance
    int grill;  // percent in "Everything"
    uint8_t theme = 0;
    int head_lo = 0, head_hi = 0;
};
constexpr StyleRecipe kStyleRecipes[] = {
    {"Clean", 0, 0, false, 0, 0, false, 30, 0},     // hair (and colour) only, now and then light make-up
    {"Natural", 0, 2, true, 0, 1, true, 50, 10},
    {"Balanced", 0, 4, true, 0, 2, true, -1, 20},
    {"Glam", 0, 1, true, 1, 3, false, 100, 25, kThGlam},      // always make-up, a little jewellery
    {"Bold", 2, 7, false, 1, 3, false, 90, 40},
    {"Inked", 6, 12, false, 0, 1, true, 60, 25},     // tattoos above all
    {"Punk", 1, 5, false, 3, 6, false, 100, 50, kThPunk},     // many piercings
    {"Wild", 5, 12, false, 2, 6, false, 100, 60},
    {"Gang", 14, 26, false, 0, 2, true, 40, 90, kThGang, 4, 9},       // over the top: inked all over, face included
    {"80s", 0, 2, true, 1, 3, false, 100, 0, kTh80s},
    {"Hip-hop", 2, 6, false, 0, 2, true, 50, 70, kThHipHop, 0, 1},
    {"Rockabilly", 2, 5, false, 0, 1, true, 100, 0, kThRockabilly},
    {"Raver", 0, 3, true, 2, 5, false, 100, 10, kThRaver},
    {"Biker", 4, 10, false, 0, 2, true, 30, 10, kThBiker},
    {"Max ink", 60, 200, false, 0, 1, true, 30, 20, 0, 11, 20},    // 0.32.237 (Nico): tattoos on every place there is
};
// 0.32.253: length (1 short, 2 medium, 3 long) | 4 dreads of a hairstyle (kit or game item), 0 unknown. NPC kits of
// style_rigs by kit, others by the 3D model the kit store names (cached once known).
bool g_hair_asked = false; // 0.32.294: the warm-up asked for an outfit in this pass (script thread only)
uint8_t hair_type_of(uint32_t key, bool warm = false)
{
    static const std::unordered_map<uint32_t, uint8_t> by_kit = [] {
        std::unordered_map<uint32_t, uint8_t> m;
        for (const HairKitType& t : kHairKitTypes)
            m[t.kit] = t.type;
        return m;
    }();
    static const std::unordered_map<uint64_t, uint8_t> by_model = [] {
        std::unordered_map<uint64_t, uint8_t> m;
        for (const HairModelType& t : kHairModelTypes)
            m[t.model] = t.type;
        return m;
    }();
    static std::unordered_map<uint32_t, uint8_t> cache;
    if (const auto it = by_kit.find(key); it != by_kit.end())
        return it->second;
    if (const auto it = cache.find(key); it != cache.end())
        return it->second;
    // 0.32.258 (Nico: every Randomize lagged): unknown keys are not looked up again on every roll (the kit store
    // walk for ~1000 hairstyles per roll); a key whose kit had no model yet is tried again after a minute.
    static std::unordered_map<uint32_t, uint64_t> unknown_until;
    const uint64_t now = GetTickCount64();
    if (const auto it = unknown_until.find(key); it != unknown_until.end() && now < it->second)
        return 0;
    std::vector<uint32_t> kits = kits_of_item(key);
    if (std::find(kits.begin(), kits.end(), key) == kits.end())
        kits.push_back(key);
    // the part models of the kit(s), read once (each body_fit_kit_models call walks the kit store index)
    std::vector<uint64_t> models;
    for (uint32_t k : kits)
        for (uint64_t m : body_fit_kit_models(k))
            models.push_back(m);
    // 0.32.286 (hair length audit, Nico: every style documented and usable): every hairstyle's models are kept in
    // hair_kit_models.txt ("<kit> <model>") for good, read at the first call. A hairstyle that is not in the kit store
    // right now (NPC styles come and go) uses the models seen in an earlier moment or session, so it never drops
    // out of the hair length rows; the file also feeds the docs (tools/gen_hair_types.py).
    static std::unordered_map<uint32_t, std::vector<uint64_t>> saved;
    static bool saved_read = false;
    std::wstring path = backup_file();
    path = path.substr(0, path.find_last_of(L"\\/") + 1) + L"hair_kit_models.txt";
    if (!saved_read) {
        saved_read = true;
        if (FILE* f = _wfopen(path.c_str(), L"r")) {
            unsigned int k = 0;
            unsigned long long m = 0;
            while (fscanf(f, "%8X %16llX", &k, &m) == 2) {
                auto& v = saved[k];
                if (std::find(v.begin(), v.end(), m) == v.end())
                    v.push_back(m);
            }
            fclose(f);
        }
    }
    if (models.empty()) {
        if (const auto it = saved.find(key); it != saved.end())
            models = it->second;
    } else if (!saved.count(key)) {
        saved[key] = models;
        std::string lines;
        char b[48];
        for (uint64_t m : models) {
            snprintf(b, sizeof b, "%08X %016llX\n", key, static_cast<unsigned long long>(m));
            lines += b;
        }
        if (FILE* f = _wfopen(path.c_str(), L"a")) {
            fputs(lines.c_str(), f);
            fclose(f);
        }
    }
    const bool any_model = !models.empty();
    for (uint64_t m : models)
        if (const auto it = by_model.find(m); it != by_model.end()) {
            cache[key] = it->second;
            return it->second;
        }
    if (any_model)
        cache[key] = 0;
    else if (!warm) // the background warm-up never blocks a key (the kit store may not be ready yet)
        unknown_until[key] = now + 600000;
    else if (is_virtual_hair(key) && npc_kit_has_model(key)) {
        // 0.32.294 (Nico: can the never-loaded hairstyles be forced?): an NPC hairstyle whose model was never seen
        // is asked for through its outfit (as a tile would); the next warm-up pass (15 s later) reads its models. At
        // most 6 asks per pass, so only a few outfits are held at a time (they are given back after keep_seconds).
        static uint64_t asked_window = 0;
        static int asked = 0;
        if (now - asked_window > 10000) {
            asked_window = now;
            asked = 0;
        }
        if (asked < 6) {
            ++asked;
            g_hair_asked = true;
            npc_outfit_wanted(key);
            log("hair length: NPC hairstyle %08X was never in the kit store, its outfit is asked for to read its model", key);
        }
    }
    return 0;
}

uint8_t style_theme_of(uint32_t kit)
{
    static const std::unordered_map<uint32_t, uint8_t> map = [] {
        std::unordered_map<uint32_t, uint8_t> m;
        for (const StyleTheme& t : kStyleThemes)
            m[t.kit] = t.themes;
        return m;
    }();
    const auto it = map.find(kit);
    return it == map.end() ? 0 : it->second;
}
static_assert(std::size(kStyleRecipes) == static_cast<size_t>(RandomStyle::Count));

const char* random_style_title(int s)
{
    return s >= 0 && s < static_cast<int>(RandomStyle::Count) ? kStyleRecipes[s].title : "?";
}

// 0.32.259 (Nico): "Style" is only a preset; its settings are rows of their own below it (tattoo density, face
// tattoos, piercings, make-up, grillz, theme). Changing one of them makes the style "Custom".
struct LevelRange {
    const char* name;
    int lo, hi;
    bool low;
};
constexpr LevelRange kTattooLevels[] = {{"None", 0, 0, false},  {"Very few", 0, 2, true}, {"Few", 0, 4, true},
                                        {"Some", 2, 6, false},  {"Many", 5, 12, false},   {"Lots", 14, 26, false},
                                        {"Max ink", 60, 200, false}};
constexpr LevelRange kFaceLevels[] = {{"None", 0, 0, false}, {"Rare", 0, 1, false}, {"Many", 4, 9, false}, {"Full face", 11, 20, false}};
constexpr LevelRange kPiercingLevels[] = {{"None", 0, 0, false},    {"Few", 0, 1, true},  {"Some", 0, 2, true},
                                          {"Several", 1, 3, false}, {"Many", 2, 6, false}, {"Lots", 3, 6, false}};
struct ThemeChoice {
    const char* name;
    uint8_t bits;
};
constexpr ThemeChoice kThemeChoices[] = {{"None", 0},      {"Glam", kThGlam},  {"Punk", kThPunk},
                                         {"Gang", kThGang}, {"80s", kTh80s},   {"Hip-hop", kThHipHop},
                                         {"Rockabilly", kThRockabilly}, {"Raver", kThRaver}, {"Biker", kThBiker}};
struct StyleSettings {
    int tattoos = 2, face = 0, piercings = 2, makeup = -1, grill = 20, theme = 0; // makeup / grill percent, -1 = ini
};
// The presets (same order as kStyleRecipes).
constexpr StyleSettings kStylePresets[] = {
    {0, 0, 0, 30, 0, 0},  {1, 0, 1, 50, 10, 0}, {2, 0, 2, -1, 20, 0}, {1, 0, 3, 100, 30, 1}, {3, 0, 3, 90, 40, 0},
    {4, 0, 1, 60, 30, 0}, {3, 0, 5, 100, 50, 2}, {4, 0, 4, 100, 60, 0}, {5, 2, 2, 40, 90, 3}, {1, 0, 3, 100, 0, 4},
    {3, 1, 2, 50, 70, 5}, {3, 0, 1, 100, 0, 6}, {1, 0, 4, 100, 10, 7}, {4, 0, 2, 30, 10, 8}, {6, 3, 1, 30, 20, 0},
};
static_assert(std::size(kStylePresets) == static_cast<size_t>(RandomStyle::Count));
StyleSettings g_style_set = kStylePresets[2];
std::atomic<bool> g_style_custom{false};
std::atomic<bool> g_style_random{false}; // 0.32.336 (Nico): every new look takes another style
std::atomic<int> g_style_set_change{0}; // 1: write style + settings to the ini
int g_style_loaded_for = -1; // the style whose rows came from the ini
void apply_style_preset(int style)
{
    g_style_set = kStylePresets[std::clamp(style, 0, static_cast<int>(RandomStyle::Count) - 1)];
    g_style_custom = false;
}
// The recipe a roll uses: the rows below "Style".
StyleRecipe current_recipe()
{
    const StyleSettings& v = g_style_set;
    const LevelRange& t = kTattooLevels[std::clamp(v.tattoos, 0, static_cast<int>(std::size(kTattooLevels)) - 1)];
    const LevelRange& f = kFaceLevels[std::clamp(v.face, 0, static_cast<int>(std::size(kFaceLevels)) - 1)];
    const LevelRange& p = kPiercingLevels[std::clamp(v.piercings, 0, static_cast<int>(std::size(kPiercingLevels)) - 1)];
    StyleRecipe r{"Custom", t.lo, t.hi, t.low, p.lo, p.hi, p.low, v.makeup, v.grill,
                  kThemeChoices[std::clamp(v.theme, 0, static_cast<int>(std::size(kThemeChoices)) - 1)].bits, f.lo, f.hi};
    return r;
}
std::string style_settings_text()
{
    const StyleSettings& v = g_style_set;
    char b[96];
    std::snprintf(b, sizeof b, "%d,%d,%d,%d,%d,%d,%d,%d", g_style_custom.load() ? 1 : 0, v.tattoos, v.face, v.piercings,
                  v.makeup, v.grill, v.theme, g_style_random.load() ? 1 : 0);
    return b;
}

SafeMutex g_enforce_mutex;
uint32_t g_enforce_groups = 0;
std::vector<uint32_t> g_enforce_keep;
uint64_t g_enforce_until = 0;
size_t g_enforce_removed = 0;

// 0.32.274 (Nico: opening Random lagged a moment): the hair types are worked out a few at a time in the background
// (in game, no shop, random off), so the first roll with a hair length / dreads preference has nothing to look up.
void hair_warm_tick(bool in_game)
{
    static size_t pos = 0;
    static uint64_t last = 0;
    const size_t total = std::size(kVirtualHairKits) + std::size(kAppearanceItems);
    const uint64_t now = GetTickCount64();
    // 0.32.286: a new pass every 2 minutes (known keys answer from the cache at once): NPC hairstyles that were
    // not in the kit store at the last pass get their models when they come
    static uint64_t pass_done = 0;
    static bool repass = false; // later passes look up fewer keys per tick (each unknown key walks the kit store)
    if (pos >= total) {
        if (!pass_done)
            pass_done = now;
        if (now - pass_done < (g_hair_asked ? 15000u : 120000u))
            return;
        g_hair_asked = false;
        pos = 0;
        pass_done = 0;
        repass = true;
    }
    if (!in_game || g_random_on.load() || shop_menu_open())
        return;
    if (now - last < 100)
        return;
    last = now;
    for (int n = 0; n < (repass ? 3 : 12) && pos < total; ++pos) {
        if (pos < std::size(kVirtualHairKits)) {
            hair_type_of(kVirtualHairKits[pos], true);
            ++n;
        } else {
            const AppearanceItem& a = kAppearanceItems[pos - std::size(kVirtualHairKits)];
            if (a.group == StyleGroup::Hair && a.sub_page == 0) {
                hair_type_of(a.hash, true);
                ++n;
            }
        }
    }
}

// 0.32.237: see apply_random_look. Every 400 ms while the window is open; logs what it took off once at the end.
void roll_enforce_tick(EntityHandle ped, bool in_game)
{
    static uint64_t last = 0;
    const uint64_t now = GetTickCount64();
    std::lock_guard<SafeMutex> g(g_enforce_mutex);
    if (!g_enforce_until)
        return;
    if (!g_random_on.load()) {
        if (g_enforce_removed)
            log("random look: %zu leftover style kits taken off after the roll (game kits, older make-up ...)", g_enforce_removed);
        g_enforce_until = 0;
        return;
    }
    // 0.32.272 (Nico: his own make-up 160 stayed in the random look): the game puts a booked make-up / beard back
    // from its own look later too, so after the first 8 s the watch goes on every 1.5 s while the random look is on
    const bool first = now < g_enforce_until;
    if (now - last < (first ? 400u : 1500u) || !in_game || !ped.valid() || shop_menu_open() || g_dressing)
        return;
    last = now;
    for (uint32_t kit : worn_style_kits(ped, g_enforce_groups)) {
        uint32_t item = 0;
        StyleGroup grp{};
        if (std::find(g_enforce_keep.begin(), g_enforce_keep.end(), kit) != g_enforce_keep.end() ||
            (style_of_kit_cached(kit, item, grp) && std::find(g_enforce_keep.begin(), g_enforce_keep.end(), item) != g_enforce_keep.end()))
            continue;
        g_dressing = true;
        remove_kit_from_ped(ped, kit);
        g_dressing = false;
        if (std::find(g_take_off.begin(), g_take_off.end(), kit) == g_take_off.end())
            g_take_off.push_back(kit);
        if (g_enforce_removed < 3)
            log("random look: leftover %08X (group %d) taken off after the roll", kit, static_cast<int>(grp));
        ++g_enforce_removed;
    }
}

void apply_random_look(const vise::Host& host, EntityHandle ped, uint32_t model)
{
    const uint64_t started = GetTickCount64();
    g_loop_since = 0.0; // a look by hand starts the loop's countdown again
    uint32_t inventory = inventory_of_model(model);
    if (!inventory)
        inventory = g_inventory.load(std::memory_order_relaxed);
    const bool can_own = inventory && inventory_calls_ready();
    if (g_random_on.load(std::memory_order_relaxed))
        take_look_backup(ped, model, inventory);
    // The pools: NPC styles the game has loaded now (others cannot go on), the game's own styles this character owns.
    RandomPools hair, hair_colour, beard, beard_colour, tattoos, piercings, makeup, grillz;
    for (uint32_t kit : kVirtualHairKits)
        if (random_style_usable(kit))
            hair.npc.push_back(kit);
    for (const AppearanceItem& a : kVirtualStyleKits) {
        if (is_reset_item(a.hash))
            continue;
        RandomPools* p = a.group == StyleGroup::Hair && a.sub_page == 1         ? &hair_colour
                         : a.group == StyleGroup::FacialHair && a.sub_page == 3 ? &beard
                         : a.group == StyleGroup::FacialHair && a.sub_page == 4 ? &beard_colour
                         : a.group == StyleGroup::Tattoos                       ? &tattoos
                         : a.group == StyleGroup::Piercings                     ? &piercings
                         : a.group == StyleGroup::Makeup                        ? &makeup
                         : a.group == StyleGroup::Grills                        ? &grillz
                                                                                : nullptr;
        if (p == &tattoos && !tattoo_zone_allowed(kit_category(a.hash)))
            continue;
        if (p && random_style_usable(a.hash))
            p->npc.push_back(a.hash);
    }
    if (can_own)
        for (const AppearanceItem& a : kAppearanceItems) {
            RandomPools* p = a.group == StyleGroup::Hair && a.sub_page == 0         ? &hair
                             : a.group == StyleGroup::Hair && a.sub_page == 1       ? &hair_colour
                             : a.group == StyleGroup::FacialHair && a.sub_page == 3 ? &beard
                             : a.group == StyleGroup::FacialHair && a.sub_page == 4 ? &beard_colour
                             : a.group == StyleGroup::Tattoos                       ? &tattoos
                             : a.group == StyleGroup::Piercings                     ? &piercings
                             : a.group == StyleGroup::Makeup                        ? &makeup
                             : a.group == StyleGroup::Grills                        ? &grillz
                                                                                    : nullptr;
            if (p == &tattoos && !tattoo_zone_allowed(kit_category(a.hash)))
                continue;
            if (p && inventory_item_count(inventory, a.hash) > 0)
                p->game.push_back(a.hash);
        }
    // 0.32.253 (Nico): preferred hair length and dreads (unknown types are left out while a preference is set; a
    // preference no hairstyle meets leaves the pool as it is).
    if (g_random.hair_length || g_random.dreads) {
        // 0.32.279 (hair length audit): when no hairstyle meets both rows, the dreads row is kept and the length
        // given up (before, the whole pool came back and any hairstyle could be picked)
        const auto pick = [&](bool use_length, bool use_dreads) {
            const auto fits = [&](uint32_t k) {
                const uint8_t t = hair_type_of(k);
                if (!t)
                    return false;
                if (use_length && g_random.hair_length && (t & 3) != g_random.hair_length)
                    return false;
                if (use_dreads && g_random.dreads == 1 && (t & 4))
                    return false;
                if (use_dreads && g_random.dreads == 2 && !(t & 4))
                    return false;
                return true;
            };
            RandomPools q;
            for (uint32_t k : hair.npc)
                if (fits(k))
                    q.npc.push_back(k);
            for (uint32_t k : hair.game)
                if (fits(k))
                    q.game.push_back(k);
            return q;
        };
        RandomPools q = pick(true, true);
        const char* relaxed = "";
        if (q.npc.empty() && q.game.empty() && g_random.hair_length && g_random.dreads) {
            q = pick(false, true);
            relaxed = " (none with both: length given up)";
        }
        log("random look: hair preference (length %d, dreads %d): %zu of %zu hairstyles fit%s", g_random.hair_length,
            g_random.dreads, q.npc.size() + q.game.size(), hair.npc.size() + hair.game.size(), relaxed);
        if (!q.npc.empty() || !q.game.empty())
            hair = std::move(q);
    }
    // 0.32.340 (Nico): preferred hair colour family; a family no colour meets leaves the pool as it is
    if (g_random.hair_colour > 0 && g_random.hair_colour < kHairColourCount) {
        RandomPools q;
        for (uint32_t k : hair_colour.npc)
            if (hair_colour_family(k) == g_random.hair_colour)
                q.npc.push_back(k);
        for (uint32_t k : hair_colour.game)
            if (hair_colour_family(k) == g_random.hair_colour)
                q.game.push_back(k);
        log("random look: hair color %s: %zu of %zu colors fit", kHairColourNames[g_random.hair_colour], q.npc.size() + q.game.size(),
            hair_colour.npc.size() + hair_colour.game.size());
        if (!q.npc.empty() || !q.game.empty())
            hair_colour = std::move(q);
    }
    if (g_random.only_es)
        for (RandomPools* p : {&hair, &hair_colour, &beard, &beard_colour, &tattoos, &piercings, &makeup, &grillz})
            p->game.clear();
    // 0.32.202 (Nico, better randomness): styles of the last rolls sit out (a pool keeps them when nothing else is left).
    size_t sat_out = 0;
    if (g_random.better_random && !g_sit_out.empty())
        for (RandomPools* p : {&hair, &hair_colour, &beard, &beard_colour, &tattoos, &piercings, &makeup, &grillz}) {
            RandomPools q;
            for (uint32_t k : p->npc)
                if (!g_sit_out.count(sit_out_key(k)))
                    q.npc.push_back(k);
            for (uint32_t k : p->game)
                if (!g_sit_out.count(sit_out_key(k)))
                    q.game.push_back(k);
            if (q.npc.empty() && q.game.empty())
                continue;
            sat_out += p->npc.size() + p->game.size() - q.npc.size() - q.game.size();
            *p = std::move(q);
        }
    std::mt19937 rng(static_cast<uint32_t>(__rdtsc() ^ (started * 2654435761ull)));
    const auto roll = [&](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
    // Every style has a weight: a game style 100, an NPC style npc_weight (150 = one and a half times as likely).
    // Per style, not per kind: a character owning one tattoo got it in nearly every roll with a 35 % kind chance.
    const auto pick = [&](const RandomPools& p) -> uint32_t {
        const uint64_t w = static_cast<uint64_t>(std::max(1, g_random.npc_weight));
        const uint64_t npc_total = p.npc.size() * w, total = npc_total + p.game.size() * 100;
        if (!total)
            return 0;
        const uint64_t r = std::uniform_int_distribution<uint64_t>(0, total - 1)(rng);
        return r < npc_total ? p.npc[r / w] : p.game[(r - npc_total) / 100];
    };
    // 0.32.205: a themed style picks from the theme's styles first (85 %, while the pool has any).
    std::map<const RandomPools*, RandomPools> themed;
    const auto pick_any = pick;
    const auto pick_themed = [&](const RandomPools& p) -> uint32_t {
        const uint8_t th = current_recipe().theme;
        if (!th)
            return pick_any(p);
        auto it = themed.find(&p);
        if (it == themed.end()) {
            RandomPools q;
            for (uint32_t k : p.npc)
                if (style_theme_of(k) & th)
                    q.npc.push_back(k);
            for (uint32_t k : p.game)
                if (style_theme_of(k) & th)
                    q.game.push_back(k);
            it = themed.emplace(&p, std::move(q)).first;
        }
        if ((it->second.npc.empty() && it->second.game.empty()) || roll(1, 100) > 85)
            return pick_any(p);
        return pick_any(it->second);
    };
    std::vector<uint32_t> picks;
    const auto add = [&](uint32_t key) {
        if (key)
            picks.push_back(key);
    };
    // 0.32.45: what this roll changes (controller D-pad up/down while random mode is on).
    std::optional<RolledLook> forced;
    forced.swap(g_forced);
    const RandomWhat what = forced ? forced->what : static_cast<RandomWhat>(g_random_what.load(std::memory_order_relaxed));
    const bool all = what == RandomWhat::All;
    // 0.32.63, style (Nico: good looks): how many tattoos and piercings, how likely make-up.
    // 0.32.336 (Nico: in the loop always other styles): Style "Random" picks another style for every new look
    if (g_style_random.load() && !forced) {
        const int n = static_cast<int>(RandomStyle::Count);
        int st = roll(0, n - 1);
        if (n > 1 && st == g_random_style.load())
            st = (st + roll(1, n - 1)) % n;
        g_random_style = st;
        apply_style_preset(st);
        g_random_include_gen.fetch_add(1); // the panel shows the style now in use
    }
    // 0.32.259: the rows below "Style" (a style only presets them)
    const StyleRecipe rec = current_recipe();
    struct Range {
        int lo, hi;
        bool low; // two rolls, the lower one counts: fewer more often
    };
    const Range tat{rec.tat_lo, rec.tat_hi, rec.tat_low}, pie{rec.pie_lo, rec.pie_hi, rec.pie_low};
    const int makeup_chance = rec.makeup < 0 ? g_random.makeup_chance : rec.makeup;
    // 0.32.63: hair style and hair colour (beard and beard colour) also on their own, as the shops split them.
    const RandomLookOptions& ro = g_random;
    const bool do_hair_style = (all && ro.inc_hair) || what == RandomWhat::Hair;
    const bool do_hair_colour = (all && ro.inc_hair_colour) || what == RandomWhat::Hair || what == RandomWhat::HairColour;
    const bool do_hair = do_hair_style || do_hair_colour, do_makeup = (all && ro.inc_makeup) || what == RandomWhat::Makeup;
    const bool do_tattoos = (all && ro.inc_tattoos) || what == RandomWhat::Tattoos;
    const bool do_piercings = (all && ro.inc_piercings) || what == RandomWhat::Piercings;
    // 0.32.90 (Nico): grillz as a kind of their own; in "Everything" now and then (more often in the louder styles).
    const bool do_grillz = (all && ro.inc_grillz) || what == RandomWhat::Grillz;
    const bool grill_rolled = !forced && do_grillz && (!all || roll(1, 100) <= rec.grill);
    if (grill_rolled)
        add(pick_themed(grillz));
    if (do_hair_style && !forced)
        add(pick_themed(hair));
    if (do_hair_colour && !forced)
        add(pick_themed(hair_colour));
    // One make-up (the game lets a character wear one at a time), with makeup_chance percent (always when only
    // make-up is rolled).
    const bool makeup_rolled = !forced && do_makeup && (!all || roll(1, 100) <= makeup_chance);
    if (makeup_rolled) {
        // 0.32.202 (Nico: the make-ups look too much alike): first a barber make-up tab other than the last roll's
        // (every tab equally likely, the big one no longer wins nearly every time), then a make-up of it that none of
        // the last 12 rolls had.
        static int last_page = -1;
        static std::vector<uint32_t> recent;
        std::map<int, std::vector<uint32_t>> by_page;
        for (const auto* v : {&makeup.npc, &makeup.game})
            for (uint32_t k : *v) {
                AppearanceItem d{};
                if (describe(k, d))
                    by_page[d.sub_page].push_back(k);
            }
        uint32_t chosen = 0;
        if (rec.theme && roll(1, 100) <= 75) {
            std::vector<uint32_t> th;
            for (const auto* v : {&makeup.npc, &makeup.game})
                for (uint32_t k : *v)
                    if ((style_theme_of(k) & rec.theme) && std::find(recent.begin(), recent.end(), k) == recent.end())
                        th.push_back(k);
            if (!th.empty())
                chosen = th[static_cast<size_t>(roll(0, static_cast<int>(th.size()) - 1))];
        }
        if (!chosen && !by_page.empty()) {
            std::vector<int> pages;
            for (const auto& [pg, list] : by_page)
                if (pg != last_page || by_page.size() == 1)
                    pages.push_back(pg);
            const int pg = pages[static_cast<size_t>(roll(0, static_cast<int>(pages.size()) - 1))];
            std::vector<uint32_t> fresh;
            for (uint32_t k : by_page[pg])
                if (std::find(recent.begin(), recent.end(), k) == recent.end())
                    fresh.push_back(k);
            const std::vector<uint32_t>& from = fresh.empty() ? by_page[pg] : fresh;
            chosen = from[static_cast<size_t>(roll(0, static_cast<int>(from.size()) - 1))];
            last_page = pg;
            recent.push_back(chosen);
            if (recent.size() > 12)
                recent.erase(recent.begin());
        }
        add(chosen ? chosen : pick_themed(makeup));
    }
    const bool beard_colour_only = what == RandomWhat::BeardColour;
    const bool beard_wanted = (model != kLuciaModel || g_options.lucia_beards) &&
                              (forced ? forced->beard : all ? (tag_on(kTagBeard) || tag_on(kTagBeardColour)) : what == RandomWhat::Beard || beard_colour_only);
    if (beard_wanted && !forced) {
        if (!beard_colour_only && (!all || tag_on(kTagBeard)))
            add(pick_themed(beard));
        if (!all || tag_on(kTagBeardColour))
            add(pick_themed(beard_colour));
    }
    // Tattoos and piercings: one per body position (kit category), so none hides another.
    std::vector<uint32_t> places; // kit categories with a style already (one per place, also across calls)
    const auto several = [&](const RandomPools& p, Range r, int least) {
        if (forced)
            return std::make_pair(0, 0);
        const int lo = std::max(least, r.lo), hi = std::max(lo, r.hi);
        int want = roll(lo, hi);
        if (r.low)
            want = std::min(want, roll(lo, hi));
        int got = 0;
        for (int tries = 0; got < want && tries < want * 25; ++tries) {
            const uint32_t key = pick_themed(p);
            if (!key || std::find(picks.begin(), picks.end(), key) != picks.end())
                continue;
            const uint32_t place = kit_category(key);
            if (place && std::find(places.begin(), places.end(), place) != places.end())
                continue;
            if (place)
                places.push_back(place);
            picks.push_back(key);
            ++got;
        }
        return std::make_pair(want, got);
    };
    // What was worn before comes off first: the mod's styles of those kinds, and with replace_all the game's own too.
    if (g_random.replace_all) {
        if (!g_inventory.load(std::memory_order_relaxed) && inventory)
            g_inventory.store(inventory, std::memory_order_relaxed);
        if (do_tattoos)
            remove_styles(host, ped, model, kResetActions[1].all_item, true);
        if (do_piercings)
            remove_styles(host, ped, model, kResetActions[2].all_item, true);
    } else {
        std::vector<uint32_t> old;
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            if (const auto it = g_kept.find(model); it != g_kept.end()) {
                std::vector<uint32_t> stay;
                for (uint32_t kit : it->second)
                    (style_is_of(kit, (do_tattoos ? group_bit(StyleGroup::Tattoos) : 0u) |
                                          (do_piercings ? group_bit(StyleGroup::Piercings) : 0u)) ? old : stay).push_back(kit);
                it->second = std::move(stay);
                g_dirty = true;
            }
        }
        g_dressing = true;
        for (uint32_t kit : old)
            take_style_off_ped(ped, kit);
        g_dressing = false;
    }
    // Only tattoos (or only piercings): at least one.
    // 0.32.205: Gang (and a little Hip-hop): tattoos on head and face first, one per place.
    int head_got = 0;
    if (do_tattoos && rec.head_hi > 0) {
        RandomPools head;
        for (const auto& [from, to] : {std::make_pair(&tattoos.npc, &head.npc), std::make_pair(&tattoos.game, &head.game)})
            for (uint32_t k : *from)
                if (category_in_zone(kit_category(k), kRandomTags[kTagZoneFirst].zone))
                    to->push_back(k);
        head_got = several(head, Range{rec.head_lo, rec.head_hi, false}, 0).second;
    }
    // 0.32.237 (Nico: better looks): tattoos gather on one to three body zones (a sleeve, a back piece ...) instead of
    // spreading one here, one there; about two thirds of them, the rest anywhere.
    int focus_got = 0, focus_want = 0;
    std::string focus_names;
    if (do_tattoos && rec.head_hi == 0 && rec.tat_hi >= 2 && !forced) {
        std::vector<int> zones;
        for (int i = kTagZoneFirst + 1; i <= kTagZoneLast; ++i) // not the head (only Gang inks the face)
            if (tag_on(i) || !all)
                zones.push_back(i);
        std::shuffle(zones.begin(), zones.end(), rng);
        zones.resize(std::min<size_t>(zones.size(), rec.tat_hi <= 4 ? 1 : rec.tat_hi <= 8 ? 2 : 3));
        RandomPools focus;
        for (const auto& [from, to] : {std::make_pair(&tattoos.npc, &focus.npc), std::make_pair(&tattoos.game, &focus.game)})
            for (uint32_t k : *from)
                for (int z : zones)
                    if (category_in_zone(kit_category(k), kRandomTags[z].zone)) {
                        to->push_back(k);
                        break;
                    }
        for (int z : zones)
            focus_names += std::string(focus_names.empty() ? "" : ", ") + kRandomTags[z].title;
        const auto r = several(focus, Range{rec.tat_lo * 2 / 3, std::max(1, rec.tat_hi * 2 / 3), rec.tat_low}, 0);
        focus_want = r.first;
        focus_got = r.second;
    }
    const Range rest{std::max(0, tat.lo - focus_got), std::max(0, tat.hi - focus_got), tat.low};
    auto [tattoos_wanted, tattoos_got] =
        do_tattoos ? several(tattoos, focus_want ? rest : tat, all || focus_got ? 0 : 1) : std::make_pair(0, 0);
    tattoos_got += head_got + focus_got;
    tattoos_wanted += focus_want;
    if (focus_want)
        log("random look: tattoos gathered on %s (%d of them)", focus_names.c_str(), focus_got);
    const auto [piercings_wanted, piercings_got] =
        do_piercings ? several(piercings, pie, all ? 0 : 1) : std::make_pair(0, 0);
    if (!forced && g_random.better_random) {
        for (auto it = g_sit_out.begin(); it != g_sit_out.end();)
            it = --it->second <= 0 ? g_sit_out.erase(it) : std::next(it);
        for (uint32_t k : picks)
            g_sit_out[sit_out_key(k)] = roll(10, 20);
        log("random look: better randomness: %zu styles sat out this roll, %zu sit out now", sat_out, g_sit_out.size());
    }
    if (forced)
        picks = forced->picks;
    else {
        // Into the history (a new roll after going back drops the looks after this one).
        if (g_history_pos + 1 < g_history.size())
            g_history.resize(g_history_pos + 1);
        g_history.push_back({what, beard_wanted, picks});
        if (g_history.size() > 30)
            g_history.erase(g_history.begin());
        g_history_pos = g_history.size() - 1;
    }
    uint32_t rolled_groups = (do_hair ? group_bit(StyleGroup::Hair) : 0u) | (do_makeup ? group_bit(StyleGroup::Makeup) : 0u) |
                             (do_tattoos ? group_bit(StyleGroup::Tattoos) : 0u) |
                             (do_piercings ? group_bit(StyleGroup::Piercings) : 0u) |
                             (beard_wanted ? group_bit(StyleGroup::FacialHair) : 0u) |
                             (do_grillz ? group_bit(StyleGroup::Grills) : 0u);
    if (all)
        rolled_groups |= kStripGroups & ~((ro.inc_makeup ? 0u : group_bit(StyleGroup::Makeup)) |
                                          (ro.inc_grillz ? 0u : group_bit(StyleGroup::Grills)) |
                                          (ro.inc_tattoos ? 0u : group_bit(StyleGroup::Tattoos)) |
                                          (ro.inc_piercings ? 0u : group_bit(StyleGroup::Piercings)));
    // 0.32.268 (Nico: Lucia's own beard stayed): Lucia rolled with the beard off wears no beard at all
    if (all && model == kLuciaModel && !beard_wanted)
        rolled_groups |= group_bit(StyleGroup::FacialHair);
    // 0.32.281 (Nico 16:53, screenshots: the same smeared eye make-up on every look): the game keeps a separate
    // make-up DEGRADATION state per character (faded / smeared after water, shared.cs ~1313575 sets it with 2); the
    // barber's make-up purchase sets it back with 0 (shared.cs ~1625617). A roll that changes make-up does the same.
    if (rolled_groups & group_bit(StyleGroup::Makeup)) {
        const uint32_t character = model == 0x1545B75Du ? 0x072B3FF4u : model == kLuciaModel ? 0xD058819Fu : 0;
        if (character) {
            vise::NativeCall c;
            c.push_u32(character);
            c.push_i32(0);
            const int rc = host.invoke_native(0xB21EAEECFFE1B337ull, c); // PERSCHAR::_TRIGGER_PERSCHAR_MAKEUP_DEGRADATION
            static bool logged = false;
            if (!logged || rc != VISE_OK) {
                logged = true;
                log("random look: make-up fading of character %08X set back (like the barber's purchase), answer %d", character, rc);
            }
        }
    }
    // Everything else back to nothing first (0.32.17): make-up, and the beard when the roll gives one.
    // NPC styles an earlier roll gave that the inventory still wears (the game booked them when they were dressed).
    if (inventory && inventory_calls_ready())
        for (uint32_t k : inventory_worn_styles(inventory, rolled_groups))
            if (is_virtual_item(k) && g_rolled.count(k) && std::find(picks.begin(), picks.end(), k) == picks.end()) {
                // Only a colour rolled: an earlier rolled hairstyle / beard stays.
                AppearanceItem d{};
                if ((what == RandomWhat::HairColour || what == RandomWhat::BeardColour) && describe_style(k, d) &&
                    d.sub_page != (what == RandomWhat::HairColour ? 1 : 4))
                    continue;
                take_off_inventory_item(inventory, k);
            }
    if (g_random.replace_all)
        reset_style_groups(ped, model, inventory,
                           rolled_groups & ~group_bit(StyleGroup::Hair) &
                               ~(what == RandomWhat::BeardColour ? group_bit(StyleGroup::FacialHair) : 0u),
                           picks);
    // 0.32.237 (Nico: original tattoos and make-up stayed): for some seconds after the roll, every style kit of the
    // stripped kinds that is no pick comes off again, whoever put it back (the game from its look, the inventory).
    {
        std::lock_guard<SafeMutex> g(g_enforce_mutex);
        // 0.32.272: the watch runs on for the whole random look; a roll of one kind only adds its picks (the
        // styles of the other kinds from the roll before stay wanted)
        const uint32_t groups_now = rolled_groups & ~group_bit(StyleGroup::Hair) &
                                    ~(what == RandomWhat::BeardColour ? group_bit(StyleGroup::FacialHair) : 0u);
        if (all || !g_enforce_until) {
            g_enforce_groups = groups_now;
            g_enforce_keep = picks;
        } else {
            // the kinds this roll changes: their earlier picks are no longer wanted
            std::vector<uint32_t> keep;
            for (uint32_t k : g_enforce_keep) {
                AppearanceItem d{};
                uint32_t item = 0;
                StyleGroup grp{};
                const bool known = describe_style(k, d) ? (grp = d.group, true) : style_of_kit(k, item, grp);
                if (!known || !(groups_now & group_bit(grp)))
                    keep.push_back(k);
            }
            g_enforce_keep = std::move(keep);
            g_enforce_keep.insert(g_enforce_keep.end(), picks.begin(), picks.end());
            g_enforce_groups |= groups_now;
        }
        for (uint32_t k : picks)
            for (uint32_t kk : kits_of_item(k))
                g_enforce_keep.push_back(kk);
        g_enforce_until = GetTickCount64() + 8000;
        g_enforce_removed = 0;
    }

    // Kept NPC styles a pick replaces come off the ped (dressing only puts kits on).
    std::vector<uint32_t> kept_before;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        if (const auto it = g_kept.find(model); it != g_kept.end())
            kept_before = it->second;
    }
    std::string line;
    size_t npc = 0, own = 0, own_asked = 0;
    {
        std::vector<uint32_t> rolled_now;
        for (uint32_t key : picks)
            if (is_virtual_item(key)) {
                g_rolled.insert(key);
                rolled_now.push_back(key);
            }
        // 0.32.61: kept in the backup file too (a reload loses g_rolled, and the restore must take these off).
        if (!rolled_now.empty() && GetFileAttributesW(backup_file().c_str()) != INVALID_FILE_ATTRIBUTES)
            if (std::FILE* f = _wfopen(backup_file().c_str(), L"a")) {
                write_list(f, "rolled", rolled_now);
                std::fclose(f);
            }
    }
    for (uint32_t key : picks) {
        note_bought(model, key, true); // kept when an NPC style; drops kept styles of its slot either way
        if (is_virtual_item(key)) {
            std::lock_guard<SafeMutex> g(g_mutex);
            auto& free = g_free[model];
            if (std::find(free.begin(), free.end(), key) == free.end())
                free.push_back(key);
            if (free.size() > kMaxKeptPerCharacter)
                free.erase(free.begin());
        }
        char word[24];
        const bool is_npc = is_virtual_item(key);
        std::snprintf(word, sizeof word, " %s%08X", is_npc ? "+" : "", key);
        line += word;
        if (is_npc) {
            ++npc;
            continue;
        }
        ++own;
        int64_t answer = -1;
        if (inventory_item_worn(inventory, key) || put_on_inventory_item(inventory, key, &answer))
            ++own_asked;
    }
    std::vector<uint32_t> dropped;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        const auto it = g_kept.find(model);
        for (uint32_t kit : kept_before)
            if (it == g_kept.end() || std::find(it->second.begin(), it->second.end(), kit) == it->second.end())
                dropped.push_back(kit);
        g_dirty = true;
    }
    g_dressing = true;
    for (uint32_t kit : dropped)
        take_style_off_ped(ped, kit);
    g_dressing = false;
    {
        std::lock_guard<SafeMutex> g(g_random_wait_mutex);
        g_random_wait_kits.clear();
        for (uint32_t key : picks)
            if (is_virtual_item(key) && !kit_in_store_now(key)) {
                npc_outfit_wanted(key);
                g_random_wait_kits.push_back(key);
            }
        g_random_wait_since = GetTickCount64();
        if (!g_random_wait_kits.empty())
            log("random look: %zu rolled NPC styles are not loaded yet, their outfits are asked for", g_random_wait_kits.size());
    }
    start_dressing(ped, model, true);
    if (do_grillz)
        log("random look: grillz pool NPC/own %zu/%zu, %s", grillz.npc.size(), grillz.game.size(),
            grill_rolled ? "one rolled" : "none this time");
    log("random look (%s, %s%s) for model %08X (+ = NPC style):%s -- pools NPC/own: hair %zu/%zu, colours %zu/%zu, beards %zu/%zu "
        "(%s), beard colours %zu/%zu, tattoos %zu/%zu, piercings %zu/%zu, make-up %zu/%zu (%s); tattoos %d of %d wanted, piercings %d of %d; "
        "%zu NPC styles kept, %zu own styles (%zu put on through inventory %08X), %zu older kept styles taken off; %llu ms",
        random_what_name(what), g_style_custom.load() ? "Custom" : random_style_title(g_random_style.load()), forced ? ", put on again from the history" : "",
        model, line.c_str(), hair.npc.size(), hair.game.size(), hair_colour.npc.size(), hair_colour.game.size(),
        beard.npc.size(), beard.game.size(), beard_wanted ? "on" : "off", beard_colour.npc.size(), beard_colour.game.size(),
        tattoos.npc.size(), tattoos.game.size(), piercings.npc.size(), piercings.game.size(), makeup.npc.size(),
        makeup.game.size(), makeup_rolled ? "rolled" : "not rolled", tattoos_got, tattoos_wanted,
        piercings_got, piercings_wanted, npc, own, own_asked, inventory, dropped.size(),
        static_cast<unsigned long long>(GetTickCount64() - started));
}

void on_inventory_seen(uint32_t inventory) { g_inventory.store(inventory, std::memory_order_relaxed); }
// What the look a shop menu shows (its own ped, else the player) wears, read at most every 400 ms.
namespace {
SafeMutex g_shop_look_mutex;
std::vector<uint32_t> g_shop_look_kits;
bool g_shop_look_ok = false;

void read_shop_look()
{
    static uint64_t read_ms = 0;
    const uint64_t now = GetTickCount64();
    if (now - read_ms <= 400)
        return;
    read_ms = now;
    EntityHandle ped = shop_ped();
    if (!ped.valid())
        ped = EntityHandle{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    std::vector<uint32_t> parts;
    g_shop_look_kits.clear();
    g_shop_look_ok = ped.valid() && ped_worn_kits(ped, g_shop_look_kits, parts);
}
} // namespace

// Whether that look wears an NPC style: 1 yes, 0 no, -1 when the answer is switched off ([Developer]
// applied_fix=0) or the ped cannot be read.
void on_item_used_up(uint32_t inventory, uint32_t item)
{
    const uint32_t model = inventory == 0xC0000003u ? 0x1545B75Du : inventory == 0xC0000002u ? 0x3F959856u : 0;
    if (!model || !is_virtual_item(item) || is_reset_item(item))
        return;
    bool kept = false;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        auto& kits = g_kept[model];
        const auto at = std::find(kits.begin(), kits.end(), item);
        if ((kept = at != kits.end())) {
            kits.erase(at);
            g_dirty = true;
        }
        if (g_mark_kit == item)
            g_mark_kit = 0;
        g_used_up.push_back(item);
    }
    {
        std::lock_guard<SafeMutex> g(g_removed_mutex);
        g_removed_in_shop.insert(item);
    }
    if (g_bought_makeup.load() == item)
        g_bought_makeup = 0;
    if (g_bought_nails.load() == item)
        g_bought_nails = 0;
    log("the game used NPC style %08X of inventory %08X up (the shop's remove): %s", item, inventory,
        kept ? "taken off the kept list, it is not put on again" : "it was not on the kept list");
}

bool makeup_bought_just_now()
{
    const uint64_t at = g_bought_look_ms.load();
    return at && GetTickCount64() - at < 8000;
}

int npc_style_applied(uint32_t kit)
{
    if (!g_options.applied_fix)
        return -1;
    if (AppearanceItem a{}; (g_bought_makeup.load() || g_bought_nails.load()) && describe(kit, a)) {
        const uint32_t last = a.group == StyleGroup::Makeup ? g_bought_makeup.load()
                              : a.group == StyleGroup::Nails ? g_bought_nails.load() : 0;
        if (last)
            return kit == last ? 1 : 0; // one make-up, one set of nails at a time: the one bought last
    }
    std::unordered_set<uint32_t> removed;
    {
        std::lock_guard<SafeMutex> g(g_removed_mutex);
        removed = g_removed_in_shop;
    }
    if (removed.count(kit))
        return 0; // 0.32.240: taken off by the shop's remove, not bought again since
    if (kit == kBeardOffTile) {
        // 0.32.240 (Nico 09:01: Clean Shaven gets no "Applied"): applied while no beard is worn, neither an NPC
        // beard in the shop's look nor a beard of the game's.
        if (!worn_game_kits_of_kind(StyleGroup::FacialHair).empty())
            return 0;
        std::lock_guard<SafeMutex> g(g_shop_look_mutex);
        read_shop_look();
        if (!g_shop_look_ok)
            return -1;
        for (uint32_t k : g_shop_look_kits)
            if (!removed.count(k) && style_of_kind(k, group_bit(StyleGroup::FacialHair), 3))
                return 0;
        return 1;
    }
    std::lock_guard<SafeMutex> g(g_shop_look_mutex);
    read_shop_look();
    if (!g_shop_look_ok)
        return -1;
    return std::find(g_shop_look_kits.begin(), g_shop_look_kits.end(), kit) != g_shop_look_kits.end() ? 1 : 0;
}

// A beard colour of the game's that look does not wear, 0 when none is found: its outfit's kits stand in for an
// NPC style's when a shop asks which kits a style puts on (the answer must name kits the ped does not wear).
uint32_t unworn_game_beard_colour()
{
    constexpr uint32_t kColours[] = {0x0F893530u, 0x30808F68u, 0x0A583C2Eu, 0xFF32A24Au, 0x4C110104u};
    std::lock_guard<SafeMutex> g(g_shop_look_mutex);
    read_shop_look();
    if (!g_shop_look_ok)
        return 0;
    for (uint32_t item : kColours) {
        const std::vector<uint32_t> kits = kits_of_item(item);
        if (kits.empty())
            continue;
        bool worn = false;
        for (uint32_t kit : kits)
            worn = worn || std::find(g_shop_look_kits.begin(), g_shop_look_kits.end(), kit) != g_shop_look_kits.end();
        if (!worn)
            return item;
    }
    return 0;
}

uint32_t known_inventory() { return g_inventory.load(std::memory_order_relaxed); }

void kept_styles_remove_all(uint32_t tile)
{
    // A purchase is seen at more than one place within a moment: once is enough.
    static std::atomic<uint64_t> last{0};
    if (shop_hint_takes_accept())
        return; // the press closes the message about the last removal
    const uint64_t now = GetTickCount64();
    if (now - last.exchange(now) < 3000)
        return;
    g_remove_asked = tile;
}

void on_preview_without_kept(uint32_t coll, uint32_t tile)
{
    const ResetAction* action = reset_action_of_item(tile);
    if (g_dressing.load(std::memory_order_relaxed) || !coll || !action || !outfit_calls_ready())
        return;
    std::vector<uint32_t> kits;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        const auto it = g_kept.find(g_player_model.load(std::memory_order_relaxed));
        if (it != g_kept.end())
            kits = it->second;
    }
    // What else the tile takes off: the other character's styles and booked NPC styles the inventory holds. Asked
    // of the inventory once per tile and half minute, not at every highlight.
    static std::vector<uint32_t> held;
    static uint32_t held_tile = 0;
    static uint64_t held_at = 0;
    const uint32_t inventory = g_inventory.load(std::memory_order_relaxed);
    const uint64_t now = GetTickCount64();
    if (inventory && inventory_calls_ready() && (held_tile != tile || now - held_at > 30000)) {
        held.clear();
        held_tile = tile;
        held_at = now;
        const auto look = [&](uint32_t item) {
            if (!is_reset_item(item) && inventory_item_count(inventory, item))
                held.push_back(item);
        };
        for (uint32_t item : other_characters_styles_of_this_character(action->shop))
            if (action->shop == ResetShop::Barber || style_is_of(item, action->groups))
                look(item);
        if (action->groups & group_bit(StyleGroup::Hair))
            for (uint32_t kit : kVirtualHairKits)
                look(kit);
        for (const AppearanceItem& a : kVirtualStyleKits)
            if (action->groups & group_bit(a.group))
                look(a.hash);
        if (reset_item_takes_all(tile))
            for (const AppearanceItem& a : kAppearanceItems)
                if (action->groups & group_bit(a.group))
                    look(a.hash);
        if (g_options.developer)
            log("dev: remove tile: preview without %zu styles the inventory holds", held.size());
    }
    std::vector<uint32_t> beard_kits;
    if (tile == kBeardOffTile) {
        beard_kits = worn_game_kits_of_kind(StyleGroup::FacialHair);
        for (uint32_t kit : held)
            for (uint32_t real : kits_of_item(kit))
                beard_kits.push_back(real);
        std::lock_guard<SafeMutex> fg(g_filled_mutex);
        FilledCollection& filled = g_filled[coll];
        filled.beard_off = true;
        filled.worn_out = beard_kits;
    }
    g_dressing = true;
    for (uint32_t kit : beard_kits)
        remove_collection_item(coll, kit);
    for (uint32_t kit : kits)
        if (style_is_of(kit, action->groups))
            remove_collection_item(coll, kit);
    for (uint32_t kit : held) {
        remove_collection_item(coll, kit);
        for (uint32_t real : kits_of_item(kit))
            if (real != kit)
                remove_collection_item(coll, real);
    }
    // The shop then puts the collection on the player, which takes nothing off: off the ped here.
    const EntityHandle player{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    if (player.valid()) {
        for (uint32_t kit : kits)
            if (style_is_of(kit, action->groups))
                take_style_off_ped(player, kit);
        for (uint32_t kit : held)
            take_style_off_ped(player, kit);
    }
    g_dressing = false;
}

// The shop's own ped (a barber shows its menu on one): styles a remove tile took off stay off it too, whatever the
// mod is doing with the player. The shop's script puts the item back on that ped about two seconds after a tile's
// purchase, so for a while after a removal this looks every frame.
bool g_shop_ped_refresh = false;

void shop_ped_off_check()
{
    static uint64_t checked = 0;
    const uint64_t now = GetTickCount64();
    // Only in the minute after a remove tile was bought: then the shop's script puts the removed hair back on its
    // ped in the main menu. At any other time a style of the off list on that ped is one the player is looking at
    // in a list (it went bald there after a few seconds).
    const bool after_removal = now + 100000 < g_watch_removed_until; // the first 20 s of the two minutes watched
    if (!g_options.menu_look_fix || now + 60000 >= g_watch_removed_until || (!after_removal && now - checked < 300))
        return;
    checked = now;
    const EntityHandle other = shop_ped();
    const EntityHandle player{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    const uint32_t model = g_player_model.load(std::memory_order_relaxed);
    if (!other.valid() || other == player || !model)
        return;
    SlowPart t("off check, shop ped");
    static int logged = 0, skipped = 0;
    const bool was_dressing = g_dressing.exchange(true);
    for (uint32_t kit : off_styles_worn(other, model)) {
        if (previewed_since_removal(kit)) {
            if (skipped < 20 && ++skipped)
                log("style %08X taken off by a remove tile is on the shop's own ped: left on, the shop previews it", kit);
            continue;
        }
        take_style_off_ped(other, kit);
        g_shop_ped_refresh = true;
        if (logged < 60 && ++logged)
            log("style %08X taken off by a remove tile was on the shop's own ped again: taken off", kit);
    }
    g_dressing = was_dressing;
}

// Before 0.27.36 the mod added the player's kept styles to every outfit collection the game filled, the other
// character's stored outfit included (the character wheel draws its portrait from it, and it is saved). Once per
// game session and player model: the player's kept styles the other character does not keep leave that outfit.
void repair_other_characters_outfit(uint32_t model)
{
    constexpr uint32_t kCharacters[] = {0x072B3FF4u, 0xD058819Fu};
    static std::unordered_set<uint32_t> done;
    if (!model || done.count(model))
        return;
    uint32_t who = 0, own_outfit = 0;
    if (!stored_outfit_of_player(&who, &own_outfit) || (who != kCharacters[0] && who != kCharacters[1]))
        return; // not known yet: asked again at the next tick
    done.insert(model);
    const uint32_t other = who == kCharacters[0] ? kCharacters[1] : kCharacters[0];
    uint32_t outfit = 0;
    const uint32_t stored = stored_outfit_of(other, &outfit);
    std::vector<uint32_t> mine;
    std::unordered_set<uint32_t> theirs;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        for (const auto& [m, kits] : g_kept)
            for (uint32_t kit : kits)
                if (m == model)
                    mine.push_back(kit);
                else
                    theirs.insert(kit);
    }
    if (!stored) {
        log("the other character's stored outfit (character %08X, outfit %08X) is not known: not looked at", other, outfit);
        return;
    }
    std::string found;
    size_t n = 0;
    g_dressing = true;
    for (uint32_t kit : mine)
        if (!theirs.count(kit) && remove_collection_item(stored, kit)) {
            char hex[12];
            std::snprintf(hex, sizeof hex, " %08X", kit);
            found += hex;
            ++n;
        }
    g_dressing = false;
    log("the other character's stored outfit (character %08X, outfit %08X, collection %08X): %zu of the player's %zu "
        "kept styles were in it and were taken out%s", other, outfit, stored, n, mine.size(), found.c_str());
}

EntityHandle g_companion{};
uint32_t g_companion_model = 0;
uint64_t g_companion_due = 0;
std::vector<uint32_t> g_companion_worn; // 0.32.368: kits the other character's ped was last seen wearing
int g_companion_tries = 0; // right after a load the other character's inventory can still read empty: asked twice
// 0.32.290: kept-style kits that came back into the kit store after they had left (kept_style_kit_back)
SafeMutex g_kit_back_mutex;
std::vector<uint32_t> g_kit_back;

// ---- random mode on the controller (0.32.30) --------------------------------------------------------------------
// A thread reads the pad every 4 ms through VISE's proxy (raw state, before any mask) and hides the combo's buttons
// from the game with the proxy's suppress mask, so the game never sees them: while pad_hold (R3) is held, R3 and the
// D-pad; while random mode is on, pad_new and pad_loop (D-pad right / left). pad_hold + pad_toggle (D-pad up)
// switches random mode on or off (the loop stays as it is: off unless switched on with pad_loop).

using RawStateFn = DWORD(WINAPI*)(DWORD, void*);
using SetMaskFn = void(WINAPI*)(uint16_t);
using GetMaskFn = uint32_t(__cdecl*)(void);
struct PadState {
    DWORD packet;
    WORD buttons;
    BYTE rest[10];
};
RawStateFn g_raw_state = nullptr;
SetMaskFn g_set_mask = nullptr;
GetMaskFn g_get_mask = nullptr;
std::thread g_pad_thread;
std::atomic<bool> g_pad_stop{false};
std::atomic<uint32_t> g_pad_events{0}; // 1 toggle, 2 new look, 4 loop
std::atomic<uint32_t> g_camera_pad{0}; // 1 next tattoo camera (D-pad up), 2 previous (D-pad down)
std::atomic<bool> g_report_style{false}; // 0.32.210: a wrong style reported in a shop (R3 + down / Ctrl+Shift+C)
std::atomic<bool> g_camera_keys{false}; // an NPC tattoo tile has the focus in a studio (tattoo_camera.cpp)
uint16_t g_my_mask = 0;

void set_my_mask(uint16_t want)
{
    want &= 0xF7FF; // 0.32.274: never 0xFFFF (VISE then also zeroes the sticks = camera locked)
    if (!g_set_mask || want == g_my_mask)
        return;
    const uint16_t now = g_get_mask ? static_cast<uint16_t>(g_get_mask()) : g_my_mask;
    g_set_mask(static_cast<uint16_t>((now & ~g_my_mask) | want)); // another mod's bits stay
    g_my_mask = want;
}

std::atomic<bool> g_panel_hidden{false}; // R3 + down; shown again each time random mode goes on

// 0.32.118 (Nico: keyboard too, keys shown for the device in use): the panel menu on the keyboard while the game
// window has the focus. Arrows up / down move (held: repeat), left / right change, Enter selects, Backspace hides
// the panel; the combo from the Controls tab (default Ctrl + R) switches random mode.
bool game_has_focus()
{
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    return w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId();
}
void keyboard_keys(WORD pad_now)
{
    static bool was[10] = {};
    static uint64_t held_since = 0, last_repeat = 0;
    if (!game_has_focus() || gui_is_open()) { // 0.32.137: the mod's own menu window has the keys
        std::fill(std::begin(was), std::end(was), true); // no edge from keys held while away
        return;
    }
    const auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
    const bool ctrl_shift = down(VK_CONTROL) && down(VK_SHIFT);
    // 0.32.360: the random look's own combo (Controls tab): its modifiers, and none of the others, plus the key
    bool toggle_combo = false;
    {
        const int m = g_random.key_mod;
        const bool c = down(VK_CONTROL), sh = down(VK_SHIFT), al = down(VK_MENU);
        const bool mods = m == 0 ? c && sh && !al : m == 1 ? c && al && !sh : m == 2 ? sh && al && !c : m == 3 ? c && !sh && !al
                        : m == 4 ? al && !c && !sh : false;
        toggle_combo = mods && g_random.key_vk > 0 && down(g_random.key_vk);
    }
    // LarpCity sends the arrow keys as the D-pad too: an arrow that also shows on the pad counts once (as the pad).
    const bool now[10] = {down(VK_UP) && !(pad_now & 0x0001), down(VK_DOWN) && !(pad_now & 0x0002),
                         down(VK_LEFT) && !(pad_now & 0x0004), down(VK_RIGHT) && !(pad_now & 0x0008), down(VK_RETURN), down(VK_BACK),
                         toggle_combo, down(VK_ESCAPE), down('H') && !down(VK_CONTROL), down(VK_DELETE)};
    // 0.32.210 (Nico): report the style looked at in a shop as wrong (the converter fits it first and repairs it)
    {
        static bool rwas = true;
        const int rk = g_random.report_key;
        const bool r = rk >= 0 && rk < 3 && ctrl_shift && down(rk == 0 ? 'C' : rk == 1 ? 'X' : 'V');
        if (r && !rwas && !g_random_on.load(std::memory_order_relaxed) && shop_menu_open())
            g_report_style = true;
        rwas = r;
    }
    const bool on = g_random_on.load(std::memory_order_relaxed);
    const bool menu = on && g_random.panel && !g_panel_hidden.load(std::memory_order_relaxed);
    const uint64_t t = GetTickCount64();
    const auto edge = [&](int i) { return now[i] && !was[i]; };
    if (edge(6))
        g_pad_events.fetch_or(1);
    else if (on && (edge(5) || edge(7)))
        g_pad_events.fetch_or(1); // 0.32.131 (Nico): Backspace / Esc close the random look
    if (!on && hair_variant_keys() && (edge(0) || edge(1)))
        hair_variant_pad(edge(0) ? +1 : -1); // 0.32.149: arrow up / down on an NPC hairstyle tile with variants
    if (on) {
        if (edge(0) || edge(1)) {
            g_pad_events.fetch_or(edge(0) ? 8 : 16);
            held_since = last_repeat = t;
        } else if ((now[0] || now[1]) && menu && t - held_since >= 350 && t - last_repeat >= 90) {
            last_repeat = t;
            g_pad_events.fetch_or(now[0] ? 8 : 16);
        }
        if (edge(2))
            g_pad_events.fetch_or(4);
        if (edge(3))
            g_pad_events.fetch_or(2);
        if (edge(4) && menu)
            g_pad_events.fetch_or(1024);
        if (edge(8))
            g_pad_events.fetch_or(32);
        if (edge(9) && menu)
            g_pad_events.fetch_or(2048); // 0.32.161: Delete takes the category off
    }
    std::copy(std::begin(now), std::end(now), std::begin(was));
}

void pad_thread_main()
{
    WORD last = 0;
    uint64_t held_since = 0, last_repeat = 0;
    while (!g_pad_stop.load(std::memory_order_relaxed)) {
        Sleep(4);
        input_device_press_tick();
        const RandomLookOptions o = g_random;
        PadState st{};
        const WORD now = o.pad_hold && g_raw_state && g_raw_state(0, &st) == 0 ? st.buttons : 0;
        const WORD pressed = static_cast<WORD>(now & ~last);
        last = now;
        if (gui_is_open()) {
            // 0.32.137: the mod's own menu window reads the pad itself (mod_gui.cpp)
            set_my_mask(0);
            keyboard_keys(now);
            continue;
        }
        uint16_t want = 0;
        if (o.pad_hold && (now & o.pad_hold) == o.pad_hold) {
            want = static_cast<uint16_t>(o.pad_hold | 0x000F | o.pad_toggle | (g_random_on.load(std::memory_order_relaxed) ? (o.pad_style | o.pad_underwear) : 0));
            if (pressed & o.pad_toggle)
                g_pad_events.fetch_or(1);
            else if (o.pad_report && (pressed & o.pad_report) && !g_random_on.load(std::memory_order_relaxed) && shop_menu_open())
                g_report_style = true;
            else if (o.pad_hide && (pressed & o.pad_hide) && g_random_on.load(std::memory_order_relaxed))
                g_pad_events.fetch_or(32);
            // 0.32.253 (Nico): R3 + left / right combos removed (previous / keep are panel buttons)
            else if (o.pad_style && (pressed & o.pad_style) && g_random_on.load(std::memory_order_relaxed))
                g_pad_events.fetch_or(256);
            else if (o.pad_underwear && (pressed & o.pad_underwear) && g_random_on.load(std::memory_order_relaxed))
                g_pad_events.fetch_or(512);
        } else if (!g_random_on.load(std::memory_order_relaxed) &&
                   (g_camera_keys.load(std::memory_order_relaxed) || g_tie_hair_keys.load(std::memory_order_relaxed))) {
            // 0.32.154: L3 = tied-back hair on / off in the studio (tattoo_camera.cpp shows the panel); R3 is the
            // random look's hold button, so it cannot be used alone here.
            if (g_tie_hair_keys.load(std::memory_order_relaxed)) {
                want |= 0x0040;
                if (pressed & 0x0040)
                    g_camera_pad.fetch_or(8);
            }
            // 0.32.120 (Nico 2026-12-12 14:50): on an NPC tattoo tile in the studio D-pad up / down step the camera
            // (tattoo_camera.cpp); the game does not get them there.
            if (g_camera_keys.load(std::memory_order_relaxed)) {
                want |= 0x0003;
                if (pressed & 0x0001)
                    g_camera_pad.fetch_or(1);
                else if (pressed & 0x0002)
                    g_camera_pad.fetch_or(2);
            }

        } else if (!g_random_on.load(std::memory_order_relaxed) && hair_variant_keys()) {
            // 0.32.149 (Nico 16:57): on an NPC hairstyle tile with variants D-pad up / down step through them.
            want = 0x0003;
            if (pressed & 0x0001)
                hair_variant_pad(+1);
            else if (pressed & 0x0002)
                hair_variant_pad(-1);
        } else if (g_random_on.load(std::memory_order_relaxed)) {
            // 0.32.102: X switches the panel menu's row while the panel is shown (the game does not get it then).
            const bool menu = g_random.panel && !g_panel_hidden.load(std::memory_order_relaxed);
            want = static_cast<uint16_t>(o.pad_new | o.pad_loop | o.pad_next | o.pad_prev | (menu ? o.pad_include | 0x2000 | 0x4000 : 0));
            // 0.32.259 (Nico: closing the panel with circle next to a barber chair sat down too): while the panel
            // shows, the game gets no pad button at all
            // 0.32.274: NOT 0xFFFF - VISE's xinput proxy zeroes the whole pad (sticks too) for exactly 0xFFFF,
            // that locked the camera. 0xF7FF = every button (0x0800 is unused), sticks and triggers pass.
            if (menu)
                want = 0xF7FF;
            if (menu && (pressed & 0x4000))
                g_pad_events.fetch_or(2048); // 0.32.161 (Nico): X / square takes the category off
            else if (menu && (pressed & 0x2000))
                g_pad_events.fetch_or(1); // 0.32.131 (Nico): B / circle closes the random look while the panel shows
            else if (menu && o.pad_include && (pressed & o.pad_include))
                g_pad_events.fetch_or(1024);
            else if ((now & (o.pad_next | o.pad_prev)) && !(pressed & (o.pad_next | o.pad_prev)) && menu) {
                // 0.32.110: up / down held scroll through the menu (after 350 ms, every 90 ms)
                const uint64_t t = GetTickCount64();
                if (t - held_since >= 350 && t - last_repeat >= 90) {
                    last_repeat = t;
                    g_pad_events.fetch_or((now & o.pad_next) ? 8 : 16);
                }
            } else if (pressed & o.pad_new)
                g_pad_events.fetch_or(2);
            else if (pressed & o.pad_loop)
                g_pad_events.fetch_or(4);
            else if (pressed & o.pad_next) {
                g_pad_events.fetch_or(8);
                held_since = last_repeat = GetTickCount64();
            } else if (pressed & o.pad_prev) {
                g_pad_events.fetch_or(16);
                held_since = last_repeat = GetTickCount64();
            }
        }
        // 0.32.259: a button hidden from the game stays hidden until it is let go (the closing press itself)
        static uint16_t still_held = 0;
        still_held = static_cast<uint16_t>((still_held | want) & now);
        set_my_mask(static_cast<uint16_t>(want | still_held));
        keyboard_keys(now);
    }
    set_my_mask(0);
}

void pad_thread_start()
{
    if (g_pad_thread.joinable())
        return;
    if (HMODULE proxy = GetModuleHandleW(L"xinput1_4.dll")) {
        g_raw_state = reinterpret_cast<RawStateFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_get_raw_state")));
        g_set_mask = reinterpret_cast<SetMaskFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_set_suppress_mask")));
        g_get_mask = reinterpret_cast<GetMaskFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_get_suppress_mask")));
        if (!g_raw_state)
            g_raw_state = reinterpret_cast<RawStateFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "XInputGetState")));
    }
    log("random look controller: raw pad %s, button mask %s", g_raw_state ? "yes" : "NO", g_set_mask ? "yes" : "no (the game sees the buttons)");
    g_pad_stop = false; // 0.32.209: runs without a pad too (it reads the keys for the purchase guard)
    g_pad_thread = std::thread(pad_thread_main);
}

void random_message(const vise::Host& host, const std::string& line)
{
    if (g_random.pad_messages)
        show_message(host, g_options.mod_name, line, 3.0f, nullptr);
}

void set_random_loop(bool on, bool from_pad);

bool g_in_loading = true; // the last 0.5 s check saw a loading screen (script thread)

std::string pad_name(uint16_t b)
{
    // Arrows for the D-pad (Segoe UI has them), names for the rest.
    // 0.32.125: PlayStation names on a PlayStation pad, Xbox names otherwise.
    static const std::pair<uint16_t, const char*> xbox[] = {
        {0x0001, "\xE2\x86\x91"}, {0x0002, "\xE2\x86\x93"}, {0x0004, "\xE2\x86\x90"}, {0x0008, "\xE2\x86\x92"},
        {0x0010, "Menu"}, {0x0020, "View"}, {0x0040, "L3"}, {0x0080, "R3"}, {0x0100, "LB"}, {0x0200, "RB"},
        {0x1000, "A"}, {0x2000, "B"}, {0x4000, "X"}, {0x8000, "Y"}};
    static const std::pair<uint16_t, const char*> ps[] = {
        {0x0001, "\xE2\x86\x91"}, {0x0002, "\xE2\x86\x93"}, {0x0004, "\xE2\x86\x90"}, {0x0008, "\xE2\x86\x92"},
        {0x0010, "Options"}, {0x0020, "Share"}, {0x0040, "L3"}, {0x0080, "R3"}, {0x0100, "L1"}, {0x0200, "R1"},
        {0x1000, "\xE2\x9C\x95"}, {0x2000, "\xE2\x97\x8B"}, {0x4000, "\xE2\x96\xA1"}, {0x8000, "\xE2\x96\xB3"}};
    std::string out;
    for (const auto& [bit, n] : (playstation_pad() ? ps : xbox))
        if (b & bit)
            out += (out.empty() ? "" : " + ") + std::string(n);
    return out.empty() ? "-" : out;
}

std::atomic<int> g_include_change{-1};

const char* random_what_title(RandomWhat w)
{
    switch (w) {
    case RandomWhat::All: return "Everything";
    case RandomWhat::Hair: return "Hair";
    case RandomWhat::HairColour: return "Hair color";
    case RandomWhat::BeardColour: return "Beard color";
    case RandomWhat::Tattoos: return "Tattoos";
    case RandomWhat::Piercings: return "Piercings";
    case RandomWhat::Makeup: return "Makeup";
    case RandomWhat::Beard: return "Beard";
    case RandomWhat::Grillz: return "Grillz";
    default: return "?";
    }
}

// The panel while random mode is on: what is randomized, the loop, the buttons (markup: overlay_toast.cpp).
std::string underwear_set_name(); // 0.32.113, below
int underwear_set_count();
extern std::atomic<int> g_uw_set;
extern std::atomic<int> g_uw_choice;
// 0.32.102 (Nico): an own menu in the panel. D-pad up / down moves, X switches the row; ticks show the state.
enum class MenuRow : uint8_t { Randomize, Save, Previous, Kind, Style, Loop, Underwear, UnderwearSave, Label, Tag, Group, Camera, Better, OnlyEs, HairLength, Dreads,
                              TattooDensity, FaceTattoos, PiercingAmount, MakeupChance, GrillChance, Theme, Section, HairColour }; // 0.32.259, 266
// 0.32.141 (Nico): camera positions for screenshots; Free (the game's own camera) is the default.
constexpr const char* kCamPresets[] = {"Free", "Auto (face for face styles)", "Face", "Upper body", "Full body", "Back", "Left side", "Right side"};
// 0.32.134 (Nico): groups of tags as one row (all on / off with A), opened with right, closed with left.
struct TagGroup {
    const char* title;
    int first, last;
};
constexpr TagGroup kTagGroups[] = {{"Hair", 0, 1}, {"Beard", 2, 3}, {"Tattoos", 5, 15}};
std::atomic<unsigned> g_group_open{0};
std::atomic<bool> g_style_open{false};
std::atomic<unsigned> g_section_open{0}; // 0.32.266: bit 0 Categories, bit 1 More // 0.32.266: the style's settings shown under it
int tag_group_of(int tag)
{
    for (int g = 0; g < static_cast<int>(std::size(kTagGroups)); ++g)
        if (tag >= kTagGroups[g].first && tag <= kTagGroups[g].last)
            return g;
    return -1;
}
// 0.32.161 (Nico): X / square (Delete on the keyboard) on a category row takes that category off. Hair is never
// taken off (no bald look). zone: one tattoo zone only.
int group_on_count(int g)
{
    int n = 0;
    for (int t = kTagGroups[g].first; t <= kTagGroups[g].last; ++t)
        n += tag_on(t) ? 1 : 0;
    return n;
}
struct MenuItem {
    MenuRow type;
    int tag;
};
std::atomic<int> g_menu_cursor{0};
bool category_clear_of(const MenuItem& it, uint32_t& groups, uint32_t& zone)
{
    groups = 0;
    zone = 0;
    if (it.type == MenuRow::Group) {
        if (it.tag == 1)
            groups = group_bit(StyleGroup::FacialHair);
        else if (it.tag == 2)
            groups = group_bit(StyleGroup::Tattoos);
    } else if (it.type == MenuRow::Tag) {
        const int t = it.tag;
        if (t == kTagBeard || t == kTagBeardColour)
            groups = group_bit(StyleGroup::FacialHair);
        else if (t == 4)
            groups = group_bit(StyleGroup::Makeup);
        else if (t >= kTagZoneFirst && t <= kTagZoneLast) {
            groups = group_bit(StyleGroup::Tattoos);
            zone = kRandomTags[t].zone;
        } else if (t == 16)
            groups = group_bit(StyleGroup::Piercings);
        else if (t == 17)
            groups = group_bit(StyleGroup::Grills);
    }
    return groups != 0;
}
// 0.32.267 (Nico): with "Randomizes" on one kind only its categories have an effect; the others are greyed out and
// skipped by the cursor (their ticks stay for "Everything").
bool tag_effective(int t)
{
    switch (static_cast<RandomWhat>(g_random_what.load())) {
    case RandomWhat::All: return true;
    case RandomWhat::Hair: return t == 0;
    case RandomWhat::HairColour: return t == 1;
    case RandomWhat::Beard: return t == kTagBeard || t == kTagBeardColour;
    case RandomWhat::BeardColour: return t == kTagBeardColour;
    case RandomWhat::Makeup: return t == 4;
    case RandomWhat::Tattoos: return t >= kTagZoneFirst && t <= kTagZoneLast;
    case RandomWhat::Piercings: return t == 16;
    case RandomWhat::Grillz: return t == 17;
    default: return true;
    }
}
bool row_disabled(const MenuItem& it)
{
    if (it.type == MenuRow::Tag)
        return !tag_effective(it.tag);
    if (it.type == MenuRow::Group) {
        for (int t = kTagGroups[it.tag].first; t <= kTagGroups[it.tag].last; ++t)
            if (tag_effective(t))
                return false;
        return true;
    }
    return it.type == MenuRow::Label;
}
std::vector<MenuItem> menu_rows(bool lucia)
{
    // 0.32.110 (Nico): buttons on top (A), options below change with left / right.
    // 0.32.266 (Nico: rethink the whole menu): what is used all the time on top, always shown; then sections with a
    // small heading that open / close (A, right / left): Style (the style row is its head), Categories, More.
    // 0.32.267 (Nico picked version 1): Only ES on top, no Theme row (the style carries its theme), one section open
    // at a time, categories follow "Randomizes".
    std::vector<MenuItem> rows = {{MenuRow::Randomize, -1}, {MenuRow::Loop, -1},      {MenuRow::Previous, -1}, {MenuRow::Save, -1},
                                  {MenuRow::Kind, -1},      {MenuRow::Underwear, -1}, {MenuRow::Camera, -1}, {MenuRow::OnlyEs, -1},
                                  {MenuRow::Label, 1},      {MenuRow::Style, -1}};
    if (g_style_open.load())
        for (MenuRow r : {MenuRow::TattooDensity, MenuRow::FaceTattoos, MenuRow::PiercingAmount, MenuRow::MakeupChance,
                          MenuRow::GrillChance, MenuRow::HairLength, MenuRow::Dreads, MenuRow::HairColour})
            rows.push_back({r, -1});
    rows.push_back({MenuRow::Label, 0});
    rows.push_back({MenuRow::Section, 0});
    const bool cats_open = g_section_open.load() & 1u;
    for (int i = 0; i < kRandomTagCount && cats_open; ++i) {
        if (lucia && !g_options.lucia_beards && (i == kTagBeard || i == kTagBeardColour))
            continue;
        const int g = tag_group_of(i);
        if (g < 0) {
            rows.push_back({MenuRow::Tag, i});
            continue;
        }
        if (i == kTagGroups[g].first)
            rows.push_back({MenuRow::Group, g});
        if ((g_group_open.load() >> g) & 1u)
            rows.push_back({MenuRow::Tag, i});
    }
    rows.push_back({MenuRow::Label, 2});
    rows.push_back({MenuRow::Section, 1});
    if (g_section_open.load() & 2u)
        for (MenuRow r : {MenuRow::Better, MenuRow::UnderwearSave})
            rows.push_back({r, -1});
    return rows;
}
int menu_cursor_clamped(const std::vector<MenuItem>& rows)
{
    int c = std::clamp(g_menu_cursor.load(), 0, static_cast<int>(rows.size()) - 1);
    // 0.32.267: never on a line or a greyed-out category (up to the next usable row above, else below)
    for (int d = 0; d < static_cast<int>(rows.size()) && row_disabled(rows[c]); ++d)
        c = c > 0 ? c - 1 : c + 1;
    return c;
}

// 0.32.134: a line under the menu explaining the focused row (Nico: what does the chosen style do?)
// 0.32.274 (Nico: "the key in front of the name"): the key that opens / closes a group, as a small key cap
// (overlay side_build draws "\x01key\x02"), only on the row under the cursor.
std::string open_key_cap(bool focused)
{
    if (!focused)
        return "";
    return std::string("\x01") + (last_input_device() == InputDevice::Keyboard ? std::string("Enter") : pad_name(0x1000)) + "\x02";
}

std::string menu_caption(const MenuItem& it)
{
    static const char* const kStyleText[] = {
        "Hair and hair color only, sometimes light makeup",
        "A few tattoos (up to 2) and maybe one piercing, makeup half the time",
        "Up to 4 tattoos and 2 piercings, makeup as set in the ini",
        "Always makeup, 1 to 3 piercings, hardly any tattoos",
        "2 to 7 tattoos, 1 to 3 piercings, mostly makeup",
        "Lots of tattoos (6 to 12), almost no piercings",
        "Many piercings (3 to 6), some tattoos, always makeup",
        "Everything at once: 5 to 12 tattoos, 2 to 6 piercings, makeup",
        "Over the top: 14 to 26 tattoos, head and face covered, grillz, gang hair and colors",
        "Mullet, bouffant, flattop or hightop, bold makeup, hoops, hardly any tattoos",
        "Cornrows, braids, dreads or afro, grillz, studs, a few tattoos",
        "Pompadour, quiff or finger waves, pin-up makeup, some arm tattoos",
        "Buns and pigtails, raver colors and makeup, several piercings",
        "Mullet or long hair, 4 to 10 tattoos, a hoop now and then",
        "A tattoo on every place there is, head and face included",
    };
    static_assert(std::size(kStyleText) == static_cast<size_t>(RandomStyle::Count));
    switch (it.type) {
    // 0.32.143 (Nico): buttons and categories need no caption, only the option rows
    case MenuRow::Kind: return "What a new look changes";
    case MenuRow::Style: // 0.32.274 (Nico): the open key is a small cap in the row now, the caption only describes
        if (g_style_random.load())
            return "Every new look takes another style (now: " + std::string(random_style_title(g_random_style.load())) + ")";
        return kStyleText[std::clamp(g_random_style.load(), 0, static_cast<int>(std::size(kStyleText)) - 1)];
    case MenuRow::Loop: return "Set the time between looks, then start it with Randomize";
    case MenuRow::Tag:
    case MenuRow::Group: {
        uint32_t gr = 0, zn = 0;
        if (!category_clear_of(it, gr, zn))
            return "";
        return std::string(last_input_device() == InputDevice::Keyboard ? "Delete" : pad_name(0x4000)) + ": take these off now";
    }
    case MenuRow::TattooDensity: return "How many tattoos a new look gets";
    case MenuRow::FaceTattoos: return "Tattoos on head and face, put on before the others";
    case MenuRow::PiercingAmount: return "How many piercings a new look gets";
    case MenuRow::MakeupChance: return "How often a new look gets makeup";
    case MenuRow::GrillChance: return "How often grillz come with Everything";
    case MenuRow::Theme: return "Styles of this theme are picked first (hair, makeup, tattoos ...)";
    case MenuRow::HairLength: return "Which hair lengths new looks pick";
    case MenuRow::Dreads: return "Dreadlocks allowed, left out, or only them";
    case MenuRow::HairColour: return "Which hair colors new looks pick (the game's own color groups)";
    case MenuRow::OnlyEs: return "On: only the new styles ExtendedShops brings, none of the game's own";
    case MenuRow::Better: return "On: a style that was just worn sits out the next 10 to 20 looks";
    case MenuRow::Camera: return "Free is the game's camera; the others hold a fixed view for screenshots";
    case MenuRow::Underwear: return "Off, a studio set or one of your own sets";
    default: return "";
    }
}

void random_panel_tick()
{
    {
        // 0.32.141 (Nico): panel hidden in the random look = the logo small in the bottom right (screenshots)
        static int mark = -1;
        const int m = g_random_on.load() && g_panel_hidden.load() && !shop_menu_open() ? 1 : 0;
        if (m != mark) {
            overlay_logo_mark(m != 0);
            mark = m;
        }
    }
    static int last = -1;
    input_device_tick();
    const bool keyboard = last_input_device() == InputDevice::Keyboard;
    const bool lucia = g_player_model.load() == kLuciaModel;
    const bool on = g_random_on.load() && g_random.panel && !g_panel_hidden.load();
    const int state = on ? (1 | (g_random_what.load() << 1) | (g_random_loop.load() ? 64 : 0) | (lucia ? 128 : 0) |
                            (g_random_style.load() << 8) | (g_underwear_on ? 4096 : 0) | ((g_random_include_gen.load() << 13) ^ (g_menu_cursor.load() << 20)) | (keyboard ? (1 << 30) : 0) | (playstation_pad() ? (1 << 29) : 0)) : 0;
    // The loop's countdown: a new picture every quarter second while the loop runs.
    const int every_ms = std::max(1, g_random.loop_seconds) * 1000;
    const int left_q = on && g_random_loop.load() ? (g_loop_left_ms.load() + 249) / 250 : -1;
    static int last_q = -2;
    if (state == last && left_q == last_q)
        return;
    static uint64_t tried = 0;
    if (!on) {
        // 0.32.105: last_q = left_q (-1), not -2: with -2 the check above never matched while off and the side
        // panel was hidden on every tick (the tattoo camera panel flashed only, Nico 2026-12-12 14:02).
        if (overlay_side_panel("", "")) {
            last = state;
            last_q = left_q;
        }
        return;
    }
    if (GetTickCount64() - tried < (state == last ? 200 : 100))
        return;
    tried = GetTickCount64();
    const RandomLookOptions& o = g_random;
    const auto what = static_cast<RandomWhat>(g_random_what.load());
    // The menu rows, a window of them around the cursor.
    const std::vector<MenuItem> rows = menu_rows(lucia);
    const int cur = menu_cursor_clamped(rows);
    constexpr int kVisible = 22; // 0.32.151 (Nico): every category visible while closed
    const int total = static_cast<int>(rows.size());
    const int first = std::clamp(cur - kVisible / 2, 0, std::max(0, total - kVisible));
    std::string menu;
    if (first > 0)
        menu += "=\xE2\x96\xB2 more\n";
    for (int r = first; r < std::min(total, first + kVisible); ++r) {
        const MenuItem& it = rows[r];
        const std::string sel = r == cur ? "1" : "0";
        switch (it.type) {
        case MenuRow::Randomize:
            if (!g_loop_armed.load())
                menu += "[" + sel + "b|Randomize|\n";
            else if (g_random_loop.load())
                menu += "[" + sel + "c|\xE2\x96\xA0 Stop loop|running\n";
            else
                menu += "[" + sel + "o|\xE2\x96\xB6 Start loop|every " + std::to_string(std::max(1, g_random.loop_seconds)) + " s\n";
            break;
        case MenuRow::Save: menu += "[" + sel + "b|Save this look|\n"; break;
        case MenuRow::Previous: menu += "[" + sel + "b|Previous look|\n"; break;
        case MenuRow::Kind: menu += "[" + sel + "v|Randomizes|" + random_what_title(what) + "\n"; break;
        case MenuRow::Style:
            // 0.32.267 (Nico): the open / close arrow in front of the title
            menu += "[" + sel + "v|" + (g_style_open.load() ? "\xE2\x96\xBE " : "\xE2\x96\xB8 ") + open_key_cap(r == cur) + "Style|" +
                    (g_style_random.load() ? std::string("Random \xC2\xB7 ") + random_style_title(g_random_style.load())
                     : g_style_custom.load() ? std::string("Custom") : random_style_title(g_random_style.load())) + "\n";
            break;
        case MenuRow::TattooDensity:
            menu += "[" + sel + "v|   Tattoos|" + kTattooLevels[std::clamp(g_style_set.tattoos, 0, static_cast<int>(std::size(kTattooLevels)) - 1)].name + "\n";
            break;
        case MenuRow::FaceTattoos:
            menu += "[" + sel + "v|   Face tattoos|" + kFaceLevels[std::clamp(g_style_set.face, 0, static_cast<int>(std::size(kFaceLevels)) - 1)].name + "\n";
            break;
        case MenuRow::PiercingAmount:
            menu += "[" + sel + "v|   Piercings|" + kPiercingLevels[std::clamp(g_style_set.piercings, 0, static_cast<int>(std::size(kPiercingLevels)) - 1)].name + "\n";
            break;
        case MenuRow::MakeupChance:
            menu += "[" + sel + "v|   Makeup|" + (g_style_set.makeup < 0 ? std::to_string(g_random.makeup_chance) : std::to_string(g_style_set.makeup)) + " %\n";
            break;
        case MenuRow::GrillChance: menu += "[" + sel + "v|   Grillz|" + std::to_string(g_style_set.grill) + " %\n"; break;
        case MenuRow::Theme:
            menu += "[" + sel + "v|   Theme|" + kThemeChoices[std::clamp(g_style_set.theme, 0, static_cast<int>(std::size(kThemeChoices)) - 1)].name + "\n";
            break;
        case MenuRow::Loop:
            menu += "[" + sel + "v|Loop|" + (g_loop_armed.load() ? "every " + std::to_string(std::max(1, g_random.loop_seconds)) + " s"
                                                                  : std::string("Off")) + "\n";
            break;
        case MenuRow::HairLength: {
            static const char* const kLen[] = {"Any", "Short", "Medium", "Long"};
            menu += "[" + sel + "v|Hair length|" + kLen[std::clamp(g_random.hair_length, 0, 3)] + "\n";
            break;
        }
        case MenuRow::HairColour:
            menu += "[" + sel + "v|Hair color|" + kHairColourNames[std::clamp(g_random.hair_colour, 0, kHairColourCount - 1)] + "\n";
            break;
        case MenuRow::Dreads: {
            static const char* const kDr[] = {"Allowed", "None", "Only dreads"};
            menu += "[" + sel + "v|Dreads|" + kDr[std::clamp(g_random.dreads, 0, 2)] + "\n";
            break;
        }
        case MenuRow::OnlyEs: menu += "[" + sel + "v|Only ES styles|" + (g_random.only_es ? "On" : "Off") + "\n"; break;
        case MenuRow::Better: menu += "[" + sel + "v|Better randomness|" + (g_random.better_random ? "On" : "Off") + "\n"; break;
        case MenuRow::Camera: menu += "[" + sel + "v|Camera|" + kCamPresets[std::clamp(g_cam_preset.load(), 0, 7)] + "\n"; break;
        case MenuRow::Underwear:
            menu += "[" + sel + "v|Underwear|" + (g_uw_choice.load() < 0 ? std::string("Off") : underwear_set_name()) + "\n";
            break;
        case MenuRow::UnderwearSave: menu += "[" + sel + "b|Save worn bikini as my set|\n"; break;
        case MenuRow::Label: menu += "-\n"; break; // 0.32.266: a line before each section
        case MenuRow::Section: {
            const bool open = (g_section_open.load() >> it.tag) & 1u;
            std::string count;
            if (it.tag == 0) { // 0.32.267: how many categories count now ("1 of 12" with one kind)
                int on_n = 0, all_n = 0;
                for (int t = 0; t < kRandomTagCount; ++t) {
                    if (lucia && !g_options.lucia_beards && (t == kTagBeard || t == kTagBeardColour))
                        continue;
                    ++all_n;
                    on_n += tag_effective(t) && tag_on(t) ? 1 : 0;
                }
                count = std::to_string(on_n) + " of " + std::to_string(all_n) + "  ";
            }
            menu += "[" + sel + "v|" + (open ? "\xE2\x96\xBE " : "\xE2\x96\xB8 ") + open_key_cap(r == cur) + (it.tag == 0 ? "Categories" : "More") + "|\x03" + count + "\n"; // 0.32.291: \x03 = no left / right arrows
            break;
        }
        case MenuRow::Tag:
            if (row_disabled(it)) { // 0.32.267: greyed out, no effect with this "Randomizes"
                menu += std::string("=") + (tag_group_of(it.tag) >= 0 ? "      " : "") + random_tag_title(it.tag) + " \xC2\xB7 no effect\n";
                break;
            }
            menu += "[" + sel + (tag_on(it.tag) ? "c" : "o") + "|" + (tag_group_of(it.tag) >= 0 ? "      " : "") +
                    random_tag_title(it.tag) + "|\n";
            break;
        case MenuRow::Group: {
            const TagGroup& g = kTagGroups[it.tag];
            if (row_disabled(it)) {
                menu += std::string("=") + g.title + " \xC2\xB7 no effect\n";
                break;
            }
            const int n = g.last - g.first + 1, on_n = group_on_count(it.tag);
            const bool open = (g_group_open.load() >> it.tag) & 1u;
            // 0.32.151 (Nico): groups stand out: how many are on, the arrow. 0.32.238: no capitals; the panel draws a
            // group row (right mark, no indent) semibold instead
            const std::string title = g.title;
            // 0.32.363 (Nico): the key that opens / closes the group, like on Style and the sections
            menu += "[" + sel + (on_n ? "c" : "o") + "|" + (open ? "\xE2\x96\xBE " : "\xE2\x96\xB8 ") + open_key_cap(r == cur) + title + "|" +
                    std::to_string(on_n) + "/" + std::to_string(n) + "\n";
            break;
        }
        }
        if (r == cur) {
            // 0.32.140 (Nico): the caption right under its row, wrapped so the panel keeps its width
            // 0.32.280 (Nico): as a speech bubble right of the panel, at the row's height ("?text" line)
            const std::string cap = menu_caption(it);
            if (!cap.empty())
                menu += "?" + cap + "\n";
        }
    }
    if (first + kVisible < total)
        menu += "=\xE2\x96\xBC more\n";

    const std::string text =
        (g_random_loop.load() ? "~+Loop on \xC2\xB7 next look in " + std::to_string((g_loop_left_ms.load() + 999) / 1000) + " s\n%" +
                                    std::to_string(1000 - std::min(1000, g_loop_left_ms.load() * 1000 / every_ms))
                              : std::string("~-Loop off")) +
        "\n~+Randomizes: " + random_what_title(what) +
        (g_underwear_on ? std::string("\n~+Underwear only") : std::string()) + "\n" + menu + "-\n" +
        // 0.32.143 (Nico): only the key that hides the panel, the rest explains itself
        (keyboard ? std::string(">H|Hide this panel")
                  : ">" + pad_name(o.pad_hold) + " + " + pad_name(o.pad_hide) + "|Hide this panel");
    if (overlay_side_panel("Random look", text)) {
        last = state;
        last_q = left_q;
    }
}

// ---- 0.32.58: a camera on the face while only make-up or piercings are randomized (Nico) ----
// Script camera (CAMERA natives, same calls as the game's scripts in shared.cs): put in front of the player's face
// each tick, rendered with a short blend. A hot reload leaves no camera behind: the next instance finds the marker
// (process environment) and switches script cameras off once.
constexpr wchar_t kFaceCamMark[] = L"EXTSHOPS_FACE_CAM";
int32_t g_face_cam = 0;

uint64_t native_of(const vise::Host& host, const char* name)
{
    uint64_t h = 0;
    return host.resolve_native_name(name, &h) == VISE_OK ? h : 0;
}

uint64_t g_face_cam_recheck = 0; // 0.32.205: script cameras switched off once more a second after the camera went

void face_cam_off(const vise::Host& host, bool blend)
{
    // 0.32.205 (Nico: leaving the random look with a changed camera left the view stuck there): no blend any more
    // (destroying the camera while the game still blended away from it left the view on it), the camera is made
    // inactive first, and the switch-off is sent again a second later.
    (void)blend;
    static const uint64_t render = native_of(host, "CAMERA::RENDER_SCRIPT_CAMS"),
                          destroy = native_of(host, "CAMERA::DESTROY_CAM"),
                          active = native_of(host, "CAMERA::SET_CAM_ACTIVE");
    int32_t cam = g_face_cam;
    if (!cam) {
        wchar_t buf[32]{};
        if (GetEnvironmentVariableW(kFaceCamMark, buf, 32))
            cam = _wtoi(buf);
    }
    if (cam && active) {
        vise::NativeCall c;
        c.push_i32(cam);
        c.push_bool(false);
        host.invoke_native(active, c);
    }
    if (render) {
        vise::NativeCall c;
        c.push_bool(false);
        c.push_bool(false);
        c.push_i32(0);
        c.push_bool(true);
        c.push_bool(false);
        c.push_i32(0);
        host.invoke_native(render, c);
    }
    if (cam && destroy) {
        vise::NativeCall c;
        c.push_i32(cam);
        c.push_bool(false);
        host.invoke_native(destroy, c);
    }
    g_face_cam = 0;
    g_face_cam_recheck = GetTickCount64() + 1000;
    SetEnvironmentVariableW(kFaceCamMark, nullptr);
}

void face_cam_tick(const vise::Host& host, EntityHandle ped, bool in_game)
{
    static bool checked = false;
    if (!checked) {
        checked = true;
        if (GetEnvironmentVariableW(kFaceCamMark, nullptr, 0)) {
            face_cam_off(host, false);
            log("random look: face camera of the instance before the reload switched off");
        }
    }
    const auto what = static_cast<RandomWhat>(g_random_what.load());
    const int preset = std::clamp(g_cam_preset.load(), 0, 7);
    static int last_preset = -1;
    if (preset != last_preset && g_face_cam) {
        face_cam_off(host, false); // a new position: a new camera (the fov is set when it is made)
    }
    last_preset = preset;
    const bool base = g_random_on.load() && in_game && ped.valid() && !shop_menu_open();
    const bool want = base && (preset >= 2 || (preset == 1 && g_random.face_camera && what != RandomWhat::All &&
                                                                 what != RandomWhat::Tattoos));
    if (!want) {
        if (g_face_cam) {
            face_cam_off(host, true);
            log("random look: face camera off");
        } else if (g_face_cam_recheck && GetTickCount64() >= g_face_cam_recheck) {
            g_face_cam_recheck = 0;
            if (!shop_menu_open()) {
                static const uint64_t render = native_of(host, "CAMERA::RENDER_SCRIPT_CAMS");
                vise::NativeCall c;
                c.push_bool(false);
                c.push_bool(false);
                c.push_i32(0);
                c.push_bool(true);
                c.push_bool(false);
                c.push_i32(0);
                if (render)
                    host.invoke_native(render, c);
                log("random look: script cameras switched off once more");
            }
        }
        return;
    }
    static const uint64_t create = native_of(host, "CAMERA::CREATE_CAMERA"),
                          active = native_of(host, "CAMERA::SET_CAM_ACTIVE"),
                          render = native_of(host, "CAMERA::RENDER_SCRIPT_CAMS"),
                          coord = native_of(host, "CAMERA::SET_CAM_COORD"),
                          point = native_of(host, "CAMERA::POINT_CAM_AT_COORD"),
                          fov = native_of(host, "CAMERA::SET_CAM_FOV"),
                          offset = native_of(host, "ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS");
    if (!create || !active || !render || !coord || !point || !offset)
        return;
    auto at = [&](float x, float y, float z, vise::Vec3& out) {
        vise::NativeCall c;
        c.push_handle({ped.lo, ped.hi});
        c.push_vec3({x, y, z});
        if (host.invoke_native(offset, c) != VISE_OK)
            return false;
        out = c.return_vec3();
        return true;
    };
    vise::Vec3 eye{}, face{};
    float cam_fov = static_cast<float>(std::clamp(g_random.face_fov, 15, 90));
    if (preset >= 3) {
        // 0.32.141: fixed views around the player (x side, y front, z up from the ped's middle)
        struct View { float ex, ey, ez, tz, fov; };
        static const View kViews[] = {{0.0f, 1.45f, 0.45f, 0.35f, 45.0f}, {0.0f, 3.1f, 0.2f, -0.05f, 50.0f},
                                      {0.0f, -1.9f, 0.45f, 0.3f, 50.0f},  {-1.9f, 0.25f, 0.45f, 0.3f, 50.0f},
                                      {1.9f, 0.25f, 0.45f, 0.3f, 50.0f}};
        const View& v = kViews[preset - 3];
        if (!at(v.ex, v.ey, v.ez, eye) || !at(0.0f, 0.0f, v.tz, face))
            return;
        cam_fov = v.fov;
    } else {
    // Hair (0.32.63, Nico): a little further and higher, so the whole hairdo is in the picture; a bit from the side.
    const bool hair = preset == 1 && (what == RandomWhat::Hair || what == RandomWhat::HairColour);
    const float dist = g_random.face_distance * (hair ? 1.35f : 1.0f), lift = hair ? 0.06f : 0.0f;
    if (!at(hair ? dist * 0.35f : 0.0f, dist, g_random.face_height + 0.03f + lift, eye) ||
        !at(0.0f, 0.0f, g_random.face_height + lift, face))
        return;
    }
    const bool fresh = !g_face_cam;
    if (fresh) {
        vise::NativeCall c;
        c.push_u32(0x019286A9u); // the scripts' default script camera
        c.push_bool(false);
        if (host.invoke_native(create, c) != VISE_OK || !(g_face_cam = c.return_i32())) {
            static bool told = false;
            if (!told)
                log("random look: the face camera could not be made");
            told = true;
            return;
        }
        SetEnvironmentVariableW(kFaceCamMark, std::to_wstring(g_face_cam).c_str());
    }
    {
        vise::NativeCall c;
        c.push_i32(g_face_cam);
        c.push_vec3(eye);
        c.push_bool(true);
        host.invoke_native(coord, c);
    }
    {
        vise::NativeCall c;
        c.push_i32(g_face_cam);
        c.push_vec3(face);
        host.invoke_native(point, c);
    }
    if (fresh) {
        if (fov) {
            vise::NativeCall c;
            c.push_i32(g_face_cam);
            c.push_f32(cam_fov);
            host.invoke_native(fov, c);
        }
        vise::NativeCall a;
        a.push_i32(g_face_cam);
        a.push_bool(true);
        host.invoke_native(active, a);
        vise::NativeCall r;
        r.push_bool(true);
        r.push_bool(true);
        r.push_i32(500);
        r.push_bool(true);
        r.push_bool(false);
        r.push_i32(0);
        host.invoke_native(render, r);
        log("random look: face camera on (camera %d, face at %.1f %.1f %.1f)", g_face_cam, face.x, face.y, face.z);
    }
}

// ---- 0.32.65: underwear only (Nico), so tattoos can be seen while randomizing ----
// On: the whole look is copied into an outfit collection (the kit probe's way, proven), then every worn kit of the
// clothing kit types comes off the ped. The game's own scripts strip an outfit the same way: they remove the
// elements of kit types 1, 3, 5, 6, 7, 8 and 9 (shared.cs, flag 2048). Off: the collection is loaded again. The
// collection id is kept in the process environment, so a hot reload can still put the clothes back.

// The look is put back from the full copy; the mod's own dressing waits until that load is through (0.32.65 dressed
// at once from the still bare ped, so the clothes did not come back).
uint64_t g_underwear_redress_at = 0;
bool underwear_busy() { return g_underwear_on || g_underwear_redress_at || g_underwear_want.load() >= 0; }
std::vector<uint32_t> g_underwear_removed; // the kits underwear only took off (script thread)
uint32_t g_underwear_release = 0; // a collection to let go together with the redress

// 0.32.82: the underwear look as the tattoo studio shows it (Nico: underwear like at the tattoo artist). The studio
// dresses its copy of the player in underwear: the probe compares that copy with the player and learns, per model,
// which clothing categories come off and which kits (the underwear) go on. Kept in UnderwearLook.txt.
struct UnderwearLook {
    std::vector<uint32_t> add;  // kits put on (underwear)
    std::vector<uint32_t> cats; // clothing categories taken off
    std::vector<std::vector<uint32_t>> sets; // 0.32.113: own sets (bikinis ...) the player wore and remembered
    std::vector<std::vector<uint32_t>> studio; // 0.32.131: every underwear a studio showed (other bikinis per studio)
};
constexpr size_t kUnderwearMaxCats = 8; // 0.32.131: a studio diff takes off ~4 categories; more = the copy was another body
std::atomic<int> g_uw_set{0}; // 0.. studio sets, then own sets
std::atomic<int> g_uw_choice{-1}; // 0.32.131: the panel's underwear value, -1 = off
std::atomic<uint64_t> g_uw_apply_at{0}; // when the panel's value is applied
int g_uw_applied = -1; // the set that is on (script thread)
std::map<uint32_t, UnderwearLook> g_uw_looks;
std::vector<uint32_t> g_underwear_added; // the underwear kits put on (script thread)
uint64_t g_underwear_check_at = 0;

std::wstring underwear_look_file()
{
    std::wstring f = backup_file();
    const size_t slash = f.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? std::wstring() : f.substr(0, slash + 1)) + L"UnderwearLook.txt";
}

void underwear_looks_save()
{
    if (std::FILE* f = open_new_version(underwear_look_file())) {
        std::fprintf(f, "# learned in the tattoo studio: model add <kits> / model cat <clothing categories>\n");
        for (const auto& [m, l] : g_uw_looks) {
            std::fprintf(f, "%08X add", m);
            for (uint32_t k : l.add)
                std::fprintf(f, " %08X", k);
            std::fprintf(f, "\n%08X cat", m);
            for (uint32_t c : l.cats)
                std::fprintf(f, " %08X", c);
            std::fprintf(f, "\n");
            for (const auto& set : l.studio) {
                std::fprintf(f, "%08X studio", m);
                for (uint32_t k : set)
                    std::fprintf(f, " %08X", k);
                std::fprintf(f, "\n");
            }
            for (const auto& set : l.sets) {
                std::fprintf(f, "%08X set", m);
                for (uint32_t k : set)
                    std::fprintf(f, " %08X", k);
                std::fprintf(f, "\n");
            }
        }
        put_new_version(f, underwear_look_file());
    }
}

void underwear_looks_load()
{
    // Lucia, from the studio of 2026-12-12 13:21:24 (Vodka): until a studio visit teaches it again.
    static const std::vector<uint32_t> kLuciaCats{0x7B420F92u, 0xD7C6BADDu, 0x3F50F104u, 0x1D4C528Au};
    // 0.32.151: pieces the shops' previews of Lucia showed in the bikini top / bottom categories (log of 2026-12-12)
    g_uw_looks[0x3F959856u] = {{0xB86D267Cu, 0xB2613700u}, kLuciaCats, {},
                               {{0xB86D267Cu, 0xB2613700u}, {0x5DDA37FCu, 0xB2613700u}, {0xE7097C92u, 0xB2613700u},
                                {0x41102F7Bu, 0xB2613700u}, {0xB86D267Cu, 0x85C10CD2u}, {0xB86D267Cu, 0x36F8C249u},
                                {0xB86D267Cu, 0x28D00594u}}};
    std::FILE* f = _wfopen(underwear_look_file().c_str(), L"r");
    if (!f)
        return;
    bool repaired = false;
    char line[1024];
    while (std::fgets(line, sizeof line, f)) {
        unsigned m = 0;
        char what[8]{};
        int used = 0;
        if (line[0] == '#' || std::sscanf(line, "%x %7s%n", &m, what, &used) < 2)
            continue;
        std::vector<uint32_t> v;
        for (char* t = std::strtok(line + used, " \r\n"); t; t = std::strtok(nullptr, " \r\n"))
            v.push_back(static_cast<uint32_t>(std::strtoul(t, nullptr, 16)));
        auto& l = g_uw_looks[m];
        const auto add_studio = [&l](const std::vector<uint32_t>& set) {
            if (!set.empty() && std::find(l.studio.begin(), l.studio.end(), set) == l.studio.end())
                l.studio.push_back(set);
        };
        if (!std::strcmp(what, "add")) {
            l.add = v;
            add_studio(v);
        } else if (!std::strcmp(what, "studio"))
            add_studio(v);
        else if (!std::strcmp(what, "cat")) {
            if (v.size() > kUnderwearMaxCats) {
                // 0.32.129 learned body parts as clothes (the body vanished): back to the known list
                repaired = true;
                if (m == 0x3F959856u)
                    l.cats = kLuciaCats;
                log("underwear: %zu learned clothing categories for model %08X are body parts too, not used", v.size(), m);
            } else
                l.cats = v;
        } else if (!std::strcmp(what, "set") && !v.empty())
            l.sets.push_back(v);
    }
    std::fclose(f);
    if (repaired)
        underwear_looks_save();
}

// 0.32.113: the kits of the chosen underwear set (0 = the studio's).
// 0.32.131: sets = the studios' underwear first, then own remembered ones.
std::vector<uint32_t> underwear_set_kits(const UnderwearLook& l, int set)
{
    const int s = static_cast<int>(l.studio.size());
    if (set >= 0 && set < s)
        return l.studio[set];
    if (set >= s && set - s < static_cast<int>(l.sets.size()))
        return l.sets[set - s];
    return l.add;
}
int underwear_set_count()
{
    const auto it = g_uw_looks.find(g_player_model.load());
    return it == g_uw_looks.end() ? 1 : std::max<int>(1, static_cast<int>(it->second.studio.size() + it->second.sets.size()));
}
std::string underwear_set_name()
{
    const auto it = g_uw_looks.find(g_player_model.load());
    const int s = it == g_uw_looks.end() ? 1 : static_cast<int>(it->second.studio.size());
    const int set = std::clamp(g_uw_set.load(), 0, underwear_set_count() - 1);
    if (set < s)
        return set == 0 ? std::string("Studio") : "Set " + std::to_string(set + 1);
    return "My set " + std::to_string(set - s + 1);
}

bool is_style_kit(uint32_t k)
{
    AppearanceItem d{};
    uint32_t item = 0;
    StyleGroup grp{};
    return describe_style(k, d) || style_of_kit(k, item, grp);
}

// The studio's copy against the player: kits only the copy wears are the underwear, the categories of kits only the
// player wears are clothes. Styles (a tattoo preview, hair) do not count.
void underwear_learn(const std::vector<uint32_t>& shop, const std::vector<uint32_t>& player, uint32_t model,
                     const std::vector<uint32_t>& shop_clothes)
{
    const auto in = [](const std::vector<uint32_t>& v, uint32_t k) { return std::find(v.begin(), v.end(), k) != v.end(); };
    std::vector<uint32_t> add, cats, style_cats;
    // 0.32.140: categories holding a style of the player (hair ...) are never underwear or clothes: the studio's
    // tied-back hair sits in the hair category (it was learned as underwear and the hair category as clothes)
    for (uint32_t k : player)
        if (is_style_kit(k))
            if (const uint32_t c = kit_category(k))
                style_cats.push_back(c);
    for (uint32_t k : shop)
        if (!in(player, k) && !is_style_kit(k) && !in(style_cats, kit_category(k)) && in(shop_clothes, k))
            add.push_back(k);
    for (uint32_t k : player)
        if (!in(shop, k) && !is_style_kit(k))
            if (const uint32_t c = kit_category(k); c && !in(cats, c) && !in(style_cats, c))
                cats.push_back(c);
    if (add.empty() && model && !cats.empty()) {
        // 0.32.253 (Nico: Jason's underwear only took off the shoes): Jason wears his underwear under his clothes all
        // the time, so the studio copy wears no kit he lacks and nothing was learned after the first outfit. When the
        // copy wears the known underwear, the player's other categories are his current clothes: learn them too.
        const auto known = g_uw_looks.find(model);
        if (known != g_uw_looks.end() && !known->second.add.empty() &&
            std::all_of(known->second.add.begin(), known->second.add.end(), [&](uint32_t k) { return in(shop, k); }))
            add = known->second.add;
    }
    if (add.empty() || cats.empty() || !model)
        return;
    if (cats.size() > kUnderwearMaxCats) {
        static uint64_t said = 0;
        if (GetTickCount64() - said > 30000) {
            said = GetTickCount64();
            log("underwear: shop copy differs in %zu categories (another body or outfit), not learned", cats.size());
        }
        return;
    }
    UnderwearLook& l = g_uw_looks[model];
    bool changed = l.add != add;
    l.add = add;
    const bool part_of_other = std::any_of(l.studio.begin(), l.studio.end(), [&](const std::vector<uint32_t>& st) {
        return st.size() > add.size() && std::all_of(add.begin(), add.end(), [&](uint32_t k) { return in(st, k); });
    });
    if (!part_of_other && std::find(l.studio.begin(), l.studio.end(), add) == l.studio.end()) {
        l.studio.push_back(add);
        changed = true;
    }
    for (uint32_t c : cats)
        if (!in(l.cats, c)) {
            l.cats.push_back(c);
            changed = true;
        }
    if (!changed)
        return;
    underwear_looks_save();
    std::string line;
    for (uint32_t k : add) {
        char w[12];
        std::snprintf(w, sizeof w, " %08X", k);
        line += w;
    }
    log("underwear: learned in the shop for model %08X: underwear kits%s, %zu clothing categories", model, line.c_str(),
        l.cats.size());
}

// 0.32.151 (Nico: find more bikinis yourself): in any shop, the player's copy trying on swimwear wears it in the
// studio underwear's categories (bikini top, bottom). Every such piece becomes a set; a lone top or bottom is paired
// with the studio's other piece. So browsing a clothing store's swimwear fills the underwear choice.
void underwear_harvest(const std::vector<uint32_t>& shop, const std::vector<uint32_t>& shop_clothes, uint32_t model)
{
    const auto it = g_uw_looks.find(model);
    if (it == g_uw_looks.end() || it->second.studio.empty())
        return;
    UnderwearLook& l = it->second;
    const std::vector<uint32_t>& base = l.studio[0];
    std::vector<uint32_t> base_cats;
    for (uint32_t k : base)
        base_cats.push_back(kit_category(k));
    std::vector<uint32_t> pieces(base.size(), 0);
    bool any = false;
    for (uint32_t k : shop) {
        if (std::find(shop_clothes.begin(), shop_clothes.end(), k) == shop_clothes.end() ||
            std::find(base.begin(), base.end(), k) != base.end())
            continue;
        const uint32_t c = kit_category(k);
        for (size_t i = 0; i < base_cats.size(); ++i)
            if (c && c == base_cats[i]) {
                pieces[i] = k;
                any = true;
            }
    }
    if (!any)
        return;
    std::vector<uint32_t> set;
    for (size_t i = 0; i < base.size(); ++i)
        set.push_back(pieces[i] ? pieces[i] : base[i]);
    if (std::find(l.studio.begin(), l.studio.end(), set) != l.studio.end())
        return;
    l.studio.push_back(set);
    underwear_looks_save();
    std::string line;
    for (uint32_t k : set) {
        char w[12];
        std::snprintf(w, sizeof w, " %08X", k);
        line += w;
    }
    log("underwear: new set from the shop's preview for model %08X:%s (%zu sets)", model, line.c_str(), l.studio.size());
    notify(Notice::Action, "underwear-set", "New underwear set found: \"Set " + std::to_string(l.studio.size()) + "\"");
}

std::wstring underwear_file()
{
    std::wstring f = backup_file();
    const size_t slash = f.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? std::wstring() : f.substr(0, slash + 1)) + L"UnderwearBackup.txt";
}

void underwear_restore(const vise::Host& host, EntityHandle ped, uint32_t coll, const char* why)
{
    // 0.32.69: the kits taken off go back on by the mod's dressing (as styles do); the saved collection is only for a
    // reload, where the list is gone.
    if (!g_underwear_removed.empty() || !g_underwear_added.empty()) {
        g_put_on_extra.insert(g_put_on_extra.end(), g_underwear_removed.begin(), g_underwear_removed.end());
        g_take_off.insert(g_take_off.end(), g_underwear_added.begin(), g_underwear_added.end());
        g_underwear_added.clear();
        log("underwear: clothes put back (%s): %zu kits", why, g_underwear_removed.size());
        g_underwear_removed.clear();
        if (const uint32_t model = g_player_model.load(); model && ped.valid())
            start_dressing(ped, model, true);
        if (coll)
            g_underwear_release = coll;
    } else if (coll) {
        const bool ok = load_outfit_collection(coll);
        log("underwear: clothes put back (%s), outfit collection %u %s", why, coll, ok ? "loaded" : "NOT loaded");
        g_underwear_release = coll;
    }
    g_underwear_redress_at = GetTickCount64() + 1200; // then checked against the file, missing kits again
    SetEnvironmentVariableW(kUnderwearMark, nullptr);
}

// 0.32.134: the studio also puts its tied-back hair on its copy (Head & Neck); such a kit sits in the category of the
// player's hairstyle and is no underwear ("Studio set 2" was that hair, Nico 15:50). Sets holding one are dropped.
void underwear_drop_style_sets(const vise::Host& host, EntityHandle ped)
{
    static uint64_t last = 0;
    if (GetTickCount64() - last < 5000)
        return;
    last = GetTickCount64();
    const auto it = g_uw_looks.find(g_player_model.load());
    if (it == g_uw_looks.end())
        return;
    std::vector<uint32_t> on, parts, style_cats;
    if (!ped_worn_kits(ped, on, parts))
        return;
    for (uint32_t k : on)
        if (is_style_kit(k))
            if (const uint32_t c = kit_category(k))
                style_cats.push_back(c);
    static const uint64_t kit_type = native_of(host, "MISC::_GET_KIT_TYPE");
    const auto bad = [&](uint32_t k) {
        if (npc_kit_has_model(k))
            return true; // 0.32.141: a previewed NPC style (grill ...), no underwear
        if (kit_type) {
            // 0.32.144: underwear is clothing (kit type > 0); the studio's previewed tattoos are type 0
            vise::NativeCall c;
            c.push_u32(k);
            if (host.invoke_native(kit_type, c) == VISE_OK && c.return_i32() == 0)
                return true;
        }
        const uint32_t c = kit_category(k);
        return c && std::find(style_cats.begin(), style_cats.end(), c) != style_cats.end();
    };
    UnderwearLook& l = it->second;
    bool changed = false;
    for (auto* list : {&l.studio, &l.sets})
        for (auto& set : *list) {
            const size_t before = set.size();
            set.erase(std::remove_if(set.begin(), set.end(), bad), set.end());
            changed = changed || set.size() != before;
        }
    const size_t add_before = l.add.size();
    l.add.erase(std::remove_if(l.add.begin(), l.add.end(), bad), l.add.end());
    changed = changed || l.add.size() != add_before;
    const size_t cats_before = l.cats.size();
    l.cats.erase(std::remove_if(l.cats.begin(), l.cats.end(),
                                [&](uint32_t c) { return std::find(style_cats.begin(), style_cats.end(), c) != style_cats.end(); }),
                 l.cats.end());
    changed = changed || l.cats.size() != cats_before;
    // a studio set that is only a part of another one (the bikini bottom alone) goes
    for (size_t i = 0; i < l.studio.size(); ++i)
        for (size_t j = 0; j < l.studio.size(); ++j)
            if (i != j && !l.studio[i].empty() && l.studio[i].size() < l.studio[j].size() &&
                std::all_of(l.studio[i].begin(), l.studio[i].end(), [&](uint32_t k) {
                    return std::find(l.studio[j].begin(), l.studio[j].end(), k) != l.studio[j].end();
                })) {
                l.studio[i].clear();
                changed = true;
            }
    // 0.32.242 (Nico: some sets change only the top or only the bottom, some hold normal clothes): a studio set is
    // one piece of every category of the studio's own underwear (Lucia: top 768BC00A, bottom A997270C); pieces of
    // other categories go, and the pieces found are paired anew so every set changes every piece.
    {
        std::vector<uint32_t> base_cats;
        bool known = !l.add.empty();
        for (uint32_t k : l.add) {
            const uint32_t c = kit_category(k);
            known = known && c != 0;
            if (c && std::find(base_cats.begin(), base_cats.end(), c) == base_cats.end())
                base_cats.push_back(c);
        }
        if (known) {
            std::vector<std::vector<uint32_t>> per_cat(base_cats.size());
            const auto take = [&](uint32_t k) {
                const uint32_t c = kit_category(k);
                for (size_t i = 0; i < base_cats.size(); ++i)
                    if (c == base_cats[i] && std::find(per_cat[i].begin(), per_cat[i].end(), k) == per_cat[i].end())
                        per_cat[i].push_back(k);
            };
            for (uint32_t k : l.add)
                take(k);
            for (const auto& set : l.studio)
                for (uint32_t k : set)
                    take(k);
            size_t n = 0;
            for (const auto& v : per_cat)
                n = std::max(n, v.size());
            std::vector<std::vector<uint32_t>> rebuilt;
            for (size_t i = 0; i < n; ++i) {
                std::vector<uint32_t> set;
                for (const auto& v : per_cat)
                    if (!v.empty())
                        set.push_back(v[i % v.size()]);
                if (std::find(rebuilt.begin(), rebuilt.end(), set) == rebuilt.end())
                    rebuilt.push_back(set);
            }
            if (!rebuilt.empty() && rebuilt != l.studio) {
                log("underwear: studio sets of model %08X rebuilt: %zu sets from %zu categories (were %zu)", it->first,
                    rebuilt.size(), base_cats.size(), l.studio.size());
                l.studio = rebuilt;
                changed = true;
            }
        }
    }
    if (!changed)
        return;
    // empty or now equal sets go
    std::vector<std::vector<uint32_t>> studio;
    for (auto& set : l.studio)
        if (!set.empty() && std::find(studio.begin(), studio.end(), set) == studio.end())
            studio.push_back(set);
    l.studio = studio;
    l.sets.erase(std::remove_if(l.sets.begin(), l.sets.end(), [](const std::vector<uint32_t>& v) { return v.empty(); }), l.sets.end());
    underwear_looks_save();
    log("underwear: hair kits / hair category taken out of the underwear look (studio's tied-back hair), %zu studio sets, %zu clothing categories",
        l.studio.size(), l.cats.size());
}

void underwear_tick(const vise::Host& host, EntityHandle ped, bool in_game)
{
    {
        // 0.32.75 research (Nico: underwear like in the tattoo studio): in a shop menu, what the shop's ped and the
        // player wear, with kit type and category, once per new set.
        static uint64_t next = 0;
        static size_t last_hash = 0;
        static const uint64_t kit_type_probe = native_of(host, "MISC::_GET_KIT_TYPE");
        if (shop_menu_open() && GetTickCount64() >= next && kit_type_probe) {
            next = GetTickCount64() + 1500;
            std::vector<uint32_t> seen[2];
            for (int who = 0; who < 2; ++who) {
                const EntityHandle p = who == 0 ? shop_ped() : ped;
                std::vector<uint32_t> on, parts;
                if (!p.valid() || !ped_worn_kits(p, on, parts))
                    continue;
                seen[who] = on;
                size_t h = static_cast<size_t>(who) * 7919u;
                for (uint32_t k : on)
                    h = h * 1000003u ^ k;
                if (h == last_hash)
                    continue;
                if (who == 0)
                    last_hash = h;
                std::string line;
                for (uint32_t k : on) {
                    vise::NativeCall c;
                    c.push_u32(k);
                    const int t = host.invoke_native(kit_type_probe, c) == VISE_OK ? c.return_i32() : -1;
                    char w[40];
                    std::snprintf(w, sizeof w, " %08X:t%d:c%08X", k, t, kit_category(k));
                    line += w;
                    if (line.size() > 120) {
                        log("shop look probe (%s): %s", who == 0 ? "shop ped" : "player", line.c_str());
                        line.clear();
                    }
                }
                if (!line.empty())
                    log("shop look probe (%s): %s", who == 0 ? "shop ped" : "player", line.c_str());
            }
            if (!seen[0].empty() && !seen[1].empty()) {
                // 0.32.141: only clothing kits (type > 0) of the shop's copy can be underwear; previewed NPC styles
                // (grillz, tattoos: type 0) were learned as bikini sets
                std::vector<uint32_t> shop_clothes;
                for (uint32_t k : seen[0]) {
                    vise::NativeCall c;
                    c.push_u32(k);
                    const int t = host.invoke_native(kit_type_probe, c) == VISE_OK ? c.return_i32() : -1;
                    if (t > 0 && !npc_kit_has_model(k))
                        shop_clothes.push_back(k);
                }
                underwear_learn(seen[0], seen[1], g_player_model.load(), shop_clothes);
                underwear_harvest(seen[0], shop_clothes, g_player_model.load());
            }
        }
    }
    {
        static bool loaded = false;
        if (!loaded) {
            loaded = true;
            underwear_looks_load();
        }
    }
    if (g_underwear_check_at && GetTickCount64() >= g_underwear_check_at && g_state != Dress::Loading && ped.valid()) {
        g_underwear_check_at = 0;
        std::vector<uint32_t> on, parts;
        size_t worn = 0, left = 0;
        if (ped_worn_kits(ped, on, parts)) {
            for (uint32_t k : g_underwear_added)
                worn += std::find(on.begin(), on.end(), k) != on.end() ? 1 : 0;
            for (uint32_t k : g_underwear_removed)
                left += std::find(on.begin(), on.end(), k) != on.end() ? 1 : 0;
        }
        log("underwear: on, checked: %zu of %zu underwear kits worn, %zu of %zu clothing kits still on", worn,
            g_underwear_added.size(), left, g_underwear_removed.size());
    }
    if (g_underwear_redress_at && GetTickCount64() >= g_underwear_redress_at && in_game && ped.valid()) {
        g_underwear_redress_at = 0;
        // Kits of the backup file the ped still lacks come on by the mod's dressing too.
        std::vector<uint32_t> missing;
        if (std::FILE* f = _wfopen(underwear_file().c_str(), L"r")) {
            unsigned model = 0;
            std::vector<uint32_t> kits;
            char word[32];
            std::vector<uint32_t> added;
            if (std::fscanf(f, "model %x", &model) == 1) {
                while (std::fscanf(f, "%31s", word) == 1) {
                    if (std::strlen(word) == 8)
                        kits.push_back(static_cast<uint32_t>(std::strtoul(word, nullptr, 16)));
                    else if (word[0] == '-' && std::strlen(word) == 9)
                        added.push_back(static_cast<uint32_t>(std::strtoul(word + 1, nullptr, 16)));
                }
            }
            std::fclose(f);
            std::vector<uint32_t> on, parts;
            if (model == g_player_model.load() && ped_worn_kits(ped, on, parts)) {
                for (uint32_t k : kits)
                    if (std::find(on.begin(), on.end(), k) == on.end() && std::find(parts.begin(), parts.end(), k) == parts.end())
                        missing.push_back(k);
                for (uint32_t k : added)
                    if (std::find(kits.begin(), kits.end(), k) == kits.end() &&
                        std::find(on.begin(), on.end(), k) != on.end())
                        g_take_off.push_back(k);
            }
            DeleteFileW(underwear_file().c_str());
        }
        if (g_underwear_release)
            release_outfit_collection(g_underwear_release);
        g_underwear_release = 0;
        g_no_store = g_random_on.load();
        if (const uint32_t model = g_player_model.load()) {
            g_put_on_extra.insert(g_put_on_extra.end(), missing.begin(), missing.end());
            start_dressing(ped, model, true);
        }
        std::string line;
        for (uint32_t k : missing) {
            char w[12];
            std::snprintf(w, sizeof w, " %08X", k);
            line += w;
        }
        log("underwear: look checked after putting back, %zu kits still missing put on again:%s", missing.size(),
            line.substr(0, 150).c_str());
    }
    static bool checked = false;
    if (!checked && in_game && ped.valid()) {
        checked = true;
        wchar_t buf[32]{};
        if (GetEnvironmentVariableW(kUnderwearMark, buf, 32)) {
            underwear_restore(host, ped, static_cast<uint32_t>(_wtoi(buf)), "the instance before the reload had them off");
            notify(Notice::Action, "underwear-reload", "Underwear only ended by the mod's reload: your clothes are back");
        } else if (GetFileAttributesW(underwear_file().c_str()) != INVALID_FILE_ATTRIBUTES) {
            // A game start with the file left: the kits it names that the player lacks come back.
            g_underwear_redress_at = GetTickCount64() + 15000;
            log("underwear: a backup of the clothes was found, missing pieces are put back in 15 s");
        }
    }
    // 0.32.75: a wish waits while the put-back is still being checked (0.32.69 dropped it: presses seemed lost).
    if (const uint64_t at = g_uw_apply_at.load(); at && GetTickCount64() >= at && !g_underwear_redress_at && g_underwear_want.load() < 0) {
        g_uw_apply_at = 0;
        const int c = g_uw_choice.load();
        if (c < 0 && g_underwear_on)
            g_underwear_want = 0;
        else if (c >= 0 && !g_underwear_on)
            g_underwear_want = 1;
        else if (c >= 0 && g_underwear_on && c != g_uw_applied)
            g_underwear_want = 2;
    }
    int want = g_underwear_redress_at ? -1 : g_underwear_want.exchange(-1);
    if (g_underwear_on && !in_game) {
        g_underwear_on = false;
        release_outfit_collection(g_underwear_coll);
        g_underwear_coll = 0;
        SetEnvironmentVariableW(kUnderwearMark, nullptr);
        g_no_store = false;
        g_uw_choice = -1;
        g_uw_applied = -1;
        log("underwear: loading screen, the game dresses the player");
        return;
    }
    if (in_game && ped.valid() && !shop_menu_open())
        underwear_drop_style_sets(host, ped);
    if (want < 0 || !in_game || !ped.valid())
        return;
    if (want == 3) {
        // 0.32.113: remember what the player wears in the underwear's categories (a bikini from the wardrobe ...)
        const uint32_t model = g_player_model.load();
        const auto it = g_uw_looks.find(model);
        std::vector<uint32_t> cats;
        if (it != g_uw_looks.end())
            for (const auto& st : it->second.studio)
                for (uint32_t k : st)
                    if (const uint32_t c = kit_category(k))
                        cats.push_back(c);
        std::vector<uint32_t> on, parts, set;
        if (!g_underwear_on && !cats.empty() && ped_worn_kits(ped, on, parts))
            for (uint32_t k : on)
                if (std::find(cats.begin(), cats.end(), kit_category(k)) != cats.end() && !is_style_kit(k))
                    set.push_back(k);
        if (set.empty() || it == g_uw_looks.end()) {
            notify(Notice::Action, "underwear-set",
                   g_underwear_on ? "Switch underwear only off first, then wear the bikini and remember it"
                                  : "Nothing to remember: wear a bikini or underwear from the wardrobe first");
            log("underwear: no set remembered (%zu categories, underwear %s)", cats.size(), g_underwear_on ? "on" : "off");
            return;
        }
        auto& sets = g_uw_looks[model].sets;
        if (std::find(sets.begin(), sets.end(), set) == sets.end())
            sets.push_back(set);
        g_uw_set = static_cast<int>(std::find(sets.begin(), sets.end(), set) - sets.begin() + g_uw_looks[model].studio.size());
        underwear_looks_save();
        std::string line;
        for (uint32_t k : set) {
            char w[12];
            std::snprintf(w, sizeof w, " %08X", k);
            line += w;
        }
        log("underwear: set %d remembered for model %08X:%s", g_uw_set.load(), model, line.c_str());
        notify(Notice::Action, "underwear-set", "Underwear set saved as \"" + underwear_set_name() + "\"");
        return;
    }
    if (want == 2) {
        // 0.32.113: another set while underwear only is on: the old set off, the new one on, in one load
        if (!g_underwear_on)
            return;
        const auto it = g_uw_looks.find(g_player_model.load());
        if (it == g_uw_looks.end())
            return;
        const std::vector<uint32_t> set = underwear_set_kits(it->second, std::clamp(g_uw_set.load(), 0, underwear_set_count() - 1));
        std::vector<uint32_t> on, parts;
        ped_worn_kits(ped, on, parts);
        std::vector<uint32_t> cats;
        for (uint32_t k : set)
            if (const uint32_t c = kit_category(k))
                cats.push_back(c);
        for (uint32_t k : g_underwear_added)
            if (std::find(set.begin(), set.end(), k) == set.end())
                g_take_off.push_back(k);
        for (uint32_t k : on)
            if (std::find(set.begin(), set.end(), k) == set.end() &&
                std::find(g_underwear_added.begin(), g_underwear_added.end(), k) == g_underwear_added.end() &&
                std::find(cats.begin(), cats.end(), kit_category(k)) != cats.end() && !is_style_kit(k)) {
                g_take_off.push_back(k);
                g_underwear_removed.push_back(k);
            }
        g_underwear_added.clear();
        for (uint32_t k : set)
            if (std::find(on.begin(), on.end(), k) == on.end()) {
                g_put_on_extra.push_back(k);
                g_underwear_added.push_back(k);
            } else if (std::find(g_underwear_removed.begin(), g_underwear_removed.end(), k) == g_underwear_removed.end()) {
                // worn already and not ours: stays when switched off
            }
        start_dressing(ped, g_player_model.load(), true);
        g_underwear_check_at = GetTickCount64() + 1500;
        g_uw_applied = g_uw_set.load();
        log("underwear: set %s put on (%zu kits)", underwear_set_name().c_str(), set.size());
        return;
    }
    if (want == 0) {
        if (!g_underwear_on)
            return;
        g_underwear_on = false;
        g_uw_applied = -1;
        g_uw_choice = -1;
        underwear_restore(host, ped, g_underwear_coll, "switched off");
        g_underwear_coll = 0;
        return;
    }
    if (g_underwear_on || g_underwear_redress_at)
        return;
    const uint32_t uw_model = g_player_model.load();
    const auto uw = g_uw_looks.find(uw_model);
    if (uw == g_uw_looks.end() || uw->second.add.empty()) {
        notify(Notice::Action, "underwear-not-ready",
               "Underwear only is not ready for this character yet: open the tattoo studio's menu once, the mod learns the underwear there");
        g_uw_choice = -1;
        log("underwear: not done, no underwear look learned for model %08X (open a tattoo studio's menu)", uw_model);
        return;
    }
    UnderwearLook look = uw->second;
    {
        // 0.32.113: the chosen set; clothes in its kits' categories come off too
        const int set = std::clamp(g_uw_set.load(), 0, underwear_set_count() - 1);
        look.add = underwear_set_kits(look, set);
        for (uint32_t k : look.add)
            if (const uint32_t c = kit_category(k); c && std::find(look.cats.begin(), look.cats.end(), c) == look.cats.end())
                look.cats.push_back(c);
        for (uint32_t k : uw->second.add)
            if (const uint32_t c = kit_category(k); c && std::find(look.cats.begin(), look.cats.end(), c) == look.cats.end())
                look.cats.push_back(c);
        // 0.32.253: clothing categories learned for the other character count too (both share most clothing
        // categories, e.g. 7B420F92); the other character's underwear categories stay out.
        std::vector<uint32_t> other_uw;
        for (const auto& [m, l] : g_uw_looks)
            if (m != uw_model)
                for (uint32_t k : l.add)
                    if (const uint32_t c = kit_category(k))
                        other_uw.push_back(c);
        for (const auto& [m, l] : g_uw_looks)
            if (m != uw_model)
                for (uint32_t c : l.cats)
                    if (std::find(look.cats.begin(), look.cats.end(), c) == look.cats.end() &&
                        std::find(other_uw.begin(), other_uw.end(), c) == other_uw.end())
                        look.cats.push_back(c);
    }
    static const uint64_t base_copy = native_of(host, "MISC::_COPY_PED_BASE_OUTFIT_TO_COLLECTION"),
                          kit_type = native_of(host, "MISC::_GET_KIT_TYPE");
    if (!base_copy || !outfit_calls_ready()) {
        log("underwear: game calls missing, not done");
        return;
    }
    // The full look first (to put back), and the worn kits into a file (a crash or game start can still repair).
    const uint32_t saved = request_outfit_collection();
    if (!saved || !copy_ped_to_collection(ped, saved)) {
        log("underwear: the clothes could not be saved, nothing taken off");
        if (saved)
            release_outfit_collection(saved);
        return;
    }
    std::vector<uint32_t> on, parts;
    ped_worn_kits(ped, on, parts);
    if (std::FILE* f = open_new_version(underwear_file())) {
        std::fprintf(f, "model %08X\n", g_player_model.load());
        for (uint32_t k : on)
            std::fprintf(f, "%08X\n", k);
        for (uint32_t k : look.add)
            std::fprintf(f, "-%08X\n", k);
        put_new_version(f, underwear_file());
    }
    // 0.32.69: the clothes come off the ped by kit type (0.32.67's base outfit load changed nothing). Types from the
    // ini ([Random] underwear_types, default the scripts' strip list 1,3,5-9 and 11); the log names every kit's type.
    std::string line_off, line_all;
    size_t off = 0;
    g_underwear_removed.clear();
    g_dressing = true;
    for (uint32_t k : on) {
        vise::NativeCall c;
        c.push_u32(k);
        const int t = kit_type && host.invoke_native(kit_type, c) == VISE_OK ? c.return_i32() : -1;
        char w[40];
        std::snprintf(w, sizeof w, " %08X:t%d:c%08X", k, t, kit_category(k));
        line_all += w;
        if (line_all.size() > 120) {
            log("underwear: worn kits (kit:type:category):%s", line_all.c_str());
            line_all.clear();
        }
        AppearanceItem d{};
        uint32_t item = 0;
        StyleGroup grp{};
        // 0.32.82: the clothing categories the studio takes off; all of it goes in one outfit load with the underwear.
        if (std::find(look.cats.begin(), look.cats.end(), kit_category(k)) != look.cats.end() &&
            std::find(look.add.begin(), look.add.end(), k) == look.add.end() && !describe_style(k, d) &&
            !style_of_kit(k, item, grp)) {
            g_take_off.push_back(k);
            g_underwear_removed.push_back(k);
            line_off += w;
            ++off;
        }
    }
    g_dressing = false;
    g_underwear_added.clear();
    for (uint32_t k : look.add)
        if (std::find(on.begin(), on.end(), k) == on.end()) {
            g_put_on_extra.push_back(k);
            g_underwear_added.push_back(k);
        }
    start_dressing(ped, uw_model, true);
    g_underwear_check_at = GetTickCount64() + 1500;
    if (!line_all.empty())
        log("underwear: worn kits (kit:type:category):%s", line_all.c_str());
    log("underwear: on, %zu clothing kits off, %zu underwear kits on:%s", off, g_underwear_added.size(),
        line_off.substr(0, 150).c_str());
    (void)base_copy;
    g_no_store = true;
    g_underwear_on = true;
    g_uw_applied = std::clamp(g_uw_set.load(), 0, underwear_set_count() - 1);
    g_uw_choice = g_uw_applied;
    g_underwear_coll = saved;
    SetEnvironmentVariableW(kUnderwearMark, std::to_wstring(saved).c_str());
}

void kept_styles_underwear(bool on)
{
    g_uw_choice = on ? std::clamp(g_uw_set.load(), 0, underwear_set_count() - 1) : -1;
    g_underwear_want = on ? 1 : 0;
}
bool kept_styles_underwear_on() { return g_underwear_on; }

std::vector<uint32_t> worn_style_kits_of(const std::vector<uint32_t>& kits, uint32_t groups)
{
    std::vector<uint32_t> out;
    for (uint32_t k : kits) {
        uint32_t item = 0;
        StyleGroup g{};
        AppearanceItem d{};
        if ((style_of_kit(k, item, g) && (groups & group_bit(g))) || (describe_style(k, d) && (groups & group_bit(d.group))))
            out.push_back(k);
    }
    return out;
}

void restore_verify_tick(EntityHandle ped)
{
    if (!g_restore_inv_off.empty() && g_state != Dress::Loading) {
        size_t n = 0;
        if (g_restore_inv_inventory && inventory_calls_ready())
            for (uint32_t k : g_restore_inv_off)
                if (inventory_item_worn(g_restore_inv_inventory, k) &&
                    take_off_inventory_item(g_restore_inv_inventory, k) == TakeOff::Asked)
                    ++n;
        log("random look: put back: %zu rolled NPC styles taken off the inventory after the load", n);
        g_restore_inv_off.clear();
    }
    if (!g_restore_check_at || GetTickCount64() < g_restore_check_at || !g_verify_backup)
        return;
    if (g_state == Dress::Loading || g_random_on.load())
        return;
    g_restore_check_at = 0;
    const LookBackup b = *g_verify_backup;
    if (g_restore_check_again) {
        // 0.32.75: a second look 3 s later (the game's own re-dressing can come after the first)
        g_restore_check_again = false;
        g_restore_check_at = GetTickCount64() + 3000;
    } else {
        g_verify_backup.reset();
    }
    if (!ped.valid() || g_player_model.load() != b.model || g_in_loading)
        return;
    const auto in = [](const std::vector<uint32_t>& v, uint32_t k) { return std::find(v.begin(), v.end(), k) != v.end(); };
    uint32_t inventory = inventory_of_model(b.model);
    if (!inventory)
        inventory = g_inventory.load(std::memory_order_relaxed);
    size_t inv_on = 0, extra = 0;
    std::string line;
    if (inventory && inventory_calls_ready())
        for (uint32_t k : b.inv_npc)
            if (inventory_item_count(inventory, k) > 0 && !inventory_item_worn(inventory, k) && put_on_inventory_item(inventory, k)) {
                ++inv_on;
                char w[12];
                std::snprintf(w, sizeof w, " i%08X", k);
                line += w;
            }
    std::vector<uint32_t> on, parts;
    if (ped_worn_kits(ped, on, parts))
        for (uint32_t k : b.ped_npc)
            if (!wears(on, parts, k) && !in(g_put_on_extra, k)) {
                g_put_on_extra.push_back(k);
                ++extra;
                char w[12];
                std::snprintf(w, sizeof w, " k%08X", k);
                line += w;
            }
    {
        const std::vector<uint32_t> hair_now = worn_style_kits(ped, group_bit(StyleGroup::Hair));
        bool snapshot_hair_on = false;
        for (uint32_t k : hair_now)
            snapshot_hair_on = snapshot_hair_on || in(b.ped_npc, k) || in(b.kept, k);
        if (snapshot_hair_on)
            for (uint32_t k : hair_now)
                if (!in(b.ped_npc, k) && !in(b.kept, k)) {
                    g_dressing = true;
                    remove_kit_from_ped(ped, k);
                    g_dressing = false;
                    char w[12];
                    std::snprintf(w, sizeof w, " -%08X", k);
                    line += w;
                }
    }
    if (inv_on || extra)
        start_dressing(ped, b.model, true);
    log("random look: put-back checked: %zu inventory styles and %zu kits were missing, put on again:%s", inv_on, extra,
        line.substr(0, 120).c_str());
}

bool menu_value_change(int dir);
void ev_next_kind(int dir)
{
    const int n = static_cast<int>(RandomWhat::Count);
    int w = g_random_what.load();
    for (int i = 0; i < n; ++i) {
        w = (w + (dir > 0 ? 1 : n - 1)) % n;
        // No beard for Lucia.
        if (!((w == static_cast<int>(RandomWhat::Beard) || w == static_cast<int>(RandomWhat::BeardColour)) &&
              g_player_model.load() == kLuciaModel && !g_options.lucia_beards))
            break;
    }
    g_random_what = w;
    play_sound_cue(dir < 0 ? SoundCue::Down : SoundCue::Up);
    log("random look: now randomizes %s", random_what_name(static_cast<RandomWhat>(w)));
}

// 0.32.110: left / right on an option row of the panel menu; false when the row has no value.
std::atomic<int> g_loop_change{0};
bool menu_value_change(int dir)
{
    const std::vector<MenuItem> rows = menu_rows(g_player_model.load() == kLuciaModel);
    const MenuItem cur_item = rows[menu_cursor_clamped(rows)];
    switch (cur_item.type) {
    case MenuRow::Section: {
        // 0.32.266: right opens the section, left closes it
        const unsigned bit = 1u << cur_item.tag;
        if (dir > 0) {
            g_section_open = bit; // 0.32.267: one section open at a time
            g_style_open = false;
        } else {
            g_section_open.fetch_and(~bit);
        }
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        return true;
    }
    case MenuRow::Group: {
        // 0.32.134: right opens the group, left closes it
        const unsigned bit = 1u << cur_item.tag;
        if (dir > 0)
            g_group_open.fetch_or(bit);
        else
            g_group_open.fetch_and(~bit);
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        return true;
    }
    case MenuRow::Tag:
        if (dir < 0 && tag_group_of(cur_item.tag) >= 0) {
            // left on a group's tag closes the group, the cursor goes to the group row
            const int g = tag_group_of(cur_item.tag);
            g_group_open.fetch_and(~(1u << g));
            const std::vector<MenuItem> now = menu_rows(g_player_model.load() == kLuciaModel);
            for (size_t r = 0; r < now.size(); ++r)
                if (now[r].type == MenuRow::Group && now[r].tag == g)
                    g_menu_cursor = static_cast<int>(r);
            play_sound_cue(SoundCue::Down);
            g_random_include_gen.fetch_add(1);
            return true;
        }
        return false;
    case MenuRow::Kind: ev_next_kind(dir); return true;
    case MenuRow::HairLength:
        g_random.hair_length = (g_random.hair_length + (dir > 0 ? 1 : 3)) % 4;
        g_hair_pref_change = g_random.hair_length | (g_random.dreads << 4);
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        return true;
    case MenuRow::HairColour:
        g_random.hair_colour = (g_random.hair_colour + (dir > 0 ? 1 : kHairColourCount - 1)) % kHairColourCount;
        g_hair_colour_change = g_random.hair_colour;
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        return true;
    case MenuRow::Dreads:
        g_random.dreads = (g_random.dreads + (dir > 0 ? 1 : 2)) % 3;
        g_hair_pref_change = g_random.hair_length | (g_random.dreads << 4);
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        return true;
    case MenuRow::OnlyEs:
        {
        g_random.only_es = !g_random.only_es;
        g_only_es_change = g_random.only_es ? 1 : 0;
        play_sound_cue(g_random.only_es ? SoundCue::On : SoundCue::Off);
        g_random_include_gen.fetch_add(1);
        log("random look: only ES styles %s", g_random.only_es ? "on" : "off");
    }
        return true;
    case MenuRow::Better:
        {
        g_random.better_random = !g_random.better_random;
        if (!g_random.better_random)
            g_sit_out.clear();
        g_better_change = g_random.better_random ? 1 : 0;
        play_sound_cue(g_random.better_random ? SoundCue::On : SoundCue::Off);
        g_random_include_gen.fetch_add(1);
        log("random look: better randomness %s", g_random.better_random ? "on" : "off");
    }
        return true;
    case MenuRow::Camera:
        g_cam_preset = (g_cam_preset.load() + (dir > 0 ? 1 : 7)) % 8;
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        log("random look: camera %s", kCamPresets[g_cam_preset.load()]);
        return true;
    case MenuRow::Style: {
        const int n = static_cast<int>(RandomStyle::Count);
        // 0.32.336: "Random" sits before the first and after the last style
        if (g_style_random.load()) {
            g_style_random = false;
            g_random_style = dir > 0 ? 0 : n - 1;
        } else if (!g_style_custom.load() && ((dir > 0 && g_random_style.load() == n - 1) || (dir < 0 && g_random_style.load() == 0))) {
            g_style_random = true;
        } else {
            g_random_style = g_style_custom.load() && dir < 0 ? g_random_style.load() : (g_random_style.load() + (dir > 0 ? 1 : n - 1)) % n;
        }
        apply_style_preset(g_random_style.load()); // 0.32.259: the style sets the rows below it
        g_style_set_change = 1;
        g_random_include_gen.fetch_add(1);
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        log("random look: style %s (%s)", random_style_title(g_random_style.load()), style_settings_text().c_str());
        return true;
    }
    case MenuRow::TattooDensity:
    case MenuRow::FaceTattoos:
    case MenuRow::PiercingAmount:
    case MenuRow::MakeupChance:
    case MenuRow::GrillChance:
    case MenuRow::Theme: {
        // 0.32.259 (Nico): the style's settings one by one; the style becomes "Custom"
        const auto step = [dir](int& v, int n) { v = (std::clamp(v, 0, n - 1) + (dir > 0 ? 1 : n - 1)) % n; };
        StyleSettings& v = g_style_set;
        switch (cur_item.type) {
        case MenuRow::TattooDensity: step(v.tattoos, static_cast<int>(std::size(kTattooLevels))); break;
        case MenuRow::FaceTattoos: step(v.face, static_cast<int>(std::size(kFaceLevels))); break;
        case MenuRow::PiercingAmount: step(v.piercings, static_cast<int>(std::size(kPiercingLevels))); break;
        case MenuRow::MakeupChance: {
            int pct = v.makeup < 0 ? (g_random.makeup_chance + 5) / 10 * 10 : v.makeup;
            v.makeup = std::clamp(pct + (dir > 0 ? 10 : -10), 0, 100);
            break;
        }
        case MenuRow::GrillChance: v.grill = std::clamp((v.grill + 5) / 10 * 10 + (dir > 0 ? 10 : -10), 0, 100); break;
        default: step(v.theme, static_cast<int>(std::size(kThemeChoices))); break;
        }
        g_style_custom = true;
        g_style_random = false; // 0.32.336: a changed setting ends "Random"
        g_style_set_change = 1;
        g_random_include_gen.fetch_add(1);
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        log("random look: style settings %s", style_settings_text().c_str());
        return true;
    }
    case MenuRow::Loop: {
        // 0.32.134 (Nico): Off, then 3 .. 60 s second by second; nothing starts here (Randomize starts the loop)
        // 0.32.151 (Nico): down to 1 s
        int now = g_loop_armed.load() ? std::max(1, g_random.loop_seconds) : 0;
        now = std::clamp(now + dir, 0, 60);
        if (now < 1) {
            g_loop_armed = false;
            if (g_random_loop.load())
                set_random_loop(false, true);
        } else {
            g_loop_armed = true;
            g_random.loop_seconds = now;
            g_loop_change = now;
        }
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        return true;
    }
    case MenuRow::Underwear: {
        // 0.32.113: the underwear set (studio, own sets); while on it is changed at once
        // 0.32.131 (Nico: left/right alone, no A): Off, then every set; applied 0.4 s after the last press
        const int n = underwear_set_count();
        int at = g_uw_choice.load() < 0 ? -1 : std::clamp(g_uw_set.load(), 0, n - 1);
        at = (at + 1 + (dir > 0 ? 1 : n)) % (n + 1) - 1;
        g_uw_choice = at;
        if (at >= 0)
            g_uw_set = at;
        g_uw_apply_at = GetTickCount64() + 400;
        play_sound_cue(dir > 0 ? SoundCue::Up : SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        log("random look: underwear %s", at < 0 ? "off" : underwear_set_name().c_str());
        return true;
    }
    default: return false;
    }
}
int kept_styles_take_loop_change() { return g_loop_change.exchange(0); }

void random_pad_tick(const vise::Host& host)
{
    pad_thread_start();
    random_panel_tick();
    {
        // 0.32.272 (Nico: the camera could not be moved with the panel open): no gameplay control block any more
        // (it held the look axes too); the pad mask hides every button from the game while the panel shows.
    }
    const uint32_t ev = g_pad_events.exchange(0);
    if (!ev || shop_menu_open())
        return;
    if (ev & 1) {
        const bool on = !g_random_on.load(std::memory_order_relaxed);
        log("random look switched %s on the controller", on ? "on" : "off");
        play_sound_cue(on ? SoundCue::On : SoundCue::Off);
        kept_styles_random_mode(on);
        random_message(host, on ? "Random look on" : "Random look off: your look is back");
        return;
    }
    if (!g_random_on.load(std::memory_order_relaxed))
        return;
    if (ev & 32) {
        const bool hide = !g_panel_hidden.load();
        g_panel_hidden = hide;
        if (!hide)
            g_menu_cursor = 0; // 0.32.274: shown again = first button
        play_sound_cue(SoundCue::Tick);
        log("random look: panel %s", hide ? "hidden" : "shown");
        return;
    }
    if (ev & 64) {
        if (g_history_pos > 0 && g_history_pos < g_history.size()) {
            --g_history_pos;
            g_forced = g_history[g_history_pos];
            g_random_asked = true;
            play_sound_cue(SoundCue::Down);
            log("random look: back to look %zu of %zu", g_history_pos + 1, g_history.size());
            random_message(host, "Look before (" + std::to_string(g_history_pos + 1) + " of " + std::to_string(g_history.size()) + ")");
        } else {
            play_sound_cue(SoundCue::Tick);
            random_message(host, "No look before this one");
        }
        return;
    }
    if (ev & 256) {
        kept_styles_random_style_next();
        random_message(host, std::string("Random look style: ") + kept_styles_random_style_name());
        return;
    }
    if (ev & 2048) {
        const std::vector<MenuItem> rows = menu_rows(g_player_model.load() == kLuciaModel);
        uint32_t groups = 0, zone = 0;
        if (category_clear_of(rows[menu_cursor_clamped(rows)], groups, zone)) {
            g_clear_zone = zone;
            g_clear_asked.fetch_or(groups);
            play_sound_cue(SoundCue::Down);
            log("random look: take off asked in the panel (groups %X, zone %08X)", groups, zone);
        } else
            play_sound_cue(SoundCue::Tick);
        return;
    }
    if (ev & 1024) {
        // 0.32.102: X on the panel menu's row.
        const bool lucia = g_player_model.load() == kLuciaModel;
        const std::vector<MenuItem> rows = menu_rows(lucia);
        const MenuItem it = rows[menu_cursor_clamped(rows)];
        switch (it.type) {
        case MenuRow::Randomize:
            if (g_loop_armed.load()) {
                const bool start = !g_random_loop.load();
                set_random_loop(start, true);
                if (start)
                    g_random_asked = true;
                play_sound_cue(start ? SoundCue::On : SoundCue::Off);
                log("random look: loop %s with Randomize", start ? "started" : "stopped");
            } else {
                g_random_asked = true;
                play_sound_cue(SoundCue::Tick);
                log("random look: new look asked in the panel menu");
            }
            g_random_include_gen.fetch_add(1);
            break;
        case MenuRow::Save: g_pad_events.fetch_or(128); break;
        case MenuRow::Previous: g_pad_events.fetch_or(64); break;
        case MenuRow::Kind: ev_next_kind(1); break;
        case MenuRow::HairLength:
            g_random.hair_length = (g_random.hair_length + 1) % 4;
            g_hair_pref_change = g_random.hair_length | (g_random.dreads << 4);
            play_sound_cue(SoundCue::Up);
            g_random_include_gen.fetch_add(1);
            break;
        case MenuRow::HairColour:
            g_random.hair_colour = (g_random.hair_colour + 1) % kHairColourCount;
            g_hair_colour_change = g_random.hair_colour;
            play_sound_cue(SoundCue::Up);
            g_random_include_gen.fetch_add(1);
            break;
        case MenuRow::Dreads:
            g_random.dreads = (g_random.dreads + 1) % 3;
            g_hair_pref_change = g_random.hair_length | (g_random.dreads << 4);
            play_sound_cue(SoundCue::Up);
            g_random_include_gen.fetch_add(1);
            break;
        case MenuRow::OnlyEs:
            {
        g_random.only_es = !g_random.only_es;
        g_only_es_change = g_random.only_es ? 1 : 0;
        play_sound_cue(g_random.only_es ? SoundCue::On : SoundCue::Off);
        g_random_include_gen.fetch_add(1);
        log("random look: only ES styles %s", g_random.only_es ? "on" : "off");
    }
            break;
        case MenuRow::Better:
            {
        g_random.better_random = !g_random.better_random;
        if (!g_random.better_random)
            g_sit_out.clear();
        g_better_change = g_random.better_random ? 1 : 0;
        play_sound_cue(g_random.better_random ? SoundCue::On : SoundCue::Off);
        g_random_include_gen.fetch_add(1);
        log("random look: better randomness %s", g_random.better_random ? "on" : "off");
    }
            break;
        case MenuRow::Camera:
            g_cam_preset = g_cam_preset.load() == 0 ? 4 : 0;
            g_random_include_gen.fetch_add(1);
            play_sound_cue(SoundCue::Tick);
            break;
        case MenuRow::Section:
            // 0.32.267 (Nico): one section open at a time
            g_section_open = (g_section_open.load() >> it.tag) & 1u ? 0u : (1u << it.tag);
            if (g_section_open.load())
                g_style_open = false;
            play_sound_cue(SoundCue::Tick);
            g_random_include_gen.fetch_add(1);
            break;
        case MenuRow::Style: // 0.32.266 (Nico): A opens / closes the style's settings (left / right change the style)
            g_style_open = !g_style_open.load();
            if (g_style_open.load())
                g_section_open = 0; // 0.32.267: one section open at a time
            play_sound_cue(g_style_open.load() ? SoundCue::Up : SoundCue::Down);
            g_random_include_gen.fetch_add(1);
            break;
        case MenuRow::Loop: {
            const bool armed = !g_loop_armed.load();
            g_loop_armed = armed;
            if (!armed && g_random_loop.load())
                set_random_loop(false, true);
            play_sound_cue(armed ? SoundCue::On : SoundCue::Off);
            g_random_include_gen.fetch_add(1);
            break;
        }
        case MenuRow::Underwear: {
            const bool on = g_uw_choice.load() < 0;
            g_uw_choice = on ? std::clamp(g_uw_set.load(), 0, underwear_set_count() - 1) : -1;
            g_uw_apply_at = GetTickCount64() + 50;
            play_sound_cue(on ? SoundCue::Up : SoundCue::Down);
            break;
        }
        case MenuRow::UnderwearSave:
            g_underwear_want = 3;
            play_sound_cue(SoundCue::Tick);
            break;
        case MenuRow::Group: {
            // 0.32.339 (Nico: the categories with sub-items cannot be opened with A / X): A opens / closes the group
            // like Style and the sections (right / left still do too)
            const unsigned bit = 1u << it.tag;
            const bool open = !((g_group_open.load() >> it.tag) & 1u);
            if (open)
                g_group_open.fetch_or(bit);
            else
                g_group_open.fetch_and(~bit);
            g_random_include_gen.fetch_add(1);
            play_sound_cue(open ? SoundCue::Up : SoundCue::Down);
            break;
        }
        case MenuRow::Tag: {
            const bool on = !tag_on(it.tag);
            kept_styles_set_random_tag(it.tag, on);
            g_tag_change = it.tag | (on ? 256 : 0);
            log("random look: tag %s %s (panel menu)", random_tag_title(it.tag), on ? "on" : "off");
            break;
        }
        default: break;
        }
        return;
    }
    if (ev & 512) {
        const bool on = !g_underwear_on;
        g_underwear_want = on ? 1 : 0;
        play_sound_cue(on ? SoundCue::Up : SoundCue::Down);
        random_message(host, on ? "Underwear only: on" : "Underwear only: off, clothes back");
        return;
    }
    if (ev & 128) {
        play_sound_cue(SoundCue::On);
        kept_styles_keep_random_look();
        random_message(host, "Look kept: random look off, this look stays");
        return;
    }
    if (ev & (8 | 16)) {
        if (g_random.panel && !g_panel_hidden.load()) {
            // 0.32.102: the panel menu's cursor (D-pad up = up the list)
            const std::vector<MenuItem> rows = menu_rows(g_player_model.load() == kLuciaModel);
            int c = menu_cursor_clamped(rows);
            const int step = (ev & 8) ? -1 : 1;
            // 0.32.268 (Nico): past the end the cursor starts at the other end again
            const int n = static_cast<int>(rows.size());
            for (int i = 0; i < n; ++i) {
                c = (c + step + n) % n;
                if (!row_disabled(rows[c]))
                    break;
            }
            g_menu_cursor = c;
            play_sound_cue(SoundCue::Tick);
        } else {
            ev_next_kind((ev & 8) ? 1 : -1);
        }
    } else if ((ev & (2 | 4)) && g_random.panel && !g_panel_hidden.load() && menu_value_change((ev & 2) ? 1 : -1)) {
        // 0.32.110: left / right changed the value of the panel menu's row
    }
    // 0.32.253 (Nico): left / right only change values; no new / previous look on them any more
}

// 0.32.90 (Nico: in grillz mode Lucia opens her mouth as in the shop). The shop plays a facial clip from its
// dictionary (shared.cs func_31A285 / func_20BDD7): intro once, then the loop whenever nothing of it plays, the outro
// at the end. Female dictionary 5AAF78B4 (C133C6BC, 7431C6D6, 5E1165D5), male 151CF4DB (5C84FC6C, 67EA706D, 02CC121D).
void mouth_tick(const vise::Host& host, EntityHandle ped, bool in_game)
{
    static bool open = false;
    static uint64_t next = 0;
    static EntityHandle open_ped{};
    static uint32_t open_dict = 0, open_outro = 0;
    static const uint64_t play = native_of(host, "PED::PLAY_FACIAL_ANIM"),
                          playing = native_of(host, "ENTITY::IS_ENTITY_PLAYING_ANIM"),
                          request = native_of(host, "STREAMING::REQUEST_ANIM_DICT"),
                          loaded = native_of(host, "STREAMING::HAS_ANIM_DICT_LOADED");
    if (!play || !playing || !request || !loaded)
        return;
    const auto clip = [&](EntityHandle p, uint32_t anim, uint32_t dict) {
        vise::NativeCall c;
        c.push_handle({p.lo, p.hi});
        c.push_u32(anim);
        c.push_u32(dict);
        return host.invoke_native(play, c) == VISE_OK;
    };
    const bool want = g_random.grill_mouth && g_random_on.load() && in_game && ped.valid() && !shop_menu_open() &&
                      static_cast<RandomWhat>(g_random_what.load()) == RandomWhat::Grillz;
    if (!want) {
        if (open) {
            open = false;
            if (open_ped.valid() && in_game)
                clip(open_ped, open_outro, open_dict);
            log("random look: grillz mouth closed again");
        }
        return;
    }
    if (GetTickCount64() < next)
        return;
    next = GetTickCount64() + 200;
    const bool female = g_player_model.load() == kLuciaModel;
    const uint32_t dict = female ? 0x5AAF78B4u : 0x151CF4DBu;
    const uint32_t intro = female ? 0xC133C6BCu : 0x5C84FC6Cu, loop = female ? 0x7431C6D6u : 0x67EA706Du,
                   outro = female ? 0x5E1165D5u : 0x02CC121Du;
    {
        vise::NativeCall c;
        c.push_u32(dict);
        if (host.invoke_native(loaded, c) != VISE_OK || !c.return_u32()) {
            vise::NativeCall r;
            r.push_u32(dict);
            host.invoke_native(request, r);
            static uint32_t told = 0;
            if (told != dict) {
                told = dict;
                log("random look: grillz mouth: clip dictionary %08X asked for", dict);
            }
            return;
        }
    }
    const auto is_playing = [&](uint32_t anim) {
        vise::NativeCall c;
        c.push_handle({ped.lo, ped.hi});
        c.push_u32(dict);
        c.push_u32(anim);
        c.push_i32(1);
        return host.invoke_native(playing, c) == VISE_OK && c.return_u32() != 0;
    };
    if (!open) {
        const bool ok = clip(ped, intro, dict);
        open = true;
        open_ped = ped;
        open_dict = dict;
        open_outro = outro;
        log("random look: grillz mouth open (clip %08X of %08X %s)", intro, dict, ok ? "played" : "NOT played");
        return;
    }
    if (!is_playing(loop) && !is_playing(intro))
        clip(ped, loop, dict);
}

// 0.32.298 (Nico: a make-up kept from the random look shows no tick in the shop): research request
// plugins\ExtendedShops\inv_probe.request with item keys (hex, empty = the player's kept styles): logs what the
// inventory holds of each - count, equipped bit, instance and parent for any slot and the shop slots, item bytes.
void inv_probe_tick()
{
    static uint64_t last = 0;
    const uint64_t now = GetTickCount64();
    if (now - last < 2000)
        return;
    last = now;
    const size_t slash = g_file.find_last_of(L"\\/");
    const std::wstring path = (slash == std::wstring::npos ? std::wstring() : g_file.substr(0, slash + 1)) + L"inv_probe.request";
    std::FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return;
    std::vector<uint32_t> items;
    unsigned v = 0;
    while (std::fscanf(f, "%x", &v) == 1)
        items.push_back(v);
    std::fclose(f);
    DeleteFileW(path.c_str());
    const uint32_t model = g_player_model.load();
    if (items.empty()) {
        std::lock_guard<SafeMutex> g(g_mutex);
        if (const auto it = g_kept.find(model); it != g_kept.end())
            items = it->second;
    }
    const uint32_t inv = model == kJasonModel ? 0xC0000003u : model == kLuciaModel ? 0xC0000002u : 0;
    log("inventory probe: model %08X inventory %08X, %zu items", model, inv, items.size());
    static const uint32_t kSlots[] = {0, 0xD1845892u, 0x05A6C39Du, 0x908CE235u, 0x6D815602u};
    for (uint32_t item : items) {
        std::string line;
        char b[160];
        std::snprintf(b, sizeof b, "%08X count %u equipped %d", item, inventory_item_count(inv, item), inventory_item_equipped(inv, item));
        line += b;
        for (uint32_t slot : kSlots) {
            uint64_t guid[2], parent[2];
            if (inventory_guid_and_parent(inv, item, slot, guid, parent)) {
                std::snprintf(b, sizeof b, " | slot %08X: guid %llX:%llX parent %llX:%llX", slot, (unsigned long long)guid[0],
                              (unsigned long long)guid[1], (unsigned long long)parent[0], (unsigned long long)parent[1]);
                line += b;
            }
        }
        uint8_t bytes[0x60];
        if (inventory_item_bytes(inv, item, bytes)) {
            line += " | bytes";
            for (size_t i = 0; i < sizeof bytes; i += 4) {
                std::snprintf(b, sizeof b, " %08X", *reinterpret_cast<const uint32_t*>(bytes + i));
                line += b;
            }
        }
        AppearanceItem a{};
        if (describe(item, a)) {
            std::snprintf(b, sizeof b, " | group %d sub %d", static_cast<int>(a.group), a.sub_page);
            line += b;
        }
        log("inventory probe: %s", line.c_str());
    }
}

EntityHandle companion_ped(uint32_t& model); // below

// 0.32.324 NPC guard (Nico 19:18 local 12-13: an NPC wearing exactly the player's style must stay right). A
// converted file replaces the model's one slot, which every ped shares; an NPC of the OTHER body wearing a kit
// whose model streams the player's fitted file draws it 9 cm off (floating brows, lashes, nails, hair). Twice a
// second the peds near the player are read; such an NPC gets a stand-in of its own body for that kit (same
// category, a model streaming its own file, not wanted by any character style), dressed the way the player is
// (copy of its look, kit out, stand-in in, the game's load and apply), and the kit taken off. Without a stand-in the
// kit only comes off. NPCs of the played body are left alone: the fitted file is right for them.
namespace {
std::atomic<bool> g_npc_guard{true};
struct GuardJob {
    EntityHandle ped{};
    uint32_t bad = 0, stand_in = 0, coll = 0;
    OutfitRequest req{};
    bool have_req = false, applied = false;
    uint64_t since = 0, check_at = 0; // check_at: the game works the apply and the removal off a moment later
};
std::optional<GuardJob> g_guard_job;
std::map<uint64_t, std::pair<uint64_t, int>> g_guard_ped_jobs; // ped -> (first job time, jobs) : max 2 a minute
std::map<std::pair<uint64_t, uint32_t>, int> g_guard_tries; // (ped, kit) -> tries
struct RigKit { uint32_t kit, cat; uint8_t rig; };
std::vector<RigKit> g_rig_kits;
size_t g_guard_fixed = 0;

int g_played_rig_for_guard(uint32_t model) { return model == 0x1545B75Du ? 2 : model == 0x3F959856u ? 1 : 0; }

uint32_t guard_stand_in(uint32_t bad, int body, EntityHandle ped)
{
    const uint32_t cat = kit_category(bad);
    if (!cat)
        return 0;
    if (g_rig_kits.empty())
        for (const StyleRig& r : kStyleRigs)
            if (r.rig == 1 || r.rig == 2)
                g_rig_kits.push_back({r.kit, 0, r.rig});
    std::vector<size_t> pool;
    for (size_t i = 0; i < g_rig_kits.size(); ++i) {
        RigKit& r = g_rig_kits[i];
        if (r.rig != body || r.kit == bad)
            continue;
        if (!r.cat)
            r.cat = kit_category(r.kit); // 0 while not in the store: asked again next time
        if (r.cat == cat)
            pool.push_back(i);
    }
    if (pool.empty())
        return 0;
    // the same NPC gets the same stand-in each time (a stable look), different NPCs different ones
    const size_t start = size_t((ped.lo ^ (ped.lo >> 17) ^ ped.hi) % pool.size());
    for (size_t n = 0; n < pool.size() && n < 60; ++n) {
        const uint32_t k = g_rig_kits[pool[(start + n) % pool.size()]].kit;
        if (kit_in_store_now(k) && body_fit_kit_free(k) && !body_fit_kit_clash(k, body))
            return k;
    }
    return 0;
}

void guard_act(bool applied)
{
    GuardJob& j = *g_guard_job;
    const bool was = g_dressing.exchange(true);
    g_npc_guard_dressing = true;
    if (applied)
        apply_outfit_request(j.ped, j.req);
    remove_kit_from_ped(j.ped, j.bad);
    g_npc_guard_dressing = false;
    g_dressing = was;
    if (j.coll)
        release_outfit_collection(j.coll);
    j.coll = 0;
    j.applied = applied;
    j.check_at = GetTickCount64() + 1500;
}

void guard_report()
{
    GuardJob& j = *g_guard_job;
    std::vector<uint32_t> kits, parts;
    const bool read = ped_worn_kits(j.ped, kits, parts);
    const bool off = read && std::find(kits.begin(), kits.end(), j.bad) == kits.end();
    const bool on = read && j.stand_in && std::find(kits.begin(), kits.end(), j.stand_in) != kits.end();
    g_guard_fixed += off ? 1 : 0;
    log("NPC guard: kit %08X %s the NPC, stand-in %08X %s (%zu NPCs fixed this session)", j.bad,
        !read ? "- NPC gone -" : off ? "is off" : "is STILL ON", j.stand_in,
        !j.stand_in ? "none found" : on ? "is on" : j.applied ? "did not go on" : "not loaded in time", g_guard_fixed);
    g_guard_job.reset();
}

void npc_guard_tick(const vise::Host& host, EntityHandle player, uint32_t model)
{
    if (!g_npc_guard.load(std::memory_order_relaxed) || !player.valid() || !outfit_calls_ready())
        return;
    if (g_guard_job) {
        GuardJob& j = *g_guard_job;
        if (!j.have_req) {
            j.req = outfit_request(j.coll);
            j.have_req = j.req.lo != 0 || j.req.hi != 0;
        }
        if (j.check_at) {
            if (GetTickCount64() >= j.check_at)
                guard_report();
        } else if (j.have_req && outfit_request_loaded(j.req)) {
            guard_act(true);
        } else if (GetTickCount64() - j.since > 8000) {
            guard_act(false);
        }
        return;
    }
    static uint64_t last = 0;
    const uint64_t now = GetTickCount64();
    if (now - last < 500)
        return;
    last = now;
    std::vector<EntityHandle> peds;
    if (!nearby_peds(player, peds))
        return;
    uint32_t comp_model = 0;
    const EntityHandle comp = companion_ped(comp_model);
    // once a minute: what the guard sees (Nico's testing rule: the log must show it works without an NPC case)
    static uint64_t said_at = 0;
    static size_t seen_peds = 0, seen_other = 0, seen_clash = 0, scans = 0;
    ++scans;
    seen_peds += peds.size();
    if (now - said_at > 60000) {
        if (said_at)
            log("NPC guard: last minute %zu scans, %.1f peds near on average, %zu NPC looks of the other body read, %zu clashes",
                scans, scans ? double(seen_peds) / double(scans) : 0.0, seen_other, seen_clash);
        said_at = now;
        scans = seen_peds = seen_other = seen_clash = 0;
    }
    for (const EntityHandle& ped : peds) {
        if (ped == player || ped == comp)
            continue;
        const uint32_t m = entity_model(host, ped);
        if (!m || m == 0x1545B75Du || m == 0x3F959856u || m == model)
            continue; // the two characters (shop copies, companion) are the mod's own business
        vise::NativeCall human;
        human.push_handle({ped.lo, ped.hi});
        if (host.invoke_native(0x566D8862467FF9E2ull, human) != VISE_OK || !human.return_bool()) // PED::IS_PED_HUMAN
            continue;
        vise::NativeCall male;
        male.push_handle({ped.lo, ped.hi});
        if (host.invoke_native(0x8B7745B99260A055ull, male) != VISE_OK) // PED::IS_PED_MALE
            continue;
        const int body = male.return_bool() ? 2 : 1;
        std::vector<uint32_t> kits, parts;
        if (!ped_worn_kits(ped, kits, parts))
            continue;
        if (body != g_played_rig_for_guard(model))
            ++seen_other;
        for (uint32_t kit : kits) {
            const uint64_t clash = body_fit_kit_clash(kit, body);
            if (!clash)
                continue;
            ++seen_clash;
            int& tries = g_guard_tries[{ped.lo ^ (ped.hi << 1), kit}];
            if (tries >= 2)
                continue;
            auto& pj = g_guard_ped_jobs[ped.lo ^ (ped.hi << 1)];
            if (now - pj.first > 60000)
                pj = {now, 0};
            if (pj.second >= 2)
                continue; // a stand-in that clashes again must not start a chain
            ++pj.second;
            ++tries;
            GuardJob j;
            j.ped = ped;
            j.bad = kit;
            j.since = now;
            j.stand_in = guard_stand_in(kit, body, ped);
            log("NPC guard: an NPC (model %08X, %s body) wears kit %08X whose model %016llX streams the file fitted "
                "for the other body; stand-in %08X (try %d)", m, body == 2 ? "male" : "female", kit,
                static_cast<unsigned long long>(clash), j.stand_in, tries);
            if (j.stand_in) {
                const bool was = g_dressing.exchange(true);
                g_npc_guard_dressing = true;
                j.coll = request_outfit_collection();
                bool taken = false;
                if (j.coll && copy_ped_to_collection(ped, j.coll)) {
                    remove_collection_item(j.coll, kit);
                    remove_slot_rivals(j.coll, j.stand_in);
                    taken = insert_kit(j.coll, j.stand_in) && load_outfit_collection(j.coll);
                }
                g_npc_guard_dressing = false;
                g_dressing = was;
                if (!taken) {
                    if (j.coll)
                        release_outfit_collection(j.coll);
                    j.coll = 0;
                    j.stand_in = 0;
                }
            }
            g_guard_job = j;
            if (!j.stand_in)
                guard_act(false);
            return; // one NPC at a time
        }
    }
    if (g_guard_tries.size() > 4000)
        g_guard_tries.clear();
    if (g_guard_ped_jobs.size() > 4000)
        g_guard_ped_jobs.clear();
}
} // namespace

void kept_styles_set_npc_guard(bool on) { g_npc_guard = on; }

void kept_styles_tick(const vise::Host& host, double dt)
{
    check_removals();
    inv_probe_tick();
    tick_step("random look panel");
    random_pad_tick(host);
    tick_step("random look");
    face_cam_tick(host, EntityHandle{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)},
                  !g_in_loading);
    mouth_tick(host, EntityHandle{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)},
               !g_in_loading);
    {
        // 0.32.274: hair types in the background, 20 s after the player is there
        static uint64_t player_since = 0;
        const bool has = !g_in_loading && g_player_lo.load(std::memory_order_relaxed) != 0;
        if (!has)
            player_since = 0;
        else if (!player_since)
            player_since = GetTickCount64();
        hair_warm_tick(has && GetTickCount64() - player_since > 20000);
    }
    roll_enforce_tick(EntityHandle{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)},
                      !g_in_loading);
    underwear_tick(host, EntityHandle{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)},
                   !g_in_loading);
    restore_verify_tick(EntityHandle{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)});
    if (g_random_loop.load(std::memory_order_relaxed)) {
        // Not while a shop menu is open or a look is still loading; the first roll comes right after switching on.
        double& since = g_loop_since;
        since += dt;
        const double every = std::max(1, g_random.loop_seconds);
        g_loop_left_ms = static_cast<int>(std::clamp(every - since, 0.0, every) * 1000.0);
        if (since >= every && g_state == Dress::Idle && !shop_menu_open() &&
            !g_random_asked.load(std::memory_order_relaxed)) {
            since = 0.0;
            g_random_asked = true;
        }
    } else {
        g_loop_since = 1e9; // the first roll comes right after switching on
    }
    {
        // Research while the price range is on: every call the game makes about one NPC hairstyle (the first tile
        // of the barbers' NPC tab), from the moment a shop builds its lists.
        static bool watching = false;
        if (const bool want = g_options.developer && g_options.self_test == 12 && npc_style_price_range_on(); want != watching) {
            watching = want;
            watch_item_calls(want ? kWatchedStyle : 0);
            if (want)
                log("watch %08X: price range on, the calls and texts about this NPC hairstyle are written down",
                    kWatchedStyle);
        }
    }
    tick_step("kept styles");
    if (g_state != Dress::Loading)
        shop_ped_off_check();
    if (g_state == Dress::Loading) {
        tick_step("dressing");
        poll_dressing(dt);
        return;
    }
    g_since_save += dt;
    if (g_since_save >= 2.0) {
        g_since_save = 0.0;
        std::lock_guard<SafeMutex> g(g_mutex);
        if (g_dirty) {
            g_dirty = false;
            save_locked();
        }
    }
    flush_preview_line();
    g_since_watch += dt;
    if (g_state == Dress::Settling)
        g_waited += dt;
    if (g_clean_in.load(std::memory_order_relaxed))
        clean_kind_leftovers(EntityHandle{g_player_lo.load(std::memory_order_relaxed),
                                          g_player_hi.load(std::memory_order_relaxed)},
                             purchase_model());
    watch_out_item_tick();
    body_fit_swap_tick();
    if (g_since_watch < 0.5)
        return;
    g_since_watch = 0.0;
    {
        SlowPart t("booked purchase");
        note_booked_purchase();
    }

    // A loading screen or a new player ped means a save was loaded (or the game started): dress again once the
    // game has dressed the player from the inventory and things have been quiet for a few seconds.
    const EntityHandle ped = [&] { SlowPart t("player ped"); return player_ped(host); }();
    const bool loading = [&] { SlowPart t("loading screen"); return loading_screen_active(host); }();
    {
        static bool was_loading = false;
        if (loading && !was_loading)
            random_look_end_at_loading();
        if (!loading && was_loading)
            g_last_kit_ms.store(0, std::memory_order_relaxed); // nothing previewed during the load counts
        was_loading = loading;
        g_in_loading = loading;
        g_loading_now.store(loading, std::memory_order_relaxed);
    }
    if (loading)
        body_fit_early_tick(dt);
    const uint32_t model = [&] { SlowPart t("model"); return ped.valid() ? entity_model(host, ped) : 0; }();
    if (model)
        g_player_model.store(model, std::memory_order_relaxed);
    if (model && body_fit_model_seen(model)) {
        // 0.32.292: a character switch. The mod's own NPC outfit requests kept hair models loaded, so their slots
        // kept the files fitted for the other head (Nico 17:53: many hairstyles broken on Jason after a switch)
        g_switches.fetch_add(1, std::memory_order_relaxed);
        npc_outfits_let_go_all(8000);
    }
    g_player_lo.store(ped.lo, std::memory_order_relaxed);
    g_player_hi.store(ped.hi, std::memory_order_relaxed);
    if (loading && g_shop_list_ms.exchange(0, std::memory_order_relaxed)) {
        g_bought_makeup = 0;
        g_bought_nails = 0;
        log("loading screen: the shop visited before it no longer counts, the looks the game builds now are left as they are");
    }
    if (static int turn = 0; ped.valid() && !loading && ++turn % 4 == 0) {
        // In game only: the price lists are read from the game's items on first use.
        SlowPart t("price entries");
        sync_npc_style_costs(g_options.price_rows);
    }
    if (g_options.outfit_repair && ped.valid() && !loading && model)
        repair_other_characters_outfit(model);
    if (ped.valid() && !loading) {
        // The map cell the player is in (150 m): the shops' ranges of the mod's styles go by it.
        constexpr uint64_t kEntityCoords = 0x6C660BB25792A0F9ull; // ENTITY::GET_ENTITY_COORDS(entity, alive) -> vec3
        vise::NativeCall where;
        where.push_handle({ped.lo, ped.hi});
        where.push_bool(true);
        SlowPart t("position");
        if (host.invoke_native(kEntityCoords, where) == VISE_OK) {
            const vise::Vec3 at = where.return_vec3();
            const auto cx = static_cast<int32_t>(std::floor(at.x / 150.0f)), cy = static_cast<int32_t>(std::floor(at.y / 150.0f));
            const uint32_t cell = (static_cast<uint32_t>(cx) * 73856093u) ^ (static_cast<uint32_t>(cy) * 19349663u) ^ 0x5F3759DFu;
            static uint32_t last = 0;
            if (cell != last && g_options.developer)
                log("dev: player at %.0f %.0f %.0f, map cell %08X", at.x, at.y, at.z, cell);
            last = cell;
            set_player_cell(cell);
        }
    }
    if (g_options.developer) {
        SlowPart t("inventory watch");
        developer_watch_inventory(host, ped, model, loading);
    }
    if (other_mod_changes_look()) {
        // Only what the player asks for by hand; and a word in the shop, at most every five minutes.
        static double since_warning = 1e9;
        since_warning += 0.5;
        if (g_shop_visited.exchange(false) && since_warning > 300.0 && !loading && ped.valid() &&
            (ms_since_last_preview() < kShopQuietMs
                 ? show_shop_hint(host, g_options.mod_name, g_options.other_mod_text, 8.0f)
                 : show_message(host, g_options.mod_name, g_options.other_mod_text, 9.0f, g_log)))
            since_warning = 0.0;
        g_last_ped = ped;
        g_state = Dress::Idle;
        g_retry_at = g_refresh_at = 0.0;
        g_player_dressed = false;
        if (const uint32_t tile = ped.valid() && !loading ? g_remove_asked.exchange(0) : 0)
            remove_styles(host, ped, model, tile);
        else if (const uint32_t hr = ped.valid() && !loading ? g_help_remove_asked.exchange(0) : 0)
            help_remove_styles(host, ped, model, hr);
        else if (ped.valid() && !loading && g_restore_asked.load() && !underwear_busy() && restore_look(ped, model))
            g_restore_asked = false;
        else if (ped.valid() && !loading && g_random_asked.exchange(false))
            apply_random_look(host, ped, model);
        else if (const uint32_t cg = ped.valid() && !loading ? g_clear_asked.exchange(0) : 0)
            clear_style_groups(ped, model, cg);
        else if ((check_random_wait(), g_redress_asked.exchange(false)) && ped.valid() && !loading)
            start_dressing(ped, model, true);
        return;
    }
    if (loading || !ped.valid() || !(ped == g_last_ped)) {
        g_last_ped = ped;
        g_retry_at = 0.0;
        g_refresh_at = 0.0;
        if (g_start_refresh == 0 && loading) {
            g_start_refresh = 1; // the first loading screen of the session
            g_start_wait = 0.0;
        } else if (g_start_refresh == 1 && loading) {
            g_start_wait = 0.0;
        }
        if (g_options.redress_after_load) {
            g_after_load = true;
            g_state = Dress::Settling;
            g_waited = 0.0;
            g_retries_left = kMaxRetries;
        }
        return;
    }
    if (g_retry_at > 0.0) {
        g_retry_at -= 0.5;
        if (g_retry_at <= 0.0) {
            g_retry_at = 0.0;
            start_dressing(ped, model);
            return;
        }
    }
    if (g_refresh_at > 0.0) {
        g_refresh_at -= 0.5;
        if (g_refresh_at <= 0.0) {
            g_refresh_at = 0.0;
            start_dressing(ped, model, true);
            return;
        }
    }
    // Once per session, a while after the first load and outside shops: NPC make-ups and nails the character owns
    // but does not wear leave the inventory, as in the original only one of each is kept (Nico 2026-12-12: 5 or 6
    // older NPC nail pairs still showed the owned tick from before the fix). [Developer] tidy_old_styles=0 off.
    if (g_start_refresh == 2 && g_options.tidy_old_styles && !g_tidied && g_state == Dress::Idle && !shop_menu_open() &&
        use_up_ready()) {
        g_tidy_wait += 0.5;
        const uint32_t inv = model == 0x1545B75Du ? 0xC0000003u : model == 0x3F959856u ? 0xC0000002u : 0;
        if (g_tidy_wait >= 15.0 && inv) {
            g_tidied = true;
            int used = 0, failed = 0, worn = 0;
            for (const AppearanceItem& v : kVirtualStyleKits) {
                if (v.group != StyleGroup::Nails && v.group != StyleGroup::Makeup)
                    continue;
                const uint32_t count = inventory_item_count(inv, v.hash);
                uint64_t guid[2];
                const bool has_guid = inventory_guid_of_item(inv, v.hash, guid);
                if (!count && !has_guid)
                    continue;
                // Nails bought before 0.29.4 sit in slot 6D815602 (the record they borrowed then); the salon's
                // "Remove Polish" and its one-pair purchase only see the nail slot 908CE235, so such a pair could
                // never be taken off. It is used up even when worn; the next pair bought lands in 908CE235.
                if (v.group == StyleGroup::Nails) {
                    uint64_t g_old[2], g_new[2];
                    const bool in_old = inventory_guid_in_slot(inv, v.hash, 0x6D815602u, g_old);
                    const bool in_new = inventory_guid_in_slot(inv, v.hash, 0x908CE235u, g_new);
                    log("tidy: NPC nails %08X: in the old slot 6D815602 %s, in the salon's slot 908CE235 %s, worn %s",
                        v.hash, in_old ? "yes" : "no", in_new ? "yes" : "no", inventory_item_worn(inv, v.hash) ? "yes" : "no");
                    if (in_old && !in_new) {
                        const bool asked = use_up_inventory_item(inv, v.hash);
                        asked ? ++used : ++failed;
                        log("tidy: NPC nails %08X from before 0.29.4: %s", v.hash,
                            asked ? "the game is asked to use them up (buy a pair again to get Remove Polish)"
                                  : "could not be asked");
                        continue;
                    }
                }
                if (inventory_item_worn(inv, v.hash)) {
                    ++worn;
                    continue;
                }
                const bool asked = use_up_inventory_item(inv, v.hash);
                asked ? ++used : ++failed;
                log("tidy: NPC %s %08X is owned but not worn (count %u, guid %s): %s", v.group == StyleGroup::Nails ? "nails" : "make-up",
                    v.hash, count, has_guid ? "yes" : "no", asked ? "the game is asked to use it up" : "could not be asked");
            }
            log("tidy: NPC make-ups and nails of inventory %08X: %d worn kept, %d older ones used up, %d could not be", inv,
                worn, used, failed);
            if (failed)
                notify(Notice::Problem, "tidy-failed",
                       std::to_string(failed) + " old NPC make-ups/nails could not be cleared from the inventory");
            return;
        }
    }
    // The game's start loads a save before the NPC outfits are in memory: the kept styles are in the ped's kit list,
    // but drawn without their models (Nico, 2026-12-11: a load later in the session shows them all). Once every NPC
    // outfit has come, the kept styles are taken off and put on again, once per session.
    if (g_start_refresh == 1 && g_options.start_refresh) {
        g_start_wait += 0.5;
        size_t there = 0;
        if (g_start_wait >= 20.0 && g_state == Dress::Idle && !shop_menu_open() &&
            (npc_outfits_loaded(&there) || g_start_wait >= 90.0)) {
            g_start_refresh = 2;
            std::vector<uint32_t> kits;
            {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (const auto it = g_kept.find(model); it != g_kept.end())
                    kits = it->second;
            }
            filter_by_save(model, kits, false);
            for (uint32_t kit : kits)
                take_style_off_ped(ped, kit);
            log("game start: %zu kept NPC styles of model %08X taken off to be put on again with their models loaded "
                "(%.0f s after the load, %zu NPC styles in the kit store)", kits.size(), model, g_start_wait, there);
            if (g_companion.valid() && entity_model(host, g_companion) == g_companion_model) {
                std::vector<uint32_t> theirs;
                {
                    std::lock_guard<SafeMutex> g(g_mutex);
                    if (const auto it = g_kept.find(g_companion_model); it != g_kept.end())
                        theirs = it->second;
                }
                filter_by_save(g_companion_model, theirs, false);
                for (uint32_t kit : theirs)
                    take_style_off_ped(g_companion, kit);
                g_companion_due = GetTickCount64() + 3000;
                g_companion_tries = 1;
                log("game start: %zu kept NPC styles of the other character (model %08X) taken off as well",
                    theirs.size(), g_companion_model);
            }
            if (!kits.empty())
                g_retry_at = 1.5;
            return;
        }
    }
    if (g_take_off_now) {
        g_take_off_now = false;
        g_dressing = true;
        for (uint32_t kit : g_take_off)
            take_style_off_ped(ped, kit);
        g_dressing = false;
        g_take_off.clear();
    }
    if (const uint32_t tile = g_remove_asked.exchange(0)) {
        remove_styles(host, ped, model, tile);
        return;
    }
    if (const uint32_t hr = g_help_remove_asked.exchange(0)) {
        help_remove_styles(host, ped, model, hr);
        return;
    }
    if (g_restore_asked.load() && !underwear_busy() && restore_look(ped, model)) {
        g_restore_asked = false;
        return;
    }
    if (g_random_asked.exchange(false)) {
        apply_random_look(host, ped, model);
        return;
    }
    if (const uint32_t cg = g_clear_asked.exchange(0)) {
        clear_style_groups(ped, model, cg);
        return;
    }
    check_random_wait();
    if (g_redress_asked.exchange(false)) {
        start_dressing(ped, model, true);
        return;
    }
    // The game dressed the player from the inventory, which does not hold the kept NPC styles: put them back on
    // once the shop (if any) has stopped previewing.
    if (g_player_dressed.load(std::memory_order_relaxed) && g_options.redress_after_load) {
        if (g_state != Dress::Settling || g_waited > kSettleSeconds - kAfterDressSeconds) {
            g_state = Dress::Settling;
            g_waited = kSettleSeconds - kAfterDressSeconds;
        }
        g_player_dressed = false;
    }
    {
        // convert probe (0.32.107): put a kit with a converted model on, log after 3 and 7 s whether it streamed in
        // and stayed on, then put everything back
        static uint32_t probe_kit = 0;
        static bool probe_was_worn = false;
        static double probe_t = 0.0, probe_check = 0.0;
        if ((probe_check += dt) >= 2.0 && !probe_kit && g_state == Dress::Idle) {
            probe_check = 0.0;
            const size_t slash = g_file.find_last_of(L"\\/");
            body_fit_stream_test(slash == std::wstring::npos ? std::wstring() : g_file.substr(0, slash + 1));
            if (const uint32_t kit = body_fit_probe_begin(slash == std::wstring::npos ? std::wstring() : g_file.substr(0, slash + 1))) {
                std::vector<uint32_t> worn, parts;
                probe_was_worn = ped_worn_kits(ped, worn, parts) && std::find(worn.begin(), worn.end(), kit) != worn.end();
                if (probe_was_worn)
                    take_style_off_ped(ped, kit);
                g_put_on_extra.push_back(kit);
                probe_kit = kit;
                probe_t = double(GetTickCount64() + 5000);
                log("convert probe: kit %08X put on (was worn: %s)", kit, probe_was_worn ? "yes" : "no");
                start_dressing(ped, model, true);
                return;
            }
        }
        if (probe_kit && GetTickCount64() >= static_cast<uint64_t>(probe_t)) {
            {
                body_fit_probe_log("after the look load");
                std::vector<uint32_t> worn, parts;
                const bool on = ped_worn_kits(ped, worn, parts) && std::find(worn.begin(), worn.end(), probe_kit) != worn.end();
                log("convert probe: kit %08X %s on the player after the look load (%zu kits worn)", probe_kit, on ? "IS" : "is NOT", worn.size());
                body_fit_probe_end(probe_kit);
                take_style_off_ped(ped, probe_kit);
                if (probe_was_worn)
                    g_put_on_extra.push_back(probe_kit);
                log("convert probe: done, kit %s", probe_was_worn ? "put on again with the normal fit" : "taken off again");
                probe_kit = 0;
                start_dressing(ped, model, true);
                return;
            }
        }
    }
    {
        // body fit: styles made for the other body pointed at this body's model; worn ones go off and on again
        static std::vector<uint32_t> due;
        for (uint32_t kit : body_fit_tick(ped, model, dt))
            if (std::find(due.begin(), due.end(), kit) == due.end())
                due.push_back(kit);
        if (!due.empty() && g_state == Dress::Idle && !shop_menu_open() && ms_since_last_preview() >= 6000) {
            for (uint32_t kit : due)
                take_style_off_ped(ped, kit);
            g_put_on_extra.insert(g_put_on_extra.end(), due.begin(), due.end());
            log("body fit: %zu worn styles taken off to be put on again with the model for this body", due.size());
            due.clear();
            start_dressing(ped, model, true);
            return;
        }
    }
    {
        // 0.32.184: styles holding slots still converted for the other body (both characters wore the same
        // style at a switch) go off until the slots have their own files again, then on again.
        // 0.32.360 (Nico 23:38-00:09, NPC Hairstyle 559 kept the male shape on Lucia through restarts and hot
        // reloads): the parked style is a KEPT style, and the dressing right after the take-off put every kept
        // style back into the same look ("dressing step: style AC80C910" in the same second, "wears: ... AC80C910"
        // 5 s later), so it never left the ped and the game never let go of its 21 slots. Parked styles are now
        // left out of the kept list until the slots are free (set_parked / filter_by_save).
        static std::vector<uint32_t> parked;
        static uint64_t parked_at = 0, looked = 0;
        static uint32_t parked_model = 0;
        static std::unordered_map<uint32_t, int> park_tries;
        const uint64_t now = GetTickCount64();
        if (!parked.empty() && (parked_model != model || g_in_loading || shop_menu_open())) {
            // a switch, a load or a shop meanwhile: the look check puts the style back like any missing kept style
            log("body fit: parking of %zu styles ended early (%s)", parked.size(), parked_model != model ? "character switch" : g_in_loading ? "loading" : "shop");
            set_parked(parked_model, {});
            parked.clear();
        }
        if (g_state == Dress::Idle && !shop_menu_open() && !g_in_loading && ms_since_last_preview() >= 6000) {
            if (parked.empty() && now - looked > 3000) {
                looked = now;
                // 0.32.219: at most 3 times per style and session (a slot an NPC nearby keeps loaded never frees)
                static uint32_t tries_of_switch = 0;
                if (tries_of_switch != g_switches.load(std::memory_order_relaxed)) {
                    tries_of_switch = g_switches.load(std::memory_order_relaxed);
                    park_tries.clear(); // 0.32.292: per switch, not per session
                }
                parked.clear();
                for (uint32_t kit : body_fit_stuck_kits(ped))
                    if (park_tries[kit]++ < 3)
                        parked.push_back(kit);
                if (!parked.empty()) {
                    parked_at = now;
                    parked_model = model;
                    set_parked(model, parked);
                    for (uint32_t kit : parked) {
                        take_style_off_ped(ped, kit);
                        npc_outfit_let_go(kit, 12000); // 0.32.235: the mod's own outfit request held the slot loaded
                    }
                    g_take_off.insert(g_take_off.end(), parked.begin(), parked.end());
                    log("body fit: %zu worn styles (first %08X) still show the old shape: off until the game let go of their models (%s)",
                        parked.size(), parked[0], body_fit_stuck_text().c_str());
                    start_dressing(ped, model, true);
                    return;
                }
            } else if (!parked.empty() && now - parked_at > 2500 && (!body_fit_any_stuck() || now - parked_at > 15000)) {
                const bool stuck = body_fit_any_stuck();
                g_put_on_extra.insert(g_put_on_extra.end(), parked.begin(), parked.end());
                log("body fit: %zu styles put on again after %.1f s (%s)", parked.size(), double(now - parked_at) / 1000.0,
                    stuck ? ("some slots still busy: " + body_fit_stuck_text()).c_str() : "fitted files in");
                if (!stuck)
                    for (uint32_t kit : parked)
                        park_tries.erase(kit); // it worked: a later conversion of the style may park it again
                set_parked(parked_model, {});
                parked.clear();
                looked = now;
                start_dressing(ped, model, true);
                return;
            }
        }
    }
    {
        // 0.32.360 (Nico 23:39 "also Jason in the wheel"): the same for the other character's ped standing by. Their
        // kept styles stream the files fitted for them (body_fit g_comp), but a slot the game loaded first, or a
        // file fitted anew in this session, kept the old shape for good: nothing ever took the style off that ped.
        static std::vector<uint32_t> cparked;
        static uint64_t cparked_at = 0, clooked = 0;
        static uint32_t cmodel = 0;
        static std::unordered_map<uint32_t, int> ctries;
        static uint32_t ctries_of_switch = 0;
        const uint64_t now = GetTickCount64();
        const bool comp_ok = g_companion.valid() && g_companion_model && g_companion_model != model &&
                             entity_model(host, g_companion) == g_companion_model;
        if (!cparked.empty() && (!comp_ok || cmodel != g_companion_model || g_in_loading)) {
            set_parked(cmodel, {});
            cparked.clear();
        }
        if (ctries_of_switch != g_switches.load(std::memory_order_relaxed)) {
            ctries_of_switch = g_switches.load(std::memory_order_relaxed);
            ctries.clear();
        }
        if (comp_ok && g_state == Dress::Idle && !shop_menu_open() && !g_in_loading && !g_companion_due) {
            if (cparked.empty() && now - clooked > 3000) {
                clooked = now;
                std::vector<uint32_t> theirs;
                {
                    std::lock_guard<SafeMutex> g(g_mutex);
                    if (const auto it = g_kept.find(g_companion_model); it != g_kept.end())
                        theirs = it->second;
                }
                {
                    std::vector<uint32_t> on, parts;
                    if (ped_worn_kits(g_companion, on, parts))
                        for (uint32_t k : on)
                            if (std::find(theirs.begin(), theirs.end(), k) == theirs.end())
                                theirs.push_back(k);
                }
                for (uint32_t kit : body_fit_companion_stuck_kits(theirs))
                    if (ctries[kit]++ < 3)
                        cparked.push_back(kit);
                if (!cparked.empty()) {
                    cparked_at = now;
                    cmodel = g_companion_model;
                    set_parked(cmodel, cparked);
                    for (uint32_t kit : cparked) {
                        take_style_off_ped(g_companion, kit);
                        npc_outfit_let_go(kit, 12000);
                    }
                    g_take_off.insert(g_take_off.end(), cparked.begin(), cparked.end());
                    log("body fit: %zu styles of the other character's ped (first %08X) still show the old shape: off until the game let go of their models",
                        cparked.size(), cparked[0]);
                    start_dressing(g_companion, g_companion_model, true);
                    return;
                }
            } else if (!cparked.empty() && now - cparked_at > 2500 && (!body_fit_companion_any_stuck() || now - cparked_at > 15000)) {
                const bool stuck = body_fit_companion_any_stuck();
                log("body fit: the other character's %zu styles are put on again after %.1f s (%s)", cparked.size(),
                    double(now - cparked_at) / 1000.0, stuck ? "some slots still busy" : "fitted files in");
                if (!stuck)
                    for (uint32_t kit : cparked)
                        ctries.erase(kit);
                set_parked(cmodel, {});
                // back on in this dressing (a style that is not on the kept list would stay off otherwise)
                g_put_on_extra.insert(g_put_on_extra.end(), cparked.begin(), cparked.end());
                cparked.clear();
                clooked = now;
                start_dressing(g_companion, g_companion_model, true);
                portrait_refresh_redraw(1);
                return;
            }
        }
    }
    {
        // 0.32.235: the other character's kept styles (the companion beside the played one) stream their own
        // character's converted files
        static uint64_t comp_at = 0;
        const uint64_t now = GetTickCount64();
        if (now - comp_at > 5000) {
            comp_at = now;
            const uint32_t other = model == kJasonModel ? kLuciaModel : model == kLuciaModel ? kJasonModel : 0;
            std::vector<uint32_t> mine, theirs;
            {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (auto it = g_kept.find(model); it != g_kept.end())
                    mine = it->second;
                if (auto it = g_kept.find(other); other && it != g_kept.end())
                    theirs = it->second;
            }
            // 0.32.368 (Nico 01:43, wheel picture: Jason with long braids sitting wrong): the other character
            // wore a style that is not on the kept list (female box braids 8722E103 from their inventory, booked
            // by a saved random look), so nothing asked for the files fitted for them. What their ped really
            // wears counts as well.
            if (g_companion.valid() && g_companion_model == other) {
                std::vector<uint32_t> on, parts;
                if (ped_worn_kits(g_companion, on, parts))
                    g_companion_worn = std::move(on);
            } else if (g_companion_model != other) {
                g_companion_worn.clear();
            }
            for (uint32_t k : g_companion_worn)
                if (std::find(theirs.begin(), theirs.end(), k) == theirs.end())
                    theirs.push_back(k);
            body_fit_set_companion_kits(theirs, mine);
            if (body_fit_companion_refit() && g_companion.valid() && !g_companion_due) {
                g_companion_due = now + 500;
                g_companion_tries = std::max(g_companion_tries, 1);
            }
        }
    }
    {
        // 0.32.219: in a shop the parking above is off, so a style shown in the preview kept the OLD shape after
        // its repair / conversion finished (Nico 23:27: "the new versions are not put on the shop ped"). The held
        // styles come off the preview; once the game let go of the slots (or after 8 s) the menu hops off the tile
        // and back, and the shop shows the style anew with the new file. At most twice per style and session.
        static std::vector<uint32_t> held;
        static uint64_t held_at = 0, looked = 0;
        static std::unordered_map<uint32_t, int> tries;
        const uint64_t now = GetTickCount64();
        static uint32_t tries_of_switch = 0;
        if (tries_of_switch != g_switches.load(std::memory_order_relaxed)) {
            tries_of_switch = g_switches.load(std::memory_order_relaxed);
            tries.clear(); // 0.32.292: per switch, not per session
        }
        if (!shop_menu_open() || g_in_loading) {
            held.clear();
        } else if (held.empty()) {
            if (g_state == Dress::Idle && now - looked > 1000 && ms_since_last_preview() >= 1500) {
                looked = now;
                for (uint32_t kit : body_fit_stuck_kits(ped))
                    if (tries[kit] < 2) {
                        ++tries[kit];
                        held.push_back(kit);
                    }
                if (!held.empty()) {
                    held_at = now;
                    for (uint32_t kit : held) {
                        take_style_off_ped(ped, kit);
                        npc_outfit_let_go(kit, 6000);
                    }
                    log("body fit: the shop preview holds %zu styles whose file was fitted anew (first %08X): taken off "
                        "the preview, shown again once the new file is in", held.size(), held[0]);
                }
            }
        } else if (now - held_at > 1200 && (!body_fit_any_stuck() || now - held_at > 8000)) {
            log("body fit: shop preview shown again (%s)", body_fit_any_stuck() ? "some slots still busy" : "new files in");
            held.clear();
            looked = now;
            menu_rehop();
        }
    }
    watch_shop_ped();
    tied_hair_tick(ped, model);
    if (!g_in_loading)
        base_face_tick(ped, model);
    if (!g_in_loading)
        npc_guard_tick(host, ped, model);
    // A ped the scripts dress that is not the player's own model is not a shop's copy of the player (the other
    // character standing by, a companion): its look is not the mod's.
    if (const EntityHandle other = shop_ped(); other.valid() && model) {
        const uint32_t theirs = entity_model(host, other);
        if (theirs && theirs != model) {
            g_other_ped_ms.store(0, std::memory_order_relaxed);
            // The other character (standing by, called over): the game dresses them from their inventory like the
            // player after a load, without the NPC styles. Their own kept styles are put on once per ped.
            static EntityHandle dressed{};
            if (g_options.companion_look && (theirs == 0x1545B75Du || theirs == 0x3F959856u) && !(other == dressed)) {
                dressed = other;
                g_companion = other;
                g_companion_model = theirs;
                g_companion_due = GetTickCount64() + 3000;
                g_companion_tries = 2;
                char v[64];
                std::snprintf(v, sizeof v, "%llX %llX %X", (unsigned long long)other.lo, (unsigned long long)other.hi, theirs);
                SetEnvironmentVariableA("EXTENDEDSHOPS_COMPANION", v); // 0.32.362: known again after a hot reload
            }
            log("a ped the scripts dressed has another model than the player (%08X, the player %08X): not a shop's "
                "copy of the player, left alone", theirs, model);
        }
    }
    {
        std::vector<uint32_t> old_ones;
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            if (!g_use_up.empty() && GetTickCount64() >= g_use_up_ms && g_use_up_model == model)
                old_ones.swap(g_use_up);
            else if (!g_use_up.empty() && g_use_up_model != model)
                g_use_up.clear();
        }
        const uint32_t inv = model == 0x1545B75Du ? 0xC0000003u : model == 0x3F959856u ? 0xC0000002u : 0;
        for (uint32_t kit : old_ones) {
            const uint32_t had = inv ? inventory_item_count(inv, kit) : 0;
            // Not used up by the mod: the game's native takes a record, not an instance id, and the call of
            // 0.27.54 with the wrong argument stopped the game (2026-12-11 21:40).
            const bool used = false;
            g_dressing = true;
            take_style_off_ped(ped, kit);
            g_dressing = false;
            log("NPC make-up or nails %08X replaced by a newer purchase: inventory held %u, %s (now %u), taken off the player", kit,
                had, used ? "used up like the barber's remove does" : had ? "left in the inventory" : "nothing to use up",
                inv ? inventory_item_count(inv, kit) : 0);
        }
    }
    {
        // A make-up the shop's remove used up: the shop's script takes its own styles out of its looks by their
        // outfit, which an NPC style has none of, so the style stayed in the look the menu compares a purchase
        // with (preview of 2026-12-11 22:31:47 still held it; buying it again was refused). The same steps as the
        // mod's own remove tiles: off the player, off the shop's ped, out of the character's stored outfit.
        std::vector<uint32_t> used;
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            used.swap(g_used_up);
        }
        if (!used.empty()) {
            g_dressing = true;
            const EntityHandle other = shop_ped();
            uint32_t who = 0, outfit = 0;
            const uint32_t stored = stored_outfit_of_player(&who, &outfit);
            for (uint32_t kit : used) {
                take_style_off_ped(ped, kit);
                if (other.valid() && !(other == ped))
                    take_style_off_ped(other, kit);
                if (stored)
                    remove_collection_item(stored, kit);
                {
                    std::lock_guard<SafeMutex> g(g_preview_mutex);
                    g_previewed_ms.erase(kit);
                }
                log("NPC style %08X used up by the shop's remove: taken off the player%s, %s", kit,
                    other.valid() && !(other == ped) ? " and the shop's own ped" : "",
                    stored ? "taken out of the character's stored outfit" : "the character's stored outfit is not known");
            }
            g_dressing = false;
            g_chair_check_at = GetTickCount64() + 1200;
        }
    }
    {
        // In passes 0.7 s apart (the game works its inventory requests off between frames): first the older ones
        // of the kind are marked not worn, then, once none of them is, the one bought last is marked worn.
        uint32_t mark = 0;
        int pass = 0;
        {
            std::lock_guard<SafeMutex> g(g_mutex);
            if (g_mark_kit && GetTickCount64() >= g_mark_ms) {
                if (g_mark_model == model) {
                    mark = g_mark_kit;
                    pass = ++g_mark_pass;
                    g_mark_ms = GetTickCount64() + 700;
                } else {
                    g_mark_kit = 0;
                }
            }
        }
        const uint32_t inv = model == 0x1545B75Du ? 0xC0000003u : model == 0x3F959856u ? 0xC0000002u : 0;
        if (AppearanceItem a{}; mark && inv && describe(mark, a)) {
            int others = 0;
            // The older ones of the kind leave the inventory, as the game's own styles do at a purchase (they
            // stayed owned: small tick on the tile, not selectable; Nico's screenshot of 2026-12-11 23:16). Used
            // up with the game's own call. Since 0.29.4 every NPC nail pair sits in the salon's nail slot (one pair of
            // all nails, as in the original), so pages 18 and 19 replace each other too.
            if (use_up_ready() && pass == 1) {
                int gone = 0, kept_owned = 0;
                for (const AppearanceItem& other : kVirtualStyleKits)
                    // 0.32.215: count > 0 only - a style used up keeps its guid at count 0, and every purchase asked
                    // the game to use up all of them again (151 calls at 23:12:24, the tile's tick did not follow)
                    if (other.group == a.group && other.hash != mark && inventory_item_count(inv, other.hash) > 0) {
                        log("NPC make-up or nails, pass 1: %08X is still owned, the game is asked to use it up (%08X was bought after it)",
                            other.hash, mark);
                        const bool asked = use_up_inventory_item(inv, other.hash);
                        asked ? ++gone : ++kept_owned;
                    }
                log("NPC make-up or nails, pass 1: %d older ones of the kind used up, %d could not be", gone, kept_owned);
                if (kept_owned)
                    notify(Notice::Problem, "tidy-failed", "The old make-up/nails could not be cleared from the inventory");
            }
            for (const AppearanceItem& other : kVirtualStyleKits)
                if (other.group == a.group && other.hash != mark && inventory_item_worn(inv, other.hash)) {
                    int64_t answer = 0;
                    const TakeOff t = take_off_inventory_item(inv, other.hash, &answer);
                    log("NPC make-up or nails, pass %d: %08X is marked worn in the inventory, asked to be not worn (%s, the game answered %lld); %08X was bought after it",
                        pass, other.hash, t == TakeOff::Asked ? "asked" : "not asked", static_cast<long long>(answer), mark);
                    ++others;
                }
            // Off the player too: every other NPC style of the kind the ped itself wears (several were seen at once,
            // Nico 2026-12-11 22:13), whether the kept list knows it or not.
            if (std::vector<uint32_t> on, parts; pass == 1 && ped_worn_kits(ped, on, parts)) {
                int taken = 0;
                for (const AppearanceItem& other : kVirtualStyleKits)
                    if (other.group == a.group && other.hash != mark &&
                        std::find(on.begin(), on.end(), other.hash) != on.end()) {
                        g_dressing = true;
                        take_style_off_ped(ped, other.hash);
                        g_dressing = false;
                        ++taken;
                    }
                log("NPC make-up or nails, pass 1: %d older ones of the kind taken off the player (%08X stays, the player %s it)",
                    taken, mark, std::find(on.begin(), on.end(), mark) != on.end() ? "wears" : "does not wear");
            }
            const bool worn = inventory_item_worn(inv, mark);
            int64_t answer = -1;
            bool asked = false;
            if (!others && !worn && inventory_item_count(inv, mark))
                asked = put_on_inventory_item(inv, mark, &answer);
            log("NPC make-up or nails, pass %d: %08X bought last is %s in the inventory, %d older ones still worn%s (the game answered %lld)",
                pass, mark, worn ? "marked worn" : "not marked worn", others, asked ? ", asked to be worn" : "",
                static_cast<long long>(answer));
            if ((worn && !others) || pass >= 8) {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (g_mark_kit == mark)
                    g_mark_kit = 0;
            }
        }
    }
    if (g_store_due && GetTickCount64() >= g_store_due && g_state == Dress::Idle && !shop_menu_open()) {
        g_store_due = 0;
        store_players_look(ped, model);
    }
    if (g_in_loading) {
        SetEnvironmentVariableA("EXTENDEDSHOPS_COMPANION", nullptr); // a load: that ped is gone
    } else if (static bool tried = false; !tried && g_hot_reload && model && !g_companion.valid()) {
        // 0.32.362 (Nico 01:21: Jason still wrong in the wheel after Lucia was fixed): after a hot reload the other
        // character's ped was unknown (it is learned when the scripts dress it), so neither their kept styles nor
        // their wheel portrait were looked after for the rest of the session
        tried = true;
        char v[64] = {};
        unsigned long long lo = 0, hi = 0;
        unsigned m = 0;
        EntityHandle h{};
        if (GetEnvironmentVariableA("EXTENDEDSHOPS_COMPANION", v, sizeof v) && std::sscanf(v, "%llX %llX %X", &lo, &hi, &m) == 3)
            h = EntityHandle{lo, hi};
        if (!h.valid() || !m || entity_model(host, h) != m) {
            // nothing remembered (the build before did not): the game's partner ped, if it is the other character
            h = portrait_partner_ped(host);
            m = h.valid() ? entity_model(host, h) : 0;
            if (m != 0x1545B75Du && m != 0x3F959856u)
                m = 0;
        }
        {
            if (h.valid() && m && m != model && entity_model(host, h) == m) {
                g_companion = h;
                g_companion_model = m;
                g_companion_due = GetTickCount64() + 3000;
                g_companion_tries = 1;
                log("hot reload: the other character's ped (model %08X) is known again: their kept styles and wheel portrait are looked after", m);
            }
        }
    }
    {
        // 0.32.290: a kept style of the other character came back into the kit store after it had left (the body
        // fit gives an NPC outfit back for a slot swap, an NPC nearby that brought it went away): the ped standing
        // by wore it meanwhile without its model (Nico 17:59: Lucia bald beside Jason after a game start, in the
        // world and in the wheel, until he switched to her; log 17:58:04 her hair 062C9306 left the store with
        // the outfit given back for Jason's parked style, 17:58:12 it came back, nothing dressed her again).
        std::vector<uint32_t> back;
        {
            std::lock_guard<SafeMutex> g(g_kit_back_mutex);
            back.swap(g_kit_back);
        }
        if (!back.empty() && g_companion.valid() && g_companion_model && g_companion_model != model) {
            std::vector<uint32_t> theirs;
            {
                std::lock_guard<SafeMutex> g(g_mutex);
                if (const auto it = g_kept.find(g_companion_model); it != g_kept.end())
                    theirs = it->second;
            }
            uint32_t hit = 0;
            for (uint32_t kit : back)
                if (std::find(theirs.begin(), theirs.end(), kit) != theirs.end()) {
                    hit = kit;
                    break;
                }
            if (hit && entity_model(host, g_companion) == g_companion_model) {
                const uint64_t due = GetTickCount64() + 1500;
                if (!g_companion_due || g_companion_due > due)
                    g_companion_due = due;
                g_companion_tries = std::max(g_companion_tries, 1);
                log("kept NPC style %08X of the other character (model %08X) is back in the kit store: their look is "
                    "loaded again in a moment", hit, g_companion_model);
            }
        }
    }
    if (g_companion_due && GetTickCount64() >= g_companion_due && g_state == Dress::Idle) {
        g_companion_due = --g_companion_tries > 0 ? GetTickCount64() + 20000 : 0;
        if (entity_model(host, g_companion) == g_companion_model) {
            log("the other character's ped (model %08X): their own kept NPC styles are put on", g_companion_model);
            {
                // 0.32.366: what that ped wears, with each kit's models (which file its slots stream decides its shape)
                std::vector<uint32_t> on, parts;
                if (ped_worn_kits(g_companion, on, parts)) {
                    std::string line;
                    char w[64];
                    for (uint32_t kit : on) {
                        const std::vector<uint64_t> models = body_fit_kit_models(kit);
                        if (models.empty())
                            continue;
                        std::snprintf(w, sizeof w, " %08X", kit);
                        line += w;
                        for (uint64_t m : models) {
                            std::snprintf(w, sizeof w, ":%016llX", (unsigned long long)m);
                            line += w;
                        }
                        if (line.size() > 150) {
                            log("the other character's ped wears (kit:models):%s", line.c_str());
                            line.clear();
                        }
                    }
                    log("the other character's ped wears (kit:models, %zu kits):%s", on.size(), line.c_str());
                }
            }
            g_dress_why = "companion";
            start_dressing(g_companion, g_companion_model, true);
            portrait_refresh_redraw(1); // same kit list as before: the wheel would not draw it again by itself
            return;
        }
        log("the other character's ped (model %08X) is gone: nothing put on", g_companion_model);
    }
    if (g_state == Dress::Settling && g_waited >= kSettleSeconds && shop_menu_open())
        g_waited = kSettleSeconds - kAfterDressSeconds; // still in a shop: wait until it is quiet
    if (g_state == Dress::Settling && g_waited >= kSettleSeconds) {
        // After a load the save's own NPC styles are in the inventory, but the game dressed the player before
        // their kits were streamed in (hair colours, face tattoos): have the look loaded again.
        g_state = Dress::Idle;
        const bool after_load = g_after_load;
        g_after_load = false;
        g_dress_why = after_load ? "after-load" : nullptr;
        start_dressing(ped, model, after_load);
        if (after_load)
            g_refresh_at = kSecondRefreshSeconds;
        return;
    }
    // Nothing announced it, but the game may have dressed the player anyway: look.
    g_since_look_check += 0.5;
    if (const uint64_t at = g_chair_check_at.load(); at && GetTickCount64() >= at && g_state == Dress::Idle) {
        g_chair_check_at = 0;
        if (const uint32_t missing = missing_kept_style(ped, model)) {
            log("the shop dressed the player again without kept NPC style %08X (after its remove or a purchase): "
                "put back at once", missing);
            g_dress_why = "taken-off";
            start_dressing(ped, model);
            return;
        }
    }
    // Styles a remove tile took off are back on the look: off again. Not while a shop previews, and not for ever
    // should the look not take it.
    if (g_options.developer) {
        static int dumped = 0;
        static double since_dump = 0.0;
        since_dump += 0.5;
        if (dumped < 2 && since_dump >= 8.0) {
            since_dump = 0.0;
            ++dumped;
            std::vector<uint32_t> on, parts;
            const bool ok = ped_worn_kits(ped, on, parts);
            std::string line;
            char word[16];
            for (uint32_t kit : on) {
                std::snprintf(word, sizeof word, " %08X", kit);
                line += word;
            }
            line += " | parts";
            for (uint32_t kit : parts) {
                std::snprintf(word, sizeof word, " %08X", kit);
                line += word;
            }
            log("dev: the player wears (%s, %zu kits, %zu parts)", ok ? "read" : "not readable", on.size(),
                parts.size());
            for (size_t i = 0; i < line.size(); i += 162)
                log("dev: wears:%s", line.substr(i, 162).c_str());
        }
    }
    watch_removal(ped);
    if (g_verify_at && GetTickCount64() >= g_verify_at) {
        g_verify_at = 0;
        missing_kept_style(ped, model);
    }
    if (g_options.developer && g_options.self_test) {
        run_self_test(host, ped, model);
        if (g_state != Dress::Idle)
            return;
    }
    // Styles a remove tile took off stay off, in a shop too: its menu puts the look from before back on when the
    // player leaves a list. Not the style the shop is previewing right now (the player may want it back).
    // The shop's ped lost a style after the script put it back on: its look is loaded again, so that what is left
    // of the style (a hairstyle's stubble on the scalp) goes too and the ped looks like the tile's preview.
    if (g_shop_ped_refresh && (g_state == Dress::Idle || g_state == Dress::Settling)) {
        g_shop_ped_refresh = false;
        if (const EntityHandle other = shop_ped(); other.valid() && !(other == ped)) {
            log("the shop's own ped: its look is loaded again without the removed styles");
            start_dressing(other, model, true);
            return;
        }
    }
    static uint64_t off_checked = 0;
    if (g_state == Dress::Idle && GetTickCount64() - off_checked >= 300) {
        off_checked = GetTickCount64();
        SlowPart t("off check");
        static int logged = 0;
        const bool in_shop = ms_since_last_preview() < kShopQuietMs;
        const uint32_t previewed = in_shop ? last_previewed_kit() : 0;
        g_dressing = true;
        for (uint32_t kit : off_styles_worn(ped, model)) {
            if (kit == previewed)
                continue;
            take_style_off_ped(ped, kit); // the ped's list shows it a moment later
            if (logged < 40 && ++logged)
                log("style %08X taken off by a remove tile was on the player again%s: taken off", kit,
                    in_shop ? " (in a shop)" : "");
        }
        g_dressing = false;
    }
    if (g_state != Dress::Idle || g_retry_at > 0.0 || g_look_check_off || g_kit_probe_running || !g_options.redress_after_load ||
        g_since_look_check < kLookCheckSeconds || shop_menu_open() || remove_tile_shown())
        return;
    // 0.32.191: right after a shop menu closes the ped still wears the last preview until the game dresses it back;
    // a re-dress then copied the preview make-up for good (Nico 2026-12-12 19:41)
    if (ms_since_last_preview() < 6000)
        return;
    g_since_look_check = 0.0;
    SlowPart t("look check");
    const uint32_t missing = missing_kept_style(ped, model);
    const bool just_dressed = g_just_dressed;
    g_just_dressed = false;
    if (!missing) {
        g_look_strikes = 0;
        g_went_on = true;
        return;
    }
    if (just_dressed)
        g_went_on = true; // the game took the look with the style in it
    if (body_fit_style_missing(missing)) {
        log("kept NPC style %08X: converted model did not load, dressed again with the normal fit", missing);
        g_dress_why = "taken-off";
        start_dressing(ped, model);
        return;
    }
    if (note_look_fight(missing))
        return;
    if (just_dressed && ++g_look_strikes >= kLookCheckStrikes) {
        g_look_check_off = true;
        log("kept NPC style %08X still reads as missing right after dressing: look check off for this session",
            missing);
        return;
    }
    log("kept NPC style %08X is no longer on the player", missing);
    g_dress_why = "taken-off";
    start_dressing(ped, model);
}

bool describe_style(uint32_t key, AppearanceItem& out) { return describe(key, out); }

void kept_styles_redress_now() { g_redress_asked = true; }
void kept_styles_shop_changed_look() { g_chair_check_at = GetTickCount64() + 1500; }
void kept_styles_set_report_keys(uint16_t pad, int key)
{
    g_random.pad_report = pad;
    g_random.report_key = key;
}
void kept_styles_set_random(const RandomLookOptions& o)
{
    g_random = o;
    // 0.32.259: only a changed start style counts (this is called again on every menu setting; the panel's style and
    // its rows stayed reset to the ini's before)
    static int applied = -1;
    const int st = std::clamp(o.style, 0, static_cast<int>(RandomStyle::Count) - 1);
    if (st != applied) {
        applied = st;
        g_random_style = st;
        if (g_style_loaded_for != st)
            apply_style_preset(st);
    }
}
// 0.32.259: [Random] style_settings = custom,tattoos,face,piercings,makeup,grill,theme (the rows below "Style")
void kept_styles_set_style_settings(int style, const std::string& text)
{
    int c = 0, rnd = 0;
    StyleSettings v;
    if (std::sscanf(text.c_str(), "%d,%d,%d,%d,%d,%d,%d,%d", &c, &v.tattoos, &v.face, &v.piercings, &v.makeup, &v.grill, &v.theme, &rnd) < 7)
        return;
    g_style_random = rnd != 0;
    g_style_set = v;
    g_style_custom = c != 0;
    g_style_loaded_for = style;
}
std::string kept_styles_take_style_settings_change()
{
    if (!g_style_set_change.exchange(0))
        return {};
    return std::to_string(g_random_style.load()) + ";" + style_settings_text();
}

const char* random_what_name(RandomWhat w)
{
    switch (w) {
    case RandomWhat::All: return "everything";
    case RandomWhat::Hair: return "hair";
    case RandomWhat::HairColour: return "hair color";
    case RandomWhat::BeardColour: return "beard color";
    case RandomWhat::Tattoos: return "tattoos";
    case RandomWhat::Piercings: return "piercings";
    case RandomWhat::Makeup: return "makeup";
    case RandomWhat::Beard: return "beard";
    case RandomWhat::Grillz: return "grillz";
    default: return "?";
    }
}
void kept_styles_random_look()
{
    if (!g_random_on.load())
        kept_styles_random_mode(true); // rolls too
    else
        g_random_asked = true;
}

void set_random_loop(bool on, bool from_pad)
{
    if (on == g_random_loop.load() && (!on || g_random_on.load()))
        return; // also the menu's own echo of a state set from here
    if (on && !g_random_on.load()) {
        g_random_on = true;
        g_restore_asked = false;
    }
    g_random_loop = on;
    log("random look loop %s (every %d s)%s", on ? "on" : "off", std::max(1, g_random.loop_seconds),
        from_pad ? " on the controller" : "");
    if (g_random_state_changed)
        g_random_state_changed(g_random_on.load(), on);
}

void kept_styles_random_loop(bool on) { set_random_loop(on, false); }

void kept_styles_open_panel()
{
    g_random.panel = true;
    g_panel_hidden = false;
    g_menu_cursor = 0; // 0.32.274 (Nico): opening always starts on the first button
    if (!g_random_on.load())
        kept_styles_random_mode(true);
}

void kept_styles_random_mode(bool on)
{
    if (on == g_random_on.load())
        return;
    g_random_on = on;
    if (on) {
        g_panel_hidden = false; // Nico: the panel is back each time random mode goes on
        g_menu_cursor = 0; // 0.32.274 (Nico): opening always starts on the first button
        g_no_store = true;
        g_history.clear();
        g_history_pos = 0;
        g_forced.reset();
        if (g_random.underwear_auto)
            g_underwear_want = 1;
        g_restore_asked = false;
        g_random_asked = true; // the backup is taken right before this roll
    } else {
        g_random_loop = false;
        g_random_asked = false;
        g_restore_asked = true;
        // 0.32.134 (Nico 15:52): leaving in underwear kept it on: the clothes always come back first
        if (g_underwear_on || g_uw_choice.load() >= 0) {
            g_uw_choice = -1;
            g_uw_apply_at = 0;
            g_underwear_want = 0;
        }
    }
    log("random look %s", on ? "on: the look is backed up, then a random one" : "off: the look before it is put back");
    if (g_random_state_changed)
        g_random_state_changed(on, g_random_loop.load());
}

void kept_styles_on_random_state(void (*fn)(bool on, bool loop)) { g_random_state_changed = fn; }

// 0.32.63: keep the look on now. Random mode ends without putting the old look back: the backup goes, the rolled NPC
// styles become normal kept styles of this character (they were kept + "free" while random was on).
void kept_styles_keep_random_look()
{
    if (!g_random_on.load())
        return;
    uint32_t model = 0;
    {
        std::lock_guard<SafeMutex> g(g_backup_mutex);
        if (g_backup)
            model = g_backup->model;
        g_backup.reset();
        g_backup_from_file = false;
    }
    DeleteFileW(backup_file().c_str());
    size_t n = 0;
    uint32_t keep_makeup = 0, keep_nails = 0;
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        if (const auto it = g_free.find(model); it != g_free.end()) {
            n = it->second.size();
            g_free.erase(it);
        }
        g_dropped_free.erase(model);
        g_dirty = true;
        // 0.32.302 (Nico: a make-up kept from the random look had no "Applied" in the shop): the shops' tick of
        // NPC make-up / nails follows the one BOUGHT last (npc_style_applied); after a kept random look that was
        // still the make-up from before. The kept one counts as the last one now (none kept: the shop's look decides).
        uint32_t makeup = 0, nails = 0;
        if (const auto it = g_kept.find(model); it != g_kept.end())
            for (uint32_t k : it->second)
                if (AppearanceItem a{}; is_virtual_item(k) && describe(k, a)) {
                    if (a.group == StyleGroup::Makeup)
                        makeup = k;
                    else if (a.group == StyleGroup::Nails)
                        nails = k;
                }
        g_bought_makeup = makeup;
        g_bought_nails = nails;
        log("random look: kept make-up %08X / nails %08X count as bought last (shop tick)", makeup, nails);
        keep_makeup = makeup;
        keep_nails = nails;
    }
    // Keeping the look is the choice a purchase is: the same after-purchase passes as for a bought NPC make-up /
    // nails (the kept one marked worn, the older ones of the kind not worn - one make-up at a time like the game).
    if (keep_makeup)
        note_bought(model, keep_makeup);
    if (keep_nails)
        note_bought(model, keep_nails);
    g_rolled.clear();
    g_no_store = g_underwear_on;
    g_random_on = false;
    g_random_loop = false;
    g_random_asked = false;
    g_restore_asked = false;
    log("random look: look kept on model %08X (%zu rolled NPC styles are kept styles now), random mode off", model, n);
    if (g_random_state_changed)
        g_random_state_changed(false, false);
}

void kept_styles_random_style_next()
{
    const int n = static_cast<int>(RandomStyle::Count);
    g_random_style = (g_random_style.load() + 1) % n;
    apply_style_preset(g_random_style.load());
    g_style_set_change = 1;
    play_sound_cue(SoundCue::Tick);
    log("random look: style %s", random_style_title(g_random_style.load()));
}

const char* kept_styles_random_style_name() { return random_style_title(g_random_style.load()); }

int kept_styles_take_include_change() { return g_include_change.exchange(-1); }
int kept_styles_take_tag_change() { return g_tag_change.exchange(-1); }
int kept_styles_take_better_change() { return g_better_change.exchange(-1); }
int kept_styles_take_only_es_change() { return g_only_es_change.exchange(-1); }
int kept_styles_take_hair_pref_change() { return g_hair_pref_change.exchange(-1); }
int kept_styles_take_hair_colour_change() { return g_hair_colour_change.exchange(-1); }
int kept_styles_take_lucia_beard_change() { return g_lucia_beard_change.exchange(-1); }
bool lucia_played() { return g_player_model.load() == kLuciaModel; }
bool kept_styles_random_tag(int i) { return tag_on(i); }
void kept_styles_set_random_tag(int i, bool on)
{
    if (i < 0 || i >= kRandomTagCount)
        return;
    if ((i == 2 || i == 3) && lucia_played()) {
        const uint32_t bit = 1u << (i - 2);
        g_random.lucia_beard = on ? (g_random.lucia_beard | bit) : (g_random.lucia_beard & ~bit);
        g_lucia_beard_change = static_cast<int>(g_random.lucia_beard);
    } else if (on)
        g_random.tags |= 1u << i;
    else
        g_random.tags &= ~(1u << i);
    sync_inc_from_tags();
    g_random_include_gen.fetch_add(1);
    play_sound_cue(on ? SoundCue::Up : SoundCue::Down);
}
void kept_styles_tags_loaded() { sync_inc_from_tags(); }

int kept_styles_loop_seconds() { return std::max(1, g_random.loop_seconds); }
void kept_styles_set_loop_seconds(int seconds)
{
    g_random.loop_seconds = std::clamp(seconds, 1, 3600);
    play_sound_cue(SoundCue::Tick);
    log("random look: loop every %d s", g_random.loop_seconds);
}

void kept_styles_shutdown()
{
    g_pad_stop = true;
    if (g_pad_thread.joinable())
        g_pad_thread.join();
}

std::vector<uint32_t> kept_style_kits()
{
    std::vector<uint32_t> kits;
    std::lock_guard<SafeMutex> g(g_mutex);
    for (const auto& [model, list] : g_kept)
        kits.insert(kits.end(), list.begin(), list.end());
    return kits;
}

bool tie_hair_on()
{
    const int sw = g_tie_hair_switch.load(std::memory_order_relaxed);
    return sw < 0 ? g_options.tattoo_hair : sw != 0;
}

void set_tie_hair(bool on) { g_tie_hair_switch.store(on ? 1 : 0, std::memory_order_relaxed); }

bool tie_hair_possible()
{
    const uint32_t model = g_player_model.load(std::memory_order_relaxed);
    return model == 0x3F959856u ? g_options.tattoo_hair_lucia != 0 : model == 0x1545B75Du ? g_options.tattoo_hair_jason != 0 : false;
}

void set_tie_hair_keys(bool on) { g_tie_hair_keys.store(on, std::memory_order_relaxed); }

bool take_report_style() { return g_report_style.exchange(false); }
uint32_t take_tattoo_camera_pad()
{
    return g_camera_pad.exchange(0);
}

bool random_look_on()
{
    return g_random_on.load(std::memory_order_relaxed);
}

void set_tattoo_camera_keys(bool on)
{
    g_camera_keys.store(on, std::memory_order_relaxed);
}

// 0.32.224: the other character's ped the scripts dressed (standing by after a load), for the wheel portrait.
void kept_style_kit_back(uint32_t kit)
{
    std::lock_guard<SafeMutex> g(g_kit_back_mutex);
    if (std::find(g_kit_back.begin(), g_kit_back.end(), kit) == g_kit_back.end())
        g_kit_back.push_back(kit);
}

EntityHandle companion_ped(uint32_t& model)
{
    model = g_companion_model;
    return g_companion;
}

} // namespace extshops
