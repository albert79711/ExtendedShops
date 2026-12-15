// Shared by the native_hooks*.cpp units only: the types, constants, state and helpers more than one of them uses.
// Everything else stays private to its unit.
#pragma once

#include "game/safe_lock.hpp"
#include "shop/native_hooks.hpp"
#include "ui/alert_dialog.hpp"
#include "shop/mod_actions.hpp"
#include "dev/ui_research.hpp"

#include "dev/hook_times.hpp"
#include "shop/item_marks.hpp"
#include "shop/item_tables.hpp"
#include "fit/body_fit.hpp"
#include "shop/item_texts.hpp"
#include "shop/shop_tabs.hpp"
#include "generated/tattoo_poses.hpp"

#include "generated/catalog_seed.hpp"
#include "game/game_calls.hpp"
#include "game/game_image.hpp"
#include "styles/kept_styles.hpp"
#include "shop/mod_picture.hpp"
#include "dev/wheel_trace.hpp"
#include "dev/wide_trace.hpp"
#include "shop/native_aliases.hpp"
#include "styles/npc_outfits.hpp"
#include "generated/hair_duplicates.hpp"
#include "styles/hair_variants.hpp"
#include "generated/virtual_hair.hpp"
#include "generated/hair_types.hpp"
#include "shop/virtual_items.hpp"
#include "generated/virtual_styles.hpp"
#include "generated/shop_item_kinds.hpp"
#include "generated/style_kinds.hpp"
#include "shop/category_fixes.hpp"
#include "shop/style_copies.hpp"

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

