// Copy check (1.0.37, Nico 2026-12-15: "a system like the random look ... change flawless between them to point out
// if they are different or not"): inside random mode, the groups of NPC styles whose kit data is identical
// (generated/identical_styles.hpp) one after the other. Each style of a group is put on in turn through the random
// look's own path (a forced roll), so the look is the backup's again when random mode ends and nothing of it is
// kept. The player's verdicts (same / different) go into copy_check.txt, a summary to send, and nowhere else;
// what it does goes to the random look's log (logs\random.log).
//
// Fix categories (1.1.0-dev.99, Nico 2026-12-15: "Items die in falsche Kategorien eingeordnet sind zu korrigieren"):
// the same walk through the NPC styles of one kind at a time (hairstyles by tab, hair colours by family, beards and
// moustaches, piercings by where they sit); A / X file the style shown under the next / previous kind. The
// corrections go to category_fixes.txt (shop/category_fixes.hpp), which the shop tabs read at the next game start.
#include "styles/kept_styles_internal.hpp"

#include "generated/appearance_items.hpp"
#include "generated/hair_duplicates.hpp"
#include "generated/identical_styles.hpp"
#include "generated/proven_copies.hpp"
#include "generated/hair_types.hpp"
#include "generated/virtual_styles.hpp"
#include "shop/category_fixes.hpp"
#include "shop/style_copies.hpp"
#include "shop/mod_actions.hpp"
#include "game/log.hpp"
#include "shop/item_texts.hpp"
#include "shop/virtual_items.hpp"
#include "dev/dev_triggers.hpp"
#include "styles/worn_styles.hpp"
#include "ui/overlay_toast.hpp"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstring>
#include <ctime>
#include <map>
#include <set>

