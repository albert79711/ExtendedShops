#include "safe_lock.hpp"
#include "native_hooks.hpp"
#include "alert_dialog.hpp"
#include "mod_actions.hpp"
#include "ui_research.hpp"

#include "hook_times.hpp"
#include "item_marks.hpp"
#include "item_tables.hpp"
#include "item_texts.hpp"
#include "shop_tabs.hpp"
#include "tattoo_poses.hpp"

#include "catalog_seed.hpp"
#include "game_calls.hpp"
#include "game_image.hpp"
#include "kept_styles.hpp"
#include "mod_picture.hpp"
#include "wheel_trace.hpp"
#include "wide_trace.hpp"
#include "native_aliases.hpp"
#include "npc_outfits.hpp"
#include "hair_duplicates.hpp"
#include "hair_variants.hpp"
#include "virtual_hair.hpp"
#include "virtual_items.hpp"
#include "virtual_styles.hpp"
#include "shop_item_kinds.hpp"

#include <MinHook.h>

#include <algorithm>
#include <cctype>
#include <array>
#include <atomic>
#include <cstring>
#include <cstdio>
#include <iterator>
#include <map>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace extshops {

void set_logo_fallback(bool on);
void set_pin_logo_slots(bool on);
void set_logo_own_entry(bool on);
bool g_wheel_trace = false; // [Developer] wheel_trace=1: research trace of the character natives
void set_wheel_trace(bool on) { g_wheel_trace = on; }
bool g_wide_trace = false; // [Developer] wide_trace=1: research trace of ~2900 natives, runs on a request file
void set_wide_trace(bool on) { g_wide_trace = on; }

namespace {

constexpr NativeSite kIsSourceListItem{"ITEMDATABASE::_ITEMDATABASE_IS_SOURCE_LIST_ITEM", 0xD790C2F4B1F419C5ull,
                                       0x03E8E090u};
constexpr NativeSite kGetItemSourceList{"ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SOURCE_LIST", 0x8BFBFDE2CEE11699ull,
                                        0x03E8DC00u};
constexpr NativeSite kUnlockIsUnlocked{"UNLOCK::UNLOCK_IS_UNLOCKED", 0x49FBF18A3B499F38ull, 0x044CB870u};
constexpr NativeSite kUnlockIsVisible{"UNLOCK::UNLOCK_IS_VISIBLE", 0x8A50F6947A775EB4ull, 0x044CB930u};
constexpr NativeSite kUnlockFlagSet{"UNLOCK::UNLOCK_IS_UNLOCK_FLAG_SET", 0xF79734D90E203BC7ull, 0x044CB810u};
constexpr NativeSite kUnlockLootable{"UNLOCK::_UNLOCK_IS_LOOTABLE", 0xF99FAF219940E681ull, 0x044CB750u};
constexpr NativeSite kGetItemSetEntries{"ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SET_ENTRIES", 0x5A40EA054C33F259ull,
                                        0x03E8DA00u};
constexpr NativeSite kGetItemSubsets{"ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SUBSETS", 0xFFE079C8E451C6C2ull,
                                     0x03E8DD30u};

StyleRules* g_rules = nullptr;
Handler g_orig_subsets = nullptr;
Handler g_orig_source_list = nullptr;
Handler g_orig_get_list = nullptr;
void (*g_log)(const std::string&) = nullptr;
Handler g_orig_unlocked = nullptr;
Handler g_orig_visible = nullptr;
Handler g_orig_flag_set = nullptr;
Handler g_orig_lootable = nullptr;
Handler g_orig_set_entries = nullptr;
bool g_minhook_ready = false;

bool answer(const NativeCallContext* c) { return (c->result[0] & 0xFF) != 0; }
uint32_t arg_u32(const NativeCallContext* c, int i) { return static_cast<uint32_t>(c->args[i]); }

// IS_SOURCE_LIST_ITEM(u32 item, u32 list, u32, u32, u32) -> bool
void detour_source_list(NativeCallContext* c)
{
    const HookTimer timer(Timed::ItemLists);
    g_orig_source_list(c);
    if (c->arg_count < 2)
        return;
    const bool game = answer(c);
    if (g_rules->on_source_list_query(arg_u32(c, 0), arg_u32(c, 1), game) != game)
        c->result[0] = 1;
}

// What GET_ITEM_SOURCE_LIST writes to its second argument (handler 0x143E9B900).
struct SourceListOut {
    uint32_t key;
    uint32_t pad;
    const ListEntry* entries;
    uint32_t count;
    uint32_t stride; // 8
};

// GET_ITEM_SOURCE_LIST(u32 list, SourceListOut* out, u32) -> bool
void detour_get_list(NativeCallContext* c)
{
    const HookTimer timer(Timed::ItemLists);
    g_orig_get_list(c);
    if (c->arg_count < 2 || !answer(c) || !c->args[1])
        return;
    auto* out = reinterpret_cast<SourceListOut*>(c->args[1]);
    if (out->stride != sizeof(ListEntry) || !out->entries)
        return;
    const uint32_t list = arg_u32(c, 0);
    if (const std::vector<ListEntry>* longer = g_rules->on_source_list(list, out->entries, out->count)) {
        out->entries = longer->data();
        out->count = static_cast<uint32_t>(longer->size());
    }
}

// UNLOCK_IS_UNLOCKED / UNLOCK_IS_VISIBLE(u32 unlock_id, u32) -> bool. For an item, the unlock id is its key.
void force_unlock(NativeCallContext* c)
{
    if (c->arg_count >= 1 && g_rules->on_unlock_query(arg_u32(c, 0), answer(c)))
        c->result[0] = 1;
}

void detour_unlocked(NativeCallContext* c)
{
    const HookTimer timer(Timed::UnlockTests);
    g_orig_unlocked(c);
    force_unlock(c);
}

void detour_visible(NativeCallContext* c)
{
    const HookTimer timer(Timed::UnlockTests);
    g_orig_visible(c);
    force_unlock(c);
}

// UNLOCK_IS_UNLOCK_FLAG_SET / _UNLOCK_IS_LOOTABLE(u32 unlock_id, u32) -> bool: the other two lock reasons a
// shop checks (flags 8 and 16 of its lock test).
void detour_flag_set(NativeCallContext* c)
{
    const HookTimer timer(Timed::UnlockTests);
    g_orig_flag_set(c);
    force_unlock(c);
}

void detour_lootable(NativeCallContext* c)
{
    const HookTimer timer(Timed::UnlockTests);
    g_orig_lootable(c);
    force_unlock(c);
}

// What GET_ITEM_SET_ENTRIES returns: a view of one node of a shop type's category tree (handler 0x143E9BF10).
struct SetEntry {
    uint32_t item;
    uint32_t fields[5];
};
static_assert(sizeof(SetEntry) == 24);
struct SetEntrySpan {
    const SetEntry* entries;
    uint32_t count;
    uint32_t stride; // 24
};

// Merged nodes stay alive for the whole session: scripts copy the entries but may keep the view a while.
uintptr_t g_game_base = 0;
SafeMutex g_merged_mutex;
// Styles of the other character per shop type, and the shop type a list was asked for last.
SafeMutex g_partner_mutex;
std::unordered_map<uint32_t, std::unordered_set<uint32_t>> g_partner_items;
std::atomic<uint32_t> g_list_type{0};
std::unordered_map<uint64_t, std::vector<SetEntry>> g_merged;
std::unordered_set<uint64_t> g_incomplete_lists;          // built while kit categories were missing
std::vector<std::vector<SetEntry>> g_retired_lists;        // replaced lists, kept alive for the game's spans

// GET_ITEM_SET_ENTRIES(u32 shop_type, u32 node, i32) -> span. With "other character's styles" on, a node also
// gets the entries of the same node of the other character's shop type (both trees share node keys). With NPC
// styles on, a barber's Hairstyle/Special node gets the NPC hairstyles, and every node of a style shop gets the NPC
// styles whose kit category one of its items has (NPC tattoos next to the tattoos of the same kind, and so on).
constexpr uint32_t kBarberJason = 0x50D3744Eu;
constexpr uint32_t kBarberLucia = 0x1546FB62u;
constexpr uint32_t kTattooLucia = 0x3C360116u;
constexpr uint32_t kTattooJason = 0x5552F91Cu;
constexpr uint32_t kNailSalon = 0x817A7937u;
constexpr uint32_t kStyleShopTypes[] = {kBarberJason, kBarberLucia, kTattooLucia, kTattooJason, kNailSalon};
constexpr uint32_t kHairstyleSignatureNode = 0x1EEA4FDBu; // Hairstyle / Signature, the first tab
constexpr uint32_t kHairstyleSpecialNode = 0x7A9FF002u; // Hairstyle / Special, in both barbers' trees

const AppearanceItem* appearance_item(uint32_t key)
{
    const auto* it = std::lower_bound(std::begin(kAppearanceItems), std::end(kAppearanceItems), key,
                                      [](const AppearanceItem& a, uint32_t k) { return a.hash < k; });
    return it != std::end(kAppearanceItems) && it->hash == key ? it : nullptr;
}

// The page of NPC tattoos below the head (tools/gen_npc_styles.py BODY_PAGE): no page of the appearance table.
constexpr uint8_t kBodyTattooPage = 24;

// Same kind of style for templates and shop lists: kit category, and for tattoos also the body zone (sub page),
// so an NPC back tattoo lands in the back list and borrows a back tattoo's item data (camera, pose).
uint64_t style_slot(uint32_t cat, const AppearanceItem* a)
{
    const bool zoned = a && a->group == StyleGroup::Tattoos;
    return (uint64_t(cat) << 8) | (zoned ? a->sub_page : 0xFFu);
}

// Z-ROX group and page of an item, for kinds whose pages tell the kinds apart (beards vs. beard colours ...).
// Tattoo pages do not match the shop's zones and piercings have no pages, so those go by kit category only.
uint32_t page_slot(const AppearanceItem* a)
{
    if (!a || a->group == StyleGroup::Tattoos || a->group == StyleGroup::Piercings)
        return 0;
    return 0x10000u | (static_cast<uint32_t>(a->group) << 8) | a->sub_page;
}

// Shop lists whose items are not in the Z-ROX table (and whose kits the kit store often does not hold), with the
// Z-ROX pages of their kind. Node keys and labels from catalog_shop_sp and idb_shop_menu (barber, Facial Hair Style
// / Standard and Facial Hair Color).
struct NodeKind {
    uint32_t node;
    StyleGroup group;
    uint8_t pages[2];
};
constexpr NodeKind kNodeKinds[] = {
    {0x9D468CD0u, StyleGroup::FacialHair, {3, 5}}, // beards, moustaches
    {0x3F76EDD7u, StyleGroup::FacialHair, {4, 6}}, // beard colours, moustache colours
};

uint32_t face_pose_item(uint32_t studio); // below
constexpr uint32_t kHeadNeckRow = 0x3F83FAF0u;  // the tattoo studios' Head & Neck row

// GUARD against styles filed under the wrong kind (0.29.7: a creative hairstyle filed as a beard colour reached the
// barber's beard colour row by its page, and the script there broke on it: crashes 01:43 and 01:49). A style that
// only finds a row by its group and page must not have a kit category the game's own items of another kind use.
// Such a style is left out of that row and written to the log once ("GUARD: ..."), to be sorted right later.
PriceKind expected_kind(const AppearanceItem& a)
{
    switch (a.group) {
    case StyleGroup::Hair: return a.sub_page == 1 ? PriceKind::HairColours : PriceKind::Hairstyles;
    case StyleGroup::FacialHair: return a.sub_page == 4 || a.sub_page == 6 ? PriceKind::HairColours : PriceKind::FacialHair;
    case StyleGroup::Brows: return PriceKind::FacialHair;
    case StyleGroup::Makeup: return PriceKind::MakeUp;
    case StyleGroup::Nails: return PriceKind::Nails;
    case StyleGroup::Tattoos: return PriceKind::Tattoos;
    case StyleGroup::Piercings: return PriceKind::Piercings;
    case StyleGroup::Grills: return PriceKind::Grillz;
    }
    return PriceKind::Count;
}

// Kit category -> the kind of the game's own items in it (PriceKind::Count: mixed); filled as categories become
// known (game items stream into the kit store), at most every 5 s.
SafeMutex g_category_kind_mutex;
std::unordered_map<uint32_t, PriceKind> g_category_kind;
uint64_t g_category_kind_ms = 0;
size_t g_category_kind_items = 0;

bool category_kind(uint32_t category, PriceKind& kind)
{
    std::lock_guard<SafeMutex> g(g_category_kind_mutex);
    const uint64_t now = GetTickCount64();
    if (g_category_kind_items < std::size(kShopItemKinds) && now - g_category_kind_ms > 5000) {
        g_category_kind_ms = now;
        g_category_kind.clear();
        g_category_kind_items = 0;
        for (const ShopItemKind& i : kShopItemKinds) {
            if (is_virtual_item(i.item))
                continue;
            const uint32_t cat = kit_category(i.item);
            if (!cat)
                continue;
            ++g_category_kind_items;
            // The Z-ROX appearance table knows how the shops file an item (shop_items.csv calls the beard and
            // moustache colours of 435C1AA9 / 9B1A6338 "creative hair": 0.29.12's guard kept 906 good styles out).
            const AppearanceItem* filed = appearance_item(i.item);
            const PriceKind kind = filed && expected_kind(*filed) != PriceKind::Count ? expected_kind(*filed) : i.kind;
            const auto [it, fresh] = g_category_kind.emplace(cat, kind);
            if (!fresh && it->second != kind)
                it->second = PriceKind::Count;
        }
    }
    const auto it = g_category_kind.find(category);
    if (it == g_category_kind.end() || it->second == PriceKind::Count)
        return false;
    kind = it->second;
    return true;
}

// Whether the style may go into a row it found by group and page only; logs a refusal once per style.
bool fits_by_page(const AppearanceItem& style, uint32_t category, uint32_t node)
{
    PriceKind theirs{};
    if (!category || !category_kind(category, theirs))
        return true; // a category none of the game's items has (most NPC make-up): nothing speaks against it
    const PriceKind ours = expected_kind(style);
    if (ours == PriceKind::Count || ours == theirs)
        return true;
    static SafeMutex mutex;
    static std::unordered_set<uint32_t> told;
    std::lock_guard<SafeMutex> g(mutex);
    if (told.insert(style.hash).second && g_log) {
        static const char* const kNames[] = {"hairstyle", "hair colour", "facial hair", "make-up",
                                             "nails",     "tattoo",      "piercing",    "grillz"};
        char line[260];
        std::snprintf(line, sizeof line,
                      "GUARD: NPC style %08X is filed as group %d page %d (%s), but the game's items of its kit category "
                      "%08X are %s: left out of row %08X; its group needs fixing",
                      style.hash, static_cast<int>(style.group), static_cast<int>(style.sub_page),
                      kNames[static_cast<size_t>(ours)], category, kNames[static_cast<size_t>(theirs)], node);
        g_log(line);
    }
    return false;
}

// The menu leaves out tiles whose kit the game has not loaded, so such a tile is never bound and never asked for its
// NPC outfit (0.32.1: 138 of 218 NPC make-ups shown, 123 of 233 head tattoos): every NPC style put into a list asks
// for the outfit that brings its kit. NPC body tattoos only with ini list_outfits_body_tattoos=1: they are spread
// over about 400 models, and keeping ~500 outfits loaded ended in a game error once (0.28.0).
void want_list_outfit(const AppearanceItem& style)
{
    if (npc_tiles_always())
        return; // 0.32.15: the tiles are there without their kits; a tile asks for its outfit when it is bound
    if (style.group == StyleGroup::Tattoos && style.sub_page == kBodyTattooPage &&
        !g_rules->settings().list_outfits_body_tattoos)
        return;
    npc_outfit_wanted(style.hash);
}

// Adds the NPC styles of the categories this node's items have; returns how many. Kit categories stream in late,
// so where they are not known yet (for the list's items or the NPC style), the Z-ROX group and page decide, and
// `incomplete` tells the caller to put the list together again next time.
// The camera and pose of a tattoo come from a position value of its kit; NPC tattoos have none and borrow a game
// tattoo's. Of the game tattoos of the same kind (kit category) in the list (or the other studio's of that row), the
// one with the position most tattoos of that kind have (tools/gen_tattoo_poses.py), else `fallback`.
uint32_t usual_pose_item(uint32_t category, const std::vector<SetEntry>& merged, size_t own,
                         const std::vector<SetEntry>* more_models, uint32_t fallback)
{
    static const std::unordered_map<uint32_t, uint32_t> usual = [] {
        std::unordered_map<uint32_t, uint32_t> m;
        for (const TattooPosition& p : kTattooCategoryPositions)
            m.emplace(p.key, p.position);
        return m;
    }();
    static const std::unordered_map<uint32_t, uint32_t> of_item = [] {
        std::unordered_map<uint32_t, uint32_t> m;
        for (const TattooPosition& p : kTattooItemPositions)
            m.emplace(p.key, p.position);
        return m;
    }();
    const auto u = usual.find(category);
    if (u == usual.end())
        return fallback;
    auto fits = [&](uint32_t item) {
        const auto p = of_item.find(item);
        return p != of_item.end() && p->second == u->second && kit_category(item) == category;
    };
    for (size_t i = 0; i < own && i < merged.size(); ++i)
        if (fits(merged[i].item))
            return merged[i].item;
    if (more_models)
        for (const SetEntry& e : *more_models)
            if (fits(e.item))
                return e.item;
    return fallback;
}

size_t add_npc_styles(std::vector<SetEntry>& merged, std::unordered_set<uint32_t>& have, size_t own, uint32_t node,
                      uint32_t studio, bool& incomplete, int whole_group = -1, uint64_t whole_pages = ~0ull,
                      const std::vector<SetEntry>* more_models = nullptr)
{
    incomplete = false;
    std::unordered_map<uint32_t, SetEntry> page_model; // group/page -> first real entry of it
    for (size_t i = 0; i < own; ++i) {
        if (const uint32_t p = page_slot(appearance_item(merged[i].item)))
            page_model.emplace(p, merged[i]);
        if (!kit_category(merged[i].item))
            incomplete = true;
    }
    if (own)
        for (const NodeKind& k : kNodeKinds)
            if (k.node == node)
                for (uint8_t page : k.pages) {
                    const AppearanceItem a{0, k.group, page};
                    page_model.emplace(page_slot(&a), merged[0]);
                }
    // The node's tattoo zone: from those of its items the appearance table knows (all items of a node share it).
    const AppearanceItem* zone_item = nullptr;
    for (size_t i = 0; i < own && !zone_item; ++i) {
        const AppearanceItem* a = appearance_item(merged[i].item);
        if (a && a->group == StyleGroup::Tattoos)
            zone_item = a;
    }
    std::unordered_map<uint64_t, SetEntry> model_of; // style slot -> first real entry of it
    for (size_t i = 0; i < own; ++i) {
        const uint32_t cat = kit_category(merged[i].item);
        if (!cat)
            continue;
        const AppearanceItem* a = appearance_item(merged[i].item);
        model_of.emplace(style_slot(cat, a ? a : zone_item), merged[i]);
        model_of.emplace(style_slot(cat, nullptr), merged[i]); // for nodes whose zone is not known
    }
    // Models of the same row in the other character's studio: kit categories only that shop sells in this zone
    // (Fire, Barbed Wire, Anchor ... are Jason's only), so their NPC tattoos find this zone too. The row's own
    // items come first and win.
    if (more_models)
        for (const SetEntry& e : *more_models) {
            if (const uint32_t cat = kit_category(e.item))
                model_of.emplace(style_slot(cat, nullptr), e);
            else
                incomplete = true;
        }
    if (model_of.empty() && page_model.empty() && !(whole_group >= 0 && own))
        return 0;
    size_t added = 0;
    for (size_t i = 0; i < std::size(kVirtualStyleKits); ++i) {
        const uint32_t kit = kVirtualStyleKits[i].hash;
        if (is_reset_item(kit))
            continue; // only in the mod's own menu entry
        if (kVirtualStyleKits[i].group == StyleGroup::Tattoos && kVirtualStyleKits[i].sub_page == kBodyTattooPage &&
            !g_rules->settings().npc_body_tattoos)
            continue;
        if (kVirtualStyleKits[i].group == StyleGroup::Brows && !g_rules->settings().npc_brows)
            continue; // the game has no brows to choose: left out unless wanted
        const uint32_t cat = kit_category(kit);
        // The appearance table's zones of NPC tattoos do not match the shop's (no NPC tattoo has the back's
        // zone), so NPC styles go by kind only.
        const SetEntry* model = nullptr;
        if (cat) {
            const auto m = model_of.find(style_slot(cat, nullptr));
            if (m != model_of.end())
                model = &m->second;
        }
        if (!model && (!cat || model_of.empty())) {
            const auto p = page_model.find(page_slot(&kVirtualStyleKits[i]));
            if (p != page_model.end() && fits_by_page(kVirtualStyleKits[i], cat, node))
                model = &p->second;
        }
        // A tab of the mod's own for one kind of style takes every NPC style of that kind (NPC make-up has kit
        // categories no make-up of the game has).
        if (whole_group >= 0) {
            if (static_cast<int>(kVirtualStyleKits[i].group) != whole_group ||
                !(whole_pages >> (kVirtualStyleKits[i].sub_page & 63) & 1))
                continue;
            if (!model && own && fits_by_page(kVirtualStyleKits[i], cat, node))
                model = &merged[0];
        }
        if (!model || !have.insert(kit).second)
            continue;
        set_style_template(i, model->item);
        want_list_outfit(kVirtualStyleKits[i]);
        // Camera and pose of the list's own item of that kind (a nose piercing's for a nose piercing). NPC tattoos
        // of Head & Neck take the face camera (at Jason's his right eyebrow piercing: the whole face from the
        // front, Nico's pick; the row's own items show the neck from the side).
        if (studio) {
            uint32_t pose = model->item;
            if (kVirtualStyleKits[i].group == StyleGroup::Tattoos && node == kHeadNeckRow)
                pose = face_pose_item(studio);
            else if (kVirtualStyleKits[i].group == StyleGroup::Tattoos && cat)
                pose = usual_pose_item(cat, merged, own, more_models, pose);
            set_pose_stand_in(studio, kit, pose);
        }
        SetEntry e = *model;
        e.item = kit;
        merged.push_back(e);
        ++added;
    }
    return added;
}

// Tattoo studios: Head & Neck and its "Signature" list. The NPC face tattoos have kit categories no studio list
// has, so they are added to that list by hand, but only when it is opened from Head & Neck (other zones may use
// the same node key).
constexpr uint32_t kHeadNeckNode = 0x3F83FAF0u;
constexpr uint32_t kHeadSignatureNode = 0x75BFC66Bu;
std::atomic<uint32_t> g_last_studio_node{0};
// Whether the studio list asked for last is one of Head & Neck's or Back's (the game's tabs, the NPC tab, the other
// character's tab): the player's hair is tied back there for the previews (kept_styles.cpp, ini tattoo_hair).
std::atomic<bool> g_head_neck_open{false};

// Script thread, tree lock held. The nodes below the Head & Neck row of the studio, read once per studio (the mod's
// own tabs are added to the tree before the first list is asked).
bool is_head_neck_node(uint32_t studio, uint32_t node)
{
    // Head & Neck and, for the tattoos on the nape (Nico 2026-12-12 13:23), Back.
    constexpr uint32_t kBackRow = 0x12D4399Au;
    // 0.32.154 (Nico 17:13): and the Piercings row (its zone leaves and the NPC piercing tab).
    constexpr uint32_t kPiercingRow = 0x9AB9D8BEu, kNpcPiercingTab = 0xE57D5A4Eu;
    if (node == kHeadNeckNode || node == kNpcTattooTabNode + 0 || node == kBackRow || node == kNpcTattooTabNode + 2 ||
        node == kPiercingRow || node == kNpcPiercingTab)
        return true;
    static std::unordered_map<uint32_t, std::vector<uint32_t>> nodes_of;
    auto it = nodes_of.find(studio);
    if (it == nodes_of.end() || it->second.size() < 3) {
        std::vector<uint32_t> all;
        for (uint32_t row : {kHeadNeckNode, kBackRow, kPiercingRow}) {
            std::vector<TabItem> items;
            std::vector<uint32_t> nodes;
            if (g_game_base && items_below(g_game_base, studio, row, items, nodes))
                all.insert(all.end(), nodes.begin(), nodes.end());
        }
        if (all.empty())
            return false;
        it = nodes_of.insert_or_assign(studio, std::move(all)).first;
    }
    return std::find(it->second.begin(), it->second.end(), node) != it->second.end();
}
void note_studio_node(uint32_t studio, uint32_t node)
{
    g_last_studio_node.store(node);
    g_head_neck_open.store(is_head_neck_node(studio, node), std::memory_order_relaxed);
}

// 0.32.202: the random look's zone tags name studio rows; tattoos carry kit categories. The row's game items give the
// categories (the NPC tattoos were put into the rows by the same categories).
} // namespace
std::vector<uint32_t> studio_row_categories(uint32_t row)
{
    static SafeMutex m;
    static std::unordered_map<uint32_t, std::vector<uint32_t>> cache;
    static std::unordered_map<uint32_t, ULONGLONG> tried; // empty answers are asked again after 5 s only
    {
        std::lock_guard<SafeMutex> g(m);
        const auto it = cache.find(row);
        if (it != cache.end())
            return it->second;
        const ULONGLONG now = GetTickCount64();
        ULONGLONG& last = tried[row];
        if (last && now - last < 5000)
            return {};
        last = now;
    }
    std::vector<uint32_t> cats;
    if (!g_game_base)
        return cats;
    for (uint32_t type : {kTattooJason, kTattooLucia}) {
        std::vector<TabItem> items;
        std::vector<uint32_t> nodes;
        if (!items_below(g_game_base, type, row, items, nodes))
            continue;
        for (const TabItem& t : items) {
            std::vector<uint32_t> kits = kits_of_item(t.item);
            kits.push_back(t.item);
            for (uint32_t k : kits) {
                const uint32_t c = kit_category(k);
                if (c && std::find(cats.begin(), cats.end(), c) == cats.end())
                    cats.push_back(c);
            }
        }
    }
    if (!cats.empty()) {
        std::lock_guard<SafeMutex> g(m);
        cache[row] = cats;
        if (g_log) {
            char b[40];
            std::snprintf(b, sizeof b, "studio row %08X kit categories:", row);
            std::string line = b;
            for (uint32_t c : cats) {
                std::snprintf(b, sizeof b, " %08X", c);
                line += b;
            }
            g_log(line.c_str());
        }
    }
    return cats;
}
namespace {

// NPC face tattoos the game has loaded right now (they come with certain NPCs, so this grows while playing).
std::vector<uint32_t> loaded_face_tattoos()
{
    std::vector<uint32_t> out;
    for (const AppearanceItem& v : kVirtualStyleKits)
        if (v.group == StyleGroup::Tattoos && v.sub_page == 20 && !is_reset_item(v.hash))
            out.push_back(v.hash); // the remove tiles share the page, they belong in the mod's own menu entry only
    return out;
}

// The real item whose pose and camera the NPC face tattoos borrow. The game picks a tattoo's camera by a position
// value in its kit properties (DE05465F). "Wasted" 803DEA88 shows the head from the side: right at Lucia's studio,
// but at Jason's the face is hidden, so there it is the right eyebrow piercing 1CFB2342 (whole face from the front,
// Nico's pick). ini face_camera overrides it for both: 1 Wings, 2 Double Dollars, 3 L Script, 4 Wasted, 5 eyebrow.
constexpr uint32_t kFacePoseItems[] = {0xF1E7BB75u, 0xCBB7F24Fu, 0xF36C145Du, 0x803DEA88u, 0x1CFB2342u};
std::atomic<uint32_t> g_face_pose_item{0}; // 0: by studio
uint32_t face_pose_item(uint32_t studio)
{
    if (const uint32_t chosen = g_face_pose_item.load(std::memory_order_relaxed))
        return chosen;
    return studio == kTattooJason ? 0x1CFB2342u : 0x803DEA88u;
}

// Adds the loaded face tattoos to a Head & Neck list; each borrows the list's first item (price, list place) and the
// pose and camera of the real face tattoo 803DEA88. Also tried: the list's first item (neck from the left) and the
// real nose ring 01C26B79 (from the front, but too close).
size_t add_face_tattoos(uint32_t studio, std::vector<SetEntry>& merged, std::unordered_set<uint32_t>& have,
                        const std::vector<uint32_t>& faces)
{
    if (merged.empty())
        return 0;
    const SetEntry model = merged.front();
    size_t added = 0;
    for (uint32_t kit : faces) {
        if (!have.insert(kit).second)
            continue;
        set_style_template_by_kit(kit, model.item);
        set_pose_stand_in(studio, kit, face_pose_item(studio));
        SetEntry e = model;
        e.item = kit;
        merged.push_back(e);
        ++added;
    }
    return added;
}

// The barbers' tab of the mod's own for the NPC hairstyles. The tab is one more node in the game's shop tree, added
// before the first menu asks for its tabs (on the script thread, which reads the tree).
std::atomic<bool> g_npc_tab{false};
std::atomic<bool> g_variant_tab{false}; // the NPC hairstyle variants have a tab of their own

bool is_hair_variant(uint32_t kit)
{
    return std::binary_search(std::begin(kHairVariantKits), std::end(kHairVariantKits), kit);
}

// 0.32.180 (Nico 17:39): the NPC hairstyles of one 3D model as the game's own variant group (a node of kind
// 2587FED1 below the tab, holding the group's hairstyles; the tattoo studios' Standard tabs and Lucia's Signature tab
// have them): the menu shows one tile per group and steps through its hairstyles with up / down itself.
std::atomic<bool> g_hair_groups{false};

bool hair_group_node(uint32_t node)
{
    return g_hair_groups.load(std::memory_order_relaxed) && node >= kHairGroupNodeBase &&
           node - kHairGroupNodeBase < hair_variant_group_count();
}

void add_hair_group_nodes()
{
    if (!hair_variants_native() || !g_npc_tab.load())
        return;
    const bool split = g_variant_tab.load();
    std::vector<uint32_t> keys[2]; // NPC tab, Variants tab
    for (size_t i = 0; i < hair_variant_group_count(); ++i) {
        const std::vector<uint32_t>* g = hair_variant_group(i);
        if (!g || g->empty())
            continue;
        keys[split && is_hair_variant((*g)[0]) ? 1 : 0].push_back(kHairGroupNodeBase + static_cast<uint32_t>(i));
    }
    bool any = false;
    for (uint32_t type : {kBarberJason, kBarberLucia})
        for (int t = 0; t < (split ? 2 : 1); ++t) {
            if (keys[t].empty())
                continue;
            const uint32_t tab = t ? kNpcHairVariantTabNode : kNpcTabNode;
            const int n = add_child_nodes(g_game_base, type, tab, keys[t], kHairGroupNodeKind);
            any = any || n >= 0;
            if (g_log) {
                char line[160];
                std::snprintf(line, sizeof line, "hair variants: tab %08X of barber %08X: %s %zu variant groups of the "
                              "game's kind", tab, type, n > 0 ? "gave it" : n == 0 ? "already has its" : "could not give it",
                              keys[t].size());
                g_log(line);
            }
        }
    g_hair_groups.store(any);
}

void add_npc_tab()
{
    static bool tried = false;
    if (tried || !g_game_base)
        return;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.npc_styles || !s.npc_tab)
        return;
    bool ready = true, added = true;
    for (uint32_t type : {kBarberJason, kBarberLucia}) {
        const TabResult r = add_tab_after(g_game_base, type, kHairstyleSignatureNode, kNpcTabNode);
        ready = ready && r != TabResult::NotReady;
        added = added && r != TabResult::NotFound;
        if (g_log && r != TabResult::NotReady) {
            char line[120];
            std::snprintf(line, sizeof line, "NPC tab of barber %08X: %s", type,
                          r == TabResult::Added ? "added" : r == TabResult::AlreadyThere ? "there already" :
                          r == TabResult::Moved ? "moved behind Signature" :
                                                                                         "no place found");
            g_log(line);
        }
    }
    if (!ready)
        return; // the shop catalog is not loaded yet
    tried = true;
    g_npc_tab.store(added);
    if (!added)
        return;
    if (!s.hair_variants_tab) {
        add_hair_group_nodes();
        return;
    }
    bool variants = true;
    for (uint32_t type : {kBarberJason, kBarberLucia}) {
        const TabResult r = add_tab_after(g_game_base, type, kNpcTabNode, kNpcHairVariantTabNode);
        variants = variants && r != TabResult::NotFound && r != TabResult::NotReady;
        if (g_log) {
            char line[120];
            std::snprintf(line, sizeof line, "NPC hair variants tab of barber %08X: %s", type,
                          r == TabResult::Added ? "added" : r == TabResult::NotFound ? "no place found" : "there already");
            g_log(line);
        }
    }
    g_variant_tab.store(variants);
    add_hair_group_nodes();
}