namespace extshops::shop_hooks {

// ---- native_hooks.cpp ------------------------------------------------------------------------------------------------
extern StyleRules* g_rules;
extern Handler g_orig_subsets;
extern void (*g_log)(const std::string&);
extern Handler g_orig_set_entries;
bool answer(const NativeCallContext* c);
uint32_t arg_u32(const NativeCallContext* c, int i);

// What GET_ITEM_SET_ENTRIES returns: a view of one node of a shop type's category tree (handler 0x143E9BF10).
struct SetEntry {
    uint32_t item;
    uint32_t fields[5];
};

// ---- native_hooks_lists.cpp ------------------------------------------------------------------------------------------
struct SetEntrySpan {
    const SetEntry* entries;
    uint32_t count;
    uint32_t stride; // 24
};
extern uintptr_t g_game_base;
extern SafeMutex g_merged_mutex;
extern SafeMutex g_partner_mutex;
extern std::atomic<uint32_t> g_list_type;
extern std::unordered_map<uint64_t, std::vector<SetEntry>> g_merged;
extern std::vector<std::vector<SetEntry>> g_retired_lists;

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
constexpr uint32_t kHairstyleSpecialNode = 0x7A9FF002u;   // Hairstyle / Special, in both barbers' trees
size_t add_npc_styles(std::vector<SetEntry>& merged, std::unordered_set<uint32_t>& have, size_t own, uint32_t node,
                      uint32_t studio, bool& incomplete, int whole_group = -1, uint64_t whole_pages = ~0ull,
                      const std::vector<SetEntry>* more_models = nullptr);

// Tattoo studios: Head & Neck and its "Signature" list. The NPC face tattoos have kit categories no studio list
// has, so they are added to that list by hand, but only when it is opened from Head & Neck (other zones may use
// the same node key).
constexpr uint32_t kHeadNeckNode = 0x3F83FAF0u;
extern std::atomic<bool> g_head_neck_open;
void note_studio_node(uint32_t studio, uint32_t node);
std::vector<uint32_t> loaded_face_tattoos();
size_t add_face_tattoos(uint32_t studio, std::vector<SetEntry>& merged, std::unordered_set<uint32_t>& have,
                        const std::vector<uint32_t>& faces);

// ---- native_hooks_tabs.cpp -------------------------------------------------------------------------------------------
extern std::atomic<bool> g_npc_tab;
extern std::atomic<bool> g_variant_tab;
bool is_hair_variant(uint32_t kit);
uint32_t hair_kind_tab_of(uint32_t kit); // the hair kind tab (kNpcHairKindTabs) an NPC hairstyle is in
bool is_npc_hair_kind_tab(uint32_t node);
extern std::atomic<bool> g_hair_groups;
bool hair_group_node(uint32_t node);
extern std::atomic<bool> g_npc_nails_tab;

// Tabs of the mod's own for one kind of NPC style each, in a row of tabs of the game's: the barbers' NPC hair
// colours and NPC make-up, the studios' NPC tattoos (one tab per body zone) and NPC piercings. A tab's items are made
// from the items of the row's own tabs (models of an entry), read from the shop's tree.
// Which of the NPC styles of its group and pages a tab of one kind holds (1.1.0-dev.92: one tab per kind).
enum class KindFilter : uint8_t { All, Beards, Moustaches, ColourFamily, PiercingKind };
constexpr uint8_t kLastHairColourFamily = 7; // "other" (hair_colour_families.hpp)
struct NpcKindTab {
    uint32_t node;  // the tab's own node
    uint32_t row;   // the node whose tabs it joins
    bool studio;    // a tattoo studio's row, else a barber's
    bool at_end;    // behind the row's tabs, else behind the first one (Nico 2026-12-11: always second)
    int group;      // every NPC style of this StyleGroup goes into the tab ...
    uint64_t pages; // ... of these Z-ROX pages (bit per page); group -1: what fits the row's own items
    const char* name;
    uint32_t own_tab = 0; // the row is a list without tabs in the game: the tab that takes the list's own items
    uint32_t after = 0;   // the tab goes behind this one (a tab of the same row listed before it), not by at_end
    KindFilter filter = KindFilter::All;
    // ColourFamily: the family (hair_colour_families.hpp), the last takes unknown ones too; PiercingKind: the kind
    // (generated/style_kinds.hpp), 0 the piercings of no known kind.
    uint8_t value = 0;
};
constexpr uint64_t kAllPages = ~0ull;
constexpr NpcKindTab kNpcKindTabs[] = {
    // Hair colours by the game's colour families (Nico 2026-12-15), blonde first.
    {kNpcHairColorTabNode, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1,
     "hair colours, blonde", 0, 0, KindFilter::ColourFamily, 1},
    {kNpcHairColourFamilyTabNode + 3, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1,
     "hair colours, bleach blonde", 0, kNpcHairColorTabNode, KindFilter::ColourFamily, 5},
    {kNpcHairColourFamilyTabNode + 2, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1,
     "hair colours, platinum", 0, kNpcHairColourFamilyTabNode + 3, KindFilter::ColourFamily, 4},
    {kNpcHairColourFamilyTabNode + 0, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1,
     "hair colours, brown", 0, kNpcHairColourFamilyTabNode + 2, KindFilter::ColourFamily, 2},
    {kNpcHairColourFamilyTabNode + 1, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1,
     "hair colours, black", 0, kNpcHairColourFamilyTabNode + 0, KindFilter::ColourFamily, 3},
    {kNpcHairColourFamilyTabNode + 4, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1,
     "hair colours, red and fantasy", 0, kNpcHairColourFamilyTabNode + 1, KindFilter::ColourFamily, 6},
    {kNpcHairColourFamilyTabNode + 5, 0x692ECC91u, false, false, static_cast<int>(StyleGroup::Hair), 1ull << 1,
     "hair colours, other", 0, kNpcHairColourFamilyTabNode + 4, KindFilter::ColourFamily, 7},
    // Make-up by kind (1.1.0-dev.97): one tab per page of the appearance table, lipstick first.
    {kNpcMakeupTabNode, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup), 1ull << 11,
     "make-up, lipstick"},
    {kNpcMakeupPageTabNode + 0, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup), 1ull << 12,
     "make-up, eyeshadow", 0, kNpcMakeupTabNode},
    {kNpcMakeupPageTabNode + 1, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup), 1ull << 13,
     "make-up, eyeliner", 0, kNpcMakeupPageTabNode + 0},
    {kNpcMakeupPageTabNode + 2, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup), 1ull << 14,
     "make-up, blush", 0, kNpcMakeupPageTabNode + 1},
    {kNpcMakeupPageTabNode + 3, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup), 1ull << 15,
     "make-up, brows", 0, kNpcMakeupPageTabNode + 2},
    {kNpcMakeupPageTabNode + 4, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup), 1ull << 16,
     "make-up, lashes", 0, kNpcMakeupPageTabNode + 3},
    {kNpcMakeupPageTabNode + 5, 0x114C7BD5u, false, false, static_cast<int>(StyleGroup::Makeup),
     ~((1ull << 11) | (1ull << 12) | (1ull << 13) | (1ull << 14) | (1ull << 15) | (1ull << 16)), "make-up, other", 0,
     kNpcMakeupPageTabNode + 4},
    // Beards and moustaches apart (Nico 2026-12-15), by 3D model (generated/beard_kinds.hpp) and page.
    {kNpcBeardTabNode, 0x509DE9C8u, false, false, static_cast<int>(StyleGroup::FacialHair), 1ull << 3 | 1ull << 5,
     "beards", 0, 0, KindFilter::Beards},
    {kNpcMoustacheTabNode, 0x509DE9C8u, false, false, static_cast<int>(StyleGroup::FacialHair), 1ull << 3 | 1ull << 5,
     "moustaches", 0, kNpcBeardTabNode, KindFilter::Moustaches},
    {kNpcBeardColorTabNode, 0x3F76EDD7u, false, false, static_cast<int>(StyleGroup::FacialHair), 1ull << 4,
     "beard colours", kBeardColorOwnTabNode},
    {kNpcMoustacheColorTabNode, 0x3F76EDD7u, false, false, static_cast<int>(StyleGroup::FacialHair), 1ull << 6,
     "moustache colours", 0, kNpcBeardColorTabNode},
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
    // By where they sit (generated/style_kinds.hpp; 1.1.0-dev.99, Nico 2026-12-15: earrings apart from the face's
    // piercings): sets first.
    {kNpcPiercingTabNode, 0x9AB9D8BEu, true, false, static_cast<int>(StyleGroup::Piercings), kAllPages,
     "piercings, sets", 0, 0, KindFilter::PiercingKind, 1},
    {kNpcPiercingKindTabNode + 0, 0x9AB9D8BEu, true, false, static_cast<int>(StyleGroup::Piercings), kAllPages,
     "piercings, earrings", 0, kNpcPiercingTabNode, KindFilter::PiercingKind, 2},
    {kNpcPiercingKindTabNode + 1, 0x9AB9D8BEu, true, false, static_cast<int>(StyleGroup::Piercings), kAllPages,
     "piercings, nose", 0, kNpcPiercingKindTabNode + 0, KindFilter::PiercingKind, 3},
    {kNpcPiercingKindTabNode + 2, 0x9AB9D8BEu, true, false, static_cast<int>(StyleGroup::Piercings), kAllPages,
     "piercings, lips", 0, kNpcPiercingKindTabNode + 1, KindFilter::PiercingKind, 4},
    {kNpcPiercingKindTabNode + 3, 0x9AB9D8BEu, true, false, static_cast<int>(StyleGroup::Piercings), kAllPages,
     "piercings, brows", 0, kNpcPiercingKindTabNode + 2, KindFilter::PiercingKind, 5},
    {kNpcPiercingKindTabNode + 4, 0x9AB9D8BEu, true, false, static_cast<int>(StyleGroup::Piercings), kAllPages,
     "piercings, other", 0, kNpcPiercingKindTabNode + 3, KindFilter::PiercingKind, 0},
};
bool node_has_npc_kind_tab(uint32_t type, uint32_t node);
bool answer_reset_entry(NativeCallContext* c, uint32_t type, uint32_t node);
extern PartnerTabs g_partner_tabs;
const PartnerTab* partner_tab(uint32_t type, uint32_t node);

