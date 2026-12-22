/* ExtendedShops mod API - example. May be copied into another mod, like sdk/extendedshops_api.h. */
// How another mod asks ExtendedShops about its styles (docs/mod-api.md). Plain C++ for any .asi or .dll of the game;
// nothing here needs VISE. Build it into your mod and call the functions where they fit (for example when your look
// editor shows or saves a kit it has no name for).
#include "extendedshops_api.h"

#include <cstdio>
#include <string>
#include <vector>

// A name for any kit: ExtendedShops' name when it is one of its styles, else the caller's fallback. Works the same
// whether ExtendedShops is installed or not.
std::string name_of_kit(uint32_t kit, const std::string& fallback)
{
    const ES_Api* api = es_api_get();
    if (!api || !api->is_ready())
        return fallback;
    ES_StyleInfo info = {};
    info.size = sizeof info;
    return api->find_style(kit, &info) ? std::string(info.name) : fallback;
}

// Whether a kit belongs to ExtendedShops (for example, to leave a bought style on instead of putting another one
// over it).
bool is_extendedshops_style(uint32_t kit)
{
    const ES_Api* api = es_api_get();
    return api && api->find_style(kit, nullptr) == 1;
}

// The styles a player model bought in the shops (Jason 0x1545B75D, Lucia 0x3F959856).
std::vector<uint32_t> bought_styles(uint32_t model)
{
    const ES_Api* api = es_api_get();
    if (!api)
        return {};
    std::vector<uint32_t> kits(api->bought_styles(model, nullptr, 0));
    kits.resize(api->bought_styles(model, kits.data(), static_cast<uint32_t>(kits.size())));
    return kits;
}

// Every style with its name and kind, for example to build a lookup table of your own once.
void list_every_style(FILE* out)
{
    const ES_Api* api = es_api_get();
    if (!api || !api->is_ready())
        return;
    char version[32];
    api->mod_version(version, sizeof version);
    std::fprintf(out, "ExtendedShops %s, API %u.%u\n", version, api->version_major, api->version_minor);
    const uint32_t count = api->style_count();
    for (uint32_t i = 0; i < count; ++i) {
        ES_StyleInfo info = {};
        info.size = sizeof info;
        if (api->style_at(i, &info))
            std::fprintf(out, "%08X\t%s\t%s%s\n", info.kit, info.kind_name, info.name,
                         (info.flags & ES_STYLE_IN_SHOPS) ? "" : "\t(not listed)");
    }
}

// API 1.1: whether `piece` of your look would replace a bought style ExtendedShops keeps on (then leave it out, unless
// the player picked it for that slot in your menu: then call player_chose_slot below first).
bool replaces_bought_style(uint32_t model, uint32_t piece)
{
    const ES_Api* api = es_api_get();
    if (!api || api->size < ES_API_SIZE_1_1)
        return false;
    std::vector<uint32_t> active(api->active_styles(model, nullptr, 0));
    active.resize(api->active_styles(model, active.data(), static_cast<uint32_t>(active.size())));
    for (uint32_t kit : active)
        if (kit == piece || api->same_slot(kit, piece))
            return true;
    return false;
}

// API 1.1: the player emptied or replaced the slot of `kit` in your menu on purpose: the slot is your mod's now.
void player_chose_slot(uint32_t model, uint32_t kit)
{
    const ES_Api* api = es_api_get();
    if (api && api->size >= ES_API_SIZE_1_1)
        api->release_slot(model, kit);
}

// API 1.2: a kit read off a ped or a look, as the kit to look up, compare and save (a piece ExtendedShops fitted to the
// lead's body is worn under a hash of its own).
uint32_t kit_to_save(uint32_t worn_kit)
{
    const ES_Api* api = es_api_get();
    return api && api->size >= ES_API_SIZE_1_2 ? api->original_kit(worn_kit) : worn_kit;
}

// API 1.3: a name for a piece of NPC clothing ("Office Loafers"), as name_of_kit above for a style.
std::string name_of_garment(uint32_t kit, const std::string& fallback)
{
    const ES_Api* api = es_api_get();
    ES_GarmentInfo info = {};
    info.size = sizeof info;
    return api && api->size >= ES_API_SIZE_1_3 && api->find_garment(kit, &info) ? std::string(info.name) : fallback;
}

// API 1.3: the NPC clothing a lead owns. False while it is not read yet: ask again when change_count() changed.
bool bought_garments(uint32_t model, std::vector<uint32_t>& kits)
{
    const ES_Api* api = es_api_get();
    kits.clear();
    if (!api || api->size < ES_API_SIZE_1_3)
        return false;
    uint32_t count = api->bought_garments(model, nullptr, 0);
    while (count != ES_NOT_KNOWN && count > kits.size()) { // it can grow between two calls
        kits.resize(count);
        count = api->bought_garments(model, kits.data(), static_cast<uint32_t>(kits.size()));
    }
    if (count == ES_NOT_KNOWN)
        return false;
    kits.resize(count);
    return true;
}

// API 1.3: whether the lead wears their own look now; do not save one the Random Look rolled.
bool is_own_look(uint32_t model)
{
    const ES_Api* api = es_api_get();
    return !api || api->size < ES_API_SIZE_1_3 || !(api->look_state(model) & ES_LOOK_RANDOM);
}