// The nail salon's tab of the mod's own for the NPC nails, behind the salon's three.
std::atomic<bool> g_npc_nails_tab{false};

void add_npc_nails_tab()
{
    static bool tried = false;
    if (tried || !g_game_base)
        return;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.npc_styles || !s.npc_tab) {
        if (remove_node(g_game_base, kNailSalon, kNpcNailsTabNode) && g_log)
            g_log("NPC tab of the nail salon: taken out again");
        tried = true;
        return;
    }
    const TabResult r = add_tab_after(g_game_base, kNailSalon, 0x1A00A9D5u, kNpcNailsTabNode); // second, behind Short Nails
    if (r == TabResult::NotReady)
        return; // the shop catalog is not loaded yet
    tried = true;
    g_npc_nails_tab.store(r != TabResult::NotFound);
    if (g_log)
        g_log(std::string("NPC tab of the nail salon: ") +
              (r == TabResult::Added ? "added" : r == TabResult::NotFound ? "no place found" : "there already"));
}

// Tabs of the mod's own for one kind of NPC style each, in a row of tabs of the game's: the barbers' NPC hair
// colours and NPC make-up, the studios' NPC tattoos (one tab per body zone) and NPC piercings. A tab's items are made
// from the items of the row's own tabs (models of an entry), read from the shop's tree.
struct NpcKindTab {
    uint32_t node;   // the tab's own node
    uint32_t row;    // the node whose tabs it joins
    bool studio;     // a tattoo studio's row, else a barber's
    bool at_end;     // behind the row's tabs, else behind the first one (Nico 2026-12-11: always second)
    int group;       // every NPC style of this StyleGroup goes into the tab ...
    uint64_t pages;  // ... of these Z-ROX pages (bit per page); group -1: what fits the row's own items
    const char* name;
    uint32_t own_tab = 0; // the row is a list without tabs in the game: the tab that takes the list's own items
};
constexpr uint64_t kAllPages = ~0ull;
constexpr NpcKindTab kNpcKindTabs[] = {
    {kNpcHairColorTabNode, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1, "hair colours"},
    {kNpcMakeupTabNode, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup), kAllPages, "make-up"},
    {kNpcBeardTabNode, 0x509DE9C8u, false, false, static_cast<int>(StyleGroup::FacialHair), 1ull << 3 | 1ull << 5, "beards"},
    {kNpcBeardColorTabNode, 0x3F76EDD7u, false, false, static_cast<int>(StyleGroup::FacialHair), 1ull << 4 | 1ull << 6,
     "beard colours", kBeardColorOwnTabNode},
    // Grillz: no tabs (Nico 2026-12-12: with them the studio menu did not open Grillz); NPC grillz are in its list.
    {kNpcTattooTabNode + 0, 0x3F83FAF0u, true, false, -1, kAllPages, "tattoos, head and neck"},
    {kNpcTattooTabNode + 1, 0x70A61001u, true, false, -1, kAllPages, "tattoos, torso"},
    {kNpcTattooTabNode + 2, 0x12D4399Au, true, false, -1, kAllPages, "tattoos, back"},
    {kNpcTattooTabNode + 3, 0x0B11EA18u, true, false, -1, kAllPages, "tattoos, left arm"},
    {kNpcTattooTabNode + 4, 0xD3205979u, true, false, -1, kAllPages, "tattoos, right arm"},
    {kNpcTattooTabNode + 5, 0x1EDAB085u, true, false, -1, kAllPages, "tattoos, legs front"},
    {kNpcTattooTabNode + 6, 0x46FFBF1Eu, true, false, -1, kAllPages, "tattoos, legs back"},
    {kNpcTattooTabNode + 7, 0xEFDD9DB8u, true, false, -1, kAllPages, "tattoos, left leg"},
    {kNpcTattooTabNode + 8, 0x362DF68Bu, true, false, -1, kAllPages, "tattoos, right leg"},
    {kNpcTattooTabNode + 9, 0xB4A6AD3Eu, true, false, -1, kAllPages, "tattoos, left leg back"},
    {kNpcTattooTabNode + 10, 0x04E63643u, true, false, -1, kAllPages, "tattoos, right leg back"},
    // Piercings: every NPC piercing (235 of 293 have kit category 1B2AE76C, which only story piercings outside the
    // studio rows have, so by category the tab held 52).
    {kNpcPiercingTabNode, 0x9AB9D8BEu, true, false, static_cast<int>(StyleGroup::Piercings), kAllPages, "piercings"},
};
// shop type << 32 | node: the nodes of the game's whose NPC styles are in a tab of the mod's instead.
SafeMutex g_kind_rows_mutex;
std::unordered_set<uint64_t> g_kind_row_nodes;

