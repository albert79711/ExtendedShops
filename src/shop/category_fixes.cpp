// ExtendedShops - corrections of the kind a style is filed under (see the header).
#include "shop/category_fixes.hpp"

#include "game/safe_lock.hpp"
#include "game/state_file.hpp"
#include "generated/hair_types.hpp"
#include "generated/style_kinds.hpp"
#include "styles/kept_styles.hpp"

#include <algorithm>

#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <mutex>
#include <utility>

namespace extshops {

namespace {

// The words of category_fixes.txt: one line per correction, "<list> <kit> <kind>", e.g. "piercing 1A2B3C4D earring".
struct ListNames {
    FixList list;
    const char* word;  // the file's word for the list
    const char* title; // shown in the copy check
    const char* const* names;
    uint8_t count;
};
constexpr const char* kHairstyleNames[] = {"Short",     "Medium", "Long", "Braids", "Buns",
                                           "Ponytails", "Dreads", "Afro", "Mohawk"};
constexpr const char* kHairColourNames[] = {nullptr,    "Blonde",        "Brown",         "Black",
                                            "Platinum", "Bleach Blonde", "Red & Fantasy", "Other"};
constexpr const char* kBeardNames[] = {"Beard", "Moustache"};
constexpr const char* kPiercingNames[] = {"Other", "Set", "Earring", "Nose", "Lips", "Brows"};
// What belongs in each kind, shown under the list (Nico 2026-12-15: unclear what some names mean).
constexpr const char* kHairstyleMeanings[] = {"Above the ears",
                                              "Down to the chin or shoulders",
                                              "Past the shoulders",
                                              "Braided: cornrows, box braids, French braids, pigtails",
                                              "Tied up into a knot on the head (also half bun, top knot)",
                                              "Tied back into one tail",
                                              "Dreadlocks",
                                              "Big round natural curls (also afro puffs)",
                                              "A strip of hair in the middle, the sides shaved or short"};
constexpr const char* kHairColourMeanings[] = {"",
                                               "Golden or yellow blonde",
                                               "Light to dark brown",
                                               "Black",
                                               "Very light, silver-white blonde",
                                               "Bleached: light, yellowish white",
                                               "Red, ginger and unnatural colours (blue, pink, green ...)",
                                               "Anything else: grey, mixed, two-tone"};
constexpr const char* kBeardMeanings[] = {"Beard on chin and cheeks (also stubble, goatee)",
                                          "Hair above the upper lip only"};
constexpr const char* kPiercingMeanings[] = {
    "None of the others", "Several piercings in one style", "In the ear: lobe or upper ear",
    "In the nose",        "In or around the lips",          "In the eyebrow"};
constexpr const char* kFacialColourNames[] = {"Not sorted",   "Black", "Brown", "Blonde", "Red",
                                              "Grey & White", "Green", "Blue",  "Other"};
constexpr const char* kFacialColourMeanings[] = {"Not given a colour yet",
                                                 "Black",
                                                 "Light to dark brown",
                                                 "Golden or yellow blonde",
                                                 "Red and ginger",
                                                 "Grey, silver and white",
                                                 "Green",
                                                 "Blue",
                                                 "Anything else: pink, purple, mixed"};
static_assert(std::size(kFacialColourMeanings) == std::size(kFacialColourNames));
static_assert(std::size(kHairstyleMeanings) == std::size(kHairstyleNames));
static_assert(std::size(kHairColourMeanings) == std::size(kHairColourNames));
static_assert(std::size(kBeardMeanings) == std::size(kBeardNames));
static_assert(std::size(kPiercingMeanings) == std::size(kPiercingNames));
constexpr const char* const* kMeanings[kFixListCount] = {kHairstyleMeanings,    kHairColourMeanings,
                                                         kBeardMeanings,        kPiercingMeanings,
                                                         kFacialColourMeanings, kFacialColourMeanings};

constexpr ListNames kLists[kFixListCount] = {
    {FixList::Hairstyle, "hairstyle", "Hairstyles", kHairstyleNames, std::size(kHairstyleNames)},
    {FixList::HairColour, "haircolour", "Hair colours", kHairColourNames, std::size(kHairColourNames)},
    {FixList::Beard, "beard", "Beards", kBeardNames, std::size(kBeardNames)},
    {FixList::Piercing, "piercing", "Piercings", kPiercingNames, std::size(kPiercingNames)},
    {FixList::MoustacheColour, "moustachecolour", "Moustache colours", kFacialColourNames,
     std::size(kFacialColourNames)},
    {FixList::BeardColour, "beardcolour", "Beard colours", kFacialColourNames, std::size(kFacialColourNames)},
};

const ListNames& names_of(FixList list) { return kLists[static_cast<size_t>(list)]; }

SafeMutex g_mutex;
std::map<std::pair<uint8_t, uint32_t>, uint8_t> g_fixes; // (list, kit) -> kind
std::wstring g_path;

// A word of the file as a list or a kind of it (case as written by write_fixes); false when unknown.
bool list_of_word(const char* word, FixList& list)
{
    for (const ListNames& l : kLists)
        if (!std::strcmp(l.word, word)) {
            list = l.list;
            return true;
        }
    return false;
}

bool value_of_word(FixList list, const char* word, uint8_t& value)
{
    const ListNames& l = names_of(list);
    for (uint8_t v = 0; v < l.count; ++v) {
        if (!l.names[v])
            continue;
        std::string name = l.names[v];
        for (char& c : name)
            c = c == ' ' ? '_' : c;
        if (name == word) {
            value = v;
            return true;
        }
    }
    return false;
}

void write_fixes()
{
    if (g_path.empty())
        return;
    std::FILE* f = open_new_version(g_path);
    if (!f)
        return;
    std::fprintf(f, "# ExtendedShops category fixes: <list> <kit> <kind> (made with Fix categories, developer=1)\n");
    for (const auto& [key, value] : g_fixes) {
        const ListNames& l = names_of(static_cast<FixList>(key.first));
        std::string name = l.names[value];
        for (char& c : name)
            c = c == ' ' ? '_' : c;
        std::fprintf(f, "%s %08X %s\n", l.word, key.second, name.c_str());
    }
    put_new_version(f, g_path);
}

// The kind of an NPC style in one of the tables of generated/style_kinds.hpp, 0 when it is not listed.
template <size_t N>
uint8_t style_kind(const StyleKind (&table)[N], uint32_t kit)
{
    const StyleKind* const it =
        std::lower_bound(table, table + N, kit, [](const StyleKind& k, uint32_t key) { return k.kit < key; });
    return it != table + N && it->kit == kit ? it->kind : 0;
}

// The mod's own hair kind (index in kNpcHairKindTabs): dreads, else the style (braids ... mohawk), else the length.
uint8_t own_hair_kind(uint32_t kit)
{
    const HairKitType* const end = std::end(kHairKitTypes);
    const HairKitType* const it = std::lower_bound(std::begin(kHairKitTypes), end, kit,
                                                   [](const HairKitType& h, uint32_t k) { return h.kit < k; });
    const uint8_t type = it != end && it->kit == kit ? it->type : 0;
    if (type & 4)
        return 6;                                         // Dreads
    constexpr uint8_t kStyleKinds[] = {0, 3, 4, 5, 7, 8}; // none, braids, buns, ponytails, afro, mohawk
    if (const uint8_t style = style_kind(kHairStyleKinds, kit); style && style < std::size(kStyleKinds))
        return kStyleKinds[style];
    return (type & 3) == 3 ? 2 : (type & 3) == 2 ? 1 : 0;
}

uint8_t own_category(FixList list, uint32_t kit)
{
    switch (list) {
    case FixList::Hairstyle:
        return own_hair_kind(kit);
    case FixList::HairColour:
        return hair_colour_family_unfixed(kit);
    case FixList::Beard:
        return std::binary_search(std::begin(kMoustacheKits), std::end(kMoustacheKits), kit) ? 1 : 0;
    case FixList::Piercing:
        return style_kind(kPiercingKinds, kit);
    case FixList::MoustacheColour:
    case FixList::BeardColour:
        return 0; // not sorted yet: no table knows their colour
    }
    return 0;
}

} // namespace

uint8_t category_of(FixList list, uint32_t kit, bool with_fix)
{
    uint8_t value = 0;
    if (with_fix && category_fix(list, kit, value))
        return value;
    return own_category(list, kit);
}

const char* fix_list_name(FixList list) { return names_of(list).title; }

uint8_t category_value_count(FixList list) { return names_of(list).count; }

const char* category_name(FixList list, uint8_t value)
{
    const ListNames& l = names_of(list);
    return value < l.count ? l.names[value] : nullptr;
}

const char* category_meaning(FixList list, uint8_t value)
{
    return value < names_of(list).count ? kMeanings[static_cast<size_t>(list)][value] : "";
}

uint8_t next_category(FixList list, uint8_t value, bool forward)
{
    const uint8_t count = names_of(list).count;
    for (uint8_t step = 1; step <= count; ++step) {
        const uint8_t v = static_cast<uint8_t>((value + (forward ? step : count * step - step)) % count);
        if (category_name(list, v))
            return v;
    }
    return value;
}

bool category_fix(FixList list, uint32_t kit, uint8_t& value)
{
    std::lock_guard<SafeMutex> g(g_mutex);
    if (g_fixes.empty())
        return false;
    const auto it = g_fixes.find({static_cast<uint8_t>(list), kit});
    if (it == g_fixes.end())
        return false;
    value = it->second;
    return true;
}

void set_category_fix(FixList list, uint32_t kit, uint8_t value, uint8_t own)
{
    std::lock_guard<SafeMutex> g(g_mutex);
    if (value == own)
        g_fixes.erase({static_cast<uint8_t>(list), kit});
    else
        g_fixes[{static_cast<uint8_t>(list), kit}] = value;
    write_fixes();
}

size_t category_fix_count()
{
    std::lock_guard<SafeMutex> g(g_mutex);
    return g_fixes.size();
}

void category_fixes_load(const std::wstring& path, void (*log)(const std::string&))
{
    std::lock_guard<SafeMutex> g(g_mutex);
    g_path = path;
    g_fixes.clear();
    std::FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return;
    char line[256];
    size_t unread = 0;
    while (std::fgets(line, sizeof line, f)) {
        char list_word[32] = {}, kind_word[32] = {};
        unsigned kit = 0;
        if (line[0] == '#' || std::sscanf(line, "%31s %8X %31s", list_word, &kit, kind_word) != 3) {
            unread += line[0] != '#' && line[0] != '\n' ? 1 : 0;
            continue;
        }
        FixList list{};
        uint8_t value = 0;
        if (list_of_word(list_word, list) && value_of_word(list, kind_word, value))
            g_fixes[{static_cast<uint8_t>(list), kit}] = value;
        else
            ++unread;
    }
    std::fclose(f);
    if (log)
        log("category fixes: " + std::to_string(g_fixes.size()) + " read from category_fixes.txt" +
            (unread ? ", " + std::to_string(unread) + " lines not understood" : ""));
}

} // namespace extshops