namespace extshops {

std::atomic<bool> g_copy_check{false};

namespace {

// The numbers of the lists across groups: beard colour groups differ only in the colour preset they name, and
// those naming a preset the game never sells may all look the same (Nico 2026-12-15). U1 holds the moustache
// colours (appearance page 6), U2 the beard colours (page 4): the two colour different hair, so in one list the
// beard colours stood out (Nico: "das ist auch ein Abweicher").
constexpr uint16_t kMoustacheBundle = 0, kBeardBundle = 0xFFFF;
constexpr uint8_t kMoustacheColourPage = 6;
// Hair variants (Nico 2026-12-15: "die bereits als Varianten eingeordneten Haare gegen das vanilla Model pruefen"):
// one group per 3D model a hairstyle the game sells shares with NPC hairstyles (generated/hair_duplicates.hpp),
// the game's hairstyle first. Numbered H<model group>, kept apart from the D numbers by this offset.
constexpr uint16_t kHairGroupBase = 0x4000;

struct CopyGroup {
    uint16_t number = 0;    // D<number>, as the shop tiles name it (ini compare_identical); or a list U1 / U2
    uint32_t game_item = 0; // the game's style with the same data, first in the group
    std::string game_name;
    std::vector<uint32_t> styles; // the NPC styles
    bool sort = false;            // a kind of Fix categories, not a group of copies
    FixList list{};               // sort: the list and the kind of it the group holds
    uint8_t kind = 0;
};

enum class Verdict : uint8_t { Open, Same, Different };

std::vector<CopyGroup> g_groups; // script thread only
bool g_sorting = false;          // g_groups are the kinds of Fix categories (else the groups of copies)
// dev.160 (Nico 2026-12-15: "ich will wirklich nur die Sachen kontrollieren, die du entfernen willst"): g_groups are
// only the proven copies the mod leaves out (generated/proven_copies.hpp), each group an original and its copies,
// numbered R<n>; the verdicts go to removed_copies_check.txt, apart from the players' copy_check.txt.
bool g_removed = false;
// Fix categories opens again on the kind left last (the lists hold 24 kinds and more).
FixList g_last_list{};
uint8_t g_last_kind = 0;
std::map<uint16_t, Verdict> g_verdicts;
std::set<uint16_t> g_outliers;    // groups in U1 that look different from the rest of it (X there, Nico 2026-12-15)
size_t g_group = 0, g_member = 0; // the group and the style of it shown now
// Nico 2026-12-15: "eine Funktion, um bestimmte Varianten in der Reihenfolge nach oben/unten zu verschieben". LB / RB
// move the NPC style shown one place; the order is kept in copy_check.txt (each group's line lists its styles in
// order) for a later display order of the variants. The groups whose order was moved by hand:
std::set<uint16_t> g_moved;
std::string g_note; // a line under the members (why a style is not shown)
// Nico 2026-12-15: colours seemed not to change at once. About 1 s after a switch the player's kits are read:
// is the style shown really worn, and is another style of the check still on?
uint32_t g_expected = 0;    // the style put on last (0: nothing to check)
uint64_t g_check_at = 0;    // GetTickCount64 when to read the kits
uint64_t g_check_until = 0; // the last read before the style counts as not worn
std::string g_worn_line;    // what the read found, shown in the panel
// What is checked now, for the camera and the open mouth (kept_styles_face_camera.cpp; -1: no check running).
std::atomic<int> g_copy_what{-1};
// Tattoos are seen in underwear (Nico 2026-12-15: "bei Tattoos die Kleidung ausblenden"); only what the check
// switched on it switches off again.
bool g_underwear_by_check = false;
// Beard and moustache colours colour nothing on a bare face (Nico 2026-12-15: "automatisch einen passenden Bart /
// Schnurrbart anlegen"): the beard (page 3) or moustache (page 5) the check put on for them, per page.
uint32_t g_base_beard[2] = {0, 0};
std::vector<uint32_t> g_unowned_on; // kits of a game style not owned, put on through g_test_styles
// Play (Nico 2026-12-15: "starten, es geht automatisch durch im Loop, Pause wenn sich einer ändert"): the styles of
// the group shown go on one after the other, round and round, each for kPlayStepMs once it is worn.
bool g_playing = false;
uint64_t g_play_next = 0;              // GetTickCount64 of the next step (0: wait for the worn check first)
constexpr uint64_t kPlayStepMs = 1500; // dev.108 (Nico: "schneller durchkommen"): was 2500
constexpr uint64_t kWornPollMs = 250;  // how often the worn check reads the ped while the style is coming
constexpr uint64_t kWornWaitMs = 4000; // after this it says "not worn"
std::atomic<int> g_copy_gen{0};        // the panel draws again when it changes
std::wstring g_folder;                 // plugins\ExtendedShops\ (from the random look's backup file)
// Started from the mod window (kept_styles_start_check): 1 copy check, 2 sort, 3 the removed copies, asked at g_start_asked_at; the
// script thread starts it once the window is closed and random mode's first roll is on.
std::atomic<int> g_start_asked{0};
std::atomic<uint64_t> g_start_asked_at{0};
// dev.178 (Nico: "ziemlich lange Wartezeit"): was 1500 ms from the ask; the roll is taken by then anyway (g_random_asked
// clears when it is put on), so only a short moment after it.
constexpr uint64_t kStartSettleMs = 300, kStartGiveUpMs = 15000;
bool g_from_menu = false; // the check running now came from the mod window: leaving it ends random mode too
std::atomic<void (*)()> g_menu_check_closed{nullptr}; // the plugin's way back to the window

// The copy check's lines go to the random look's log (logs\random.log), each beginning with "copy check".
std::string hex8(uint32_t k)
{
    char text[12];
    std::snprintf(text, sizeof text, "%08X", k);
    return text;
}

void copy_log(const char* fmt, ...)
{
    char text[400];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(text, sizeof text, fmt, a);
    va_end(a);
    log_info(LogArea::Random, std::string("copy check: ") + text);
}

bool is_bundle_number(uint16_t number) { return number == kMoustacheBundle || number == kBeardBundle; }
bool is_bundle(const CopyGroup& g) { return is_bundle_number(g.number); }
bool is_hair_number(uint16_t number) { return number >= kHairGroupBase && number < kBeardBundle; }

std::string group_label(const CopyGroup& g)
{
    if (g_removed)
        return "R" + std::to_string(g.number);
    if (g.sort)
        return std::string(fix_list_name(g.list)) + ": " + category_name(g.list, g.kind);
    if (is_bundle(g))
        return g.number == kMoustacheBundle ? "U1" : "U2";
    if (is_hair_number(g.number))
        return "H" + std::to_string(g.number - kHairGroupBase);
    return "D" + std::to_string(g.number);
}

bool is_moustache_colour(uint32_t kit)
{
    AppearanceItem d{};
    return describe_style(kit, d) && d.sub_page == kMoustacheColourPage;
}

// The game's hairstyle a group is shown with: one the character owns (only those can be worn), else the first.
uint32_t reference_game_hair(const std::vector<uint32_t>& game)
{
    const uint32_t inventory = g_inventory.load(std::memory_order_relaxed);
    for (const uint32_t k : game)
        if (inventory && inventory_item_count(inventory, k) > 0)
            return k;
    return game.front();
}

// After the groups of identical data: per 3D model, the game's hairstyle and the NPC hairstyles that use it.
void add_hair_variant_groups(std::vector<CopyGroup>& out)
{
    std::map<uint16_t, std::pair<std::vector<uint32_t>, std::vector<uint32_t>>> models; // game, NPC
    for (const HairDuplicate& h : kHairDuplicates)
        if (!is_proven_copy(h.kit)) // out of the mod: nothing left to check
            (h.shop_item ? models[h.group].first : models[h.group].second).push_back(h.kit);
    for (const auto& [model, kits] : models) {
        if (kits.first.empty() || kits.second.empty())
            continue;
        const uint32_t game = reference_game_hair(kits.first);
        out.push_back({static_cast<uint16_t>(kHairGroupBase + model), game, style_name_of(game, false), kits.second});
    }
}

// U1 and U2 first: one style of every beard colour group whose preset the game never sells, then every group.
std::vector<CopyGroup> copy_groups()
{
    std::vector<CopyGroup> out(2);
    out[0].number = kMoustacheBundle;
    out[1].number = kBeardBundle;
    for (const IdenticalStyle& s : kIdenticalStyles) {
        if (is_proven_copy(s.kit))
            continue; // out of the mod (shop/style_copies.hpp): its group keeps the style it copies
        if (out.size() == 2 || out.back().number != s.group) {
            // dev.92: most groups have no game style (game_name nullptr); a std::string made from nullptr throws, and
            // that throw ended the mod's whole tick (vise.log "plugin tick faulted ... 0xC00000FF") since dev.68
            out.push_back({s.group, s.game_item, s.game_name ? s.game_name : "", {}});
            for (const uint16_t unsold : kUnsoldColourBeardGroups)
                if (unsold == s.group)
                    out[is_moustache_colour(s.kit) ? 0 : 1].styles.push_back(s.kit);
        }
        out.back().styles.push_back(s.kit);
    }
    // A group left with one style after its proven copies went out has nothing to compare (the bundles stay).
    std::erase_if(out, [](const CopyGroup& g) {
        return g.number != kMoustacheBundle && g.number != kBeardBundle && g.styles.size() + (g.game_item ? 1 : 0) < 2;
    });
    for (int i = 1; i >= 0; --i) // the bundles stay at the front
        if (out[static_cast<size_t>(i)].styles.empty())
            out.erase(out.begin() + i);
    add_hair_variant_groups(out);
    return out;
}

// The kind of a style for the order of the removed copies: beard colours, moustache colours, hair colours, hairstyles.
int removed_order_of(uint32_t kit)
{
    AppearanceItem d{};
    if (!describe_style(kit, d))
        return 1 << 16;
    return (static_cast<int>(d.group) << 8) | d.sub_page;
}

uint32_t member_key_first(const CopyGroup& g) { return g.game_item ? g.game_item : g.styles.front(); }

// Only the proven copies, one group per style they copy: the original first (the game's style when it is one), then
// its copies. Shown even though the shops leave the copies out.
std::vector<CopyGroup> removed_groups()
{
    std::map<uint32_t, std::vector<uint32_t>> copies_of; // original -> its copies
    for (const ProvenCopy& c : kProvenCopies)
        copies_of[c.original].push_back(c.kit);
    std::vector<CopyGroup> out;
    for (auto& [original, copies] : copies_of) {
        CopyGroup g;
        if (is_virtual_item(original)) {
            g.styles.push_back(original);
        } else {
            g.game_item = original;
            g.game_name = style_name_of(original, false);
        }
        g.styles.insert(g.styles.end(), copies.begin(), copies.end());
        out.push_back(std::move(g));
    }
    std::stable_sort(out.begin(), out.end(), [](const CopyGroup& a, const CopyGroup& b) {
        return removed_order_of(member_key_first(a)) < removed_order_of(member_key_first(b));
    });
    for (size_t i = 0; i < out.size(); ++i)
        out[i].number = static_cast<uint16_t>(i + 1);
    return out;
}

// The kind a style is shown under in Fix categories: hair colours of no known family are in the last family's tab.
uint8_t shown_category(FixList list, uint32_t kit, bool with_fix)
{
    const uint8_t kind = category_of(list, kit, with_fix);
    return list == FixList::HairColour && !category_name(list, kind) ? category_value_count(list) - 1 : kind;
}

// Whether an NPC style of kVirtualStyleKits belongs to a list of Fix categories (not hairstyles: those are in
// hair_types.hpp).
bool list_holds(FixList list, const AppearanceItem& a)
{
    switch (list) {
    case FixList::HairColour:
        return a.group == StyleGroup::Hair && a.sub_page == 1;
    case FixList::Beard:
        return a.group == StyleGroup::FacialHair && (a.sub_page == 3 || a.sub_page == 5);
    case FixList::Piercing:
        return a.group == StyleGroup::Piercings;
    case FixList::MoustacheColour:
        return a.group == StyleGroup::FacialHair && a.sub_page == 6;
    case FixList::BeardColour:
        return a.group == StyleGroup::FacialHair && a.sub_page == 4;
    case FixList::Hairstyle:
        break;
    }
    return false;
}

// The NPC styles of a list of Fix categories, from the tables the shop tabs are made of.
std::vector<uint32_t> styles_of_list(FixList list)
{
    std::vector<uint32_t> out;
    if (list == FixList::Hairstyle) {
        for (const HairKitType& h : kHairKitTypes)
            if (is_virtual_hair(h.kit) && !is_proven_copy(h.kit))
                out.push_back(h.kit);
        return out;
    }
    for (const AppearanceItem& a : kVirtualStyleKits) {
        const bool wanted = list_holds(list, a);
        if (wanted && !is_reset_item(a.hash) && !is_proven_copy(a.hash))
            out.push_back(a.hash);
    }
    return out;
}

// One group per kind of every list, holding the styles filed under it now (corrections included).
std::vector<CopyGroup> sort_groups()
{
    std::vector<CopyGroup> out;
    for (int l = 0; l < kFixListCount; ++l) {
        const auto list = static_cast<FixList>(l);
        const std::vector<uint32_t> styles = styles_of_list(list);
        for (uint8_t kind = 0; kind < category_value_count(list); ++kind) {
            if (!category_name(list, kind))
                continue;
            CopyGroup g;
            g.sort = true;
            g.list = list;
            g.kind = kind;
            for (const uint32_t kit : styles)
                if (shown_category(list, kit, true) == kind)
                    g.styles.push_back(kit);
            if (!g.styles.empty())
                out.push_back(std::move(g));
        }
    }
    return out;
}

uint16_t group_of(uint32_t kit);

// The groups a list took a style of (a "same" for it is a "same" for each of them not checked yet).
std::vector<uint16_t> groups_in_bundle(const CopyGroup& bundle)
{
    std::vector<uint16_t> out;
    for (const uint32_t kit : bundle.styles)
        out.push_back(group_of(kit));
    return out;
}

size_t member_count(const CopyGroup& g) { return g.styles.size() + (g.game_item ? 1 : 0); }

uint32_t member_key(const CopyGroup& g, size_t i)
{
    if (g.game_item)
        return i == 0 ? g.game_item : g.styles[i - 1];
    return g.styles[i];
}

uint16_t group_of(uint32_t kit)
{
    for (const IdenticalStyle& s : kIdenticalStyles)
        if (s.kit == kit)
            return s.group;
    return 0;
}

// Behind a name in Fix categories: where the style was moved this time ("-> Long"), or that a correction files it.
std::string sort_mark(const CopyGroup& g, uint32_t kit)
{
    const uint8_t now = shown_category(g.list, kit, true);
    if (now != g.kind)
        return std::string(" \xE2\x86\x92 ") + category_name(g.list, now);
    return now != shown_category(g.list, kit, false) ? " (fixed)" : "";
}

std::string member_name(const CopyGroup& g, size_t i)
{
    if (g.game_item && i == 0)
        return "Game: " + g.game_name;
    const uint32_t kit = member_key(g, i);
    if (const TextEntry* t = own_text_entry(name_label_of(kit)); t && t->words) {
        std::string name = t->words; // without the " · D12 = ..." the tiles carry with compare_identical
        if (const size_t dot = name.find(" \xC2\xB7 D"); dot != std::string::npos)
            name.resize(dot);
        if (is_bundle(g))
            name +=
                " (D" + std::to_string(group_of(kit)) + ")" + (g_outliers.count(group_of(kit)) ? " \xE2\x89\xA0" : "");
        if (g.sort)
            name += sort_mark(g, kit);
        if (g_removed && kit != member_key_first(g))
            name += " (removed)";
        return name;
    }
    char key[16];
    std::snprintf(key, sizeof key, "%08X", kit);
    if (g_removed && kit != member_key_first(g))
        return key + std::string(" (removed)");
    return g.sort ? key + sort_mark(g, kit) : std::string(key);
}

// What a forced roll changes for this style: its kind, so the roll takes off the others of that kind first.
bool what_of(uint32_t key, RandomWhat& what, bool& beard)
{
    AppearanceItem d{};
    beard = false;
    if (!describe_style(key, d)) {
        // Styles found later are not in the appearance table (Nico 2026-12-15: "dass der Mod diese nicht kennt"):
        // their kind comes from the kit tables.
        uint32_t item = 0;
        StyleGroup group{};
        // The game's own hairstyles are not in the appearance table either (Nico 2026-12-15: the H groups' game
        // hairstyle was "not known" and never shown, and the game's camera came back for it)
        if (is_virtual_hair(key) || is_game_hairstyle(key))
            group = StyleGroup::Hair;
        else if (!style_of_kit(key, item, group))
            return false;
        d.group = group;
        d.sub_page = group == StyleGroup::FacialHair ? 3 : 0;
    }
    switch (d.group) {
    case StyleGroup::Hair:
        what = d.sub_page == 1 ? RandomWhat::HairColour : RandomWhat::Hair;
        return true;
    case StyleGroup::FacialHair:
        what = d.sub_page == 3 || d.sub_page == 5 ? RandomWhat::Beard : RandomWhat::BeardColour;
        beard = true;
        return true;
    case StyleGroup::Makeup:
        what = RandomWhat::Makeup;
        return true;
    case StyleGroup::Tattoos:
        what = RandomWhat::Tattoos;
        return true;
    case StyleGroup::Piercings:
        what = RandomWhat::Piercings;
        return true;
    case StyleGroup::Grills:
        what = RandomWhat::Grillz;
        return true;
    default: // nails have no kind of their own in the random look: "everything" takes the others off
        what = RandomWhat::All;
        return true;
    }
}

const char* kind_of(const CopyGroup& g)
{
    if (g.sort)
        return "Fix categories";
    if (is_bundle(g))
        return g.number == kMoustacheBundle ? "Moustache colours, not sold" : "Beard colours, not sold";
    if (is_hair_number(g.number))
        return "Hairstyle model";
    AppearanceItem d{};
    if (g.styles.empty() || !describe_style(g.styles[0], d))
        return "Style";
    switch (d.group) {
    case StyleGroup::Hair:
        return d.sub_page == 1 ? "Hair colour" : "Hairstyle";
    case StyleGroup::FacialHair:
        return d.sub_page == 3 || d.sub_page == 5 ? "Beard" : "Beard colour";
    case StyleGroup::Makeup:
        return "Make-up";
    case StyleGroup::Tattoos:
        return "Tattoo";
    case StyleGroup::Piercings:
        return "Piercing";
    case StyleGroup::Nails:
        return "Nails";
    case StyleGroup::Grills:
        return "Grillz";
    default:
        return "Style";
    }
}

// The kind (StyleGroup) of a style, or false when the mod does not know it.
bool group_of_style(uint32_t key, StyleGroup& group)
{
    AppearanceItem d{};
    if (describe_style(key, d)) {
        group = d.group;
        return true;
    }
    uint32_t item = 0;
    return style_of_kit(key, item, group);
}

bool is_hairstyle(uint32_t kit) { return is_virtual_hair(kit) || is_game_hairstyle(kit); }

// The styles of the check of the same kind as `key` that the player wears now (another slot of the kind is not
// replaced by a roll: a moustache colour stayed beside a beard colour, Nico 2026-12-15 "they stack").
std::vector<uint32_t> other_check_styles_worn(uint32_t key, const std::vector<uint32_t>& on)
{
    std::vector<uint32_t> out;
    StyleGroup group{}, other{};
    if (!group_of_style(key, group))
        return out;
    for (const IdenticalStyle& s : kIdenticalStyles)
        for (const uint32_t k : {s.kit, s.game_item})
            if (k && k != key && std::find(on.begin(), on.end(), k) != on.end() &&
                std::find(out.begin(), out.end(), k) == out.end() && group_of_style(k, other) && other == group &&
                is_hairstyle(k) == is_hairstyle(key))
                out.push_back(k);
    return out;
}

void forget_kept_style(uint32_t model, uint32_t kit)
{
    std::lock_guard<SafeMutex> g(g_mutex);
    for (auto* lists : {&g_kept, &g_free})
        if (const auto it = lists->find(model); it != lists->end())
            if (const auto at = std::find(it->second.begin(), it->second.end(), kit); at != it->second.end()) {
                it->second.erase(at);
                g_dirty = true;
            }
}

// Takes the other styles of the check of this kind off the player before the next one goes on.
void take_off_other_check_styles(uint32_t key)
{
    const EntityHandle ped{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    std::vector<uint32_t> on, parts;
    if (!ped.valid() || !ped_worn_kits(ped, on, parts))
        return;
    const uint32_t inventory = g_inventory.load(std::memory_order_relaxed);
    const uint32_t model = g_player_model.load();
    for (const uint32_t k : other_check_styles_worn(key, on)) {
        // Off the kept list too, or the dressing puts it back (a beard colour stayed on under every moustache
        // colour, Nico 2026-12-15); the random look's backup brings the kept list of before back when it ends.
        forget_kept_style(model, k);
        if (inventory && is_virtual_item(k))
            take_off_inventory_item(inventory, k);
        remove_kit_from_ped(ped, k);
        copy_log("took %08X off before %08X", k, key);
    }
}

// The kits of a game style not owned that the check put on, off again.
void take_off_unowned_game_style()
{
    if (g_unowned_on.empty())
        return;
    g_test_styles.clear();
    const EntityHandle ped{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    if (ped.valid())
        for (const uint32_t k : g_unowned_on)
            remove_kit_from_ped(ped, k);
    g_unowned_on.clear();
}

// The one hair colour every hairstyle of the check is shown in (Nico 2026-12-15: "alle Varianten die gleiche Farbe ...
// die Vanilla Frisur hat eine hellere Farbe"): the first NPC hair colour, so a colour never tells two styles apart.
uint32_t check_hair_colour()
{
    static uint32_t colour = 0;
    for (const AppearanceItem& a : kAppearanceItems)
        if (!colour && a.group == StyleGroup::Hair && a.sub_page == 1 && is_virtual_item(a.hash))
            colour = a.hash;
    return colour;
}

// The hairstyle every hair colour of the check is shown on: the first long NPC hairstyle (no dreads) that is no copy
// and can be put on now.
uint32_t check_hairstyle()
{
    static uint32_t hairstyle = 0;
    for (const HairKitType& h : kHairKitTypes)
        if (!hairstyle && (h.type & 7) == 3 && is_virtual_hair(h.kit) && random_style_usable(h.kit))
            hairstyle = h.kit;
    return hairstyle;
}

// The beard (page 3) or moustache (page 5) a beard colour (page 4) or moustache colour (page 6) is shown on: the
// first NPC style of that page.
uint32_t base_for_colour(uint32_t key)
{
    AppearanceItem d{};
    if (!describe_style(key, d) || d.group != StyleGroup::FacialHair || (d.sub_page != 4 && d.sub_page != 6))
        return 0;
    // Always the same one, whatever the player wore before (Nico 2026-12-15: "immer der gleiche ... zum Testen")
    const uint8_t page = d.sub_page == 6 ? 5 : 3;
    uint32_t& base = g_base_beard[page == 5 ? 1 : 0];
    for (const AppearanceItem& a : kAppearanceItems)
        if (!base && a.group == StyleGroup::FacialHair && a.sub_page == page && is_virtual_item(a.hash))
            base = a.hash;
    return base;
}

// The kind the camera frames: the shown style's, or, when it has none of its own (a style the mod does not know,
// nails), the kind of the group's NPC styles, so every member of a group gets the same camera (Nico 2026-12-15:
// "Kamera von Vanilla Sachen unterscheidet sich ... immer unsere").
RandomWhat camera_what_of(const CopyGroup& g, RandomWhat what)
{
    if (what != RandomWhat::All)
        return what;
    for (const uint32_t kit : g.styles) {
        RandomWhat other = RandomWhat::All;
        bool beard = false;
        if (what_of(kit, other, beard) && other != RandomWhat::All)
            return other;
    }
    return what;
}

// Puts the style shown now on the player (random look's forced roll); a game style only when the character owns it.
void put_on_shown_style()
{
    if (g_groups.empty())
        return;
    const CopyGroup& g = g_groups[g_group];
    const uint32_t key = member_key(g, g_member);
    g_note.clear();
    RandomWhat what = RandomWhat::All;
    bool beard = false;
    if (!what_of(key, what, beard)) {
        g_note = "This style is not known to the mod";
    }
    take_off_unowned_game_style();
    if (g_note.empty() && !is_virtual_item(key)) {
        // A game style the character does not own (Nico 2026-12-15: owning does not matter here): its kits go on
        // with every dressing like a developer test style, and come off with the next switch.
        const uint32_t inventory = g_inventory.load(std::memory_order_relaxed);
        if (!inventory || inventory_item_count(inventory, key) == 0) {
            g_test_styles = kits_of_item(key);
            if (g_test_styles.empty())
                g_test_styles.push_back(key);
            g_unowned_on = g_test_styles;
            copy_log("%08X is not owned: its kits go on directly", key);
        }
    }
    g_expected = 0;
    g_worn_line.clear();
    g_copy_what = static_cast<int>(camera_what_of(g, what));
    uint32_t base = 0;
    if (g_note.empty()) {
        take_off_other_check_styles(key);
        // A colour alone shows nothing on a bare face: a beard or moustache goes on with it (the whole facial hair
        // is rolled then), and stays for the next colours.
        base = what == RandomWhat::BeardColour ? base_for_colour(key) : 0;
        const uint32_t colour = what == RandomWhat::Hair ? check_hair_colour() : 0;
        // dev.179 (Nico 2026-12-15: hair colours showed no hairstyle): a hair colour goes on with one fixed long
        // hairstyle, so every colour of a group is seen on the same hair.
        const uint32_t hairstyle = what == RandomWhat::HairColour ? check_hairstyle() : 0;
        g_forced = base        ? RolledLook{RandomWhat::Beard, true, {base, key}}
                   : colour    ? RolledLook{RandomWhat::Hair, false, {key, colour}}
                   : hairstyle ? RolledLook{RandomWhat::Hair, false, {hairstyle, key}}
                               : RolledLook{what, beard, {key}};
        g_random_asked = true;
        g_expected = key;
        g_check_at = GetTickCount64() + kWornPollMs;
        g_check_until = GetTickCount64() + kWornWaitMs;
        overlay_center("Loading\xE2\x80\xA6", ""); // in the middle until the style is on (Nico 2026-12-15)
    } else {
        overlay_center_hide();
        if (g_playing)
            g_play_next = GetTickCount64() + kPlayStepMs; // nothing to wait for: the round goes on
    }
    if (base)
        copy_log("%08X goes on with it: a colour needs a beard / moustache to be seen", base);
    copy_log("%s %u/%zu: %08X %s%s%s", group_label(g).c_str(), static_cast<unsigned>(g_member + 1), member_count(g),
             key, member_name(g, g_member).c_str(), g_note.empty() ? "" : " - ", g_note.c_str());
    g_copy_gen.fetch_add(1);
}

// Where the verdicts go: the removed copies' check has a file of its own.
std::wstring summary_file() { return g_folder + (g_removed ? L"removed_copies_check.txt" : L"copy_check.txt"); }

// The summary: every group with its verdict, so Nico can send one file (written anew after each verdict).
void write_summary()
{
    std::FILE* f = open_new_version(summary_file());
    if (!f)
        return;
    size_t same = 0, different = 0;
    for (const auto& [n, v] : g_verdicts) {
        same += v == Verdict::Same ? 1 : 0;
        different += v == Verdict::Different ? 1 : 0;
    }
    std::time_t now = std::time(nullptr);
    char stamp[32];
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M", std::localtime(&now));
    std::fprintf(f, "# ExtendedShops %s, %s, %s\n", g_removed ? "check of the removed copies" : "copy check", stamp,
                 g_player_model.load() == kLuciaModel ? "Lucia" : "Jason");
    std::fprintf(f, "# checked %zu of %zu groups: same %zu, different %zu\n", same + different, g_groups.size(), same,
                 different);
    std::fprintf(f, "# group verdict kind: styles (the game's first)\n");
    for (const CopyGroup& g : g_groups) {
        const auto it = g_verdicts.find(g.number);
        const Verdict v = it == g_verdicts.end() ? Verdict::Open : it->second;
        std::fprintf(f, "%s %s %s:", group_label(g).c_str(),
                     v == Verdict::Same        ? "same"
                     : v == Verdict::Different ? "different"
                                               : "open",
                     kind_of(g));
        for (size_t i = 0; i < member_count(g); ++i)
            std::fprintf(f, "%s %08X %s", i ? " |" : "", member_key(g, i), member_name(g, i).c_str());
        std::fprintf(f, "\n");
    }
    std::fprintf(f, "Outliers (U1/U2):");
    for (const uint16_t number : g_outliers)
        std::fprintf(f, " D%u", static_cast<unsigned>(number));
    std::fprintf(f, "\n");
    std::fprintf(f, "Order moved (LB/RB):");
    for (const CopyGroup& g : g_groups)
        if (g_moved.count(g.number))
            std::fprintf(f, " %s", group_label(g).c_str());
    std::fprintf(f, "\n");
    put_new_version(f, summary_file());
}

// The styles of a group in the order a line of copy_check.txt lists them ("D12 same hair: KEY name | KEY name").
// Styles the line does not name stay behind them in their order; the game's style stays first.
void take_order_from_line(uint16_t number, const char* line)
{
    const auto group =
        std::find_if(g_groups.begin(), g_groups.end(), [&](const CopyGroup& g) { return g.number == number; });
    const char* at = std::strchr(line, ':');
    if (group == g_groups.end() || !at)
        return;
    std::vector<uint32_t> order;
    for (; at; at = std::strchr(at + 1, '|')) {
        unsigned key = 0;
        if (std::sscanf(at + 1, " %8X", &key) == 1)
            order.push_back(key);
    }
    std::vector<uint32_t>& styles = group->styles;
    std::stable_partition(styles.begin(), styles.end(),
                          [&](uint32_t k) { return std::find(order.begin(), order.end(), k) != order.end(); });
    const auto named = std::find_if(styles.begin(), styles.end(), [&](uint32_t k) {
        return std::find(order.begin(), order.end(), k) == order.end();
    });
    std::stable_sort(styles.begin(), named, [&](uint32_t a, uint32_t b) {
        return std::find(order.begin(), order.end(), a) < std::find(order.begin(), order.end(), b);
    });
}

// Moved by hand: "Order moved (LB/RB): H12 D40".
void read_moved(const char* line)
{
    unsigned n = 0;
    for (const char* at = std::strchr(line, ':'); at; at = std::strchr(at + 1, ' ')) {
        if (std::sscanf(at + 1, "H%u", &n) == 1 && n && n < kBeardBundle - kHairGroupBase)
            g_moved.insert(static_cast<uint16_t>(kHairGroupBase + n));
        else if (std::sscanf(at + 1, "D%u", &n) == 1 && n && n < kHairGroupBase)
            g_moved.insert(static_cast<uint16_t>(n));
        else if (!std::strncmp(at + 1, "U1", 2) || !std::strncmp(at + 1, "U2", 2))
            g_moved.insert(at[2] == '1' ? kMoustacheBundle : kBeardBundle);
    }
}

// Verdicts of an earlier check (a crash or a restart in the middle loses none of them).
void read_summary()
{
    std::FILE* f = _wfopen(summary_file().c_str(), L"r");
    if (!f)
        return;
    char line[1024];
    while (std::fgets(line, sizeof line, f)) {
        unsigned n = 0;
        char word[16] = {};
        if (g_removed) {
            if (std::sscanf(line, "R%u %15s", &n, word) == 2 && n && n < 65536)
                if (!std::strcmp(word, "same") || !std::strcmp(word, "different"))
                    g_verdicts[static_cast<uint16_t>(n)] = word[0] == 's' ? Verdict::Same : Verdict::Different;
        } else if (!std::strncmp(line, "Order moved", 11)) {
            read_moved(line);
        } else if (!std::strncmp(line, "U1 outliers:", 12) || !std::strncmp(line, "Outliers", 8)) {
            for (const char* at = std::strchr(line, 'D'); at; at = std::strchr(at + 1, 'D'))
                if (std::sscanf(at, "D%u", &n) == 1 && n && n < 65536)
                    g_outliers.insert(static_cast<uint16_t>(n));
        } else if (!std::strncmp(line, "U1 ", 3) || !std::strncmp(line, "U2 ", 3)) {
            const uint16_t bundle = line[1] == '1' ? kMoustacheBundle : kBeardBundle;
            take_order_from_line(bundle, line);
            if (std::sscanf(line + 3, "%15s", word) == 1 && !std::strcmp(word, "same"))
                g_verdicts[bundle] = Verdict::Same;
            else if (!std::strcmp(word, "different"))
                g_verdicts[bundle] = Verdict::Different;
        } else if (std::sscanf(line, "H%u %15s", &n, word) == 2 && n && n < kBeardBundle - kHairGroupBase) {
            const uint16_t number = static_cast<uint16_t>(kHairGroupBase + n);
            take_order_from_line(number, line);
            if (!std::strcmp(word, "same"))
                g_verdicts[number] = Verdict::Same;
            else if (!std::strcmp(word, "different"))
                g_verdicts[number] = Verdict::Different;
        } else if (std::sscanf(line, "D%u %15s", &n, word) == 2 && n && n < kHairGroupBase) {
            take_order_from_line(static_cast<uint16_t>(n), line);
            if (!std::strcmp(word, "same"))
                g_verdicts[static_cast<uint16_t>(n)] = Verdict::Same;
            else if (!std::strcmp(word, "different"))
                g_verdicts[static_cast<uint16_t>(n)] = Verdict::Different;
        }
    }
    std::fclose(f);
}

void go_to_group(size_t index)
{
    g_group = index % g_groups.size();
    g_member = 0;
    put_on_shown_style();
}

// X in U1: the style shown is not like the rest; its group is left to be checked on its own. X again takes it back.
void toggle_outlier()
{
    const CopyGroup& g = g_groups[g_group];
    const uint16_t number = group_of(member_key(g, g_member));
    const auto bundle = g_verdicts.find(g.number);
    const bool bundle_same = bundle != g_verdicts.end() && bundle->second == Verdict::Same;
    if (g_outliers.erase(number)) {
        if (bundle_same)
            g_verdicts.emplace(number, Verdict::Same);
    } else {
        g_outliers.insert(number);
        if (const auto it = g_verdicts.find(number);
            bundle_same && it != g_verdicts.end() && it->second == Verdict::Same)
            g_verdicts.erase(it); // its "same" came from U1
    }
    write_summary();
    const bool marked = g_outliers.count(number) != 0;
    copy_log("%s: D%u %s", group_label(g).c_str(), static_cast<unsigned>(number),
             marked ? "marked as an outlier" : "no outlier any more");
    play_sound_cue(marked ? SoundCue::Off : SoundCue::On);
    g_copy_gen.fetch_add(1);
}

// The NPC style shown moves one place up or down, also in U1 / U2 (Nico 2026-12-15: there it did nothing); the
// game's style stays first.
bool can_move_shown_style()
{
    const CopyGroup& g = g_groups[g_group];
    return !g.sort && g.styles.size() > 1 && (!g.game_item || g_member > 0);
}

void move_shown_style(bool up)
{
    if (!can_move_shown_style())
        return;
    CopyGroup& g = g_groups[g_group];
    const size_t first = g.game_item ? 1 : 0; // the place of styles[0] in the members
    const size_t at = g_member - first;
    if (up ? at == 0 : at + 1 == g.styles.size()) {
        play_sound_cue(SoundCue::Off); // already at the end
        return;
    }
    const size_t to = up ? at - 1 : at + 1;
    std::swap(g.styles[at], g.styles[to]);
    g_member = to + first;
    g_moved.insert(g.number);
    write_summary();
    copy_log("%s: %08X moved %s to place %zu of %zu", group_label(g).c_str(), g.styles[to], up ? "up" : "down", to + 1,
             g.styles.size());
    play_sound_cue(up ? SoundCue::Up : SoundCue::Down);
    g_copy_gen.fetch_add(1);
}

// Fix categories (Nico 2026-12-15: moving by next / previous kind was "zu schwer / unuebersichtlich"): the kinds of
// the list stand in the panel, up / down picks one, A files the style shown under it and the next style comes on.
// The cursor starts on the kind the style is filed under whenever another style is shown.
uint32_t g_cursor_kit = 0; // the style the cursor was put on for
// X turns the camera around the character a quarter at a time (Nico 2026-12-15: "kann die Kamera nicht drehen und
// somit nicht sehen ob ich einen Pferdeschwanz habe"): 0 front, 1 left, 2 back, 3 right.
std::atomic<int> g_camera_turn{0};
uint8_t g_kind_cursor = 0;

uint8_t kind_cursor(const CopyGroup& g)
{
    const uint32_t kit = member_key(g, g_member);
    if (g_cursor_kit != kit) {
        g_cursor_kit = kit;
        g_kind_cursor = shown_category(g.list, kit, true);
    }
    return g_kind_cursor;
}

void move_kind_cursor(bool down)
{
    const CopyGroup& g = g_groups[g_group];
    g_kind_cursor = next_category(g.list, kind_cursor(g), down);
    play_sound_cue(down ? SoundCue::Down : SoundCue::Up);
    g_copy_gen.fetch_add(1);
}

// Files the style shown under `to` (its own kind leaves no correction). It stays in the group shown until the next
// start, marked with where it went; the shop tabs take it at the next game start.
void file_shown_style(uint8_t to)
{
    const CopyGroup& g = g_groups[g_group];
    const uint32_t kit = member_key(g, g_member);
    const uint8_t own = shown_category(g.list, kit, false);
    const uint8_t was = shown_category(g.list, kit, true);
    // `own` as shown: a hair colour of no known family is in "Other", so a move back there leaves no correction.
    set_category_fix(g.list, kit, to, own);
    if (to != was)
        copy_log("%s: %08X filed under %s (the mod's own: %s), %zu corrections", group_label(g).c_str(), kit,
                 category_name(g.list, to), category_name(g.list, own), category_fix_count());
    play_sound_cue(to != was ? SoundCue::On : SoundCue::Tick);
    g_copy_gen.fetch_add(1);
}

void give_verdict(Verdict v)
{
    const CopyGroup& g = g_groups[g_group];
    g_verdicts[g.number] = v;
    if (is_bundle(g) && v == Verdict::Same)
        for (const uint16_t number : groups_in_bundle(g))
            if (!g_outliers.count(number))
                g_verdicts.emplace(number, Verdict::Same); // a verdict given before stays; outliers stay open
    write_summary();
    copy_log("%s: %s", group_label(g).c_str(), v == Verdict::Same ? "same" : "different");
    play_sound_cue(v == Verdict::Same ? SoundCue::On : SoundCue::Off);
    // On to the next group not checked yet
    for (size_t step = 1; step <= g_groups.size(); ++step) {
        const size_t next = (g_group + step) % g_groups.size();
        if (!g_verdicts.count(g_groups[next].number)) {
            go_to_group(next);
            return;
        }
    }
    g_note = g_removed ? "All checked: send removed_copies_check.txt" : "All checked: send copy_check.txt";
    g_copy_gen.fetch_add(1);
}

} // namespace

void copy_check_start(bool sort, bool removed)
{
    // dev.92 (Nico 2026-12-15: "Check copies" did nothing): every way out is logged, so a press that starts nothing
    // says why.
    if (g_copy_check.load()) {
        copy_log("start asked while it runs already");
        return;
    }
    if (!g_random_on.load()) {
        copy_log("start asked with random mode off: nothing started");
        return;
    }
    copy_log("start asked");
    const std::wstring backup = backup_file();
    g_folder = backup.substr(0, backup.find_last_of(L"\\/") + 1);
    // Fix categories are made anew each time: the corrections of last time moved styles to other kinds.
    if (g_groups.empty() || sort || g_sorting || removed != g_removed) {
        const uint64_t since = GetTickCount64();
        g_removed = removed && !sort;
        g_groups = sort ? sort_groups() : g_removed ? removed_groups() : copy_groups();
        g_sorting = sort;
        g_group = 0;
        copy_log("%zu %s built in %llu ms", g_groups.size(),
                 sort        ? "kinds to sort"
                 : g_removed ? "groups of removed copies"
                             : "groups",
                 static_cast<unsigned long long>(GetTickCount64() - since));
    }
    if (g_groups.empty()) {
        copy_log("no groups: nothing started");
        return;
    }
    set_random_loop(false, true);
    if (sort) {
        g_copy_check = true;
        copy_log("fix categories started: %zu kinds, %zu corrections kept", g_groups.size(), category_fix_count());
        size_t at = 0;
        while (at < g_groups.size() && (g_groups[at].list != g_last_list || g_groups[at].kind != g_last_kind))
            ++at;
        go_to_group(at < g_groups.size() ? at : 0);
        return;
    }
    g_verdicts.clear();
    g_outliers.clear();
    g_moved.clear();
    read_summary();
    g_copy_check = true;
    // dev.108 (Nico: "schneller durchkommen"): each group plays round by itself from the start; A / X give the
    // verdict at any moment, Y pauses
    g_playing = true;
    g_play_next = 0;
    copy_log("started: %zu groups, %zu checked before", g_groups.size(), g_verdicts.size());
    // The first group not checked yet
    size_t first = 0;
    while (first < g_groups.size() && g_verdicts.count(g_groups[first].number))
        ++first;
    go_to_group(first < g_groups.size() ? first : 0);
}

void copy_check_stop()
{
    if (!g_copy_check.exchange(false))
        return;
    g_from_menu = false;
    g_copy_what = -1;
    g_playing = false;
    overlay_center_hide();
    take_off_unowned_game_style();
    if (g_sorting && g_group < g_groups.size()) {
        g_last_list = g_groups[g_group].list;
        g_last_kind = g_groups[g_group].kind;
    }
    if (!g_sorting)
        write_summary();
    copy_log("ended");
}

int copy_check_generation() { return g_copy_gen.load(); }

// The names of the Sort & check page (dev.150): what the player does, not what the tool is
const char* copy_check_title() { return g_sorting ? "Sort styles" : g_removed ? "Removed copies" : "Find copies"; }

namespace {

// A button's name on the pad or keyboard in use.
std::string key_name(bool keyboard, const char* key, const char* pad, const char* ps_pad)
{
    return keyboard ? key : playstation_pad() ? ps_pad : pad;
}

std::string upper(std::string text)
{
    for (char& c : text)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return text;
}

// What B does: back to the random look, or (started from the mod window) the end, the look before comes back.
std::string done_label() { return g_from_menu ? "Done (your look comes back)" : "Back to the random look"; }

// Fix categories' panel: the kind open now in large letters, the style shown, then the kinds of the list to pick from.
std::string sort_panel(const CopyGroup& g, bool keyboard)
{
    const uint32_t kit = member_key(g, g_member);
    const uint8_t now = shown_category(g.list, kit, true), own = shown_category(g.list, kit, false);
    const uint8_t cursor = kind_cursor(g);
    std::string text = std::string("~-") + fix_list_name(g.list) + "\n";
    text += "~+" + upper(category_name(g.list, g.kind)) + "\n";
    text += "~-Style " + std::to_string(g_member + 1) + " of " + std::to_string(member_count(g)) + ": " +
            member_name(g, g_member) + "\n";
    if (!g_note.empty())
        text += "~-" + g_note + "\n";
    if (g_playing)
        text += "~+\xE2\x96\xB6 Playing\n";
    text += "-\n";
    for (uint8_t v = 0; v < category_value_count(g.list); ++v) {
        if (!category_name(g.list, v))
            continue;
        const std::string tag = v == now   ? (now != own ? "filed here (fixed)" : "filed here")
                                : v == own ? "mod's own"
                                           : "";
        text += "[" + std::string(v == cursor ? "1" : "0") + (v == now ? "c" : "o") + "|" + category_name(g.list, v) +
                "|" + tag + "\n";
    }
    text += "~-" + std::string(category_meaning(g.list, cursor)) + "\n";
    text += "-\n";
    text += ">" + key_name(keyboard, "Enter", "A", "Cross") + "|" +
            (cursor == now ? "Right kind, next style" : std::string("Move to ") + category_name(g.list, cursor)) + "\n";
    text += ">\xE2\x86\x91 \xE2\x86\x93|Pick the kind\n>\xE2\x86\x90 \xE2\x86\x92|Other style\n";
    text += ">" + key_name(keyboard, "PgUp PgDn", "LB RB", "L1 R1") + "|Open another kind\n";
    constexpr const char* kViews[] = {"front", "left", "back", "right"};
    text += ">" + key_name(keyboard, "Del", "X", "Square") +
            "|Turn the camera (now: " + kViews[g_camera_turn.load() & 3] + ")\n";
    text += ">" + key_name(keyboard, "Space", "Y", "Triangle") + (g_playing ? "|Pause\n" : "|Play through\n");
    text += ">" + key_name(keyboard, "Esc", "B", "Circle") + "|" + done_label() + "\n";
    text += "~-" + std::to_string(category_fix_count()) + " corrections \xC2\xB7 shops show them after a restart\n";
    return text;
}

} // namespace

std::string copy_check_panel(bool keyboard)
{
    if (g_groups.empty())
        return {};
    const CopyGroup& g = g_groups[g_group];
    if (g.sort)
        return sort_panel(g, keyboard);
    size_t done = 0;
    for (const auto& [n, v] : g_verdicts)
        done += v == Verdict::Open ? 0 : 1;
    const auto it = g_verdicts.find(g.number);
    const Verdict v = it == g_verdicts.end() ? Verdict::Open : it->second;
    // Short lines and a window of the list (Nico 2026-12-15: with U1's 165 rows the lines under it were off screen)
    std::string text = "~+" + group_label(g) + " \xC2\xB7 " + kind_of(g) + " \xC2\xB7 " + std::to_string(g_group + 1) +
                       "/" + std::to_string(g_groups.size()) + "\n";
    text += "~-Do these styles look the same? Switch through them, then answer.\n";
    text += std::string("~") +
            (v == Verdict::Open   ? "-Not checked yet"
             : v == Verdict::Same ? "+Same"
                                  : "+Different") +
            "\n";
    text += "~-" + std::to_string(done) + " of " + std::to_string(g_groups.size()) + " groups checked\n";
    if (is_bundle(g))
        text += "~-" + std::to_string(g_outliers.size()) + " outliers\n";
    if (!g_note.empty())
        text += "~-" + g_note + "\n";
    if (g_playing)
        text += "~+\xE2\x96\xB6 Playing\n";
    if (!g_worn_line.empty())
        text += "~" + std::string(g_worn_line.rfind("\xE2\x9C\x93", 0) == 0 ? "+" : "-") + g_worn_line + "\n";
    text += "-\n";
    constexpr size_t kRowsShown = 9;
    const size_t count = member_count(g);
    size_t first = g_member > kRowsShown / 2 ? g_member - kRowsShown / 2 : 0;
    if (count > kRowsShown && first + kRowsShown > count)
        first = count - kRowsShown;
    const size_t last = std::min(count, first + kRowsShown);
    if (first > 0)
        text += "=\xE2\x80\xA6 " + std::to_string(first) + " more above\n";
    for (size_t i = first; i < last; ++i)
        text += "[" + std::string(i == g_member ? "1" : "0") + (i == g_member ? "c" : "o") + "|" + member_name(g, i) +
                "|" + std::to_string(i + 1) + "/" + std::to_string(count) + "\n";
    if (last < count)
        text += "=\xE2\x80\xA6 " + std::to_string(count - last) + " more below\n";
    text += "-\n";
    const bool bundle = is_bundle(g);
    const char* same = bundle ? "All others same" : "Yes, the same";
    const char* different = bundle ? "Outlier (again: undo)" : "No, they differ";
    const bool ps = playstation_pad();
    text += ">\xE2\x86\x90 \xE2\x86\x92|Switch style\n>\xE2\x86\x91 \xE2\x86\x93|Other group\n>" +
            std::string(keyboard ? "Enter"
                        : ps     ? "Cross"
                                 : "A") +
            "|" + same + "\n>" +
            (keyboard ? "Del"
             : ps     ? "Square"
                      : "X") +
            "|" + different + "\n>" +
            (keyboard ? "Esc"
             : ps     ? "Circle"
                      : "B") +
            "|" + done_label() + "\n>" +
            (keyboard ? "Space"
             : ps     ? "Triangle"
                      : "Y") +
            (g_playing ? "|Pause\n" : "|Play through the group\n");
    if (can_move_shown_style())
        text += std::string(">") +
                (keyboard ? "PgUp PgDn"
                 : ps     ? "L1 R1"
                          : "LB RB") +
                "|Move up / down" + (g_moved.count(g.number) ? " (order moved)" : "") + "\n";
    return text;
}

namespace {

// The next (or the one before) style of the group shown goes on.
void step_member(bool forward)
{
    if (g_groups.empty())
        return;
    const size_t n = member_count(g_groups[g_group]);
    g_member = (g_member + (forward ? 1 : n - 1)) % n;
    put_on_shown_style();
}

void play_tick()
{
    if (!g_playing || !g_play_next || GetTickCount64() < g_play_next)
        return;
    g_play_next = 0;
    step_member(true);
}

} // namespace

int copy_check_what() { return g_copy_what.load(); }

int copy_check_camera_turn() { return g_copy_check.load() && g_sorting ? g_camera_turn.load() & 3 : 0; }

namespace {

void underwear_for_tattoos()
{
    const bool want = g_copy_check.load() && g_copy_what.load() == static_cast<int>(RandomWhat::Tattoos);
    if (want && !g_underwear_by_check && !kept_styles_underwear_on()) {
        kept_styles_underwear(true);
        g_underwear_by_check = true;
        copy_log("underwear on for the tattoos");
    } else if (!want && g_underwear_by_check) {
        kept_styles_underwear(false);
        g_underwear_by_check = false;
        copy_log("underwear off again");
    }
}

} // namespace

// developer=1: a file "copy_check.request" beside the ini runs the check without the pad: random mode on (if it was
// off), the check started, one step to the next style, then both ended again. What happened goes to random.log.
void copy_check_self_test_tick()
{
    static uint64_t next_look = 0, step_at = 0;
    static int step = 0;
    static bool switched_random_on = false, sorting = false;
    const uint64_t now = GetTickCount64();
    if (step == 0) {
        if (!dev_triggers() || now < next_look)
            return;
        next_look = now + 2000;
        const std::wstring backup = backup_file();
        const std::wstring folder = backup.substr(0, backup.find_last_of(L"\\/") + 1);
        // sort_check.request: the same with Fix categories (one style filed under the next kind and back again)
        std::wstring request = folder + L"copy_check.request";
        sorting = GetFileAttributesW(request.c_str()) == INVALID_FILE_ATTRIBUTES;
        if (sorting)
            request = folder + L"sort_check.request";
        if (GetFileAttributesW(request.c_str()) == INVALID_FILE_ATTRIBUTES)
            return;
        DeleteFileW(request.c_str());
        switched_random_on = !g_random_on.load();
        copy_log("self test: asked by copy_check.request (random mode %s)",
                 switched_random_on ? "off, switched on" : "on");
        if (switched_random_on)
            kept_styles_random_mode(true);
        step = 1;
        step_at = now + 4000;
        return;
    }
    if (now < step_at)
        return;
    if (step == 1) {
        copy_check_start(sorting);
        copy_log("self test: the check %s", g_copy_check.load() ? "runs" : "did NOT start");
        step = g_copy_check.load() ? 2 : 3;
        step_at = now + 6000;
    } else if (step == 2) {
        copy_check_event(2);
        copy_log("self test: next style asked");
        if (sorting) {
            const CopyGroup& g = g_groups[g_group];
            const uint32_t kit = member_key(g, g_member);
            const uint8_t was = shown_category(g.list, kit, true);
            move_kind_cursor(true);
            file_shown_style(kind_cursor(g)); // filed under the next kind ...
            file_shown_style(was);            // ... and back: no correction is left
            copy_log("self test: moved to the next kind and back, %zu corrections", category_fix_count());
        }
        step = 3;
        step_at = now + 6000;
    } else {
        copy_check_stop();
        if (switched_random_on)
            kept_styles_random_mode(false);
        copy_log("self test: ended");
        step = 0;
    }
}

namespace {

// The mod window asked for a check (kept_styles_start_check): it starts when the window is closed, random mode is on
// and its first roll has been put on (a check started during that roll would be dressed over by it).
void start_asked_tick()
{
    const int asked = g_start_asked.load();
    if (!asked || gui_is_open())
        return;
    const uint64_t waited = GetTickCount64() - g_start_asked_at.load();
    if (waited > kStartGiveUpMs) {
        g_start_asked = 0;
        copy_log("start from the menu given up: random mode %s after %llu ms", g_random_on.load() ? "on" : "off",
                 static_cast<unsigned long long>(waited));
        return;
    }
    if (!g_random_on.load() || g_random_asked.load() || waited < kStartSettleMs)
        return;
    g_start_asked = 0;
    copy_check_start(asked == 2, asked == 3);
    g_from_menu = g_copy_check.load();
}

} // namespace

void kept_styles_on_menu_check_closed(void (*fn)()) { g_menu_check_closed = fn; }

void kept_styles_start_check(bool sort)
{
    if (g_copy_check.load()) {
        copy_log("start from the menu asked while a check runs");
        return;
    }
    g_start_asked_at = GetTickCount64();
    g_start_asked = sort ? 2 : 1;
    copy_log("start from the menu asked: %s", sort ? "sort styles" : "find copies");
    kept_styles_open_panel();
}

void kept_styles_start_removed_copies_check()
{
    if (g_copy_check.load()) {
        copy_log("start from the menu asked while a check runs");
        return;
    }
    g_start_asked_at = GetTickCount64();
    g_start_asked = 3;
    copy_log("start from the menu asked: removed copies");
    kept_styles_open_panel();
}

void copy_check_tick()
{
    copy_check_self_test_tick();
    start_asked_tick();
    underwear_for_tattoos();
    if (g_copy_check.load())
        play_tick();
    if (!g_copy_check.load() || !g_expected || g_random_asked.load() || GetTickCount64() < g_check_at)
        return;
    const uint32_t key = g_expected;
    const EntityHandle ped{g_player_lo.load(std::memory_order_relaxed), g_player_hi.load(std::memory_order_relaxed)};
    std::vector<uint32_t> on, parts;
    const bool read = ped.valid() && ped_worn_kits(ped, on, parts);
    const auto is_on = [&](uint32_t kit) { return std::find(on.begin(), on.end(), kit) != on.end(); };
    // A game style not owned goes on as its kits: one of them on counts
    const bool worn = read && (is_on(key) || std::any_of(g_unowned_on.begin(), g_unowned_on.end(), is_on));
    // Read again every 250 ms until it is on, so "Loading" goes as soon as the style is there
    if (!worn && GetTickCount64() < g_check_until) {
        g_check_at = GetTickCount64() + kWornPollMs;
        return;
    }
    g_expected = 0;
    overlay_center_hide();
    if (!read) {
        g_worn_line = "\xE2\x9A\xA0 Could not read";
        g_copy_gen.fetch_add(1);
        return;
    }
    const std::vector<uint32_t> other = other_check_styles_worn(key, on); // the same kind only
    std::string others;
    for (const uint32_t k : other)
        others += " " + hex8(k);
    const size_t other_count = other.size();
    // Only what is wrong stays in the panel; a style that is on needs no line
    g_worn_line =
        std::string(worn ? "" : "\xE2\x9A\xA0 Not worn") +
        (other_count ? std::string(worn ? "" : " \xC2\xB7 ") + std::to_string(other_count) + " other on" : "");
    if (g_playing)
        g_play_next = GetTickCount64() + kPlayStepMs;
    copy_log("worn check %08X: %s, other styles of its kind in the check on:%s", key, worn ? "worn" : "NOT worn",
             others.empty() ? " none" : others.c_str());
    g_copy_gen.fetch_add(1);
}

namespace {

// Fix categories' own buttons; false: the button does what it does in the copy check (style, play).
bool sort_event(uint32_t ev)
{
    if (ev & 1024) { // A: filed under the kind picked, then the next style
        file_shown_style(kind_cursor(g_groups[g_group]));
        step_member(true);
    } else if (ev & 2048) {
        g_camera_turn = (g_camera_turn.load() + 1) & 3;
        play_sound_cue(SoundCue::Tick);
        g_copy_gen.fetch_add(1);
    } else if (ev & (8 | 16)) {
        move_kind_cursor((ev & 16) != 0);
    } else if (ev & (8192 | 16384)) {
        go_to_group(g_group + ((ev & 8192) ? g_groups.size() - 1 : 1));
        play_sound_cue(SoundCue::Tick);
    } else {
        return (ev & (2 | 4 | 4096)) == 0; // the rest: nothing
    }
    return true;
}

} // namespace

bool copy_check_event(uint32_t ev)
{
    if (!g_copy_check.load() || g_groups.empty())
        return false;
    if (ev & 1) { // B / Esc: done
        const bool from_menu = g_from_menu;
        copy_check_stop();
        play_sound_cue(SoundCue::Down);
        g_random_include_gen.fetch_add(1);
        // Started from the mod window: random mode was only the way in, so the look before comes back at once
        // (before dev.150 the random look's panel stayed, a second step nobody expected there).
        if (from_menu) {
            kept_styles_random_mode(false);
            if (void (*back)() = g_menu_check_closed.load())
                back();
        }
        return true;
    }
    if (g_groups[g_group].sort && sort_event(ev))
        return true;
    if (ev & 1024)
        give_verdict(Verdict::Same);
    else if ((ev & 2048) && is_bundle(g_groups[g_group]))
        toggle_outlier();
    else if (ev & 2048)
        give_verdict(Verdict::Different);
    else if (ev & (8 | 16)) {
        go_to_group(g_group + ((ev & 8) ? g_groups.size() - 1 : 1));
        play_sound_cue(SoundCue::Tick);
    } else if (ev & (8192 | 16384)) {
        move_shown_style((ev & 8192) != 0);
    } else if (ev & 4096) {
        g_playing = !g_playing;
        g_play_next = g_playing ? GetTickCount64() + 300 : 0;
        copy_log("%s", g_playing ? "playing" : "paused");
        play_sound_cue(g_playing ? SoundCue::On : SoundCue::Off);
        g_copy_gen.fetch_add(1);
    } else if (ev & (2 | 4)) {
        step_member((ev & 2) != 0);
        play_sound_cue((ev & 2) ? SoundCue::Up : SoundCue::Down);
    }
    return true; // every other button does nothing while the check runs
}

} // namespace extshops