void add_npc_kind_tabs()
{
    static bool tried = false;
    if (tried || !g_game_base)
        return;
    const RuleSettings& s = g_rules->settings();
    const bool wanted = s.enabled && s.npc_styles && s.npc_tab && s.npc_kind_tabs;
    std::unordered_set<uint64_t> covered;
    for (uint32_t type : {kTattooJason, kTattooLucia})
        join_list(g_game_base, type, 0x0AC93C74u, kGrillzOwnTabNode); // split by an earlier build in this session
    for (const NpcKindTab& t : kNpcKindTabs) {
        for (uint32_t type : {t.studio ? kTattooJason : kBarberJason, t.studio ? kTattooLucia : kBarberLucia}) {
            if (!wanted || (t.own_tab && !s.npc_list_tabs)) {
                if (t.own_tab)
                    join_list(g_game_base, type, t.row, t.own_tab);
                else
                    remove_node(g_game_base, type, t.node);
                continue;
            }
            const TabResult r = t.own_tab ? split_list(g_game_base, type, t.row, t.own_tab, t.node)
                                          : add_tab_in_row(g_game_base, type, t.row, t.node, t.at_end);
            if (r == TabResult::NotReady)
                return; // the shop catalog is not loaded yet
            if (r != TabResult::NotFound) {
                std::vector<TabItem> items;
                std::vector<uint32_t> nodes;
                if (items_below(g_game_base, type, t.row, items, nodes))
                    for (uint32_t n : nodes)
                        if (n != t.node && n != t.row)
                            covered.insert((static_cast<uint64_t>(type) << 32) | n);
            }
            if (g_log) {
                char line[140];
                std::snprintf(line, sizeof line, "NPC tab for %s of shop %08X: %s", t.name, type,
                              r == TabResult::Added ? "added" : r == TabResult::NotFound ? "the shop has no such row" :
                              "there already");
                g_log(line);
            }
        }
    }
    {
        std::lock_guard<SafeMutex> g(g_kind_rows_mutex);
        g_kind_row_nodes = std::move(covered);
    }
    tried = true;
}

// Whether `node` is a tab of the game's whose NPC styles the mod shows in a tab of their own instead.
bool node_has_npc_kind_tab(uint32_t type, uint32_t node)
{
    std::lock_guard<SafeMutex> g(g_kind_rows_mutex);
    return g_kind_row_nodes.count((static_cast<uint64_t>(type) << 32) | node) != 0;
}

// The menu entries that take the mod's styles off again (mod_actions.hpp).
constexpr uint32_t kCreativeTabNode = 0xE21B90DEu; // Creative Styles' first tab, with items at both barbers
constexpr uint32_t kGrillzNode = 0x0AC93C74u;
constexpr uint32_t kBeardColorNode = 0x3F76EDD7u; // Facial Hair Color, in both barbers' main lists
constexpr uint32_t kNailsFirstTab = 0x1A00A9D5u, kNailsSecondTab = 0x5E06E920u, kNailsLastTab = 0x763AE512u;
constexpr uint32_t kResetShopTypes[] = {kBarberJason, kBarberLucia, kTattooJason, kTattooLucia, kNailSalon};

constexpr ResetShop reset_shop_of(uint32_t type)
{
    return type == kBarberJason || type == kBarberLucia ? ResetShop::Barber :
           type == kNailSalon ? ResetShop::NailSalon : ResetShop::Studio;
}

// The nail salon's tile crashed the game when it was highlighted (2026-12-11, 0.26.2), so its entry has a switch
// of its own (remove_nails_entry) until it is confirmed in the salon.
bool reset_entry_ready(const ResetAction& a)
{
    return a.shop != ResetShop::NailSalon || g_rules->settings().remove_nails_entry;
}

void add_reset_entry()
{
    static bool tried = false;
    if (tried || !g_game_base)
        return;
    const RuleSettings& s = g_rules->settings();
    const bool wanted = s.enabled && s.npc_styles && s.remove_entry;
    // Nodes an earlier load of the mod in this game session left behind.
    int removed = 0;
    for (uint32_t type : kResetShopTypes) {
        const ResetShop shop = reset_shop_of(type);
        removed += remove_node(g_game_base, type, kResetLegacyTab) ? 1 : 0;
        for (const ResetAction& a : kResetActions)
            if (a.node && (!wanted || a.shop != shop || !reset_entry_ready(a)))
                removed += remove_node(g_game_base, type, a.node) ? 1 : 0;
    }
    if (removed && g_log)
        g_log("menu entries to take the mod's styles off: " + std::to_string(removed) +
              " nodes taken out of the shops' menus again");
    if (!wanted) {
        tried = true;
        return;
    }
    bool ready = true;
    for (uint32_t type : kResetShopTypes) {
        const ResetShop shop = reset_shop_of(type);
        // Entries that hold their tile themselves, like the one they stand behind: Facial Hair Color in the
        // barbers' main list, Grillz in the studios', the last tab in the nail salon (or the mod's NPC tab there).
        uint32_t behind = shop == ResetShop::Barber ? kBeardColorNode : shop == ResetShop::Studio ? kGrillzNode :
                          kNailsLastTab;
        for (const ResetAction& a : kResetActions) {
            if (!a.node || a.shop != shop || !reset_entry_ready(a))
                continue;
            const TabResult r = add_tab_after(g_game_base, type, behind, a.node);
            behind = a.node;
            ready = ready && r != TabResult::NotReady;
            if (g_log && r != TabResult::NotReady) {
                char line[140];
                std::snprintf(line, sizeof line, "menu entry %08X to take the mod's styles off, shop %08X: %s", a.node,
                              type,
                              r == TabResult::Added ? "added" : r == TabResult::NotFound ? "no place found" : "there already");
                g_log(line);
            }
        }
    }
    if (ready)
        tried = true;
}

// An entry's one tile: an item entry like the shop's own next to it, under the tile's key.
bool answer_reset_entry(NativeCallContext* c, uint32_t type, uint32_t node)
{
    if (std::find(std::begin(kResetShopTypes), std::end(kResetShopTypes), type) == std::end(kResetShopTypes))
        return false;
    const ResetShop shop = reset_shop_of(type);
    const ResetAction* action = nullptr;
    for (const ResetAction& a : kResetActions)
        if (a.node && a.node == node && a.shop == shop)
            action = &a;
    if (!action)
        return false;
    static SafeMutex mutex;
    // By shop type and entry; the game keeps the address it is given.
    static std::unordered_map<uint64_t, std::array<SetEntry, 2>> tiles;
    std::lock_guard<SafeMutex> g(mutex);
    const uint64_t slot = (uint64_t(type) << 32) | node;
    auto it = tiles.find(slot);
    if (it == tiles.end()) {
        const uint64_t asked = c->args[1];
        c->args[1] = shop == ResetShop::Barber ? kCreativeTabNode : shop == ResetShop::Studio ? kGrillzNode : kNailsFirstTab;
        g_orig_set_entries(c);
        c->args[1] = asked;
        const auto* span = reinterpret_cast<const SetEntrySpan*>(c->result);
        if (shop == ResetShop::Studio && (!span->entries || span->count == 0)) {
            c->args[1] = kGrillzOwnTabNode; // Grillz has tabs of the mod's: its items are in the first
            g_orig_set_entries(c);
            c->args[1] = asked;
        }
        if (!span->entries || span->count == 0 || span->stride != sizeof(SetEntry))
            return true; // answered like the list beside it would be: empty
        std::array<SetEntry, 2> made{span->entries[0], span->entries[0]};
        for (uint32_t key : {action->item, action->all_item}) {
            if (!key)
                continue;
            const size_t index = virtual_style_index(key);
            if (index != SIZE_MAX)
                force_style_template(index, made[0].item);
            if (g_log) {
                char line[160];
                std::snprintf(line, sizeof line, "tile %08X to take styles off in shop %08X: stands on item %08X", key,
                              type, made[0].item);
                g_log(line);
            }
        }
        made[0].item = action->item;
        made[1].item = action->all_item;
        it = tiles.emplace(slot, made).first;
    }
    auto* span = reinterpret_cast<SetEntrySpan*>(c->result);
    span->entries = it->second.data();
    // The second tile only in a game session whose item tables hold it (they are extended at the game's start).
    span->count = action->all_item && g_rules->settings().remove_all_tiles && npc_style_has_own_ui_data(action->all_item) ? 2 : 1;
    span->stride = sizeof(SetEntry);
    return true;
}

// The tabs for the other character's styles ("Jason" at Lucia's shops, "Lucia" at Jason's), by shop type and node.
PartnerTabs g_partner_tabs; // guarded by g_partner_mutex
std::string g_jason_tab = "Jason", g_lucia_tab = "Lucia";

const PartnerTab* partner_tab(uint32_t type, uint32_t node)
{
    for (const PartnerTab& t : g_partner_tabs.tabs)
        if (t.shop_type == type && t.key == node)
            return &t;
    return nullptr;
}

// The tabs only the other character's shop has (beards at Lucia's barber, make-up at Jason's ...).
void add_missing_tabs()
{
    static bool done = false;
    if (done || !g_game_base)
        return;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.missing_tabs)
        return;
    for (uint32_t type : {kBarberJason, kBarberLucia, kTattooJason, kTattooLucia}) {
        const uint32_t partner = g_rules->partner_type(type);
        if (!partner)
            return; // other character's styles are off
        std::vector<uint32_t> keys;
        PartnerTabs tabs;
        const int added = share_missing_tabs(g_game_base, type, partner, &keys, s.partner_tab ? &tabs : nullptr);
        if (added < 0)
            return; // the shop catalog is not loaded yet
        {
            const bool lucias = type == kBarberLucia || type == kTattooLucia;
            std::lock_guard<SafeMutex> g(g_partner_mutex);
            for (PartnerTab& t : tabs.tabs) {
                item_texts_add(t.key, lucias ? g_jason_tab : g_lucia_tab);
                if (g_log && s.developer) {
                    char text[120];
                    std::snprintf(text, sizeof text, "dev: tab %08X in row %08X of %08X: %zu styles of the other character",
                                  t.key, t.row, type, t.items.size());
                    g_log(text);
                }
                g_partner_tabs.tabs.push_back(std::move(t));
            }
            g_partner_tabs.covered.insert(tabs.covered.begin(), tabs.covered.end());
        }
        if (g_log) {
            char text[64];
            std::snprintf(text, sizeof text, "tabs of the other character's shop for %08X: %d added", type, added);
            std::string line = text;
            for (uint32_t key : keys) {
                std::snprintf(text, sizeof text, " %08X", key);
                line += text;
            }
            g_log(line);
            if (s.developer) {
                std::snprintf(text, sizeof text, "dev: tree of %08X", type);
                g_log(text + describe_shop_tree(g_game_base, type));
            }
        }
    }
    done = true;
}

std::wstring g_logo_file, g_symbol_file;

void load_logo_now()
{
    if (g_rules && g_rules->settings().enabled && g_rules->settings().npc_styles && g_rules->settings().logo &&
        g_game_base && !g_logo_file.empty() && g_log)
        mod_picture_load(g_game_base, g_logo_file, g_symbol_file, g_log);
}

// Developer diagnostics: what a style shop's menu asks for as tabs and what the game answers (each different
// question once). Shows whether the menu reaches the tabs taken over from the other character's shop.
void log_subsets(const NativeCallContext* c)
{
    if (!g_log || c->arg_count < 2)
        return;
    const uint32_t type = arg_u32(c, 0);
    if (std::find(std::begin(kStyleShopTypes), std::end(kStyleShopTypes), type) == std::end(kStyleShopTypes))
        return;
    // The path: a script array (count, then one 8-byte cell per node key).
    std::string line;
    char text[48];
    uint64_t seen_key = type;
    const auto* path = reinterpret_cast<const uint64_t*>(c->args[1]);
    MEMORY_BASIC_INFORMATION mbi{};
    if (path && VirtualQuery(path, &mbi, sizeof mbi) && mbi.State == MEM_COMMIT &&
        !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) && path[0] <= 8)
        for (uint64_t i = 1; i <= path[0]; ++i) {
            std::snprintf(text, sizeof text, " %08X", static_cast<uint32_t>(path[i]));
            line += text;
            seen_key = seen_key * 31 + static_cast<uint32_t>(path[i]);
        }
    std::string answer;
    const auto* span = reinterpret_cast<const SetEntrySpan*>(c->result);
    if (span && span->entries && span->count <= 64 && span->stride >= 8 && span->stride <= 64 &&
        VirtualQuery(span->entries, &mbi, sizeof mbi) && mbi.State == MEM_COMMIT &&
        !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
        for (uint32_t i = 0; i < span->count; ++i) {
            const auto* e = reinterpret_cast<const uint8_t*>(span->entries) + size_t(i) * span->stride;
            std::snprintf(text, sizeof text, " %08X", *reinterpret_cast<const uint32_t*>(e));
            answer += text;
            seen_key = seen_key * 31 + *reinterpret_cast<const uint32_t*>(e);
        }
    } else if (c->result) {
        std::snprintf(text, sizeof text, " (cells %016llX %016llX)", static_cast<unsigned long long>(c->result[0]),
                      static_cast<unsigned long long>(c->result[1]));
        answer = text;
    }
    static SafeMutex m;
    static std::unordered_set<uint64_t> seen;
    {
        std::lock_guard<SafeMutex> g(m);
        if (!seen.insert(seen_key).second || seen.size() > 200)
            return;
    }
    std::snprintf(text, sizeof text, "dev: tabs asked of %08X, path", type);
    g_log(text + (line.empty() ? std::string(" (none)") : line) + " ->" + (answer.empty() ? " nothing" : answer));
}

// The shop trees are the game's own data, and more than one script asks for them at a time (the barber's and the
// nail salon's menus were seen in the same moment). The mod changes the trees, so both natives that read them take
// turns: without this, a tab being moved by one call was read half-moved by the other, and a barber showed no menu.
std::recursive_mutex g_tree_mutex;

// The mod's nodes in the shop trees and what it keeps about them (the other character's tabs, the rows with an NPC
// tab). Each step runs until it is done once per load of the mod.
void prepare_shop_trees()
{
    add_npc_tab();
    add_missing_tabs();
    add_npc_kind_tabs();
    add_npc_nails_tab(); // before the entry that stands behind it
    add_reset_entry();
}

void detour_subsets(NativeCallContext* c)
{
    const HookTimer timer(Timed::ItemLists);
    std::lock_guard<std::recursive_mutex> tree(g_tree_mutex);
    // A shop menu is about to ask for its tabs: this is the script thread, and nothing is on screen yet.
    prepare_shop_trees();
    load_logo_now();
    g_orig_subsets(c);
    if (g_rules->settings().developer)
        log_subsets(c);
}

// The nail salon's NPC tab: the NPC nails that fit the salon's own two lists, standing on entries of those. The
// salon's own nails are not in it.
void answer_npc_nails(NativeCallContext* c)
{
    static std::vector<SetEntry> list;
    static bool complete = false;
    static int builds = 0;
    std::lock_guard<SafeMutex> g(g_merged_mutex);
    if (!complete && builds < 20) {
        ++builds;
        std::vector<SetEntry> merged;
        const uint64_t asked = c->args[1];
        for (uint32_t tab : {kNailsFirstTab, kNailsSecondTab}) {
            c->args[1] = tab;
            g_orig_set_entries(c);
            const auto* own = reinterpret_cast<const SetEntrySpan*>(c->result);
            if (own->entries && own->count && own->stride == sizeof(SetEntry))
                merged.insert(merged.end(), own->entries, own->entries + own->count);
        }
        c->args[1] = asked;
        std::unordered_set<uint32_t> have;
        for (const SetEntry& e : merged)
            have.insert(e.item);
        const size_t own = merged.size();
        bool incomplete = false;
        const bool wanted = g_rules->settings().enabled && g_rules->settings().npc_styles;
        const size_t added = wanted && own ? add_npc_styles(merged, have, own, kNailsFirstTab, 0, incomplete) : 0;
        complete = own != 0 && !incomplete;
        g_retired_lists.push_back(std::move(list)); // the game may still read the span it was given
        list.assign(merged.begin() + static_cast<std::ptrdiff_t>(own), merged.end());
        if (g_log) {
            char line[160];
            std::snprintf(line, sizeof line, "NPC tab of the nail salon: %zu NPC nails (the salon's own lists: %zu)%s",
                          added, own, complete ? "" : ", kit data still missing");
            g_log(line);
        }
    }
    on_style_shop_visit();
    set_current_studio(0);
    auto* span = reinterpret_cast<SetEntrySpan*>(c->result);
    span->entries = list.empty() ? nullptr : list.data();
    span->count = static_cast<uint32_t>(list.size());
    span->stride = sizeof(SetEntry);
}