// ---- native_hooks_logo.cpp -------------------------------------------------------------------------------------------
void load_logo_now();
void log_subsets(const NativeCallContext* c);

// ---- native_hooks_tabs.cpp -------------------------------------------------------------------------------------------
extern std::recursive_mutex g_tree_mutex;
void prepare_shop_trees();
void detour_subsets(NativeCallContext* c);
void answer_npc_nails(NativeCallContext* c, uint32_t node);
bool answer_npc_kind_tab(NativeCallContext* c, uint32_t type, uint32_t node);
void answer_hair_group(NativeCallContext* c, uint32_t type, uint32_t node);
// Tells the list coverage check (list_coverage.hpp) which NPC styles entries[from..] of a list just put together hold.
void report_listed_styles(uint32_t type, uint32_t node, const std::vector<SetEntry>& entries, size_t from);

// ---- native_hooks_lists.cpp ------------------------------------------------------------------------------------------
void detour_set_entries(NativeCallContext* c);

// ---- native_hooks.cpp ------------------------------------------------------------------------------------------------
bool developer();
extern bool g_allow_rel_jump;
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
               (st == MH_OK ? (foreign ? "hooked (after another mod's hook)" : "hooked") : MH_StatusToString(st)) +
               "\n";
    return st == MH_OK;
}

// ---- native_hooks_ui.cpp ---------------------------------------------------------------------------------------------
void hook_text_lookup(uintptr_t image_base, HookReport& r);
void hook_alert_buttons(uintptr_t image_base, HookReport& r);
void log_stand_in_entry();
void hook_item_marks(uintptr_t image_base, HookReport& r);
void hook_layout_research(uintptr_t image_base, HookReport& r);

// ---- native_hooks_logo.cpp -------------------------------------------------------------------------------------------
void hook_logo_pictures(uintptr_t image_base, StyleRules& rules, HookReport& r);

} // namespace extshops::shop_hooks