bool answer_npc_kind_tab(NativeCallContext* c, uint32_t type, uint32_t node)
{
    const bool barber = type == kBarberJason || type == kBarberLucia;
    const bool studio = type == kTattooJason || type == kTattooLucia;
    if (!barber && !studio)
        return false;
    const NpcKindTab* t = nullptr;
    for (const NpcKindTab& known : kNpcKindTabs)
        if (known.node == node && known.studio == studio)
            t = &known;
    if (!t)
        return false;
    struct Made {
        std::vector<SetEntry> list;
        bool complete = false;
        int builds = 0;
        size_t faces = 0;
        uint32_t model = 0; // the own item the NPC styles borrow their data from, when it is one for all
        bool model_worn = false;
    };
    static std::unordered_map<uint64_t, Made> made_lists;
    const bool head = t->row == kHeadNeckNode;
    const std::vector<uint32_t> faces = head ? loaded_face_tattoos() : std::vector<uint32_t>{};
    std::lock_guard<SafeMutex> g(g_merged_mutex);
    Made& made = made_lists[(static_cast<uint64_t>(type) << 32) | node];
    // The menu reads "applied" for an NPC style from the item it borrows its data from, so that must be one the
    // character does not wear: the list is made again when it has been put on.
    const uint32_t inventory = known_inventory();
    const bool can_ask_worn = inventory && inventory_calls_ready();
    const bool model_put_on = made.model && !made.model_worn && can_ask_worn && inventory_item_worn(inventory, made.model);
    if ((!made.complete && made.builds < 20) || made.faces != faces.size() || model_put_on) {
        ++made.builds;
        made.faces = faces.size();
        // The items of the row's own tabs; a row this shop only took over from the other character's has none of
        // its own, so the other shop's are the models then.
        std::vector<TabItem> items;
        std::vector<uint32_t> nodes;
        items_below(g_game_base, type, t->row, items, nodes);
        if (items.empty()) {
            const uint32_t other = type == kBarberJason ? kBarberLucia : type == kBarberLucia ? kBarberJason :
                                   type == kTattooJason ? kTattooLucia : kTattooJason;
            nodes.clear();
            items_below(g_game_base, other, t->row, items, nodes);
        }
        std::vector<SetEntry> merged;
        std::unordered_set<uint32_t> have;
        for (const TabItem& item : items) {
            if (!have.insert(item.item).second)
                continue;
            SetEntry e;
            std::memcpy(&e, &item, sizeof e);
            merged.push_back(e);
        }
        const size_t own = merged.size();
        made.model = 0;
        made.model_worn = false;
        if (t->group >= 0 && own && can_ask_worn) {
            std::stable_partition(merged.begin(), merged.end(),
                                  [&](const SetEntry& e) { return !inventory_item_worn(inventory, e.item); });
            made.model = merged[0].item;
            made.model_worn = inventory_item_worn(inventory, made.model); // every own item is worn: nothing better
        }
        // A studio's zone row: the other studio's items of the same row lend their kit categories too.
        std::vector<SetEntry> other_models;
        if (studio && t->group < 0 && g_rules->settings().other_studio_zones) {
            const uint32_t other = type == kTattooJason ? kTattooLucia : kTattooJason;
            std::vector<TabItem> other_items;
            std::vector<uint32_t> other_nodes;
            if (items_below(g_game_base, other, t->row, other_items, other_nodes))
                for (const TabItem& item : other_items) {
                    if (have.count(item.item))
                        continue;
                    SetEntry e;
                    std::memcpy(&e, &item, sizeof e);
                    other_models.push_back(e);
                }
        }
        bool incomplete = false;
        const bool wanted = g_rules->settings().enabled && g_rules->settings().npc_styles;
        size_t added = wanted && own ? add_npc_styles(merged, have, own, t->row, studio ? type : 0, incomplete, t->group,
                                                      t->pages, other_models.empty() ? nullptr : &other_models) : 0;
        if (wanted && own && head)
            added += add_face_tattoos(type, merged, have, faces);
        // 0.32.196: the beard tab starts with a tile that takes the mod's beards off (like the shop's own entry).
        // 0.32.234 (Nico 08:22): not in the beard colours tab (same group, pages 4 and 6).
        if (wanted && own && barber && t->group == static_cast<int>(StyleGroup::FacialHair) && (t->pages & (1ull << 3)) &&
            g_rules->settings().remove_entry) {
            static bool templated = false;
            if (!templated) {
                templated = true;
                // 0.32.269: the template its item entries were made of stays (the beards' own, item_tables.cpp); the
                // tab's first beard only when it has none yet.
                if (const size_t index = virtual_style_index(kBeardOffTile); index != SIZE_MAX)
                    set_style_template(index, merged[0].item);
                if (g_log) {
                    char line[120];
                    std::snprintf(line, sizeof line, "tile %08X to take beards off in the NPC beard tab: stands on item %08X",
                                  kBeardOffTile, virtual_template(kBeardOffTile));
                    g_log(line);
                }
            }
            // 0.32.250 (Nico 09:37: Clean Shaven must work exactly like the other beards; log 09:37:06: the game's
            // own check of the purchase answers 59CD03F1 for the mod's tile E57D5A3E - no kit of that name exists -
            // so nothing is booked and the shop never moves its tick). The barber's own "Shaves" list (node
            // 6683B22B, Jason's shop; Lucia's shows it too) holds the game's real shave items: the one named clean
            // shaven (else one whose outfit puts on no kit) takes the tile's place, bought, ticked and saved by the
            // game like any of its items. Every item of the list is logged once with its name and kits.
            static uint32_t shave_item = 0;
            static SetEntry shave_entry{};
            static bool looked = false;
            if (!looked) {
                std::vector<TabItem> shaves;
                std::vector<uint32_t> shave_nodes;
                // 0.32.256 (log 09:54:32: "Shaves" 6683B22B are 27 shaved HAIR designs, no beard item): the game's
                // beard lists are looked through instead - Standard 9D468CD0, Signature 67EC88AD, Magazine 84CD3221.
                for (uint32_t node : {0x9D468CD0u, 0x67EC88ADu, 0x84CD3221u}) {
                    std::vector<TabItem> part;
                    std::vector<uint32_t> part_nodes;
                    if (items_below(g_game_base, kBarberJason, node, part, part_nodes))
                        for (const TabItem& it : part)
                            if (!is_virtual_item(it.item))
                                shaves.push_back(it);
                }
                if (!shaves.empty()) {
                    looked = true;
                    uint32_t by_name = 0, by_kits = 0;
                    for (const TabItem& it : shaves) {
                        uint32_t name = 0, title = 0;
                        std::string n, tt;
                        if (ui_text_labels(g_game_base, it.item, name, title)) {
                            game_text(name, n);
                            game_text(title, tt);
                        }
                        const std::vector<uint32_t> kits = kits_of_item(it.item);
                        std::string low_name = n + " " + tt;
                        for (char& ch : low_name)
                            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                        if (!by_name && (low_name.find("clean") != std::string::npos ||
                                         low_name.find("shaven") != std::string::npos ||
                                         low_name.find("no beard") != std::string::npos ||
                                         low_name.find("rasiert") != std::string::npos ||
                                         low_name.find("glatt") != std::string::npos))
                            by_name = it.item;
                        if (!by_kits && kits.empty())
                            by_kits = it.item;
                        if (g_log) {
                            char line[200];
                            std::snprintf(line, sizeof line, "barber beards: item %08X \"%s\" / \"%s\", %zu kits%s%08X",
                                          it.item, n.c_str(), tt.c_str(), kits.size(), kits.empty() ? " " : ", first ",
                                          kits.empty() ? 0u : kits[0]);
                            g_log(line);
                        }
                    }
                    shave_item = by_name ? by_name : by_kits;
                    for (const TabItem& it : shaves)
                        if (it.item == shave_item)
                            std::memcpy(&shave_entry, &it, sizeof shave_entry);
                    set_beard_off_item(shave_item);
                    if (g_log) {
                        char line[160];
                        std::snprintf(line, sizeof line, "barber beards: %zu items, the NPC beard tab's Clean Shaven tile is %s %08X",
                                      shaves.size(), shave_item ? (by_name ? "the game's item (by name)" : "the game's item (no kits)")
                                                                : "the mod's own tile, no shave item found:", shave_item ? shave_item : kBeardOffTile);
                        g_log(line);
                    }
                }
            }
            if (shave_item) {
                merged.insert(merged.begin() + static_cast<std::ptrdiff_t>(own), shave_entry);
            } else {
                SetEntry e = merged[0];
                e.item = kBeardOffTile;
                merged.insert(merged.begin() + static_cast<std::ptrdiff_t>(own), e);
            }
        }
        made.complete = own != 0 && !incomplete;
        g_retired_lists.push_back(std::move(made.list)); // the game may still read the span it was given
        made.list.assign(merged.begin() + static_cast<std::ptrdiff_t>(own), merged.end());
        // The menu leaves out tiles whose kit the game has not loaded, so such a tile is never bound and would never
        // ask for its NPC outfit: a barber's kind tab asks for all of its styles' outfits when it is made (make-up:
        // 218 styles in 47 models; with on-demand loading only the ~138 already loaded were shown, 0.32.1).
        // Studios: Head & Neck (~70 models) and Piercings (~26) too; the body zones would want hundreds of models
        // together (0.28.0 crashed with 517), their tiles still come as the kits get loaded.
        if (!npc_tiles_always() && ((barber && t->group >= 0) || (studio && (head || t->node == kNpcPiercingTabNode))))
            for (const SetEntry& e : made.list)
                npc_outfit_wanted(e.item);
        if (g_log) {
            char line[180];
            std::snprintf(line, sizeof line, "NPC tab for %s of shop %08X: %zu NPC styles (the row's own tabs: %zu items)%s",
                          t->name, type, added, own, made.complete ? "" : ", kit data still missing");
            g_log(line);
            for (size_t at = 0; at < made.list.size(); at += 40) {
                std::string kits = std::string("NPC tab list (") + t->name + "):";
                for (size_t i = at; i < made.list.size() && i < at + 40; ++i) {
                    char k[12];
                    std::snprintf(k, sizeof k, " %08X", made.list[i].item);
                    kits += k;
                }
                g_log(kits.c_str());
            }
        }
        // Which NPC tattoos are in no zone's tab of this studio: once every zone tab of it was made (log).
        if (studio && g_log) {
            static std::unordered_map<uint32_t, std::unordered_map<uint32_t, std::vector<uint32_t>>> zone_lists;
            auto& zones = zone_lists[type];
            std::vector<uint32_t>& mine = zones[node];
            mine.clear();
            for (const SetEntry& e : made.list)
                mine.push_back(e.item);
            static std::unordered_set<uint32_t> told;
            size_t zone_tabs = 0;
            for (const NpcKindTab& k : kNpcKindTabs)
                zone_tabs += k.studio && k.row != 0x9AB9D8BEu && k.row != 0x0AC93C74u ? 1 : 0;
            size_t made_zones = 0;
            std::unordered_set<uint32_t> placed;
            for (const NpcKindTab& k : kNpcKindTabs)
                if (k.studio && k.row != 0x9AB9D8BEu && k.row != 0x0AC93C74u)
                    if (const auto z = zones.find(k.node); z != zones.end()) {
                        ++made_zones;
                        placed.insert(z->second.begin(), z->second.end());
                    }
            if (made_zones == zone_tabs && told.insert(type).second) {
                std::map<uint32_t, size_t> by_category;
                size_t missing = 0, tattoos = 0;
                for (const AppearanceItem& v : kVirtualStyleKits)
                    if (v.group == StyleGroup::Tattoos && !is_reset_item(v.hash)) {
                        ++tattoos;
                        if (!placed.count(v.hash)) {
                            ++missing;
                            ++by_category[kit_category(v.hash)];
                        }
                    }
                std::string text = "NPC tattoos of studio " + [&] { char b[12]; std::snprintf(b, sizeof b, "%08X", type); return std::string(b); }() +
                                   ": " + std::to_string(tattoos - missing) + " of " + std::to_string(tattoos) +
                                   " are in a zone's tab; not in any, by kit category:";
                for (const auto& [cat, n] : by_category) {
                    char b[24];
                    std::snprintf(b, sizeof b, " %08X:%zu", cat, n);
                    text += b;
                }
                g_log(text);
            }
        }
    }
    on_style_shop_visit();
    set_current_studio(studio ? type : 0);
    // Research (Nico 2026-12-11: every NPC beard colour reads "Applied" at Jason's): the calls and texts about the
    // tab's first style are written down, anew every 30 s the tab is asked.
    if (static uint64_t last = 0; g_log && g_rules->settings().developer && node == kNpcBeardColorTabNode && !made.list.empty() &&
                                  GetTickCount64() - last > 30000) {
        last = GetTickCount64();
        watch_item_calls(made.list[0].item);
        if (g_log) {
            char line[120];
            std::snprintf(line, sizeof line, "watch %08X: first NPC beard colour of shop %08X, its calls are written down",
                          made.list[0].item, type);
            g_log(line);
        }
    }
    if (studio)
        note_studio_node(type, node);
    g_list_type.store(type, std::memory_order_relaxed);
    auto* span = reinterpret_cast<SetEntrySpan*>(c->result);
    span->entries = made.list.empty() ? nullptr : made.list.data();
    span->count = static_cast<uint32_t>(made.list.size());
    span->stride = sizeof(SetEntry);
    return true;
}

// A variant group node of the NPC hairstyles (0.32.180): its items are the group's hairstyles, each with the item
// data of the barber's first Special hairstyle (as the NPC tab's tiles).
void answer_hair_group(NativeCallContext* c, uint32_t type, uint32_t node)
{
    const uint64_t asked = c->args[1];
    c->args[1] = kHairstyleSpecialNode;
    g_orig_set_entries(c);
    c->args[1] = asked;
    auto* span = reinterpret_cast<SetEntrySpan*>(c->result);
    const std::vector<uint32_t>* kits = hair_variant_group(node - kHairGroupNodeBase);
    if (!span->entries || !span->count || span->stride != sizeof(SetEntry) || !kits || !g_rules->settings().enabled ||
        !g_rules->settings().npc_styles) {
        span->count = 0;
        return;
    }
    set_hair_template(span->entries[0].item);
    const uint64_t key = ((static_cast<uint64_t>(type) << 32) | node) ^ 0x0400000000000000ull;
    std::lock_guard<SafeMutex> g(g_merged_mutex);
    auto it = g_merged.find(key);
    if (it == g_merged.end()) {
        std::vector<SetEntry> list;
        for (uint32_t kit : *kits) {
            if (!npc_tiles_always())
                npc_outfit_wanted(kit);
            SetEntry e = span->entries[0];
            e.item = kit;
            list.push_back(e);
        }
        it = g_merged.emplace(key, std::move(list)).first;
        static int lines = 0;
        if (g_log && lines++ < 12) {
            char line[140];
            std::snprintf(line, sizeof line, "hair variants: group node %08X of %08X asked: %zu hairstyles (first %08X)",
                          node, type, it->second.size(), it->second.empty() ? 0u : it->second[0].item);
            g_log(line);
        }
    }
    span->entries = it->second.data();
    span->count = static_cast<uint32_t>(it->second.size());
    span->stride = sizeof(SetEntry);
}

void answer_set_entries(NativeCallContext* c)
{
    std::lock_guard<std::recursive_mutex> tree(g_tree_mutex);
    if (c->arg_count < 2 || !c->result)
        return g_orig_set_entries(c);
    // A shop menu that was open while the mod was loaded again asks for no tabs any more: without this its tab for
    // the other character's styles stayed empty and nameless, and the NPC styles of rows with an NPC tab were mixed
    // into the game's tabs (2026-12-12, hot reload in the studio).
    if (std::find(std::begin(kStyleShopTypes), std::end(kStyleShopTypes), arg_u32(c, 0)) != std::end(kStyleShopTypes))
        prepare_shop_trees();
    const uint32_t type = arg_u32(c, 0);
    const uint32_t node = arg_u32(c, 1);
    // The mod's own tab has no items in the game's tree: the barber's Special tab is asked instead, whose first
    // hairstyle stands in for the NPC hairstyles (they are added to the answer below).
    if (answer_reset_entry(c, type, node))
        return;
    if (type == kNailSalon && node == kNpcNailsTabNode) {
        answer_npc_nails(c);
        return;
    }
    if (answer_npc_kind_tab(c, type, node))
        return;
    if ((type == kBarberJason || type == kBarberLucia) && hair_group_node(node)) {
        answer_hair_group(c, type, node);
        return;
    }
    // The mod's own hairstyle tabs: NPCs (hairstyles only the mod brings) and Variants (the game's models).
    const bool variant_tab = node == kNpcHairVariantTabNode && (type == kBarberJason || type == kBarberLucia);
    const bool npc_tab = (node == kNpcTabNode && (type == kBarberJason || type == kBarberLucia)) || variant_tab;
    if (npc_tab) {
        const uint64_t asked = c->args[1];
        c->args[1] = kHairstyleSpecialNode;
        g_orig_set_entries(c);
        c->args[1] = asked;
    } else {
        g_orig_set_entries(c);
    }
    auto* span = reinterpret_cast<SetEntrySpan*>(c->result);
    const bool nothing = span->count == 0 || !span->entries; // a node without items may come without a stride
    if (span->stride != sizeof(SetEntry) && !(nothing && span->stride == 0))
        return;
    const uint32_t partner = g_rules->partner_type(type);
    if (partner) // other lists (clothes, a shop without a partner ...) do not change whose shop the player is in
        g_list_type.store(type, std::memory_order_relaxed);
    const bool barber = type == kBarberJason || type == kBarberLucia;
    const bool tattoo_studio = type == kTattooLucia || type == kTattooJason;
    // The tab for the other character's styles: its items are the mod's list, made when the tab was added.
    if (partner) {
        std::lock_guard<SafeMutex> pg(g_partner_mutex);
        if (const PartnerTab* tab = partner_tab(type, node)) {
            if (tattoo_studio)
                set_current_studio(type);
            const uint64_t key = ((static_cast<uint64_t>(type) << 32) | node) ^ 0x0800000000000000ull;
            std::lock_guard<SafeMutex> g(g_merged_mutex);
            auto it = g_merged.find(key);
            if (it == g_merged.end()) {
                std::vector<SetEntry> list;
                list.reserve(tab->items.size());
                for (const TabItem& e : tab->items) {
                    SetEntry entry;
                    std::memcpy(&entry, &e, sizeof entry);
                    list.push_back(entry);
                    g_partner_items[type].insert(e.item);
                    if (tattoo_studio && !tab->own_items.empty()) {
                        // Pose: an own style of the same position if there is one, else the row's first.
                        uint32_t own_item = tab->own_items[0];
                        const uint32_t cat = kit_category(e.item);
                        for (size_t k = 0; cat && k < tab->own_items.size(); ++k)
                            if (kit_category(tab->own_items[k]) == cat) {
                                own_item = tab->own_items[k];
                                break;
                            }
                        set_pose_stand_in(type, e.item, own_item);
                    }
                }
                it = g_merged.emplace(key, std::move(list)).first;
                if (g_log) {
                    char line[140];
                    std::snprintf(line, sizeof line, "node %08X of %08X: the other character's tab, %zu styles", node,
                                  type, it->second.size());
                    g_log(line);
                }
            }
            span->entries = it->second.data();
            span->count = static_cast<uint32_t>(it->second.size());
            span->stride = sizeof(SetEntry);
            return;
        }
    }
    const bool style_shop = std::find(std::begin(kStyleShopTypes), std::end(kStyleShopTypes), type) !=
                            std::end(kStyleShopTypes);
    bool face_list = false;
    if (tattoo_studio) {
        set_current_studio(type);
        face_list = node == kHeadSignatureNode && g_last_studio_node.load() == kHeadNeckNode;
        note_studio_node(type, node);
    } else if (style_shop) {
        set_current_studio(0);
        g_head_neck_open.store(false, std::memory_order_relaxed);
    }
    if (style_shop)
        on_style_shop_visit();
    // A tab taken over from the other character's shop has no items of its own: they come from the partner below.
    const bool has_own = span->entries && span->count > 0;
    // The nail salon's NPC nails are in the mod's own tab when there is one.
    const bool npc = style_shop && g_rules->settings().enabled && g_rules->settings().npc_styles &&
                     (has_own || (partner && !npc_tab)) && !(type == kNailSalon && g_npc_nails_tab.load());
    // NPC hairstyles: in the mod's own tab, or in the Special tab when there is none.
    const bool npc_hair = npc && has_own && barber && (npc_tab || (node == kHairstyleSpecialNode && !g_npc_tab.load()));
    if (npc_hair)
        set_hair_template(span->entries[0].item); // this barber's own Special hairstyle stands in
    face_list = face_list && npc && has_own;
    if (!partner && !npc) {
        if (npc_tab)
            span->count = 0;
        return;
    }
    const uint64_t key = ((static_cast<uint64_t>(type) << 32) | node) ^ (partner ? 0x8000000000000000ull : 0) ^
                         (npc ? 0x4000000000000000ull : 0) ^ (face_list ? 0x2000000000000000ull : 0) ^
                         (npc_hair ? 0x1000000000000000ull : 0);
    const std::vector<uint32_t> faces = face_list ? loaded_face_tattoos() : std::vector<uint32_t>{};
    std::lock_guard<SafeMutex> g(g_merged_mutex);
    auto it = g_merged.find(key);
    if (it != g_merged.end()) {
        // Put together again when kit data was missing last time, or more face tattoos have loaded since. The old
        // list stays allocated: the game may still read the span it was given.
        static std::unordered_map<uint64_t, int> rebuilds;
        bool rebuild = g_incomplete_lists.count(key) != 0 && ++rebuilds[key] <= 20;
        if (face_list) {
            static std::unordered_map<uint64_t, size_t> face_counts;
            size_t& known = face_counts[key];
            if (faces.size() != known) {
                known = faces.size();
                rebuild = true;
            }
        }
        if (rebuild) {
            g_retired_lists.push_back(std::move(it->second));
            g_merged.erase(it);
            it = g_merged.end();
        }
    }
    if (it == g_merged.end()) {
        // The mod's own tab holds NPC hairstyles only: neither the Special tab's own nor the other character's.
        std::vector<SetEntry> merged(span->entries, span->entries + (span->entries && !npc_tab ? span->count : 0));
        std::unordered_set<uint32_t> have;
        for (const SetEntry& e : merged)
            have.insert(e.item);
        // Rows with a tab for the other character's styles keep their own tabs as the game has them.
        bool in_partner_row = false;
        if (partner && has_own) {
            std::lock_guard<SafeMutex> pg(g_partner_mutex);
            in_partner_row = g_partner_tabs.covered.count((static_cast<uint64_t>(type) << 32) | node) != 0;
        }
        if (partner && !npc_tab && !in_partner_row) {
            uint64_t args[3] = {partner, node, c->arg_count > 2 ? c->args[2] : 0};
            uint64_t res[4] = {};
            NativeCallContext pc{args, res, 3, 0};
            g_orig_set_entries(&pc);
            const auto* other = reinterpret_cast<const SetEntrySpan*>(res);
            if (other->entries && other->stride == sizeof(SetEntry))
                for (uint32_t i = 0; i < other->count; ++i)
                    if (have.insert(other->entries[i].item).second) {
                        merged.push_back(other->entries[i]);
                        {
                            std::lock_guard<SafeMutex> g(g_partner_mutex);
                            g_partner_items[type].insert(other->entries[i].item);
                        }
                        if (tattoo_studio && span->entries && span->count > 0) {
                            // Pose: an own tattoo of the same position if there is one, else the list's first.
                            uint32_t own_item = span->entries[0].item;
                            const uint32_t cat = kit_category(other->entries[i].item);
                            for (uint32_t k = 0; cat && k < span->count; ++k)
                                if (kit_category(span->entries[k].item) == cat) {
                                    own_item = span->entries[k].item;
                                    break;
                                }
                            set_pose_stand_in(type, other->entries[i].item, own_item);
                        }
                    }
        }
        const size_t own = merged.size();
        size_t hair_count = 0;
        if (npc_hair) {
            const SetEntry model = span->entries[0];
            // With the Variants tab, it takes the NPC hairstyles that share a game hairstyle's model and the NPC tab
            // the others; the game's own hairstyles are in neither.
            const bool split = g_variant_tab.load() && node != kHairstyleSpecialNode;
            // 0.32.149: hairstyles of one 3D model are one tile (the group's first); D-pad up / down step through
            // them (hair_variants.cpp).
            auto wanted = [&](uint32_t kit) {
                // 0.32.180: with the game's own variant groups the grouped hairstyles are in the group nodes only.
                if (g_hair_groups.load(std::memory_order_relaxed) && hair_variant_count(kit) > 1)
                    return false;
                return (!split || is_hair_variant(kit) == variant_tab) && hair_variant_tile(kit) == kit;
            };
            // compare_hair: hairstyles of one 3D model together (group order), the rest after them.
            if (g_rules->settings().compare_hair)
                for (const HairDuplicate& h : kHairDuplicates)
                    if (!h.shop_item && is_virtual_hair(h.kit) && wanted(h.kit) && have.insert(h.kit).second) {
                        SetEntry e = model;
                        e.item = h.kit;
                        merged.push_back(e);
                        ++hair_count;
                    }
            for (uint32_t kit : kVirtualHairKits)
                if (wanted(kit) && have.insert(kit).second) {
                    if (!npc_tiles_always())
                        npc_outfit_wanted(kit); // NPC hair from model files is only there with its outfit
                    SetEntry e = model;
                    e.item = kit;
                    merged.push_back(e);
                    ++hair_count;
                }
        }
        bool incomplete = false;
        // The NPC styles of a row with an NPC tab of its own are in that tab only.
        size_t style_count = npc && !npc_tab && !node_has_npc_kind_tab(type, node) ? add_npc_styles(merged, have, own, node, tattoo_studio ? type : 0, incomplete) : 0;
        if (incomplete)
            g_incomplete_lists.insert(key);
        else
            g_incomplete_lists.erase(key);
        if (face_list && !node_has_npc_kind_tab(type, node))
            style_count += add_face_tattoos(type, merged, have, faces);
        it = g_merged.emplace(key, std::move(merged)).first;
        if (g_log) {
            char line[220];
            std::snprintf(line, sizeof line,
                          "node %08X of %08X: %u own -> %zu (other character %s, NPC hair %zu, other NPC styles %zu)",
                          node, type, span->count, it->second.size(), partner ? "on" : "off", hair_count, style_count);
            g_log(line);
        }
    }
    if (!it->second.empty()) {
        span->entries = it->second.data();
        span->count = static_cast<uint32_t>(it->second.size());
        span->stride = sizeof(SetEntry);
    } else if (npc_tab) {
        span->count = 0;
    }
}

// ---- the mod's styles spread over the shops ----------------------------------------------------------------------
//
// With all_styles_everywhere off, a shop offers a fixed part of the styles the mod adds (NPC styles, the other
// character's): which part depends on where the shop is, so every shop has its own range and it is the same range
// in every game session. The game's own items of a list are never touched.
constexpr uint32_t kShopSharePercent = 40;
std::atomic<uint32_t> g_player_cell{0};
uint32_t g_test_location = 0; // self-test only: the place to answer for

// The place the lists are made for. Held while lists keep being asked, so a shop does not change its range
// because the player crosses a cell border inside it.
uint32_t shop_location()
{
    static uint64_t last_ask = 0;
    static uint32_t held = 0;
    if (g_test_location)
        return g_test_location;
    const uint64_t now = GetTickCount64();
    if (now - last_ask > 60000 || !held)
        held = g_player_cell.load(std::memory_order_relaxed);
    last_ask = now;
    return held;
}

bool sold_at(uint32_t item, uint32_t location)
{
    uint32_t h = item ^ (location * 0x9E3779B1u);
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return h % 100 < kShopSharePercent;
}

void spread_over_shops(NativeCallContext* c, uint32_t type, uint32_t node)
{
    auto* span = reinterpret_cast<SetEntrySpan*>(c->result);
    if (!span->entries || span->count == 0 || span->stride != sizeof(SetEntry))
        return;
    for (const ResetAction& a : kResetActions)
        if (a.node && a.node == node)
            return;
    struct Made {
        const SetEntry* from = nullptr;
        uint32_t from_count = 0;
        std::vector<SetEntry> list;
    };
    static std::map<std::pair<uint64_t, uint32_t>, Made> made;
    const uint32_t location = shop_location();
    Made& m = made[{(static_cast<uint64_t>(type) << 32) | node, location}];
    if (m.from != span->entries || m.from_count != span->count) {
        // The game's own items of this list: what it answers without the mod.
        uint64_t args[3] = {c->args[0], c->args[1], c->arg_count > 2 ? c->args[2] : 0};
        uint64_t res[4] = {};
        NativeCallContext own_call{args, res, 3, 0};
        g_orig_set_entries(&own_call);
        const auto* own = reinterpret_cast<const SetEntrySpan*>(res);
        std::unordered_set<uint32_t> own_items;
        if (own->entries && own->stride == sizeof(SetEntry))
            for (uint32_t i = 0; i < own->count; ++i)
                own_items.insert(own->entries[i].item);
        std::vector<SetEntry> list;
        const SetEntry* first_added = nullptr;
        size_t added = 0, kept = 0;
        for (uint32_t i = 0; i < span->count; ++i) {
            const SetEntry& e = span->entries[i];
            if (own_items.count(e.item) || is_reset_item(e.item)) {
                list.push_back(e);
                continue;
            }
            ++added;
            if (!first_added)
                first_added = &e;
            if (sold_at(e.item, location)) {
                list.push_back(e);
                ++kept;
            }
        }
        if (added && !kept)
            list.push_back(*first_added); // a tab of the mod's own is never left empty
        if (g_log && added) {
            char line[180];
            std::snprintf(line, sizeof line, "node %08X of %08X at place %08X: %zu of the mod's %zu styles are sold here",
                          node, type, location, kept ? kept : size_t{1}, added);
            g_log(line);
        }
        g_retired_lists.push_back(std::move(m.list)); // the game may still read the span it was given
        m.list = std::move(list);
        m.from = span->entries;
        m.from_count = span->count;
    }
    span->entries = m.list.data();
    span->count = static_cast<uint32_t>(m.list.size());
}

void detour_set_entries(NativeCallContext* c)
{
    const HookTimer timer(Timed::ItemLists);
    std::lock_guard<std::recursive_mutex> tree(g_tree_mutex);
    answer_set_entries(c);
    if (c->arg_count < 2 || !c->result || !g_rules->settings().enabled || g_rules->settings().all_styles_everywhere)
        return;
    const uint32_t type = arg_u32(c, 0);
    if (std::find(std::begin(kStyleShopTypes), std::end(kStyleShopTypes), type) != std::end(kStyleShopTypes))
        spread_over_shops(c, type, arg_u32(c, 1));
}

// A purchase the game refuses in _INVENTORY_VALIDATE_ITEM_LIST (pack and edition styles, NPC styles): let it go
// ahead for the style the shop previews. The item list holds no item key (only pointers), so the previewed kit is
// the item being bought.
bool purchase_check_fix(uint32_t error)
{
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.unlock_locked_styles)
        return false;
    const uint32_t item = last_previewed_kit();
    const bool npc = item && is_virtual_item(item);
    const bool allow = item && g_rules->is_style_item(item) && (!npc || s.book_npc_styles);
    if (g_log) {
        char line[120];
        std::snprintf(line, sizeof line, "purchase check %08X for %08X -> %s", error, item,
                      allow ? "allowed" : "left refused");
        g_log(line);
    }
    return allow;
}

// Developer diagnostics (developer=1): who looks NPC styles up and which unlock tests refuse them, once per
// (key, caller), to find out why a loaded save can lose bought NPC styles.

SafeMutex g_seen_mutex;
std::unordered_set<uint64_t> g_seen;

void log_once(const char* what, uint32_t key, uintptr_t caller, const char* result)
{
    SafeMutex& m = g_seen_mutex;
    std::unordered_set<uint64_t>& seen = g_seen;
    const uintptr_t rva = caller - g_game_base;
    {
        std::lock_guard<SafeMutex> g(m);
        if (seen.size() >= 4000 || !seen.insert((uint64_t(key) << 32) ^ rva ^ (uint64_t(what[0]) << 28)).second)
            return;
    }
    char line[160];
    std::snprintf(line, sizeof line, "dev: %s %08X from %08llX: %s", what, key, static_cast<unsigned long long>(rva),
                  result);
    g_log(line);
}

bool developer() { return g_log && g_rules && g_rules->settings().developer; }

} // namespace

// Cameras the player can pick from for an NPC tattoo of the studio's row asked for last (tattoo_camera.cpp): one
// game item per position of that row's tattoos (both studios), at Head & Neck the face cameras first.
bool studio_head_neck_open()
{
    return current_studio() != 0 && g_head_neck_open.load(std::memory_order_relaxed);
}

uint32_t last_studio_node() { return g_last_studio_node.load(); }

bool studio_npc_tattoo_tab_open()
{
    if (!current_studio())
        return false;
    const uint32_t node = g_last_studio_node.load();
    for (const NpcKindTab& k : kNpcKindTabs)
        if (k.studio && k.node == node && k.row != 0x9AB9D8BEu)
            return true;
    return false;
}

std::vector<uint32_t> tattoo_camera_candidates(uint32_t studio)
{
    const uint32_t node = g_last_studio_node.load();
    uint32_t row = 0;
    for (const NpcKindTab& k : kNpcKindTabs)
        if (k.studio && k.node == node && k.row != 0x9AB9D8BEu)
            row = k.row;
    std::vector<uint32_t> out;
    if (!g_game_base || (studio != kTattooJason && studio != kTattooLucia))
        return out;
    if (!row) {
        // 0.32.79: the game's own tabs of a zone (face tattoos also sit in Head & Neck's Signature list, Nico
        // 2026-12-12 13:15: nothing happened there): the row whose tree holds the list.
        std::lock_guard<std::recursive_mutex> tree(g_tree_mutex);
        for (const NpcKindTab& k : kNpcKindTabs) {
            if (!k.studio || k.row == 0x9AB9D8BEu || row)
                continue;
            if (k.row == node) {
                row = k.row;
                break;
            }
            std::vector<TabItem> items;
            std::vector<uint32_t> nodes;
            if (items_below(g_game_base, studio, k.row, items, nodes) &&
                std::find(nodes.begin(), nodes.end(), node) != nodes.end())
                row = k.row;
        }
    }
    if (!row)
        return out;
    // 0.32.117 (Nico 2026-12-12 14:37, Head & Neck): cameras 1-5 look the same, 7/8, 14-16 and 17-22 too. The items
    // that showed a camera already shown by an earlier one are left out (more once the log names them).
    static const std::unordered_set<uint32_t> kSameCamera = {
        0xC92FF404u, 0x1A6C4856u, 0x81A63180u, 0x2BED3F5Au, // = 1CFB2342 (face)
        0xB18CFC9Au, 0x07D29494u,                           // = 803DEA88 (head, side)
        0xAC0E3A97u, 0xB7795155u, 0x331E200Du,              // = 9BB799EA
        0x444BC268u, 0xF2FB1FC8u,                           // = 9BB799EA (Nico 16:20: head 11-13 same)
        0x5E9126DFu,                                        // = 4C22F5F4 (Nico 16:20: head 3, 4 same)
        // Nico 16:21 torso (studio 3C360116 list 45557246..): 2/3, 10/11, 15/16 same
        0x2C5831D5u, 0x9B42FC5Fu, 0xAE661BC6u,
        // Nico 16:23 back (list 213E2D8D..): 2/3, 6/7, 9/10/11, 14/15/16 same
        0x48631FE8u, 0x6D7538A3u, 0x35FD3442u, 0x443CD0C1u, 0x1A63FCE2u, 0x56583771u,
        // Nico 16:27 right arm (list 8EE7147F..): 6/7, 14/15 same
        0xE428623Eu, 0x137F69C0u,
        // Nico 16:27 legs (leg group list 5E207E49..): 10/11/12, 27/28 same
        0x012EB1E9u, 0x7D5EAA53u, 0xF71E3EA2u,
        0x9BB799EAu, // = 4C22F5F4 (Nico 16:46: head 3/10 same)
        // Nico 16:49 torso groups (0.32.142 list): 2/5/9/14/16, 1/6, 4/7/12/15, 3/11, 10/13
        0xA8397FADu, 0x6D38D6EBu, 0x2DE69034u, 0x66CCE573u, 0x57581772u, 0xD5D5EF33u, 0xDF069D18u, 0x229A0EF7u,
        0xECE9ACBBu, 0x9C22F740u,
        // Nico 16:51 back groups: 2/4/6/9, 5/8/10
        0xCC1648A1u, 0xECAD5F25u, 0xDCDDCFEEu, 0x5D2EADACu, 0xC324FEBAu,
        // Nico 16:45 left arm (list 41236719..): 5/12/17, 7/14 same
        0x04DB3EFDu, 0xB5B742A6u, 0x3D0F4686u,
        0x8B1E5C97u, // Nico 16:29 back legs: camera 22 broken (11/12, 27/28 = the pairs above)
    };
    if (row == kHeadNeckRow) {
        // Right brow bar (the default at Jason's), left and right beauty mark studs (left / right cheek), Medusa
        // stud, nose stud, then the four head positions (Wings, Double Dollars, L Script, Wasted).
        for (uint32_t face : {0x1CFB2342u, 0xC92FF404u, 0x1A6C4856u, 0x81A63180u, 0x2BED3F5Au})
            if (!kSameCamera.count(face))
                out.push_back(face);
    }
    static const std::unordered_map<uint32_t, uint32_t> of_item = [] {
        std::unordered_map<uint32_t, uint32_t> m;
        for (const TattooPosition& p : kTattooItemPositions)
            m.emplace(p.key, p.position);
        return m;
    }();
    // The rows whose cameras (and poses: lying on the back or the belly) fit: the row itself first, then its
    // neighbours (Nico 2026-12-12: NPC tattoos of "legs front" that sit on the back of the leg).
    static const std::vector<std::vector<uint32_t>> kRowGroups = {
        {0x3F83FAF0u, 0x70A61001u, 0x12D4399Au},                                         // head & neck, torso, back
        {0x70A61001u, 0x12D4399Au, 0x3F83FAF0u, 0x0B11EA18u, 0xD3205979u},               // torso / back
        {0x0B11EA18u, 0xD3205979u, 0x70A61001u, 0x12D4399Au},                             // arms
        {0x1EDAB085u, 0x46FFBF1Eu, 0xEFDD9DB8u, 0x362DF68Bu, 0xB4A6AD3Eu, 0x04E63643u}, // legs
    };
    // 0.32.93 (Nico 2026-12-12 13:40): only the cameras of the tile's own zone, no neighbour zones.
    // 0.32.120 (Nico 14:52): the legs need cameras from the front AND the back: the leg rows share their cameras
    // (the borrowed game tattoo also turns the ped). Other zones keep their own.
    std::vector<uint32_t> rows{row};
    if (std::find(kRowGroups[3].begin(), kRowGroups[3].end(), row) != kRowGroups[3].end())
        for (uint32_t r : kRowGroups[3])
            if (r != row)
                rows.push_back(r);
    std::unordered_set<uint32_t> positions;
    std::lock_guard<std::recursive_mutex> tree(g_tree_mutex);
    for (uint32_t r : rows)
        for (uint32_t type : {studio, studio == kTattooJason ? kTattooLucia : kTattooJason}) {
            std::vector<TabItem> items;
            std::vector<uint32_t> nodes;
            items_below(g_game_base, type, r, items, nodes);
            for (const TabItem& item : items) {
                const auto p = of_item.find(item.item);
                if (kSameCamera.count(item.item)) {
                    if (p != of_item.end())
                        positions.insert(p->second); // its position's camera is shown by an earlier item
                    continue;
                }
                if (p != of_item.end() && positions.insert(p->second).second)
                    out.push_back(item.item);
            }
        }
    return out;
}

void developer_log_again()
{
    std::lock_guard<SafeMutex> g(g_seen_mutex);
    g_seen.clear();
}

namespace {

// Installs a MinHook detour on game code after checking its first bytes.
// 0.32.240: for one hook, also chain onto a relative jump (E9) another mod put there (MinHook moves it)
bool g_allow_rel_jump = false;
template <typename Fn>
bool hook_code(uintptr_t base, uint32_t rva, const uint8_t* code, size_t code_size, Fn detour, Fn* original,
               const char* name, std::string& details)
{
    void* target = reinterpret_cast<void*>(base + rva);
    // Another mod may have hooked the same function with an absolute jump (jmp [rip+0], then the address). MinHook
    // chains onto that: our detour first, then theirs.
    static constexpr uint8_t kForeignJump[] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
    const bool foreign = std::memcmp(target, kForeignJump, sizeof kForeignJump) == 0 ||
                         (g_allow_rel_jump && *static_cast<const uint8_t*>(target) == 0xE9);
    if (!foreign && std::memcmp(target, code, code_size) != 0) {
        char bytes[80] = {};
        int at = 0;
        for (size_t i = 0; i < code_size && i < 16; ++i)
            at += std::snprintf(bytes + at, sizeof bytes - at, " %02X", static_cast<const uint8_t*>(target)[i]);
        details += std::string(name) + ": code does not match this game build, left alone (found" + bytes + ")\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(detour), &trampoline);
    if (st == MH_OK) {
        *original = reinterpret_cast<Fn>(trampoline);
        st = MH_QueueEnableHook(target);
    }
    details += std::string(name) + ": " +
               (st == MH_OK ? (foreign ? "hooked (after another mod's hook)" : "hooked") : MH_StatusToString(st)) + "\n";
    return st == MH_OK;
}

// The game's transaction check "is this unlock flag satisfied" (item or required unlock, flag byte, transaction).
// Both refusals of pack and edition styles come from here: B1362542 when the bought item itself is not unlocked for
// purchase, 1AE73071 when a required unlock (the pack or edition) is missing. _INVENTORY_APPLY_ITEM_COLLECTION runs
// the same check again, so forcing only the VALIDATE result books nothing. While a style shop previews a style
// (last preview at most kPurchaseWindowMs ago), a refusal is turned into a pass.
constexpr uint32_t kUnlockCheckRva = 0x02EC3CA0u;
constexpr uint8_t kUnlockCheckCode[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC,
                                        0x98, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0x35};
constexpr uint64_t kPurchaseWindowMs = 120000;
constexpr uintptr_t kPurchaseUnlockCheckCaller = 0x02ED2748u; // the check of a purchase's item (seen at purchases only)
using UnlockCheckFn = bool (*)(uint32_t id, const uint8_t* flag, void* transaction);
UnlockCheckFn g_orig_unlock_check = nullptr;

bool detour_unlock_check(uint32_t id, const uint8_t* flag, void* transaction)
{
    const HookTimer timer(Timed::UnlockTests);
    // A tile that takes the mod's styles off is checked here when it is bought (the menu's own checks at
    // highlighting do not come this way): the check that asked for this notes it and refuses the purchase
    // (native_aliases.cpp), so nothing is booked or paid.
    // 0.32.233 (Nico 07:56: after Clean Shaven the old NPC beard kept its tick): the beard tab's tile is bought for
    // real, like the game's own shave item - the game takes the worn beard out itself and builds its tiles again.
    if (is_reset_item(id) && id != kBeardOffTile &&
        reinterpret_cast<uintptr_t>(__builtin_return_address(0)) - g_game_base == kPurchaseUnlockCheckCaller) {
        note_reset_tile_in_purchase(id);
        if (developer())
            g_log("dev: remove tile: checked by the purchase code");
        return false;
    }
    const bool ok = g_orig_unlock_check(id, flag, transaction);
    if (ok || !g_rules)
        return ok;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.unlock_locked_styles)
        return ok;
    // A booked NPC style carries the "not unlocked" flag of the real item it copies: it always passes.
    if (s.book_npc_styles && is_virtual_item(id))
        return true;
    if (ms_since_last_preview() > kPurchaseWindowMs)
        return ok;
    const uint32_t item = last_previewed_kit();
    if (!item || !g_rules->is_style_item(item) || (is_virtual_item(item) && !s.book_npc_styles))
        return ok;
    return true;
}

// The game's "is this unlock flag set" test (unlock set, id, flag bits) behind the transaction check above and 23
// more callers. An id the unlock set does not hold counts as locked, and NPC styles are in no unlock set: with
// book_npc_styles they count as unlocked.
constexpr uint32_t kUnlockFlagTestRva = 0x006132B0u;
constexpr uint8_t kUnlockFlagTestCode[] = {0x53, 0x48, 0x83, 0xEC, 0x20, 0x83, 0x79, 0x04, 0x00, 0x44, 0x89, 0xC3};
using UnlockFlagTestFn = bool (*)(const void* set, uint32_t id, uint8_t flags);
UnlockFlagTestFn g_orig_unlock_flag_test = nullptr;

bool detour_unlock_flag_test(const void* set, uint32_t id, uint8_t flags)
{
    const HookTimer timer(Timed::UnlockTests);
    const bool ok = g_orig_unlock_flag_test(set, id, flags);
    if (ok || !g_rules || !is_virtual_item(id))
        return ok;
    const RuleSettings& s = g_rules->settings();
    const bool pass = s.enabled && s.book_npc_styles;
    if (developer())
        log_once("unlock flag test of NPC style", id, reinterpret_cast<uintptr_t>(__builtin_return_address(0)),
                 pass ? "refused, passed" : "refused");
    return pass;
}

// The item database lookup the transaction and inventory code use (database, item key -> record or null). An NPC
// style the item tables do not hold yet (item_tables.cpp) borrows the record of its template.
constexpr uint32_t kItemLookupRva = 0x033397F0u;
constexpr uint8_t kItemLookupCode[] = {0x56, 0x48, 0x85, 0xC9, 0x74, 0x59, 0x44, 0x0F, 0xB7, 0x41, 0x20};
using ItemLookupFn = const void* (*)(const void* db, uint32_t key);
ItemLookupFn g_orig_item_lookup = nullptr;
constexpr uintptr_t kPurchaseLookupCaller = 0x03EA879Eu; // return address inside the purchase (transaction) code

const void* detour_item_lookup(const void* db, uint32_t key)
{
    const HookTimer timer(Timed::ItemLookup);
    const void* record = g_orig_item_lookup(db, key);
    // 0.32.261 (log 10:05:25: the purchase of the Clean Shaven tile goes through the game's whole transaction, yet
    // the inventory holds 0 of E57D5A3E afterwards; the barber's tick for a beard is nothing but "the inventory
    // holds the item and it is equipped", shared.cs func_605A5B / func_605414): this very line told the purchase
    // code that the tile is no item, so it could never be booked. The beard tile is booked like an NPC beard now:
    // the game takes the old beard out, puts the tile's item in, and ticks it. The other remove tiles stay as before.
    if (is_reset_item(key) && key != kBeardOffTile &&
        reinterpret_cast<uintptr_t>(__builtin_return_address(0)) - g_game_base == kPurchaseLookupCaller)
        return nullptr; // should a tile of the mod's own ever get this far: it is no item to hand out
    if (is_virtual_item(key) &&
        reinterpret_cast<uintptr_t>(__builtin_return_address(0)) - g_game_base == kPurchaseLookupCaller)
        on_purchase_item_lookup(key);
    if (record || !db || !g_rules || !is_virtual_item(key)) {
        if (record && developer() && is_virtual_item(key))
            log_once("item lookup of NPC style", key, reinterpret_cast<uintptr_t>(__builtin_return_address(0)),
                     "found");
        return record;
    }
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.npc_styles || !s.book_npc_styles)
        return record;
    const uint32_t tmpl = virtual_template(key);
    record = tmpl && tmpl != key ? g_orig_item_lookup(db, tmpl) : record;
    if (developer())
        log_once("item lookup of NPC style", key, reinterpret_cast<uintptr_t>(__builtin_return_address(0)),
                 record ? "missing, borrowed the template" : "missing");
    return record;
}

// The item definitions lookup (object B; database, key -> entry + 8 or null). A saved game's inventory is read
// through it: an NPC style missing there before the tables are extended is dropped from the inventory.
constexpr uint32_t kItemDefLookupRva = 0x00B1ED80u;
constexpr uint8_t kItemDefLookupCode[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x89, 0xD6, 0x48, 0x89, 0xCF};
ItemLookupFn g_orig_item_def_lookup = nullptr;

const void* detour_item_def_lookup(const void* db, uint32_t key)
{
    const HookTimer timer(Timed::ItemLookup);
    const void* entry = g_orig_item_def_lookup(db, key);
    if (!entry && db && is_virtual_item(key) && extend_tables_on_lookup(g_game_base, key)) {
        entry = g_orig_item_def_lookup(db, key);
        if (developer())
            log_once("definition lookup of NPC style (after extending)", key,
                     reinterpret_cast<uintptr_t>(__builtin_return_address(0)), entry ? "found" : "missing");
    }
    if (developer() && is_virtual_item(key))
        log_once("definition lookup of NPC style", key, reinterpret_cast<uintptr_t>(__builtin_return_address(0)),
                 entry ? "found" : "missing");
    return entry;
}

bool hook(uintptr_t base, const NativeSite& site, void* detour, Handler* original, std::string& details)
{
    const uintptr_t target = base + site.rva;
    if (!is_native_handler(target, site.hash)) {
        details += std::string(site.name) + ": handler does not match this game build, left alone\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(reinterpret_cast<void*>(target), detour, &trampoline);
    if (st == MH_OK) {
        *original = reinterpret_cast<Handler>(trampoline);
        st = MH_QueueEnableHook(reinterpret_cast<void*>(target));
    }
    if (st != MH_OK) {
        details += std::string(site.name) + ": hook failed (" + MH_StatusToString(st) + ")\n";
        return false;
    }
    details += std::string(site.name) + ": hooked\n";
    return true;
}

// The game's text lookup: (table selector, label hash, a flag, unused) -> text entry or null. The flag is 1 from
// "does this label exist" and 0 from the lookup the shop menus use; both are answered. A label
// the game does not know is answered with one of our own texts (item_texts.cpp): the names of the NPC styles. Found
// and documented by the VISE project (VISE::_SET_TEXT_LABEL, MIT). A plain text entry is {vtable, words}; slot 1
// of that vtable hands out the words.
constexpr uint32_t kTextLookupRva = 0x037580D0u;
constexpr uint8_t kTextLookupCode[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55,
                                       0x53, 0x48, 0x83, 0xEC, 0x78, 0xC5, 0xF9, 0x7F, 0x74, 0x24, 0x60};
constexpr uint32_t kPlainTextVtableRva = 0x06501A20u;
constexpr uint32_t kPlainTextWordsRva = 0x03756770u; // slot 1 of that vtable
constexpr uint32_t kRemoveMakeupLabel = 0xF8C0D865u; // "Remove Makeup"
constexpr uint32_t kRemovePolishLabel = 0xEF364213u; // "Remove Polish"
using TextLookupFn = TextEntry* (*)(uint64_t* selector, uint32_t label, bool is_hash, void* unused);
TextLookupFn g_orig_text_lookup = nullptr;


TextEntry* detour_text_lookup(uint64_t* selector, uint32_t label, bool is_hash, void* unused)
{
    const HookTimer timer(Timed::TextLookup);
    TextEntry* e = g_orig_text_lookup(selector, label, is_hash, unused);
    // 0.32.220: 0.32.218 showed "Remove Makeup" empty on tiles of another kind. The label is looked up only once,
    // when the script makes the prompt (right after a purchase, 23:36:25), not when the tile changes: it hid the
    // real prompt after a make-up purchase and never reached the leftover one on beards. Taken out again.
    const bool own = !e && is_own_text_label(label);
    if (developer()) {
        // The labels looked up around an NPC style's name, to see what the menu asks for and in which order.
        static std::atomic<int> after{0}, shown{0};
        static std::atomic<uint32_t> before[4];
        static std::atomic<unsigned> at{0};
        if (own && shown.load() < 6) {
            shown.fetch_add(1);
            char line[160];
            std::snprintf(line, sizeof line, "dev: text lookup of own label %08X, before it: %08X %08X %08X %08X", label,
                          before[(at + 0) % 4].load(), before[(at + 1) % 4].load(), before[(at + 2) % 4].load(),
                          before[(at + 3) % 4].load());
            g_log(line);
            after = 8;
        } else if (after.load() > 0) {
            after.fetch_sub(1);
            char line[96];
            std::snprintf(line, sizeof line, "dev:   then %08X (%s)", label, e ? "game" : own ? "own" : "unknown");
            g_log(line);
        }
        before[at.fetch_add(1) % 4].store(label);
    }
    if (uint32_t watched = 0; developer() && item_calls_watched(&watched)) {
        // The texts the menu fetches while a watched style is highlighted (its price line, "sold out" ...).
        static std::atomic<int> lines{0};
        if (lines.fetch_add(1) < 160) {
            char words[41] = {};
            SIZE_T got = 0;
            if (e && e->words)
                ReadProcessMemory(GetCurrentProcess(), e->words, words, 40, &got);
            for (char& ch : words)
                if (ch && (static_cast<unsigned char>(ch) < 0x20 || static_cast<unsigned char>(ch) > 0x7E))
                    ch = '?';
            char line[160];
            std::snprintf(line, sizeof line, "watch %08X: text %08X (%s) \"%s\"", watched, label,
                          e ? "game" : own ? "own" : "unknown", words);
            g_log(line);
        }
    }
    // A style of the other character carries labels of the mod's own that read like the game's (item_marks.cpp).
    if (!e && !own)
        if (const uint32_t game_label = game_label_of(label))
            return g_orig_text_lookup(selector, game_label, is_hash, unused);
    if (own) {
        // The alert screen takes a text only from a table it counts as loaded: the game's "any table" id says so
        // (VISE's text hook does the same for its pages).
        if (is_alert_label(label)) {
            constexpr uint64_t kAnyTable = 0xFFFFFFFEA5B67FD4ull;
            if (selector)
                *selector = kAnyTable;
            if (unused)
                *static_cast<uint64_t*>(unused) = kAnyTable;
        }
        return own_text_entry(label);
    }
    return e;
}

// The words of a text label as the game (or the mod, for its own labels) would show them; false: unknown label or the
// lookup is not hooked. For the worn-styles list (worn_styles.cpp).
} // namespace
bool game_text(uint32_t label, std::string& out)
{
    out.clear();
    if (!g_orig_text_lookup || !label)
        return false;
    uint64_t selector = 0xFFFFFFFEA5B67FD4ull; // the "any table" id the shop menus pass
    const TextEntry* e = detour_text_lookup(&selector, label, false, nullptr);
    if (!e || !e->words)
        return false;
    char words[97] = {};
    SIZE_T got = 0;
    ReadProcessMemory(GetCurrentProcess(), e->words, words, 96, &got);
    out = words;
    return !out.empty();
}
namespace {

// ---- the mod's alert (alert_dialog.cpp) ----------------------------------------------------------------------------

// The game's handler of an alert's button events (manager, event). The mod's alert closes on any button.
constexpr uint32_t kAlertButtonRva = 0x02358620u;
constexpr uint8_t kAlertButtonCode[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54,
                                        0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38};
using AlertButtonFn = void (*)(void* manager, void* event);
AlertButtonFn g_orig_alert_button = nullptr;

void detour_alert_button(void* manager, void* event)
{
    g_orig_alert_button(manager, event);
    alert_button_pressed(g_game_base, manager, event);
}

// ---- the mod's mark on its items (item_marks.cpp) ---------------------------------------------------------------

// Copies one item's UI data (key, labels, images) into the lists the script gets from
// ITEMDATABASE::_ITEMDATABASE_FILLOUT_UI_DATA: (out, block, list type, list type).
constexpr uint32_t kUiDataCopyRva = 0x01A87D70u;
constexpr uint8_t kUiDataCopyCode[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x8B, 0x02, 0x48, 0x89, 0xCE};
using UiDataCopyFn = void* (*)(void* out, const void* block, void* a3, void* a4);
UiDataCopyFn g_orig_ui_data_copy = nullptr;

void* detour_ui_data_copy(void* out, const void* block, void* a3, void* a4)
{
    const HookTimer timer(Timed::UiData);
    const void* marked = marked_ui_block(block);
    if (developer() && marked != block) {
        static std::atomic<uint32_t> logged{0};
        const uint32_t n = marked_item_count();
        if (n != logged.exchange(n) && n <= 5) {
            char line[96];
            std::snprintf(line, sizeof line, "dev: UI data of item %08X handed out with the mod's labels",
                          *static_cast<const uint32_t*>(block));
            g_log(line);
        }
    }
    return g_orig_ui_data_copy(out, marked, a3, a4);
}

// One step of the menu's data binding: copies one value of a model into one property of a widget. The source
// answers through its virtual functions where the value lies (11th) and how many bytes it has (12th).
constexpr uint32_t kBindValueRva = 0x0100B0C0u;
constexpr uint8_t kBindValueCode[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57,
                                      0x55, 0x53, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00};
constexpr size_t kAddressSlot = 10;
constexpr size_t kSizeSlot = 11;
using BindValueFn = uint64_t (*)(void* binding, void* source, uint32_t flags, void* a4, void* a5, void* a6);
BindValueFn g_orig_bind_value = nullptr;

bool in_game_code(uintptr_t p) { return p > g_game_base + 0x1000u && p < g_game_base + 0x05F41000u; }

void log_stand_in_entry();

uint64_t detour_bind_value(void* binding, void* source, uint32_t flags, void* a4, void* a5, void* a6)
{
    const HookTimer timer(Timed::MenuBinding);
    void* badge = nullptr;
    if (source) {
        const auto* vtable = *reinterpret_cast<const uintptr_t* const*>(source);
        const auto v = reinterpret_cast<uintptr_t>(vtable);
        // Only sources whose virtual table and getters lie in the game's own data and code.
        if (v > g_game_base + 0x05F41000u && v < g_game_base + 0x0ABCF000u && in_game_code(vtable[kAddressSlot]) &&
            in_game_code(vtable[kSizeSlot])) {
            using Getter = uintptr_t (*)(void*);
            const uintptr_t size = reinterpret_cast<Getter>(vtable[kSizeSlot])(source);
            if (size == 8 || size == 1) { // also with the logo off: the tile's style is asked for (kit loading)
                const int tile = mark_tile_picture(
                    reinterpret_cast<void*>(reinterpret_cast<Getter>(vtable[kAddressSlot])(source)), size, mod_picture_key());
                static std::atomic<int> lines{0};
                if (tile && lines.fetch_add(1) < 12)
                    g_log(tile == 1 ? "remove tile: logo set as its picture" :
                          tile == 2 ? "remove tile: logo set in place of the picture it came with" :
                                      "remove tile: logo NOT set (its model looks different)");
            }
            if (size == sizeof(uint32_t)) { // a label is 4 bytes
                auto* value = reinterpret_cast<uint32_t*>(reinterpret_cast<Getter>(vtable[kAddressSlot])(source));
                badge = mark_bound_value(value, source, developer(), [](const char* line) { g_log(line); });
            }
        }
    }
    {
        // Every 3 s while menus bind values: how the mod's tiles were found (a line only when it changed).
        static std::atomic<uint64_t> next{0};
        static SafeMutex mutex;
        static std::string last;
        const uint64_t now = GetTickCount64();
        uint64_t due = next.load(std::memory_order_relaxed);
        if (now >= due && next.compare_exchange_strong(due, now + 3000)) {
            std::string line = tile_picture_counts();
            if (!mod_picture_key())
                line += "; the logo's picture key is NOT set";
            std::lock_guard<SafeMutex> g(mutex);
            if (line != last) {
                last = line;
                g_log(line);
            }
            log_stand_in_entry();
            const std::vector<uint32_t> fresh = take_new_tile_styles();
            for (size_t at = 0; at < fresh.size(); at += 40) {
                std::string tiles = "tiles: NPC styles shown for the first time:";
                for (size_t i = at; i < fresh.size() && i < at + 40; ++i) {
                    char k[12];
                    std::snprintf(k, sizeof k, " %08X", fresh[i]);
                    tiles += k;
                }
                g_log(tiles);
            }
        }
    }
    const uint64_t result = g_orig_bind_value(binding, source, flags, a4, a5, a6);
    badge_bound(badge);
    return result;
}

// The game's list of picture assets, asked by key for a picture's request, size, loaded state and layout. The mod's
// picture is not in that list, and a tile whose key is unknown there draws nothing. So the mod's key reads as a
// picture of the game's own that the shop menus have loaded anyway, and the game answers all of those itself (own
// answers for size and loaded state were tried in 0.15 and 0.16: nothing was drawn). What is drawn is decided by the
// picture lookup below.
// (Hooked at the inner function: the outer one, 0x4F66960, starts with a thread-local read that LarpCity rewrites.)
constexpr uint32_t kAssetEntryRva = 0x04F66AC0u;
constexpr uint8_t kAssetEntryCode[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x80, 0x3D};
constexpr uint64_t kStandInPictureKey = 0x0A8BC6139C4FB713ull;
using AssetEntryFn = void* (*)(uint64_t key);
AssetEntryFn g_orig_asset_entry = nullptr;

std::atomic<unsigned> g_logo_asset_asks{0};

// Research (the menus lost all their pictures and the game crashed in the texture queue, several sessions): the
// game's asset entry of the stand-in picture, written down whenever it changes. The logo's tiles are answered
// with this entry; if their release counts against it, the game would unload a picture its menus still use.
void log_stand_in_entry()
{
    if (!g_orig_asset_entry)
        return;
    static SafeMutex mutex;
    static std::string last;
    static int lines = 0;
    void* const entry = g_orig_asset_entry(kStandInPictureKey);
    uint64_t cells[12] = {};
    SIZE_T got = 0;
    if (entry)
        ReadProcessMemory(GetCurrentProcess(), entry, cells, sizeof cells, &got);
    char text[420];
    int at = std::snprintf(text, sizeof text, "logo: stand-in picture's asset entry %p (the logo was asked for %u times):",
                           entry, g_logo_asset_asks.load());
    for (const uint64_t c : cells)
        if (at > 0 && at < static_cast<int>(sizeof text) - 20)
            at += std::snprintf(text + at, sizeof text - at, " %llX", static_cast<unsigned long long>(c));
    std::lock_guard<SafeMutex> g(mutex);
    // Compared without the count of asks: only a change of the entry itself is news.
    const std::string body = std::strchr(text, ':') ? std::strchr(std::strchr(text, ')'), ':') : text;
    if (body != last && lines < 400) {
        last = body;
        ++lines;
        g_log(text);
    }
}

// The logo's tiles are answered with the asset entry of a picture of the game (the stand-in). The game only draws
// a tile's picture while that entry names a loaded asset (the high half of its first cell, 0 when not loaded), and
// the stand-in is loaded only while one of the game's own tiles shows it: in lists without such a tile, and from
// then on, every logo was missing (log of 2026-12-11 21:11:40: the entry read 0 while 17 logo tiles were bound).
// When the stand-in is not loaded, the entry of another picture of the same kind that a menu asked for in the last
// seconds and that is loaded is given instead. [Developer] logo_fallback=0 switches this off.
bool g_logo_fallback = true;
constexpr size_t kLoadedKeys = 8;
std::atomic<uint64_t> g_loaded_keys[kLoadedKeys] = {};
std::atomic<uint64_t> g_loaded_ms[kLoadedKeys] = {};
std::atomic<unsigned> g_loaded_next{0};

bool entry_loaded(const void* entry, uint32_t* kind = nullptr)
{
    if (!entry)
        return false;
    uint64_t cell = 0;
    SIZE_T got = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), entry, &cell, sizeof cell, &got) || got != sizeof cell)
        return false;
    if (kind)
        *kind = static_cast<uint32_t>(cell);
    return (cell >> 32) != 0;
}

// The game's table of loaded picture slots (16 bytes each: the resource at +0, its count of holders as a word at +8,
// counts of requests in flight at +0xA / +0xB). An asset entry names its slot in the word at +6 (0: not loaded).
// When a slot's holders reach 0 the game frees its resource (game code at 0x121F20). The logo's tiles are drawn
// from a borrowed entry of the game's own, but the game's holds and releases for those tiles do not match up: on
// 2026-12-12 00:02 the game crashed working on the stand-in's entry whose slot resource was already freed
// (play.log: rcx = the entry this log names). So the mod keeps a hold of its own on every slot it lends to the
// logo, as it does on its own texture, for the whole session. [Developer] pin_logo_slots=0 switches this off.
constexpr uint32_t kSlotTableRva = 0x09C3E108u; // qword: the slot table (read by game code at 0x122011, 0x4037A36)
constexpr uint16_t kSlotHolds = 0x2000;
bool g_pin_slots = true;

void pin_lent_slot(const void* entry)
{
    if (!g_pin_slots || !entry || !g_game_base)
        return;
    uint64_t cell = 0;
    SIZE_T got = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), entry, &cell, sizeof cell, &got) || got != sizeof cell)
        return;
    const uint32_t slot = static_cast<uint32_t>(cell >> 48);
    if (!slot)
        return;
    static SafeMutex mutex;
    static std::unordered_set<uint32_t> pinned;
    std::lock_guard<SafeMutex> g(mutex);
    if (pinned.count(slot) || pinned.size() >= 64)
        return;
    uint64_t table = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(g_game_base + kSlotTableRva), &table,
                           sizeof table, &got) || !table)
        return;
    auto* const record = reinterpret_cast<uint8_t*>(table + uint64_t(slot) * 16);
    uint64_t resource = 0;
    uint16_t holders = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), record, &resource, sizeof resource, &got) || !resource ||
        !ReadProcessMemory(GetCurrentProcess(), record + 8, &holders, sizeof holders, &got) || !holders ||
        holders > 0x8000) {
        char text[160];
        std::snprintf(text, sizeof text, "logo: picture slot %04X not held (resource %llX, holders %u)", slot,
                      static_cast<unsigned long long>(resource), holders);
        g_log(text);
        return;
    }
    pinned.insert(slot);
    const uint16_t before = __atomic_fetch_add(reinterpret_cast<uint16_t*>(record + 8), kSlotHolds, __ATOMIC_SEQ_CST);
    char text[180];
    std::snprintf(text, sizeof text, "logo: picture slot %04X lent to the logo is now held by the mod too (holders %u -> %u)",
                  slot, before, static_cast<unsigned>(static_cast<uint16_t>(before + kSlotHolds)));
    g_log(text);
}

// 0.30.0: the logo no longer borrows an entry of the game's asset list. Every crash with the logo on (2026-12-11
// 15:19 and 18:12, 2026-12-12 00:02 and 02:42, logo=0 never) stopped in the same place: the game's per-frame texture
// residency update (0x1B2B30) counts the entries of one of its lists (0x4F9A3D0) and then takes that many off the
// list's head (0x3E43980), and the list was empty (play.log: mov eax,[rcx+4] with rcx 0 at 0x3E439B4). The entries
// of those lists stand for asset entries; hundreds of logo tiles worked on the entry lent to them (the stand-in's),
// beside the game's own tiles of that picture. Holding the lent slot (0.29.1) did not help: on 02:42 the hold was in
// place, the slot never changed and the logo's texture count was balanced.
// So the logo's key stays unknown to the asset list (the game's own pictures are never touched for it), and the three
// places of a tile's picture that asked the list for it are answered by the mod for that key alone:
//  - the picture reference (0x1969970): its state becomes "found" (1) without a request of the game's,
//  - the "is it loaded" test of a tile's picture holder (0x13B8A20): yes (the caller makes state 4, shown, of it),
//  - the size query (0x15BE960): the logo texture's size.
// The picture lookup (0x4037A10) already answers the logo's own texture from the mod's dictionary.
// [Developer] logo_own_entry=0: the old way (the stand-in's entry lent to the logo).
bool g_logo_own_entry = true;
std::atomic<unsigned> g_own_answers[3] = {};

void note_own_answer(int which)
{
    static const char* const kWhat[] = {"picture reference set to found", "loaded test answered yes",
                                        "size query answered with the logo's size"};
    if (g_own_answers[which].fetch_add(1) < 2 && g_log)
        g_log(std::string("logo (own entry): ") + kWhat[which]);
}

constexpr uint32_t kPictureRefRva = 0x01969970u;
constexpr uint8_t kPictureRefCode[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xCE, 0x48, 0x8B, 0x49, 0x18};
using PictureRefFn = void (*)(void* reference);
PictureRefFn g_orig_picture_ref = nullptr;

void detour_picture_ref(void* reference)
{
    auto* const r = static_cast<uint8_t*>(reference);
    if (g_logo_own_entry && r && mod_picture_key() && *reinterpret_cast<const uint64_t*>(r + 0x18) == kModPictureKey) {
        // What the game does for a picture it found (0x19699B0 with state 1): new state, then the reference's
        // second virtual function hears of the change.
        *reinterpret_cast<uint32_t*>(r + 0x10) = 1;
        auto* const* vtable = *reinterpret_cast<void* const* const*>(r);
        reinterpret_cast<void (*)(void*, uint32_t)>(vtable[1])(reference, 1);
        note_own_answer(0);
        return;
    }
    g_orig_picture_ref(reference);
}

constexpr uint32_t kHolderLoadedRva = 0x013B8A20u;
constexpr uint8_t kHolderLoadedCode[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54,
                                         0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30};
using HolderLoadedFn = bool (*)(void* holder);
HolderLoadedFn g_orig_holder_loaded = nullptr;

bool detour_holder_loaded(void* holder)
{
    if (g_logo_own_entry && holder && mod_picture_key() &&
        *reinterpret_cast<const uint64_t*>(static_cast<uint8_t*>(holder) + 8) == kModPictureKey) {
        note_own_answer(1);
        return true;
    }
    return g_orig_holder_loaded(holder);
}

constexpr uint32_t kPictureSizeRva = 0x015BE960u;
constexpr uint8_t kPictureSizeCode[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0xC7, 0x01, 0x00, 0x00, 0x00, 0x00};
using PictureSizeFn = void (*)(float* size, uint64_t key);
PictureSizeFn g_orig_picture_size = nullptr;

void detour_picture_size(float* size, uint64_t key)
{
    if (g_logo_own_entry && size && key == kModPictureKey && mod_picture_key()) {
        uint32_t w = 0, h = 0;
        mod_picture_size(w, h);
        size[0] = static_cast<float>(w ? w : 256);
        size[1] = static_cast<float>(h ? h : 256);
        note_own_answer(2);
        return;
    }
    g_orig_picture_size(size, key);
}

// 0.32.252 research (developer, pause_dump): which picture keys the game asks for while the pause menu is built.
// The pause rows' icons are UIImage elements naming TextureDictionary "pausemenu_textures" and a Texture such as
// "index_settings"; the key format (which hash in which half) is what this is to show.
void pause_icon_research(uint64_t key, void* entry)
{
    if (!developer())
        return;
    static constexpr uint32_t kKnown[] = {0x11A94CD9u /*pausemenu_textures*/, 0xEEEF2841u /*index_settings*/,
                                          0xB832F9A3u /*index_settings_focus*/};
    const uint32_t hi = static_cast<uint32_t>(key >> 32), lo = static_cast<uint32_t>(key);
    bool known = false;
    for (uint32_t k : kKnown)
        known = known || hi == k || lo == k;
    const uint64_t at = pause_list_parsed_ms();
    const bool window = at && GetTickCount64() - at < 4000;
    if (!known && !window)
        return;
    static SafeMutex mutex;
    static std::unordered_set<uint64_t> seen;
    {
        std::lock_guard<SafeMutex> g(mutex);
        if (seen.size() >= 300 || !seen.insert(key).second)
            return;
    }
    char line[200];
    std::snprintf(line, sizeof line, "dev: pause icon research: picture key %016llX asked%s, entry %p%s",
                  static_cast<unsigned long long>(key), window ? " while the pause menu was built" : "", entry,
                  known ? " (holds a pause menu texture hash)" : "");
    g_log(line);
}

void* detour_asset_entry(uint64_t key)
{
    const HookTimer timer(Timed::Pictures);
    if (key != kModPictureKey || !mod_picture_key()) {
        void* const entry = g_orig_asset_entry(key);
        pause_icon_research(key, entry);
        // Remembered at most a few times a second: menus ask thousands of times.
        static std::atomic<uint64_t> noted_ms{0};
        const uint64_t now = GetTickCount64();
        uint32_t kind = 0;
        if (g_logo_fallback && key != kStandInPictureKey && now - noted_ms.load(std::memory_order_relaxed) > 100 &&
            entry_loaded(entry, &kind) && kind == 5) {
            noted_ms.store(now, std::memory_order_relaxed);
            bool known = false;
            for (size_t i = 0; i < kLoadedKeys; ++i)
                if (g_loaded_keys[i].load(std::memory_order_relaxed) == key) {
                    g_loaded_ms[i].store(now, std::memory_order_relaxed);
                    known = true;
                }
            if (!known) {
                const size_t at = g_loaded_next.fetch_add(1, std::memory_order_relaxed) % kLoadedKeys;
                g_loaded_keys[at].store(key, std::memory_order_relaxed);
                g_loaded_ms[at].store(now, std::memory_order_relaxed);
            }
        }
        return entry;
    }
    g_logo_asset_asks.fetch_add(1, std::memory_order_relaxed);
    if (g_logo_own_entry)
        return nullptr; // 0.30.0: the logo has no entry in the game's asset list, see logo_own_answers below
    void* entry = g_orig_asset_entry(kStandInPictureKey);
    static std::atomic<int> lines{0};
    if (developer() && lines.fetch_add(1) < 3)
        g_log(entry ? "dev: logo asked for in the asset list, stand-in entry given" :
                      "dev: logo asked for in the asset list, the stand-in picture is NOT there");
    static std::atomic<int> state{-1}; // 0 stand-in loaded, 1 another picture given, 2 nothing loaded found
    int now_state = 0;
    uint64_t other = 0;
    if (g_logo_fallback && !entry_loaded(entry)) {
        now_state = 2;
        uint64_t best_ms = 0;
        void* best = nullptr;
        for (size_t i = 0; i < kLoadedKeys; ++i) {
            const uint64_t k = g_loaded_keys[i].load(std::memory_order_relaxed);
            const uint64_t ms = g_loaded_ms[i].load(std::memory_order_relaxed);
            if (!k || ms <= best_ms)
                continue;
            uint32_t kind = 0;
            void* const e = g_orig_asset_entry(k);
            if (entry_loaded(e, &kind) && kind == 5) {
                best = e;
                best_ms = ms;
                other = k;
            }
        }
        if (best) {
            entry = best;
            now_state = 1;
        }
    }
    if (now_state != 2)
        pin_lent_slot(entry);
    if (state.exchange(now_state) != now_state && g_log) {
        char text[200];
        std::snprintf(text, sizeof text,
                      now_state == 0 ? "logo: the stand-in picture is loaded, its entry is given" :
                      now_state == 1 ? "logo: the stand-in picture is not loaded, the entry of loaded picture %016llX is given instead" :
                                       "logo: the stand-in picture is not loaded and no other loaded picture is known: the logo cannot show",
                      static_cast<unsigned long long>(other));
        g_log(text);
    }
    return entry;
}

// Research (developer mode, [Developer] layout_dump=1): the game turns a list of layout source elements into
// widgets here; ui_research.cpp writes each element tree to a file before the game reads it. VISE detours the same
// function for its pause rows.
constexpr uint32_t kLayoutParseRva = 0x04062610u;
constexpr uint8_t kLayoutParseCode[] = {0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56,
                                        0x57, 0x53, 0x48, 0x81, 0xEC, 0xA8, 0x00, 0x00, 0x00};
using LayoutParseFn = void (*)(void* parser, void* element, void* destination);
LayoutParseFn g_orig_layout_parse = nullptr;
bool g_layout_research = false;

void detour_layout_parse(void* parser, void* element, void* destination)
{
    ui_research_layout(element);
    g_orig_layout_parse(parser, element, destination);
}

// 0.32.240: the pause menu research (ui_research.cpp pause_research): before and after the call, so a row VISE puts
// into the list inside its own detour of this function shows on one side.
bool g_pause_research = false;
void detour_layout_parse_pause(void* parser, void* element, void* destination)
{
    pause_icon_before_parse(element);
    pause_research(element, false);
    g_orig_layout_parse(parser, element, destination);
    pause_research(element, true);
}

// Research (developer mode): which picture keys the menus ask the game's asset lookup for. An item's UI data holds
// three 64-bit values per picture; this shows which of them is the asset's key.
constexpr uint32_t kAssetLookupRva = 0x04037A10u;
constexpr uint8_t kAssetLookupCode[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC,
                                        0x58, 0x48, 0x89, 0xCF, 0x4C, 0x89, 0xC1};
using AssetLookupFn = void* (*)(void* context, void* data, uint64_t key, void* place);
AssetLookupFn g_orig_asset_lookup = nullptr;

void* detour_asset_lookup(void* context, void* data, uint64_t key, void* place)
{
    const HookTimer timer(Timed::Pictures);
    if (key == kModPictureKey && mod_picture_key()) {
        void* const answer = mod_picture_asset(context, data, place);
        static std::atomic<int> lines{0};
        if (developer() && lines.fetch_add(1) < 5)
            g_log(answer ? "dev: logo asked for at the picture lookup, answered" :
                           "dev: logo asked for at the picture lookup, NO answer (store lookup or wrap failed)");
        return answer;
    }
    void* result = g_orig_asset_lookup(context, data, key, place);
    if (!developer())
        return result;
    static SafeMutex mutex;
    static uint64_t seen[400] = {};
    static size_t count = 0;
    std::lock_guard<SafeMutex> g(mutex);
    bool known = false;
    for (size_t i = 0; i < count && !known; ++i)
        known = seen[i] == key;
    if (!known && count < std::size(seen)) {
        seen[count++] = key;
        char line[120];
        std::snprintf(line, sizeof line, "dev: picture asked for, key %016llX, %s", static_cast<unsigned long long>(key),
                      result ? "found" : "not found");
        g_log(line);
    }
    return result;
}

} // namespace

void set_logo_fallback(bool on) { g_logo_fallback = on; }
void set_pin_logo_slots(bool on) { g_pin_slots = on; }
void set_logo_own_entry(bool on) { g_logo_own_entry = on; }

void logo_research_tick() { log_stand_in_entry(); }

void set_face_camera(int choice)
{
    if (choice >= 1 && choice <= static_cast<int>(std::size(kFacePoseItems)))
        g_face_pose_item = kFacePoseItems[choice - 1];
}

bool is_other_characters_style_here(uint32_t item)
{
    std::lock_guard<SafeMutex> g(g_partner_mutex);
    const auto it = g_partner_items.find(g_list_type.load(std::memory_order_relaxed));
    return it != g_partner_items.end() && it->second.count(item) != 0;
}

std::vector<uint32_t> other_characters_styles_of_this_character(ResetShop shop, int who)
{
    if (shop == ResetShop::NailSalon)
        return {}; // one salon for both characters
    const bool barber = shop == ResetShop::Barber;
    const uint32_t here = g_list_type.load(std::memory_order_relaxed);
    // 0.32.241: who 1 Jason / 2 Lucia names the character outside a shop (the mod window's Help page)
    const bool lucia = who ? who == 2 : here == kBarberLucia || here == kTattooLucia;
    const bool jason = who ? who == 1 : here == kBarberJason || here == kTattooJason;
    if (!lucia && !jason)
        return {};
    const uint32_t type = barber ? (lucia ? kBarberLucia : kBarberJason) : (lucia ? kTattooLucia : kTattooJason);
    std::unordered_set<uint32_t> items;
    // Every style the other character's shop of this kind sells and this character's does not, whether or not
    // its list has been opened since the mod was loaded.
    for (const SeedShopType& own : kSeedShopTypes) {
        if (own.key != type)
            continue;
        for (const SeedShopType& other : kSeedShopTypes)
            if (other.key == own.partner)
                items.insert(other.items, other.items + other.count);
        for (uint32_t i = 0; i < own.count; ++i)
            items.erase(own.items[i]);
    }
    std::lock_guard<SafeMutex> g(g_partner_mutex);
    const auto it = g_partner_items.find(type);
    if (it != g_partner_items.end())
        items.insert(it->second.begin(), it->second.end());
    for (const PartnerTab& tab : g_partner_tabs.tabs)
        if (tab.shop_type == type)
            for (const TabItem& e : tab.items)
                items.insert(e.item);
    return {items.begin(), items.end()};
}

std::vector<uint32_t> own_styles_of_this_character(ResetShop shop, int who)
{
    const uint32_t here = g_list_type.load(std::memory_order_relaxed);
    const bool lucia = who ? who == 2 : here == kBarberLucia || here == kTattooLucia;
    const bool jason = who ? who == 1 : here == kBarberJason || here == kTattooJason;
    uint32_t type = kNailSalon;
    if (shop != ResetShop::NailSalon) {
        if (!lucia && !jason)
            return {};
        type = shop == ResetShop::Barber ? (lucia ? kBarberLucia : kBarberJason) : (lucia ? kTattooLucia : kTattooJason);
    }
    for (const SeedShopType& own : kSeedShopTypes)
        if (own.key == type)
            return {own.items, own.items + own.count};
    return {};
}

size_t styles_listed_at(uint32_t type, uint32_t node, uint32_t location, uint32_t* fingerprint)
{
    uint64_t args[3] = {type, node, 0};
    uint64_t res[4] = {};
    NativeCallContext call{args, res, 3, 0};
    g_test_location = location;
    detour_set_entries(&call);
    g_test_location = 0;
    const auto* span = reinterpret_cast<const SetEntrySpan*>(res);
    uint32_t sum = 0;
    if (span->entries && span->stride == sizeof(SetEntry))
        for (uint32_t i = 0; i < span->count; ++i)
            sum = sum * 31 + span->entries[i].item;
    if (fingerprint)
        *fingerprint = sum;
    return span->entries ? span->count : 0;
}

void set_player_cell(uint32_t cell) { g_player_cell.store(cell, std::memory_order_relaxed); }

void set_layout_research(bool on)
{
    g_layout_research = on;
}

void set_pause_research(bool on) { g_pause_research = g_pause_research || on; }

HookReport install_hooks(uintptr_t image_base, StyleRules& rules, void (*log)(const std::string&))
{
    HookReport r;
    g_rules = &rules;
    g_log = log;
    if (!g_minhook_ready) {
        const MH_STATUS st = MH_Initialize();
        if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) {
            r.details = std::string("MinHook init failed: ") + MH_StatusToString(st) + "\n";
            return r;
        }
        g_minhook_ready = true;
    }
    if (!resolve_game_calls(image_base, r.details))
        r.details += "some game calls are missing: NPC styles or the re-dress after loading may not work\n";
    set_purchase_check_fix(&purchase_check_fix);
    set_alias_developer_log(developer() ? g_log : nullptr);
    set_alias_problem_log(g_log);

    struct NativeHook {
        const NativeSite& site;
        void* detour;
        Handler* original;
    };
    const NativeHook native_hooks[] = {
        {kGetItemSourceList, reinterpret_cast<void*>(&detour_get_list), &g_orig_get_list},
        {kIsSourceListItem, reinterpret_cast<void*>(&detour_source_list), &g_orig_source_list},
        {kUnlockIsUnlocked, reinterpret_cast<void*>(&detour_unlocked), &g_orig_unlocked},
        {kUnlockIsVisible, reinterpret_cast<void*>(&detour_visible), &g_orig_visible},
        {kUnlockFlagSet, reinterpret_cast<void*>(&detour_flag_set), &g_orig_flag_set},
        {kUnlockLootable, reinterpret_cast<void*>(&detour_lootable), &g_orig_lootable},
        {kGetItemSetEntries, reinterpret_cast<void*>(&detour_set_entries), &g_orig_set_entries},
        {kGetItemSubsets, reinterpret_cast<void*>(&detour_subsets), &g_orig_subsets},
    };
    for (const NativeHook& h : native_hooks)
        r.installed += hook(image_base, h.site, h.detour, h.original, r.details);
    hook_code(image_base, kAlertButtonRva, kAlertButtonCode, sizeof kAlertButtonCode, &detour_alert_button,
              &g_orig_alert_button, "alert buttons", r.details);
    r.installed += hook_code(image_base, kUnlockCheckRva, kUnlockCheckCode, sizeof kUnlockCheckCode,
                             &detour_unlock_check, &g_orig_unlock_check, "transaction unlock check", r.details);
    r.installed += hook_code(image_base, kUnlockFlagTestRva, kUnlockFlagTestCode, sizeof kUnlockFlagTestCode,
                             &detour_unlock_flag_test, &g_orig_unlock_flag_test, "unlock flag test", r.details);
    {
        const auto* vtable = reinterpret_cast<const uintptr_t*>(image_base + kPlainTextVtableRva);
        if (vtable[1] == image_base + kPlainTextWordsRva &&
            hook_code(image_base, kTextLookupRva, kTextLookupCode, sizeof kTextLookupCode, &detour_text_lookup,
                      &g_orig_text_lookup, "text lookup", r.details)) {
            item_texts_set_vtable(vtable);
            ++r.installed;
        } else {
            r.details += "text lookup: left alone, NPC styles keep their template's name\n";
        }
    }
    const bool marks =
        hook_code(image_base, kUiDataCopyRva, kUiDataCopyCode, sizeof kUiDataCopyCode, &detour_ui_data_copy,
                  &g_orig_ui_data_copy, "item UI data copy", r.details) &&
        hook_code(image_base, kBindValueRva, kBindValueCode, sizeof kBindValueCode, &detour_bind_value,
                  &g_orig_bind_value, "menu data binding", r.details);
    r.installed += marks ? 2 : 0;
    r.installed += hook_code(image_base, kItemLookupRva, kItemLookupCode, sizeof kItemLookupCode,
                             &detour_item_lookup, &g_orig_item_lookup, "item database lookup", r.details);
    // The logo: both or none (a tile must not be promised a picture that cannot be answered).
    if (rules.settings().logo || developer()) {
        const bool logo =
            hook_code(image_base, kAssetEntryRva, kAssetEntryCode, sizeof kAssetEntryCode, &detour_asset_entry,
                      &g_orig_asset_entry, "picture asset list", r.details) &&
            hook_code(image_base, kAssetLookupRva, kAssetLookupCode, sizeof kAssetLookupCode, &detour_asset_lookup,
                      &g_orig_asset_lookup, "picture lookup", r.details);
        // 0.30.0: the logo's own answers; without all three the logo falls back to the lent entry.
        if (logo && g_logo_own_entry) {
            g_logo_own_entry =
                hook_code(image_base, kPictureRefRva, kPictureRefCode, sizeof kPictureRefCode, &detour_picture_ref,
                          &g_orig_picture_ref, "picture reference (logo)", r.details) &&
                hook_code(image_base, kHolderLoadedRva, kHolderLoadedCode, sizeof kHolderLoadedCode,
                          &detour_holder_loaded, &g_orig_holder_loaded, "picture holder loaded test (logo)", r.details) &&
                hook_code(image_base, kPictureSizeRva, kPictureSizeCode, sizeof kPictureSizeCode, &detour_picture_size,
                          &g_orig_picture_size, "picture size (logo)", r.details);
            r.details += g_logo_own_entry ? "logo: own answers, no entry of the game's asset list is lent to it\n"
                                          : "logo: own answers incomplete, the stand-in's entry is lent as before\n";
        }
        if (!logo)
            g_logo_file.clear();
    }
    r.wanted = static_cast<int>(std::size(native_hooks)) + 6;
    g_game_base = image_base;
    if (g_layout_research) {
        r.installed += hook_code(image_base, kLayoutParseRva, kLayoutParseCode, sizeof kLayoutParseCode,
                                 &detour_layout_parse, &g_orig_layout_parse, "menu layout parser (developer)",
                                 r.details);
        ++r.wanted;
    } else if (g_pause_research) {
        g_allow_rel_jump = true;
        r.installed += hook_code(image_base, kLayoutParseRva, kLayoutParseCode, sizeof kLayoutParseCode,
                                 &detour_layout_parse_pause, &g_orig_layout_parse, "menu layout parser (pause research)",
                                 r.details);
        g_allow_rel_jump = false;
        ++r.wanted;
    }
    // Always: a saved game read before the start thread extended the item tables would lose its NPC styles.
    r.installed += hook_code(image_base, kItemDefLookupRva, kItemDefLookupCode, sizeof kItemDefLookupCode,
                             &detour_item_def_lookup, &g_orig_item_def_lookup, "item definition lookup", r.details);
    ++r.wanted;
    // The item natives (native_aliases.cpp) are queued too; one thread suspension enables everything.
    r.aliases = install_alias_hooks(image_base, r.details);
    if (g_wheel_trace && g_log)
        install_wheel_trace(image_base, g_log, r.details);
    if (g_wide_trace && g_log)
        install_wide_trace(image_base, g_log, r.details);
    const MH_STATUS applied = MH_ApplyQueued();
    if (applied != MH_OK) {
        r.details += std::string("enabling the hooks failed: ") + MH_StatusToString(applied) + "\n";
        r.installed = 0;
        r.aliases = 0;
    }
    return r;
}

void load_logo() { load_logo_now(); }

void set_partner_tab_titles(const std::string& jason, const std::string& lucia)
{
    if (!jason.empty())
        g_jason_tab = jason;
    if (!lucia.empty())
        g_lucia_tab = lucia;
}

void set_logo_file(const std::wstring& file, const std::wstring& symbol_file)
{
    g_logo_file = file;
    g_symbol_file = symbol_file;
}

void remove_hooks()
{
    if (!g_minhook_ready)
        return;
    // Only disabled: a game thread may still be inside a trampoline or one of our detours, so neither the
    // trampolines nor this module are freed (the module pins itself, see plugin_main.cpp).
    MH_DisableHook(MH_ALL_HOOKS);
}

} // namespace extshops
