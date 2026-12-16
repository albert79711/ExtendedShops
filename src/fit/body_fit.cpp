#include "fit/body_fit.hpp"
#include "game/log.hpp"
#include "game/mod_files.hpp"

#include "fit/body_fit_guard.hpp"
#include "game/game_image.hpp"
#include "game/safe_lock.hpp"
#include "game/state_file.hpp"
#include "game/text.hpp"
#include "shop/item_tables.hpp"
#include "dev/dev_triggers.hpp"

#include "generated/rig_pairs.hpp"
#include "generated/face_part_models.hpp"
#include "generated/appearance_items.hpp"
#include "styles/kept_styles.hpp"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <atomic>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace extshops {
namespace {

constexpr uintptr_t kKitStoresRva = 0xAB566C0; // item_tables.cpp: 0x30 bytes per store
constexpr uint32_t kJason = 0x1545B75Du, kLucia = 0x3F959856u;
uintptr_t g_base = 0;
std::atomic<bool> g_on{true}, g_material{true};
// Grill parts come in two kinds (character_kits_streamed.zmt, part words +0x10..+0x27 and +0x40):
// - a real texture set of its model, drawn as it is;
// - the game's palette set kGrillPaletteSet with a palette name at part +0x40 (kit_settings.zmt): such a part is
//   coloured by the tint bytes of the kit record (+0x20). NPC Grillz 3B367C8F (fr1_001) and 9CB0EAB2 (mr1_001) are
//   the game's templates of that kind with the tints unset (FF FF FF): worn as they are they draw nothing; the
//   game's own grills are kits made from them that set f and the tints (2D949F89, 052BB0D0).
constexpr uint64_t kGrillPaletteSet[3] = {0xD2288F458AC8C7E2ull, 0x13B3A5B916AC7F30ull, 0x8DC90D4805245ED9ull};
struct GrillLook {
    uint64_t model;
    uint64_t real_set[3]; // a set of this model the game's kits use (another body's set draws black)
    uint32_t palette;     // the palette its palette parts name
    uint32_t tint_field;  // record +0x1C and +0x20 of a game kit made from its template
    uint32_t tints;
};
constexpr GrillLook kGrillLooks[] = {
    {0x9B29D574E588E437ull, // teethaccsgrills_fr1_001, template 3B367C8F, game kit 2D949F89
     {0xDB74B93326BEAF3Full, 0xA78AABBDB5A0E71Cull, 0x0DD801279524C8B5ull},
     0xC31870EDu,
     0x2071BB12u,
     0x003B1D3Bu},
    {0x2767914AD41EAA07ull, // teethaccsgrills_mr1_001, template 9CB0EAB2, game kit 052BB0D0
     {0x010BEF701CBAF3B7ull, 0xA52955A3D3F2EC50ull, 0x9C4A156D17A1BE32ull},
     0xD23C8F39u,
     0x2071BB12u,
     0x003F1D3Bu},
};
const GrillLook* grill_look(uint64_t model)
{
    for (const GrillLook& g : kGrillLooks)
        if (g.model == model)
            return &g;
    return nullptr;
}
bool is_palette_set(const uint64_t* set) { return !std::memcmp(set, kGrillPaletteSet, sizeof kGrillPaletteSet); }
// Material sets (2nd hash of a part) each grill model is drawn with by the game's own kits. Another body's set
// draws black: such a part gets the model's real set.
constexpr uint64_t kFemaleGrillSets[] = {0xDB74B93326BEAF3Full, 0x6EB9DCFFA44D73E3ull, 0xD2288F458AC8C7E2ull};
constexpr uint64_t kMaleGrillSets[] = {0x010BEF701CBAF3B7ull, 0xD2288F458AC8C7E2ull};
bool set_works(uint64_t model, uint64_t material)
{
    if (model == 0x9B29D574E588E437ull)
        return std::find(std::begin(kFemaleGrillSets), std::end(kFemaleGrillSets), material) !=
               std::end(kFemaleGrillSets);
    if (model == 0x2767914AD41EAA07ull)
        return std::find(std::begin(kMaleGrillSets), std::end(kMaleGrillSets), material) != std::end(kMaleGrillSets);
    return true;
}
void (*g_log)(const std::string&) = nullptr;

bool copy(void* dst, uintptr_t src, size_t n)
{
    if (src < 0x10000 || src > 0x00007FFFFFFFFFFFull)
        return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(src), dst, n, &got) && got == n;
}
template <typename T>
bool rd(uintptr_t p, T& v)
{
    return copy(&v, p, sizeof v);
}
bool write_mem(uintptr_t at, const void* src, size_t n)
{
    return write_game_memory(reinterpret_cast<void*>(at), src, n);
}

struct Patch {
    // 32 bytes from `at`: a part's model field (+8: model, material set), a grill part's palette field (+0x40) or a
    // kit record's tint field (+0x18)
    uintptr_t at;
    uint64_t old[4];
    uint64_t mine[4];
    uint32_t kit;
};
std::mutex g_mx;
std::vector<Patch> g_patches;
bool g_list_skipped = false;            // converted.txt not used (cut-off conversion)
int g_rig = 0;                          // body the patches are for (1 female, 2 male)
std::vector<uint32_t> g_preview_queue;  // kits a shop previewed, patched on the next tick
std::vector<uint32_t> g_preview_fitted; // kits a shop previewed that were patched at once (parts changed)
std::unordered_set<uint32_t> g_done;    // kits already looked at for this body

// Records of the kits in store 0 (the one the game dresses from), read once per pass.
std::unordered_map<uint32_t, uintptr_t> g_index;
void build_index_into(std::unordered_map<uint32_t, uintptr_t>& g_index);
bool kit_probe_ok();
uintptr_t probe_kit_record(uint32_t kit);
size_t keep_game_file_in_slots_of(const char* name);
// The whole index (~29,000 kits, 3-9 ms) is only built while the game's own probe is not known to work.
void build_index()
{
    if (!kit_probe_ok())
        build_index_into(g_index);
}
// Also without g_mx (the kit model dump runs on the main tick; g_mx there deadlocked with the dressing
// thread that holds it while it waits for the game - the mod stopped at 22:08:56)
void build_index_into(std::unordered_map<uint32_t, uintptr_t>& g_index)
{
    g_index.clear();
    if (!g_base)
        return; // off: the game code is not the one this was made for
    uintptr_t stores = 0, records = 0, ctrl = 0;
    uint32_t groups = 0;
    if (!rd(g_base + kKitStoresRva, stores) || !stores || !rd(stores + 0x10, records) || !rd(stores + 0x18, groups) ||
        !rd(stores + 0x20, ctrl) || !groups || groups > (1u << 20))
        return;
    std::vector<uint8_t> g(size_t(groups) * 0xD0);
    if (!copy(g.data(), ctrl, g.size()))
        return;
    for (uint32_t gi = 0; gi < groups; ++gi) {
        const uint8_t* grp = g.data() + size_t(gi) * 0xD0;
        for (int i = 0; i < 16; ++i) {
            if (grp[i] & 0x80)
                continue;
            uint32_t h, idx;
            std::memcpy(&h, grp + 0x10 + i * 12, 4);
            std::memcpy(&idx, grp + 0x10 + i * 12 + 4, 4);
            g_index.emplace(h, records + size_t(idx) * 0x58);
        }
    }
}
uintptr_t kit_record(uint32_t kit)
{
    if (kit_probe_ok())
        return probe_kit_record(kit);
    const auto it = g_index.find(kit);
    return it == g_index.end() ? 0 : it->second;
}

// One kit's record found the way the game finds it. Store 0 is a table of groups (16 control bytes, then 16 slots
// {hash, record index, third}); the search starts at group (hash >> 7) & (groups - 1), goes on group by group and
// ends at a group with a free control byte (0x80): a few reads instead of the whole index. 1.1.3-dev.251 (Nico
// 2026-12-16: stutter in and out of shops): the index was built anew every 5 s for the other character's styles
// and once per kit of a list, 8-30 ms frames and 60-75 ms after a load.
uintptr_t probe_kit_record(uint32_t kit)
{
    uintptr_t stores = 0, records = 0, ctrl = 0;
    uint32_t groups = 0;
    if (!g_base || !rd(g_base + kKitStoresRva, stores) || !stores || !rd(stores + 0x10, records) ||
        !rd(stores + 0x18, groups) || !rd(stores + 0x20, ctrl) || !groups || groups > (1u << 20) ||
        (groups & (groups - 1)))
        return 0;
    for (uint32_t g = (kit >> 7) & (groups - 1), n = 0; n < groups && n < 256; g = (g + 1) & (groups - 1), ++n) {
        uint8_t grp[0xD0];
        if (!copy(grp, ctrl + size_t(g) * 0xD0, sizeof grp))
            return 0;
        bool free = false;
        for (int i = 0; i < 16; ++i) {
            free |= grp[i] == 0x80;
            if (grp[i] & 0x80)
                continue;
            uint32_t h, idx;
            std::memcpy(&h, grp + 0x10 + i * 12, 4);
            if (h != kit)
                continue;
            std::memcpy(&idx, grp + 0x10 + i * 12 + 4, 4);
            return records + size_t(idx) * 0x58;
        }
        if (free)
            return 0;
    }
    return 0;
}

// Whether probe_kit_record agrees with the whole index: checked once against it (every 32nd kit, and as many
// hashes that are not there) before the probe is used; a mismatch (the store can change while it is read) is
// checked again at the next ask, three times at most, then the whole index stays in use for the session.
bool kit_probe_ok()
{
    static std::atomic<int> state{0}; // 0 not checked yet, 1 agrees, 2 does not
    static std::atomic<int> tries{0};
    static std::mutex mx;
    if (const int s = state.load(std::memory_order_acquire); s != 0)
        return s == 1;
    std::lock_guard<std::mutex> l(mx);
    if (const int s = state.load(std::memory_order_acquire); s != 0)
        return s == 1;
    std::unordered_map<uint32_t, uintptr_t> index;
    build_index_into(index);
    if (index.size() < 1000)
        return false; // the store is not filled yet: asked again next time
    size_t checked = 0, wrong = 0, n = 0;
    for (const auto& [kit, rec] : index) {
        if (n++ % 32)
            continue;
        ++checked;
        if (probe_kit_record(kit) != rec)
            ++wrong;
        const uint32_t absent = kit * 2654435761u + 0x9E3779B9u;
        if (!index.count(absent) && probe_kit_record(absent) != 0)
            ++wrong;
    }
    const bool ok = wrong == 0;
    if (ok || tries.fetch_add(1) >= 2)
        state.store(ok ? 1 : 2, std::memory_order_release);
    if (g_log) {
        char line[200];
        std::snprintf(line, sizeof line,
                      "body fit: kit lookup through the store's own search %s (%zu of %zu kits checked, %zu wrong)%s",
                      ok ? "agrees with the whole index" : "does NOT agree with the whole index", checked * 2,
                      index.size(), wrong,
                      ok                 ? ""
                      : tries.load() < 3 ? ": checked again"
                                         : ": index kept");
        g_log(line);
    }
    return ok;
}
// A few kits' records: the probe once it agrees, else one whole index for all asks of this object.
class KitLookup {
public:
    uintptr_t operator()(uint32_t kit)
    {
        if (kit_probe_ok())
            return probe_kit_record(kit);
        if (!built_) {
            build_index_into(index_);
            built_ = true;
        }
        const auto it = index_.find(kit);
        return it == index_.end() ? 0 : it->second;
    }

private:
    std::unordered_map<uint32_t, uintptr_t> index_;
    bool built_ = false;
};

// Models converted for the other body (files in mods\stream\ExtendedShops, list "converted.txt" beside the ini:
// "<original hash> <converted hash> <rig 1|2>" per line). A converted model keeps its own material sets.
std::vector<RigPair> g_converted;
std::unordered_set<uint64_t> g_bad_converted; // converted models a worn kit did not come on with (not loaded)
bool is_converted(uint64_t model)
{
    for (const RigPair& p : g_converted)
        if (p.to == model)
            return true;
    return false;
}
// The game model a converted model was made from (0 when it is none).
uint64_t converted_from(uint64_t model)
{
    for (const RigPair& p : g_converted)
        if (p.to == model)
            return p.from;
    return 0;
}
// Whether the zdd streaming module has a slot for a model hash (a converted file vise-vfs registered).
// GetStreamingModuleByTypeId 0x55AEC90; module vtable +0x10 FindSlotFromHashKey(module, &idx, {kind 4, hash64}).
bool model_known(uint64_t hash)
{
    using GetModule = void* (*)(uint32_t);
    struct Key {
        uint32_t kind, pad;
        uint64_t hash;
    };
    using Find = void (*)(void*, uint32_t*, const Key*);
    if (!g_base)
        return false;
    void* module = reinterpret_cast<GetModule>(g_base + 0x55AEC90)(4);
    if (!module)
        return false;
    uintptr_t vt = 0, fn = 0;
    if (!rd(reinterpret_cast<uintptr_t>(module), vt) || !rd(vt + 0x10, fn) || !fn)
        return false;
    uint32_t idx = 0x3FFFFF;
    const Key key{4, 0, hash};
    reinterpret_cast<Find>(fn)(module, &idx, &key);
    return idx != 0x3FFFFF;
}

// Streaming state of a model (0.32.107 probe): slot in the zdd module, global index, loaded bit.
// MakeStrIndex 0x4D9EDB0 (base, &out, local), IsLoaded 0x4E51F40 (strIndex); module +0x08 = base index.
std::string load_state(uint64_t hash)
{
    using GetModule = void* (*)(uint32_t);
    struct Key {
        uint32_t kind, pad;
        uint64_t hash;
    };
    using Find = void (*)(void*, uint32_t*, const Key*);
    using MakeIdx = uint32_t* (*)(uint32_t, uint32_t*, uint32_t);
    using IsLoaded = uint8_t (*)(uint32_t);
    char out[160];
    if (!g_base)
        return "body fit off";
    void* module = reinterpret_cast<GetModule>(g_base + 0x55AEC90)(4);
    uintptr_t vt = 0, fn = 0;
    uint32_t base = 0;
    if (!module || !rd(reinterpret_cast<uintptr_t>(module), vt) || !rd(vt + 0x10, fn) || !fn ||
        !rd(reinterpret_cast<uintptr_t>(module) + 8, base))
        return "no module";
    uint32_t idx = 0x3FFFFF;
    const Key key{4, 0, hash};
    reinterpret_cast<Find>(fn)(module, &idx, &key);
    if (idx == 0x3FFFFF) {
        snprintf(out, sizeof out, "%016llX no slot", (unsigned long long)hash);
        return out;
    }
    uint32_t str = 0xFFFFFFFF;
    reinterpret_cast<MakeIdx>(g_base + 0x4D9EDB0)(base, &str, idx);
    const bool loaded = reinterpret_cast<IsLoaded>(g_base + 0x4E51F40)(str) != 0;
    // per-index file handle (SetObjectHandle 0x5561790 writes it) and resource bit (SetResourceFlag 0x55AEC40)
    uintptr_t harr = 0, rarr = 0;
    uint32_t handle = 0xFFFFFFFF, bits = 0;
    if (rd(g_base + 0xABCC598, harr) && harr)
        rd(harr + uintptr_t(str & 0xFFFFFFF) * 4, handle);
    if (rd(g_base + 0xABCC5B0, rarr) && rarr)
        rd(rarr + uintptr_t((str & 0xFFFFFFF) >> 5) * 4, bits);
    snprintf(out, sizeof out, "%016llX slot %u str %u %s handle %08X rsc %u", (unsigned long long)hash, idx, str,
             loaded ? "LOADED" : "not loaded", handle, (bits >> (str & 31)) & 1);
    return out;
}
// Stream test (0.32.115): plugins\ExtendedShops\stream_test.request, lines
//   register <path>            RawStreamer GetEntryIndex (vtbl +0x2A8) + RegisterStreamingFile 0x258E220
//   replace <hash64> <path>    the model's slot gets the file's handle (SetObjectHandle, SetResourceFlag) if not loaded
//   kitmodel <kit> <from>=<to>  the kit's parts with model <from> point at <to> (1.1.3 copy research)
//   ownkit <new> <kit> <from>=<to> [<own base>]  a new kit in store 0: the kit's record with own parts
//                              (<from> -> <to>), or a variant of an own base kit made before
//   restore                    replaced slots get their own handles back, kitmodel parts their model, own kits go
std::vector<std::pair<uint32_t, uint32_t>> g_replaced;   // str index, old handle
std::vector<std::pair<uintptr_t, uint64_t>> g_kit_words; // kit part model word, its model before (kitmodel)
std::vector<uintptr_t> g_own_kit_ctrl;                   // control bytes of own kits' slots (ownkit; 0x80 at restore)
std::mutex g_own_kits_mx;                                // own kit -> the kit it copies (any thread asks)
std::unordered_map<uint32_t, uint32_t> g_own_kits;
uint32_t raw_entry(const char* path)
{
    uintptr_t inst = 0, vt = 0, fn = 0;
    if (!g_base || !rd(g_base + 0x7BC7FC0, inst) || !inst || !rd(inst, vt) || !rd(vt + 0x2A8, fn) || !fn)
        return 0xFFFF;
    using GetIdx = uint32_t (*)(void*, const char*);
    return reinterpret_cast<GetIdx>(fn)(reinterpret_cast<void*>(inst), path) & 0xFFFF;
}
uint32_t str_of(uint64_t hash, uint32_t type = 4)
{
    using GetModule = void* (*)(uint32_t);
    struct Key {
        uint32_t kind, pad;
        uint64_t hash;
    };
    using Find = void (*)(void*, uint32_t*, const Key*);
    using MakeIdx = uint32_t* (*)(uint32_t, uint32_t*, uint32_t);
    if (!g_base)
        return 0xFFFFFFFF;
    void* module = reinterpret_cast<GetModule>(g_base + 0x55AEC90)(type); // 4 = zdd, 88 = SecMotionStore (hair strands)
    uintptr_t vt = 0, fn = 0;
    uint32_t base = 0;
    if (!module || !rd(reinterpret_cast<uintptr_t>(module), vt) || !rd(vt + 0x10, fn) ||
        !rd(reinterpret_cast<uintptr_t>(module) + 8, base))
        return 0xFFFFFFFF;
    uint32_t idx = 0x3FFFFF;
    const Key key{4, 0, hash};
    reinterpret_cast<Find>(fn)(module, &idx, &key);
    if (idx == 0x3FFFFF)
        return 0xFFFFFFFF;
    uint32_t str = 0xFFFFFFFF;
    reinterpret_cast<MakeIdx>(g_base + 0x4D9EDB0)(base, &str, idx);
    return str;
}
} // namespace
uint32_t body_fit_str_index(uint64_t hash) { return g_base ? str_of(hash) : 0xFFFFFFFF; }
namespace {
// 1.1.3 copy research: room for own kit records. The kit store finds a record as records + index * 0x58 (u32
// index), so an own record must lie above the store's array, at a multiple of 0x58 from it.
uintptr_t own_record_room(uintptr_t records, size_t bytes)
{
    static uintptr_t room = 0, used = 0, end = 0;
    if (!room) {
        for (uintptr_t hint = (records + 0x10000000) & ~uintptr_t(0xFFFF); hint < records + 0x4000000000ull;
             hint += 0x10000000) {
            void* p = VirtualAlloc(reinterpret_cast<void*>(hint), 0x100000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
            if (!p)
                continue;
            room = reinterpret_cast<uintptr_t>(p);
            end = room + 0x100000;
            used = room;
            break;
        }
        if (!room)
            return 0;
    }
    uintptr_t at = used + (0x58 - (used - records) % 0x58) % 0x58;
    if (at + bytes > end)
        return 0;
    used = at + bytes;
    return at;
}
// Inserts kit `fresh` into store 0 as a copy of `kit` whose parts draw `to` in place of `from`. Text for the log.
// own_base: a variant keeps its own record and gets that own base kit (made before by this call) in place of its
// game base kit; 0: the record gets own parts.
std::string add_own_kit(uint32_t fresh, uint32_t kit, uint64_t from, uint64_t to, uint32_t own_base)
{
    uintptr_t stores = 0, records = 0, ctrl = 0;
    uint32_t groups = 0;
    uint8_t ready = 0;
    char out[400];
    if (!rd(g_base + kKitStoresRva, stores) || !stores || !rd(stores + 0x10, records) || !rd(stores + 0x18, groups) ||
        !rd(stores + 0x20, ctrl) || !rd(stores + 0x28, ready) || ready != 1 || !groups || (groups & (groups - 1)))
        return "store not ready";
    build_index();
    if (kit_record(fresh)) {
        // a hot reload keeps the game's memory: the kit is there from the old copy
        std::lock_guard<std::mutex> l(g_own_kits_mx);
        g_own_kits[fresh] = kit;
        set_worn_kit_original(&body_fit_kit_copied_by);
        return "the new kit is in the store already (from before a reload), known again as a copy";
    }
    const uintptr_t rec = kit_record(kit);
    uint32_t cnt = 0;
    uintptr_t parts = 0;
    // a variant has no parts of its own: those of its base kit (up to 3 deep)
    for (uintptr_t r = rec, depth = 0; r && depth < 4 && rd(r + 8, cnt) && rd(r + 0x10, parts) && !(cnt && parts);) {
        uint32_t base = 0;
        r = rd(r + 4, base) && base && r != kit_record(base) ? kit_record(base) : 0;
        ++depth;
    }
    if (!rec || !cnt || !parts || cnt > 16)
        return "kit or its parts not found";
    // the kit's own slot: its third word goes along
    uint32_t third = 0;
    for (uint32_t g = (kit >> 7) & (groups - 1), n = 0; n < groups && !third; g = (g + 1) & (groups - 1), ++n) {
        uint8_t grp[0xD0];
        if (!copy(grp, ctrl + size_t(g) * 0xD0, sizeof grp))
            break;
        for (int i = 0; i < 16; ++i) {
            uint32_t h = 0;
            std::memcpy(&h, grp + 0x10 + i * 12, 4);
            if (!(grp[i] & 0x80) && h == kit)
                std::memcpy(&third, grp + 0x10 + i * 12 + 8, 4);
        }
        bool empty = false;
        for (int i = 0; i < 16; ++i)
            empty |= grp[i] == 0x80;
        if (empty)
            break;
    }
    const uintptr_t mine = own_record_room(records, 0x58 + size_t(cnt) * 184);
    if (!mine)
        return "no room for the record";
    uint8_t r[0x58];
    std::vector<uint8_t> pp(size_t(cnt) * 184);
    if (!copy(r, rec, sizeof r) || !copy(pp.data(), parts, pp.size()))
        return "record not readable";
    int swapped = 0;
    for (uint32_t i = 0; i < cnt; ++i) {
        uint64_t m = 0;
        std::memcpy(&m, pp.data() + size_t(i) * 184 + 8, 8);
        if (m == from) {
            std::memcpy(pp.data() + size_t(i) * 184 + 8, &to, 8);
            ++swapped;
        }
    }
    uint32_t first = 0;
    std::memcpy(&first, r, 4);
    if (first == kit)
        std::memcpy(r, &fresh, 4);
    const uintptr_t own_parts = mine + 0x58;
    if (own_base) {
        // dev.235: a variant without a base kit does not go into a look (dev.234 "not loaded?"), and with the game's
        // base kit it draws that kit's parts (dev.233): the copy keeps the variant's form with an own base kit
        std::memcpy(r + 4, &own_base, 4);
    } else {
        uint32_t own_count = 0;
        std::memcpy(&own_count, r + 8, 4);
        if (!own_count) {
            const uint32_t no_base = 0;
            std::memcpy(r + 4, &no_base, 4);
        }
        std::memcpy(r + 8, &cnt, 4);
        std::memcpy(r + 0x10, &own_parts, 8);
    }
    std::memcpy(reinterpret_cast<void*>(own_parts), pp.data(), pp.size());
    std::memcpy(reinterpret_cast<void*>(mine), r, sizeof r);
    const uint32_t idx = uint32_t((mine - records) / 0x58);
    // first free control byte on the new kit's probe path (the lookup stops at a group with one)
    for (uint32_t g = (fresh >> 7) & (groups - 1), n = 0; n < groups; g = (g + 1) & (groups - 1), ++n) {
        const uintptr_t grp = ctrl + size_t(g) * 0xD0;
        uint8_t c[16];
        if (!copy(c, grp, sizeof c))
            break;
        for (int i = 0; i < 16; ++i)
            if (c[i] == 0x80) {
                const uint32_t slot[3] = {fresh, idx, third};
                const uint8_t h2 = uint8_t(fresh & 0x7F);
                if (!write_mem(grp + 0x10 + i * 12, slot, sizeof slot) || !write_mem(grp + i, &h2, 1))
                    return "slot not writable";
                g_own_kit_ctrl.push_back(grp + i);
                {
                    std::lock_guard<std::mutex> l(g_own_kits_mx);
                    g_own_kits[fresh] = kit;
                    set_worn_kit_original(&body_fit_kit_copied_by);
                }
                build_index();
                snprintf(out, sizeof out,
                         "kit %08X in store 0 as a copy of %08X (record %p index %u, group %u byte %d, third %08X, "
                         "first word %08X, %u parts, %d pointed at %016llX), found again: %s",
                         fresh, kit, reinterpret_cast<void*>(mine), idx, g, i, third, first, cnt, swapped,
                         (unsigned long long)to, kit_record(fresh) == mine ? "yes" : "NO");
                return out;
            }
    }
    return "no free slot";
}
void stream_test_line(const char* line)
{
    char cmd[16] = {}, a[300] = {}, b[300] = {};
    const int n = sscanf(line, "%15s %299s %299s", cmd, a, b);
    char out[700];
    unsigned fresh = 0, kit = 0, own_base = 0;
    unsigned long long from = 0, to = 0;
    if (!strcmp(cmd, "ownkit") && sscanf(line, "%*s %x %x %llx=%llx %x", &fresh, &kit, &from, &to, &own_base) >= 4) {
        snprintf(out, sizeof out, "stream test: ownkit: %s", add_own_kit(fresh, kit, from, to, own_base).c_str());
    } else if (n >= 2 && !strcmp(cmd, "register")) {
        const uint32_t raw = raw_entry(a);
        uint32_t str = 0xFFFFFFFF;
        if (raw != 0xFFFF)
            reinterpret_cast<uint32_t* (*)(uint32_t*, uint32_t)>(g_base + 0x258E220)(&str, raw);
        snprintf(out, sizeof out, "stream test: register %s -> raw entry %u, str %u", a, raw, str);
    } else if (n == 3 && !strcmp(cmd, "replace")) {
        const uint64_t h = strtoull(a, nullptr, 16);
        const uint32_t str = str_of(h);
        const bool loaded = str != 0xFFFFFFFF && reinterpret_cast<uint8_t (*)(uint32_t)>(g_base + 0x4E51F40)(str);
        uint32_t raw = 0xFFFF;
        uintptr_t harr = 0;
        uint32_t old = 0;
        if (str != 0xFFFFFFFF && !loaded && (raw = raw_entry(b)) != 0xFFFF && rd(g_base + 0xABCC598, harr) && harr &&
            rd(harr + uintptr_t(str & 0xFFFFFFF) * 4, old)) {
            g_replaced.push_back({str, old});
            uint32_t s2 = str;
            reinterpret_cast<void (*)(uint32_t*, uint32_t)>(g_base + 0x5561790)(&s2, raw);
            reinterpret_cast<void (*)(uint32_t, uint8_t)>(g_base + 0x55AEC40)(str, 1);
        }
        snprintf(out, sizeof out,
                 "stream test: replace %016llX (str %u, loaded %d, old handle %08X) with %s -> raw entry %u",
                 (unsigned long long)h, str, int(loaded), old, b, raw);
    } else if (n == 3 && !strcmp(cmd, "addslot")) {
        // 1.1.3 copy research: "addslot <hash> <path>" gives a hair strand file (store 88) a slot of its own under a
        // new hash, as RegisterStreamingFile 0x258E220 does for the types it knows (.strands is not one of them)
        const uint64_t h = strtoull(a, nullptr, 16);
        const uint32_t raw = raw_entry(b);
        uint32_t str = str_of(h, 88);
        void* module = reinterpret_cast<void* (*)(uint32_t)>(g_base + 0x55AEC90)(88);
        uintptr_t devices = 0, vt = 0, add = 0, name_fn = 0;
        if (str == 0xFFFFFFFF && raw != 0xFFFF && module && rd(g_base + 0x98D4B30, devices) && devices &&
            rd(reinterpret_cast<uintptr_t>(module), vt) && rd(vt + 0xE0, add)) {
            void* dev = reinterpret_cast<void* (*)(uintptr_t, uint32_t)>(g_base + 0x4EFC9F0)(devices, raw);
            uintptr_t dvt = 0;
            uint32_t name32 = 0;
            if (dev && rd(reinterpret_cast<uintptr_t>(dev), dvt) && rd(dvt + 0x2B0, name_fn))
                name32 = reinterpret_cast<uint32_t (*)(void*, uint32_t)>(name_fn)(dev, raw);
            uint32_t slot = 0;
            reinterpret_cast<void (*)(void*, uint32_t*, uint32_t, uint64_t)>(add)(module, &slot, name32, h);
            uint32_t base = 0;
            rd(reinterpret_cast<uintptr_t>(module) + 8, base);
            reinterpret_cast<uint32_t* (*)(uint32_t, uint32_t*, uint32_t)>(g_base + 0x4D9EDB0)(base, &str, slot);
            uint32_t s2 = str;
            reinterpret_cast<void (*)(uint32_t*, uint32_t)>(g_base + 0x5561790)(&s2, raw);
            reinterpret_cast<void (*)(uint32_t, uint8_t)>(g_base + 0x55AEC40)(str, 1);
        }
        snprintf(out, sizeof out,
                 "stream test: addslot %016llX (store 88) for %s -> raw entry %u, str %u, found again %u",
                 (unsigned long long)h, b, raw, str, str_of(h, 88));
    } else if (!strcmp(cmd, "restore")) {
        int k = 0;
        for (auto& r : g_replaced)
            if (!reinterpret_cast<uint8_t (*)(uint32_t)>(g_base + 0x4E51F40)(r.first)) {
                uint32_t s2 = r.first;
                reinterpret_cast<void (*)(uint32_t*, uint32_t)>(g_base + 0x5561790)(&s2, r.second);
                ++k;
            }
        for (const auto& w : g_kit_words)
            write_mem(w.first, &w.second, sizeof w.second);
        const uint8_t empty = 0x80;
        for (uintptr_t c : g_own_kit_ctrl)
            write_mem(c, &empty, 1);
        {
            std::lock_guard<std::mutex> l(g_own_kits_mx);
            g_own_kits.clear();
        }
        snprintf(out, sizeof out,
                 "stream test: %d of %zu replaced slots got their own file back, %zu kit parts their model, %zu own "
                 "kits left the store",
                 k, g_replaced.size(), g_kit_words.size(), g_own_kit_ctrl.size());
        g_own_kit_ctrl.clear();
        g_replaced.clear();
        g_kit_words.clear();
    } else if (n == 3 && !strcmp(cmd, "kitmodel")) {
        // 1.1.3 copy research: "kitmodel <kit> <from>=<to>" points the kit's parts at another model directly (no
        // pair, no replacement route in between); "restore" puts them back
        unsigned kit = 0;
        unsigned long long from = 0, to = 0;
        int k = 0;
        if (sscanf(a, "%x", &kit) == 1 && sscanf(b, "%llx=%llx", &from, &to) == 2) {
            const uintptr_t rec = kit_record(kit);
            uint32_t cnt = 0;
            uintptr_t parts = 0;
            if (rec && rd(rec + 8, cnt) && rd(rec + 0x10, parts) && parts)
                for (uint32_t i = 0; i < cnt && i < 16; ++i) {
                    const uintptr_t at = parts + size_t(i) * 184 + 8;
                    uint64_t m = 0;
                    if (rd(at, m) && m == from && write_mem(at, &to, sizeof to)) {
                        g_kit_words.push_back({at, from});
                        ++k;
                    }
                }
        }
        snprintf(out, sizeof out, "stream test: kit %s: %d parts %s -> %s", a, k, b, k ? "pointed" : "not found");
    } else if (!strcmp(cmd, "never") && n >= 2) {
        // dev.293: a model that has its own copy per body keeps the game's own file in its slots for every body
        const size_t k = keep_game_file_in_slots_of(a);
        snprintf(out, sizeof out, "stream test: never: %zu slots of %s keep the game's own file from now on", k, a);
    } else if (!strcmp(cmd, "kitparts") && n >= 2) {
        // dev.291: a kit record's chain (kit -> base -> ...) with each record's part models, to check own kits
        std::string text = "stream test: kitparts";
        uint32_t k = uint32_t(strtoul(a, nullptr, 16));
        for (int depth = 0; k && depth < 4; ++depth) {
            const uintptr_t rec = kit_record(k);
            char part[96];
            snprintf(part, sizeof part, " | %08X rec %llX", k, (unsigned long long)rec);
            text += part;
            if (!rec)
                break;
            uint32_t base = 0, cnt = 0;
            uintptr_t parts = 0;
            if (!rd(rec + 4, base) || !rd(rec + 8, cnt) || !rd(rec + 0x10, parts))
                break;
            snprintf(part, sizeof part, " base %08X parts %u:", base, cnt);
            text += part;
            for (uint32_t i = 0; i < cnt && i < 6 && parts; ++i) {
                uint32_t slot = 0;
                uint64_t model = 0;
                if (rd(parts + size_t(i) * 184, slot) && rd(parts + size_t(i) * 184 + 8, model)) {
                    snprintf(part, sizeof part, " %08X=%016llX", slot, (unsigned long long)model);
                    text += part;
                }
            }
            k = base;
        }
        if (g_log)
            g_log(text);
        return;
    } else if (!strcmp(cmd, "state") && n >= 2) {
        snprintf(out, sizeof out, "stream test: state %s", load_state(strtoull(a, nullptr, 16)).c_str());
    } else {
        snprintf(out, sizeof out, "stream test: line not understood: %s", line);
    }
    if (g_log)
        g_log(out);
}

// Replacement route (0.32.124): the game only streams models that its own catalog lists, so a converted model is
// given to the game under the ORIGINAL model's name: while the body it was made for is played, that model's
// streaming slot points at the converted file (only while the slot is not loaded); for the other body it gets
// its own file back. converted.txt: "replace <model hash64> <rig> <file under plugins\ExtendedShops\>".
struct Repl {
    uint64_t hash;
    uint8_t rig;
    std::string path;
    uint32_t type = 4; // streaming module: 4 zdd, 88 hair strands
    uint32_t raw = 0xFFFF, own = 0;
    bool ours = false, failed = false;
    bool never = false, checked = false; // A player's own face piece, never swapped (see never_swap)
    // Listed by a conversion that ended while the game runs: a slot the game has loaded keeps the old
    // shape until it streams again, so worn styles using it are taken off until the slot is free (no restart)
    bool fresh = false;
};
// The base face pieces of Jason and Lucia (lashes, brows, stubble: player_story000_01 = Jason,
// _00 = Lucia) are on the other character all the time. A copy fitted to the other body ended up on them at a
// character switch (the slot is loaded before the switch is seen) - Jason had his lashes 9 cm too low.
// Developer (copy research, dev.341): dev\copies_never.txt, one file name part per line: slots whose file name holds
// it keep the game's own file from the start of the game, before the save loads (the "never" stream test came too
// late: the slot was loaded with the other body's file by then and stayed so while a character wore it).
bool listed_in_copies_never(const char* path)
{
    static std::vector<std::string> names;
    static bool read = false;
    if (!read) {
        read = true;
        if (dev_triggers())
            if (FILE* f = _wfopen(mod_file(ModPlace::Dev, L"copies_never.txt").c_str(), L"r")) {
                char line[200];
                while (fgets(line, sizeof line, f)) {
                    line[strcspn(line, "\r\n")] = 0;
                    if (line[0])
                        names.emplace_back(line);
                }
                fclose(f);
            }
    }
    for (const std::string& name : names)
        if (strstr(path, name.c_str()))
            return true;
    return false;
}

bool never_swap(const char* path)
{
    if (listed_in_copies_never(path))
        return true;
    // Lashes whose strands could not be converted stand in with Jason's own lashes (rig_pairs.hpp)
    for (const char* k : {"lashesnatural_fr1_000_", "lashesnatural_fr1_001_", "lashesnatural_fr1_002_",
                          "lashesopen_fr1_001_", "lashesopen_fr1_002_"})
        if (strstr(path, k))
            return true;
    if (!strstr(path, "player_story000_"))
        return false;
    for (const char* k : {"lashes", "brows", "beard", "stache", "goatee"})
        if (strstr(path, k))
            return true;
    return false;
}
std::vector<Repl> g_repl;
// The slots whose file name holds `name` keep the game's own file for every body (stream test "never").
size_t keep_game_file_in_slots_of(const char* name)
{
    size_t k = 0;
    for (Repl& r : g_repl)
        if (r.path.find(name) != std::string::npos && !r.never) {
            r.never = true;
            ++k;
        }
    return k;
}
std::string g_dir_utf8;
// The slots of each model and body in list order, rebuilt when the list changes. dev.182: replaced_now and
// listed_for walked all ~13,700 lines for every part of every kit; a refit of the worn and previewed kits after a
// hairstyle preview asked them thousands of times and held one frame 130-180 ms (Vodka log 2026-12-15 21:03).
std::unordered_map<uint64_t, std::vector<uint32_t>> g_repl_of_model;
size_t g_repl_of_model_n = size_t(-1);
// Every line's file stem with its index, sorted (repl_of_kits finds a kit's strand parts by name), rebuilt when the
// list or a line's file changes.
std::vector<std::pair<std::string, uint32_t>> g_repl_stems;
size_t g_repl_stems_n = size_t(-1);
const std::vector<uint32_t>* repl_slots_of(uint64_t model, int rig)
{
    if (g_repl_of_model_n != g_repl.size()) {
        g_repl_of_model_n = g_repl.size();
        g_repl_of_model.clear();
        for (size_t q = 0; q < g_repl.size(); ++q)
            g_repl_of_model[(g_repl[q].hash << 2) ^ g_repl[q].rig].push_back(uint32_t(q));
    }
    const auto it = g_repl_of_model.find((model << 2) ^ uint64_t(rig));
    return it == g_repl_of_model.end() ? nullptr : &it->second;
}
bool replaced_now(uint64_t model, int rig)
{
    if (const std::vector<uint32_t>* slots = repl_slots_of(model, rig))
        for (uint32_t q : *slots)
            if (g_repl[q].hash == model && g_repl[q].rig == rig)
                return g_repl[q].ours;
    return false;
}
// A file fitted to the played character's own head from a style made for the SAME body (an mr1 beard
// refitted to Jason's face, if esconvert lists one): the kit is not one of the other body, its hidden head poly
// stays (male beards carry the female poly and look right with it, 0.32.231)
bool same_body_file(const Repl& r)
{
    const char* tag = r.rig == 2 ? "_mr1_" : r.rig == 1 ? "_fr1_" : nullptr;
    if (!tag)
        return false;
    const size_t slash = r.path.find_last_of("\\/");
    return r.path.find(tag, slash == std::string::npos ? 0 : slash) != std::string::npos;
}
// A model converted.txt lists for this body (a converted file exists for it), whether or not its slot
// streams that file yet; set rebuilt when the list changes
std::unordered_set<uint64_t> g_listed;
size_t g_listed_n = size_t(-1);
bool listed_for(uint64_t model, int rig)
{
    if (g_listed_n != g_repl.size()) {
        g_listed_n = g_repl.size();
        g_listed.clear();
        for (const Repl& r : g_repl)
            if (!r.never && !same_body_file(r))
                g_listed.insert((r.hash << 2) ^ r.rig);
    }
    if (!g_listed.count((model << 2) ^ uint64_t(rig)))
        return false;
    if (const std::vector<uint32_t>* slots = repl_slots_of(model, rig))
        for (uint32_t q : *slots) {
            const Repl& r = g_repl[q];
            if (r.hash == model && r.rig == rig && !r.never && !r.failed &&
                !same_body_file(r)) // a file that failed to open does not count
                return true;
        }
    return false;
}
bool slot_loaded(uint32_t str)
{
    return g_base && reinterpret_cast<uint8_t (*)(uint32_t)>(g_base + 0x4E51F40)(str) != 0;
}
// 0.32.299 (Nico 18:35: plates / clips / caps floating over Lucia's head with NPC Hairstyle 604, 653, 354): a slot
// the game loaded while the OTHER character was played keeps that character's shape in memory. "In use" was only
// "loaded": with ~28 GB the streamer never throws anything out, so such a slot never let go (854 slots at the
// switch 18:31:06, every NPC hairstyle Lucia looked at afterwards showed "4 are in use"). Now the game's own
// CStreaming::RemoveObject(strIndex) (0x4F665F0 -> strStreamingInfoManager 0xE9520) unloads it first: the game
// itself refuses (returns false) while anything holds the object (refs / dependents / pending request), so only
// unused leftovers go; the next load reads the file for the played body.
uint32_t g_evicted = 0;
// True while the pass of the save-read hook runs (before the mod's tick): no RemoveObject, no "failed" marks
bool g_early_thread = false;
std::atomic<bool> g_tick_running{false}; // the mod's tick runs (or the plugin leaves): the save-read hook stops
bool slot_evict(uint32_t str)
{
    if (g_early_thread || !g_base)
        return false;
    if (!reinterpret_cast<bool (*)(uint32_t)>(g_base + 0x4F665F0)(str))
        return false;
    if (slot_loaded(str))
        return false;
    ++g_evicted;
    return true;
}
bool slot_handle(uint32_t str, uint32_t& h)
{
    uintptr_t harr = 0;
    return g_base && rd(g_base + 0xABCC598, harr) && harr && rd(harr + uintptr_t(str & 0xFFFFFFF) * 4, h);
}
void set_handle(uint32_t str, uint32_t h)
{
    if (!g_base)
        return;
    uint32_t s2 = str;
    reinterpret_cast<void (*)(uint32_t*, uint32_t)>(g_base + 0x5561790)(&s2, h);
    reinterpret_cast<void (*)(uint32_t, uint8_t)>(g_base + 0x55AEC40)(str, 1);
}
// The game's own file handle of a replaced slot, kept beside converted.txt for a hot reload that finds the slot
// still streaming the converted file. 0.32.184: read once into a map (it was read again per slot: 2 MB x 4,900
// slots froze the game for seconds after a hot reload) and appended in one write per tick.
std::unordered_map<uint64_t, uint32_t> g_slots;
bool g_slots_read = false;
std::string g_slots_add;
uint32_t saved_own(uint64_t hash)
{
    if (!g_slots_read) {
        g_slots_read = true;
        if (FILE* f = fopen((g_dir_utf8 + "converted_slots.txt").c_str(), "r")) {
            unsigned long long h = 0;
            unsigned o = 0;
            size_t lines = 0;
            while (fscanf(f, "%llx %x", &h, &o) == 2) {
                g_slots[h] = o;
                ++lines;
            }
            fclose(f);
            // Older builds appended every slot on every pass; written again once with one line per slot
            if (lines > g_slots.size() * 2 + 1000) {
                std::string all;
                all.reserve(g_slots.size() * 26);
                char line[40];
                for (const auto& [k, v] : g_slots) {
                    snprintf(line, sizeof line, "%016llX %08X\n", (unsigned long long)k, v);
                    all += line;
                }
                if (FILE* w = open_new_version(g_dir_utf8 + "converted_slots.txt")) {
                    fwrite(all.data(), 1, all.size(), w);
                    put_new_version(w, g_dir_utf8 + "converted_slots.txt");
                }
            }
        }
    }
    const auto it = g_slots.find(hash);
    return it == g_slots.end() ? 0 : it->second;
}
void save_own(uint64_t hash, uint32_t own)
{
    if (own < 0x10000) // a loose file (collection 0) is not the game's own: keep what is saved
        return;
    saved_own(0); // map read first
    // Only a changed value is appended (each pass appended all ~5,500 slots: 20 MB, 740,000 lines)
    if (const auto it = g_slots.find(hash); it != g_slots.end() && it->second == own)
        return;
    g_slots[hash] = own;
    char line[40];
    snprintf(line, sizeof line, "%016llX %08X\n", (unsigned long long)hash, own);
    g_slots_add += line;
}
void flush_slots()
{
    if (g_slots_add.empty())
        return;
    if (FILE* f = fopen((g_dir_utf8 + "converted_slots.txt").c_str(), "a")) {
        fwrite(g_slots_add.data(), 1, g_slots_add.size(), f);
        fclose(f);
    }
    g_slots_add.clear();
}
// Repl entries the OTHER character's kept styles use (the companion standing beside the played one
// wears them: Jason's bought pixie hair was the broken original next to Lucia, Nico 08:25); their slots stream the
// file converted for that character unless the played character keeps the same model
std::unordered_set<size_t> g_comp;
size_t g_model_repl_size = SIZE_MAX; // g_repl size the model index below was built for
size_t g_repl_cursor = 0;            // Where the last tick's time ran out (0 = a pass is done)
bool g_repl_pass_on = false;
// What a pass over the list did. The pass after a character switch (and the first of a session) writes
// one line instead of one per slot: 12,000 log lines were a good part of the 80-120 s such a pass took.
struct PassCount {
    int on = 0, back = 0, busy = 0;
};
PassCount g_pass;
bool g_pass_quiet = true;
std::vector<size_t>* g_busy_out = nullptr; // swap_kit_now: the slots the game would not let go
// 1.1.0-dev.57 (Nico 08:13 local 12-15, NPC Beard 5 on Lucia: chin beard and moustache pulled up in the preview
// although the fitted files are right): 4 of its 12 slots stayed "in use by the game" from the first look on, and
// neither the NPC guard nor the parking saw a holder. Which slots and who wears them goes to the log.
struct BusyReport {
    uint32_t kit = 0;
    std::vector<size_t> idx;
};
BusyReport g_busy_report;
int g_pass_rig = 0;       // the body of the pass that is under way (g_repl_cursor != 0)
bool g_pass_redo = false; // a pass that ended in the per-frame tick put replacements on: fitted kits are redone
// ONLY the slots of styles the player wears, keeps or previews stream a converted file. Before, every
// converted file of the played body was switched on (12,600 files): a slot is shared by everyone, so every NPC of
// the other body wearing one of those models drew it fitted to the player's head - female NPCs with brows and
// lashes floating 9 cm above/in front of the face while Jason was played (Nico 2026-12-13 18:40), male NPC beards
// 9 cm low while Lucia was played. An NPC wearing the same model as the player at the same time still shares it.
std::unordered_set<size_t> g_need; // Repl indices wanted (both bodies; repl_one checks the body)
bool g_need_ready = false;         // false: nothing known yet, every listed slot of the body is wanted
std::vector<uint32_t> g_need_worn; // kits on the played ped (body_fit_tick)
std::vector<uint32_t> g_need_kept_own, g_need_kept_other; // kept styles (kept_styles, every 5 s)
std::unordered_map<uint32_t, uint64_t> g_need_prev;       // kit -> time of the last shop preview
uint64_t g_need_saved_at = 0;
bool g_need_dirty = false;
bool needed(size_t idx) { return !g_need_ready || g_need.count(idx) != 0; }
void need_rebuild();
void need_load_saved(int played_rig);
// 1.0.34 (audit item 2): only the folder "converted" was checked. One listed file missing or empty (a virus scanner,
// a full disk) and the game opened a path that is not there (0xC000003A, outside report 2026-12-14). Each file is
// looked at before its slot may point at it: a missing or empty one is marked failed (the slot keeps the game's own
// model) and its model is converted again (convert.cpp takes body_fit_take_missing_models). g_mx held.
std::vector<uint64_t> g_missing_models;
size_t g_missing_files = 0;
bool converted_file_there(Repl& r)
{
    WIN32_FILE_ATTRIBUTE_DATA a{};
    const std::wstring path = wide(g_dir_utf8 + r.path);
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a) &&
        !(a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (a.nFileSizeLow || a.nFileSizeHigh))
        return true;
    const bool missing = GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES;
    r.failed = true;
    if (std::find(g_missing_models.begin(), g_missing_models.end(), r.hash) == g_missing_models.end() &&
        g_missing_models.size() < 20000)
        g_missing_models.push_back(r.hash);
    if (g_log && ++g_missing_files <= 10) {
        char line[400];
        snprintf(line, sizeof line,
                 "body fit: converted file %s for model %016llX is %s: the slot keeps the game's own model, the model "
                 "is converted again%s",
                 r.path.c_str(), (unsigned long long)r.hash, missing ? "missing" : "empty",
                 g_missing_files == 10 ? " (no more lines of this kind this session)" : "");
        g_log(line);
    }
    return false;
}

// g_mx held: whether a slot should stream its converted file for the played body (rig)
bool slot_wanted(size_t idx, int rig)
{
    const Repl& r = g_repl[idx];
    return ((rig == r.rig && needed(idx)) || (rig && g_comp.count(idx))) && !r.failed && !r.never;
}
// 1.1.0-dev.126: a slot the copy before a hot reload (or a crash) left on a converted file it no longer wants.
// The new copy starts with every slot "not ours", so an unwanted slot was never given its own file back: Jason's
// French Crop kept streaming the file fitted to Lucia's head after each reload (log 16:20-16:35 local 12-15, no
// "in use" line any more, the slot still pointed at her file). Asked once per slot; the file entry is looked up
// only when the slot points away from its saved own file (cheap for the 13,000 slots that do not).
void notice_file_left_on_by_old_copy(Repl& r)
{
    const uint32_t str = str_of(r.hash, r.type);
    uint32_t h = 0;
    if (str == 0xFFFFFFFF || !slot_handle(str, h))
        return;
    const uint32_t own = saved_own(r.hash);
    if (!own || h == own) {
        r.checked = true;
        return;
    }
    const uint32_t raw = r.raw != 0xFFFF ? r.raw : raw_entry((g_dir_utf8 + r.path).c_str());
    if (raw == 0xFFFF && g_early_thread)
        return; // file entries may not be ready this early: asked again by the game thread's pass
    r.checked = true;
    if (raw == 0xFFFF || h != raw)
        return;
    r.raw = raw;
    r.own = own;
    r.ours = true; // repl_one gives the slot its own file back once the game lets go of it
    static int told = 0;
    if (g_log && ++told <= 20) {
        char line[300];
        std::snprintf(line, sizeof line,
                      "body fit: model %016llX still streamed the converted file %s from before the reload: its own "
                      "file goes back once the game lets go",
                      (unsigned long long)r.hash, r.path.c_str());
        g_log(line);
    }
}
// One slot of the list: gets the converted file or its own file back when the game does not hold it loaded.
// Returns true when a converted file went on.
bool repl_one(size_t idx, int rig)
{
    bool on_now = false;
    Repl& r = g_repl[idx];
    if (r.never && !r.checked) {
        // left on the converted file by an older build: give the slot its own file back once it is free
        const uint32_t s0 = str_of(r.hash, r.type);
        uint32_t h0 = 0;
        if (s0 != 0xFFFFFFFF && slot_handle(s0, h0)) {
            r.checked = true;
            const uint32_t raw = raw_entry((g_dir_utf8 + r.path).c_str());
            if (raw != 0xFFFF && h0 == raw && (r.own = saved_own(r.hash)) != 0)
                r.ours = true;
        }
    }
    const bool want = slot_wanted(idx, rig);
    if (!want && !r.ours && !r.checked)
        notice_file_left_on_by_old_copy(r);
    if (r.fresh && (r.failed || r.never || r.rig != rig)) {
        r.fresh = false;
    } else if (r.fresh && want == r.ours) {
        const uint32_t s1 = str_of(r.hash, r.type);
        if (s1 == 0xFFFFFFFF || !slot_loaded(s1) || slot_evict(s1))
            r.fresh = false; // the next load reads the new file
    }
    if (want == r.ours)
        return false;
    const uint32_t str = str_of(r.hash, r.type);
    uint32_t h = 0;
    if (str == 0xFFFFFFFF || !slot_handle(str, h))
        return false;
    if (want && r.raw == 0xFFFF && !g_early_thread && !converted_file_there(r))
        return false;
    if (want && r.raw == 0xFFFF)
        r.raw = raw_entry((g_dir_utf8 + r.path).c_str());
    if (want && r.raw != 0xFFFF && h == r.raw) {
        // still ours from before a hot reload (the slot was in use when the old instance left)
        body_fit_guard_note_switch();
        r.ours = true;
        r.own = saved_own(r.hash);
        if (g_log && !g_pass_quiet) {
            char line[300];
            snprintf(line, sizeof line, "body fit: model %016llX still streams the converted file (own file %08X)",
                     (unsigned long long)r.hash, r.own);
            g_log(line);
        }
        return false;
    }
    if (slot_loaded(str) && !slot_evict(str)) {
        if (want != r.ours) {
            ++g_pass.busy;
            if (g_busy_out && g_busy_out->size() < 64)
                g_busy_out->push_back(idx);
        }
        return false; // held by the game (worn, by an NPC too): try again later
    }
    char line[400];
    if (want) {
        if (r.raw == 0xFFFF)
            r.raw = raw_entry((g_dir_utf8 + r.path).c_str());
        if (r.raw == 0xFFFF && g_early_thread)
            return false; // file entries may not be ready this early: the game thread's pass decides
        if (r.raw == 0xFFFF) {
            r.failed = true;
            snprintf(line, sizeof line, "body fit: converted file %s for model %016llX could not be opened",
                     r.path.c_str(), (unsigned long long)r.hash);
        } else if (!body_fit_guard_game_opens(g_dir_utf8 + r.path)) {
            // 1.0.25: the game ends in its own int3 when a slot points at a file it cannot open (Vodka 0.7.2 report)
            r.failed = true;
            snprintf(line, sizeof line, "body fit: the game cannot open the converted file %s for model %016llX",
                     r.path.c_str(), (unsigned long long)r.hash);
        } else {
            body_fit_guard_note_switch();
            r.own = h;
            save_own(r.hash, h);
            set_handle(str, r.raw);
            r.ours = on_now = true;
            ++g_pass.on;
            r.fresh = false;
            snprintf(line, sizeof line,
                     "body fit: model %016llX now streams from the converted file %s (own file %08X)",
                     (unsigned long long)r.hash, r.path.c_str(), h);
        }
    } else {
        if (r.own)
            set_handle(str, r.own);
        r.ours = false;
        ++g_pass.back;
        snprintf(line, sizeof line, "%sbody fit: model %016llX streams from its own file again",
                 r.failed ? "" : "dev: ", (unsigned long long)r.hash);
    }
    // A slot going back to its own file is counted for the pass's summary line (dev.157: one line per slot and pass
    // was ~3300 lines a session); a failure is still written on its own.
    if (g_log && (r.failed || (!g_pass_quiet && on_now)))
        g_log(line);
    return on_now;
}
// Returns true when a replacement went on (kits fitted with a stand-in model must be dressed again).
bool repl_tick(int rig, double budget_ms = 15.0)
{
    bool on_now = false;
    LARGE_INTEGER t0, fq, t1;
    QueryPerformanceCounter(&t0);
    QueryPerformanceFrequency(&fq);
    size_t idx = g_repl_cursor;
    if (idx == 0)
        g_pass = PassCount{};
    g_pass_rig = rig;
    for (; idx < g_repl.size(); ++idx) {
        if (budget_ms > 0 && (idx & 15) == 15) {
            QueryPerformanceCounter(&t1);
            if (double(t1.QuadPart - t0.QuadPart) * 1000.0 / double(fq.QuadPart) > budget_ms)
                break;
        }
        on_now = repl_one(idx, rig) || on_now;
    }
    flush_slots();
    g_repl_pass_on = g_repl_pass_on || on_now;
    if (idx < g_repl.size()) {
        g_repl_cursor = idx; // the rest in the next tick
        return false;
    }
    g_repl_cursor = 0;
    if (!g_pass_quiet && g_log && g_pass.back) {
        char line[160];
        snprintf(line, sizeof line, "dev: body fit: pass for body %d done: %d slots stream their own file again", rig,
                 g_pass.back);
        g_log(line);
    }
    if (g_pass_quiet) {
        g_pass_quiet = false;
        if (g_log && (g_pass.on || g_pass.back || g_pass.busy)) {
            char line[240];
            snprintf(line, sizeof line,
                     "body fit: pass for body %d done: %d slots stream the converted files now, %d their own again, %d "
                     "still in use by the game (they follow once it lets go); %u unused loaded slots unloaded so far",
                     rig, g_pass.on, g_pass.back, g_pass.busy, g_evicted);
            g_log(line);
        }
    }
    const bool any = g_repl_pass_on;
    g_repl_pass_on = false;
    return any;
}
bool all_parts_stream_converted(uint64_t model, int rig);
// Brows and lashes made for the other body (a brow or lash make-up, an NPC Brows style, Lucia's own brows inside
// the game's make-ups) stand in on the played character with that character's own brows / lashes. Their converted
// files rarely get the slot: browsflat_fr1_000 (Lucia's brows, in most brow make-ups) and the common lash models
// are worn by Lucia and by nearly every woman nearby, so the slot keeps the female file and Jason showed brow and
// lash strands 9 cm low across nose and cheek (Nico 2026-12-15 15:08, log "kit 2E50B2E8 slots in use ... want
// r2"). The fitted file is used only when the model AND all its strand parts stream it: the _full model alone often
// got its slot while the strands (_base, _lod1, _lod2) stayed busy with the female shape (dev.121 log 16:38:24,
// "6CD98656 left as it is (streams a converted file)" beside "slots in use: browsflat_fr1_000_short_m_base").
const RigPair* own_face_piece_for(uint64_t model, int rig)
{
    if (rig != 1 && rig != 2)
        return nullptr;
    static std::unordered_map<uint64_t, uint8_t> other_body_piece; // model -> flag, for the body it is NOT made for
    static std::once_flag built;
    std::call_once(built, [] {
        for (const FacePartModel& f : kFacePartModels)
            if (f.body)
                other_body_piece[(f.model << 2) ^ uint64_t(f.body == 1 ? 2 : 1)] = f.flag;
    });
    const auto it = other_body_piece.find((model << 2) ^ uint64_t(rig));
    if (it == other_body_piece.end() || all_parts_stream_converted(model, rig))
        return nullptr;
    // player_story000_01 = Jason's own pieces, _00 = Lucia's (the pairs of 0.32.184 in rig_pairs.hpp)
    static const RigPair kOwn[] = {
        {0, 0xBF639A8546D0B208ull, 2}, // lashes -> player_story000_01_lashesnatural_mr1_000_full
        {0, 0x349A49614E216AB8ull, 2}, // brows -> player_story000_01_browsflat_mr1_000_medium_m_full
        {0, 0x8EDB7A29D80DED8Dull, 1}, // lashes -> player_story000_00_lashesnatural_fr1_000_full
        {0, 0x45F1A7AE9D081E38ull, 1}, // brows -> player_story000_00_browsangle_fr1_000_medium_n_full
    };
    const int i = (rig == 2 ? 0 : 2) + (it->second == 2 ? 1 : 0);
    return &kOwn[i];
}
const RigPair* pair_for(uint64_t model, int rig)
{
    if (const RigPair* own = own_face_piece_for(model, rig))
        return own;
    if (replaced_now(model, rig))
        return nullptr; // the model itself streams the converted file
    for (const RigPair& p : g_converted)
        if (p.from == model && p.rig == rig && !g_bad_converted.count(p.to)) {
            static std::unordered_map<uint64_t, bool> known;
            auto it = known.find(p.to);
            if (it == known.end()) {
                it = known.emplace(p.to, model_known(p.to)).first;
                if (g_log) {
                    char line[160];
                    snprintf(line, sizeof line, "body fit: converted model %016llX %s", (unsigned long long)p.to,
                             it->second ? "is registered, used"
                                        : "is NOT registered (file missing or VFS not rescanned), pair used instead");
                    g_log(line);
                }
            }
            if (it->second)
                return &p;
        }
    for (const RigPair& p : kRigPairs)
        if (p.from == model && p.rig == rig)
            return &p;
    return nullptr;
}
bool is_grill(uint64_t to) { return to == 0x9B29D574E588E437ull || to == 0x2767914AD41EAA07ull; }

// g_mx held: writes 32 bytes at `at` and keeps the old ones for undo_all. Returns whether it wrote.
bool patch_words(uintptr_t at, const uint64_t (&mine)[4], uint32_t kit)
{
    uint64_t old[4];
    if (!copy(old, at, sizeof old) || !std::memcmp(old, mine, sizeof old) || !write_mem(at, mine, sizeof mine))
        return false;
    Patch pt{at, {}, {}, kit};
    std::memcpy(pt.old, old, sizeof old);
    std::memcpy(pt.mine, mine, sizeof mine);
    g_patches.push_back(pt);
    return true;
}

// A grill part about to be worn as `n` (model, material set): a set the model cannot draw becomes its real set; a
// palette part names the palette of its model and gets the colour a game kit gives it when the worn kit leaves it
// unset (NPC Grillz templates 3B367C8F / 9CB0EAB2 drew nothing, Nico 2026-12-15). Returns the patches it wrote.
int fit_grill_look(uint32_t kit, uintptr_t at, uint64_t (&n)[4])
{
    const GrillLook* look = grill_look(n[0]); // null for a converted copy: it keeps its original's sets and palette
    const GrillLook* source = look ? look : grill_look(converted_from(n[0]));
    if (!source)
        return 0;
    if (!is_palette_set(n + 1)) {
        if (look && !set_works(n[0], n[1]))
            std::memcpy(n + 1, look->real_set, sizeof look->real_set);
        return 0;
    }
    int wrote = 0;
    uint64_t pal[4];
    if (look && copy(pal, at + 0x38, sizeof pal) && uint32_t(pal[0]) != look->palette) {
        pal[0] = (pal[0] & 0xFFFFFFFF00000000ull) | look->palette; // the other body's palette shows nothing
        wrote += patch_words(at + 0x38, pal, kit);
    }
    const uintptr_t rec = kit_record(kit);
    uint64_t r[4];
    if (rec && copy(r, rec + 0x18, sizeof r) && (r[1] & 0xFFFFFFu) == 0xFFFFFFu) {
        const GrillLook& tint = *source;
        r[0] = (r[0] & 0xFFFFFFFFull) | (uint64_t(tint.tint_field) << 32);
        r[1] = (r[1] & 0xFFFFFFFF00000000ull) | tint.tints;
        if (patch_words(rec + 0x18, r, kit)) {
            ++wrote;
            if (g_log) {
                char line[160];
                std::snprintf(line, sizeof line,
                              "body fit: kit %08X grill colour was unset: tints %06X (as the game's grills)", kit,
                              tint.tints);
                g_log(line);
            }
        }
    }
    return wrote;
}

// Points the kit's parts (and its base kits') at the body's models. Returns how many parts changed.
int fit_kit(uint32_t kit, int rig)
{
    int changed = 0;
    uint32_t k = kit;
    for (int depth = 0; depth < 4 && k; ++depth) {
        const uintptr_t rec = kit_record(k);
        uint32_t base = 0, cnt = 0;
        uintptr_t parts = 0;
        if (!rec || !rd(rec + 4, base) || !rd(rec + 8, cnt) || !rd(rec + 0x10, parts))
            break;
        if (depth == 0) {
            // a kit whose own model streams a converted file draws that file: its base kits (the shop grill it was
            // made from ...) keep their models, a stand-in from them would be drawn instead (silver grill, 0.32.130)
            bool own_replaced = false;
            for (uint32_t i = 0; i < cnt && i < 16 && parts; ++i) {
                uint64_t m0 = 0;
                if (rd(parts + size_t(i) * 184 + 8, m0) && replaced_now(m0, rig))
                    own_replaced = true;
            }
            if (own_replaced)
                base = 0;
        }
        // The hidden head poly stands in only on kits made for the OTHER body (Lucia's base brow/lash
        // kits, converted hair). Male NPC beards carry scextrahiddenpoly_fr1_001 themselves and look right with it
        // on Jason; swapped to the male one nearly all of them showed faults (Nico 07:37)
        auto hidden_poly = [](uint64_t m) { return m == 0x1A49A1C5BB7DA0A2ull || m == 0xF1F972A2338A2A96ull; };
        // Decided by what converted.txt LISTS for this body, not by what streams right now: at a game
        // start or hot reload the kits are fitted before the slots are switched (or while a slot is still loaded
        // with the game's file), the hidden poly stayed female and Jason showed a second set of brows and lashes
        // 9 cm low across nose and cheeks (Nico 2026-12-13 18:06, afro hair AA693AD6 after loading a save)
        bool other_body = false;
        for (uint32_t i = 0; i < cnt && i < 16 && parts && !other_body; ++i) {
            uint64_t m0 = 0;
            if (!rd(parts + size_t(i) * 184 + 8, m0) || !m0 || hidden_poly(m0))
                continue;
            if (listed_for(m0, rig) || replaced_now(m0, rig) || pair_for(m0, rig))
                other_body = true;
        }
        for (uint32_t i = 0; i < cnt && i < 16 && parts; ++i) {
            const uintptr_t at = parts + size_t(i) * 184 + 8;
            uint64_t v[4];
            if (!copy(v, at, sizeof v))
                break;
            const RigPair* p = pair_for(v[0], rig);
            if (p && hidden_poly(v[0]) && !other_body)
                p = nullptr;
            {
                // All four words of every part, once per kit and part (Lucia's black beard shadow: the
                // beard's _full model is only a 2 KB stub, so the shadow must come from its material words)
                static std::unordered_set<uint64_t> told;
                if (g_log && dev_triggers() && told.size() < 600 && told.insert((uint64_t(k) << 8) | i).second) {
                    char line[220];
                    std::snprintf(
                        line, sizeof line,
                        "dev: body fit: kit %08X (record of %08X) part %u words %016llX %016llX %016llX %016llX", kit,
                        k, i, (unsigned long long)v[0], (unsigned long long)v[1], (unsigned long long)v[2],
                        (unsigned long long)v[3]);
                    g_log(line);
                }
            }
            // a grill: its material set and colour are checked even when the model stays
            const bool grill = g_material && (is_grill(v[0]) || is_grill(converted_from(v[0])) ||
                                              (p && is_grill(p->to)) || (p && is_grill(converted_from(p->to))));
            if (!p && !grill) {
                // What the previewed/worn kits carry (to find the parts that still float), once per model
                static std::unordered_set<uint64_t> seen;
                if (g_log && dev_triggers() && v[0] && seen.size() < 400 && seen.insert(v[0]).second) {
                    char line[160];
                    std::snprintf(line, sizeof line, "dev: body fit: kit %08X part %u model %016llX left as it is%s",
                                  kit, i, static_cast<unsigned long long>(v[0]),
                                  replaced_now(v[0], rig) ? " (streams a converted file)" : "");
                    g_log(line);
                }
                continue;
            }
            uint64_t n[4] = {p ? p->to : v[0], v[1], v[2], v[3]};
            if (grill)
                changed += fit_grill_look(kit, at, n);
            if (!patch_words(at, n, kit))
                continue;
            ++changed;
            // dev.191: once per kit, part and new model: the patches are taken back and made anew at every refit
            // (conversion batches, NPC guard), which wrote the same line up to 46 times in 20 minutes
            static std::unordered_set<uint64_t> fitted_told;
            const uint64_t told_key = (uint64_t(kit) << 32) ^ (uint64_t(i) << 24) ^ n[0];
            if (g_log && changed == 1 && fitted_told.size() < 4000 && fitted_told.insert(told_key).second) {
                char line[200];
                std::snprintf(line, sizeof line,
                              "body fit: kit %08X (record of %08X) part %u model %016llX -> %016llX for the %s body "
                              "(and its other parts)",
                              kit, k, i, static_cast<unsigned long long>(v[0]), static_cast<unsigned long long>(n[0]),
                              rig == 1 ? "female" : "male");
                g_log(line);
            }
        }
        k = base;
    }
    return changed;
}

// What a kit's parts were pointed at when the patches were last taken back (undo_all), and when. The patches are
// taken back and made anew whenever slots change hands (a conversion adding files, the NPC guard, a pass that
// ended): a worn kit that comes out of it exactly as it was needs no dressing again. Without this the player's
// beard B526052D went off and on every few seconds (Nico 2026-12-14 13:32, log 13:25-13:33 "worn kits with changed
// parts, dressed again: B526052D", 30 times in 8 minutes).
struct FitBefore {
    uint64_t at_ms = 0;
    std::vector<std::pair<uintptr_t, std::array<uint64_t, 4>>> parts;
};
std::unordered_map<uint32_t, FitBefore> g_fit_before;

std::vector<std::pair<uintptr_t, std::array<uint64_t, 4>>> fit_of_kit(uint32_t kit)
{
    std::vector<std::pair<uintptr_t, std::array<uint64_t, 4>>> parts;
    for (const Patch& pt : g_patches)
        if (pt.kit == kit) {
            std::array<uint64_t, 4> mine;
            std::memcpy(mine.data(), pt.mine, sizeof pt.mine);
            parts.emplace_back(pt.at, mine);
        }
    std::sort(parts.begin(), parts.end());
    return parts;
}

// Whether `kit`, fitted again just now, must be dressed again: yes when its parts changed (`changed`) and it does
// not stand exactly as it did before the patches were taken back; yes too when it was patched before and stands
// differently now (the model itself streams the fitted file, so the stand-in went). The note is used up.
bool fit_needs_dressing(uint32_t kit, int changed)
{
    const auto it = g_fit_before.find(kit);
    if (it == g_fit_before.end())
        return changed > 0;
    const FitBefore before = std::move(it->second);
    g_fit_before.erase(it);
    if (GetTickCount64() - before.at_ms > 10000)
        return changed > 0; // too long ago: the ped may have been dressed in between
    return before.parts != fit_of_kit(kit);
}

std::vector<uint32_t> kits_with_patches()
{
    std::vector<uint32_t> kits;
    for (const Patch& pt : g_patches)
        if (std::find(kits.begin(), kits.end(), pt.kit) == kits.end())
            kits.push_back(pt.kit);
    return kits;
}
// g_mx held: kits whose patches were just taken back, fitted anew (a stand-in stays while its slot is busy)
void fit_again(const std::vector<uint32_t>& kits, int rig)
{
    bool indexed = false;
    for (uint32_t kit : kits)
        if (g_done.insert(kit).second) {
            if (!indexed) {
                build_index();
                indexed = true;
            }
            fit_kit(kit, rig);
        }
}
void undo_all()
{
    {
        const uint64_t now = GetTickCount64();
        std::vector<uint32_t> kits;
        for (const Patch& pt : g_patches)
            if (std::find(kits.begin(), kits.end(), pt.kit) == kits.end())
                kits.push_back(pt.kit);
        for (uint32_t kit : kits)
            g_fit_before[kit] = FitBefore{now, fit_of_kit(kit)};
    }
    int back = 0;
    for (auto it = g_patches.rbegin(); it != g_patches.rend(); ++it) {
        uint64_t now[4];
        if (copy(now, it->at, sizeof now) && !std::memcmp(now, it->mine, sizeof now) &&
            write_mem(it->at, it->old, sizeof it->old))
            ++back;
    }
    if (g_log && !g_patches.empty())
        g_log("body fit: " + std::to_string(back) + " of " + std::to_string(g_patches.size()) +
              " parts back to the game's models");
    g_patches.clear();
    g_done.clear();
}

} // namespace

bool body_fit_style_missing(uint32_t kit)
{
    std::lock_guard<std::mutex> l(g_mx);
    bool hit = false;
    for (auto it = g_patches.begin(); it != g_patches.end();) {
        if (it->kit == kit && is_converted(it->mine[0])) {
            g_bad_converted.insert(it->mine[0]);
            uint64_t now[4];
            if (copy(now, it->at, sizeof now) && !std::memcmp(now, it->mine, sizeof now))
                write_mem(it->at, it->old, sizeof it->old);
            if (g_log) {
                char line[200];
                snprintf(line, sizeof line,
                         "body fit: kit %08X did not come on with converted model %016llX (not loaded): back to the "
                         "normal fit",
                         kit, (unsigned long long)it->mine[0]);
                g_log(line);
            }
            it = g_patches.erase(it);
            hit = true;
        } else {
            ++it;
        }
    }
    if (hit)
        g_done.clear(); // the next tick fits the kit again, without the converted model
    return hit;
}

// ---- converted model probe (0.32.107): the mod puts a kit with a converted model on by itself and logs whether it
// streamed in; started by plugins\ExtendedShops\convert_probe.request ("<orig> <converted> <rig> <kit>" in hex).
namespace {
RigPair g_probe{};
bool g_probe_added = false;
bool g_probe_keeps = false; // "keep" behind the kit: the kit stays on after the probe (1.1.3 own kit test)
} // namespace
uint32_t body_fit_probe_begin(const std::wstring& dir)
{
    if (!dev_triggers())
        return 0;
    const std::wstring file = dir + L"convert_probe.request";
    FILE* f = _wfopen(file.c_str(), L"r");
    if (!f)
        return 0;
    // 1.1.3: one probe per line, one after the other (a control first, then the copy): the rest stays for later
    char line[256] = {};
    fgets(line, sizeof line, f);
    std::string rest;
    for (char more[256]; fgets(more, sizeof more, f);)
        if (more[0] && more[0] != '\n' && more[0] != '\r')
            rest += more;
    fclose(f);
    DeleteFileW(file.c_str());
    if (!rest.empty())
        if (FILE* w = _wfopen(file.c_str(), L"w")) {
            fputs(rest.c_str(), w);
            fclose(w);
        }
    unsigned long long a = 0, b = 0;
    unsigned rig = 0, kit = 0;
    char keep[8] = {};
    if (sscanf(line, "%llx %llx %u %x %7s", &a, &b, &rig, &kit, keep) < 4 || !kit || (rig != 1 && rig != 2)) {
        if (g_log)
            g_log("convert probe: request file not understood");
        return 0;
    }
    std::lock_guard<std::mutex> l(g_mx);
    g_probe = RigPair{a, b, uint8_t(rig)};
    g_probe_keeps = !strcmp(keep, "keep");
    g_probe_added = true;
    for (const RigPair& p : g_converted)
        if (p.from == a && p.to == b && p.rig == rig)
            g_probe_added = false;
    if (g_probe_added)
        g_converted.insert(g_converted.begin(), g_probe);
    g_bad_converted.erase(b);
    build_index();
    // drop an earlier fit of this kit so it is fitted with the converted model now
    for (auto it = g_patches.begin(); it != g_patches.end();) {
        if (it->kit == kit) {
            uint64_t now[4];
            if (copy(now, it->at, sizeof now) && !std::memcmp(now, it->mine, sizeof now))
                write_mem(it->at, it->old, sizeof it->old);
            it = g_patches.erase(it);
        } else {
            ++it;
        }
    }
    g_done.insert(kit);
    const int n = g_rig ? fit_kit(kit, g_rig) : 0;
    if (g_log) {
        g_log("convert probe: kit " +
              [&] {
                  char t[16];
                  snprintf(t, sizeof t, "%08X", kit);
                  return std::string(t);
              }() +
              ", " + std::to_string(n) + " parts pointed at the converted model; converted " + load_state(b) +
              "; original " + load_state(a));
    }
    return kit; // n == 0 when the probe keeps the original model (identity line)
}
void body_fit_probe_log(const char* when)
{
    std::lock_guard<std::mutex> l(g_mx);
    if (g_log && g_probe.to)
        g_log(std::string("convert probe ") + when + ": converted " + load_state(g_probe.to) + "; original " +
              load_state(g_probe.from) + "; Lucia's grill " + load_state(0x9B29D574E588E437ull) + "; Jason's grill " +
              load_state(0x2767914AD41EAA07ull));
}
uint32_t body_fit_kit_copied_by(uint32_t kit)
{
    std::lock_guard<std::mutex> l(g_own_kits_mx);
    const auto it = g_own_kits.find(kit);
    return it == g_own_kits.end() ? 0 : it->second;
}
bool body_fit_probe_keeps() { return g_probe_keeps; }
void body_fit_probe_end(uint32_t kit)
{
    body_fit_style_missing(kit); // parts back, converted model blocked for the session, kit fitted the normal way
    std::lock_guard<std::mutex> l(g_mx);
    if (g_probe_added)
        g_converted.erase(std::remove_if(g_converted.begin(), g_converted.end(),
                                         [](const RigPair& p) { return p.from == g_probe.from && p.to == g_probe.to; }),
                          g_converted.end());
    g_bad_converted.erase(g_probe.to);
    g_probe = RigPair{};
    g_probe_added = false;
    g_done.clear();
}

void body_fit_stream_test(const std::wstring& dir)
{
    if (!dev_triggers())
        return;
    const std::wstring file = dir + L"stream_test.request";
    FILE* f = _wfopen(file.c_str(), L"r");
    if (!f)
        return;
    std::vector<std::string> lines;
    char line[700];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (*line)
            lines.push_back(line);
    }
    fclose(f);
    DeleteFileW(file.c_str());
    std::lock_guard<std::mutex> l(g_mx);
    for (const std::string& x : lines)
        stream_test_line(x.c_str());
}

namespace {
// The "converted" folder beside converted.txt is gone (outside report 2026-12-14: the whole folder was missing while
// converted.txt still listed 13557 files): nothing of the list is used.
bool converted_folder_missing(const std::wstring& list_file)
{
    const size_t slash = list_file.find_last_of(L"\\/");
    const std::wstring dir = slash == std::wstring::npos ? std::wstring() : list_file.substr(0, slash + 1);
    if (GetFileAttributesW((dir + L"converted").c_str()) != INVALID_FILE_ATTRIBUTES)
        return false;
    if (g_log)
        g_log("body fit: converted.txt lists files but the folder \"converted\" is missing: the game's own models "
              "are used until the styles are converted again");
    return true;
}
} // namespace

namespace {
// The folder of the list read last (body_fit_load_converted) has no "converted" folder in it now
std::wstring g_list_dir;
bool converted_folder_gone()
{
    return !g_list_dir.empty() && GetFileAttributesW((g_list_dir + L"converted").c_str()) == INVALID_FILE_ATTRIBUTES;
}
} // namespace

namespace {
// 1.0.34 (audit item 1): body fit calls the game's streaming functions and reads its globals at fixed addresses of
// game build 1.0.2.1. Another build (a game update) would crash at the first call, at the game start. Before body
// fit is switched on: the build is the one the mod knows (image size, the kit store lookup's code bytes), every
// function lies in executable memory of the image and starts with code, every global is readable. A failed check
// leaves body fit off with a notice. The first bytes of each function are logged, so a later build can pin them.
struct GameFunction {
    uint32_t rva;
    const char* name;
};
constexpr GameFunction kGameFunctions[] = {
    {0x55AEC90u, "GetStreamingModuleByTypeId"},
    {0x4D9EDB0u, "MakeStrIndex"},
    {0x4E51F40u, "IsLoaded"},
    {0x5561790u, "SetObjectHandle"},
    {0x55AEC40u, "SetResourceFlag"},
    {0x258E220u, "RegisterStreamingFile"},
    {0x4F665F0u, "RemoveObject"},
};
constexpr uint32_t kGameGlobals[] = {0x7BC7FC0u, 0xABCC598u, 0xABCC5B0u, static_cast<uint32_t>(kKitStoresRva)};

bool executable(uintptr_t at, size_t n)
{
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(at), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
        return false;
    const DWORD exec = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    return (mbi.Protect & exec) && !(mbi.Protect & PAGE_GUARD) &&
           at + n <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
}

std::string game_code_problem(uintptr_t base)
{
    char text[160];
    if (!base)
        return "the game image was not found";
    if (!kit_store_code_matches(base))
        return "the kit store lookup differs from game build 1.0.2.1";
    for (const GameFunction& f : kGameFunctions) {
        const uintptr_t at = base + f.rva;
        if (f.rva + 16u > kImageSize1021 || !executable(at, 16)) {
            std::snprintf(text, sizeof text, "%s (RVA %X) is not in the game's code", f.name, f.rva);
            return text;
        }
        const uint8_t first = *reinterpret_cast<const uint8_t*>(at);
        if (first == 0xCC || first == 0x00) {
            std::snprintf(text, sizeof text, "%s (RVA %X) starts with padding, not code", f.name, f.rva);
            return text;
        }
    }
    for (const uint32_t rva : kGameGlobals)
        if (rva + 8u > kImageSize1021 || !readable(reinterpret_cast<const void*>(base + rva), 8)) {
            std::snprintf(text, sizeof text, "the global at RVA %X cannot be read", rva);
            return text;
        }
    return {};
}

void log_game_code_bytes(uintptr_t base)
{
    if (!g_log)
        return;
    std::string line = "body fit: game code checked:";
    char word[48];
    for (const GameFunction& f : kGameFunctions) {
        const auto* p = reinterpret_cast<const uint8_t*>(base + f.rva);
        std::snprintf(word, sizeof word, " %X=%02X%02X%02X%02X%02X%02X%02X%02X", f.rva, p[0], p[1], p[2], p[3], p[4],
                      p[5], p[6], p[7]);
        line += word;
    }
    g_log(line);
}
} // namespace

bool body_fit_configure(uintptr_t image_base, bool on, void (*log)(const std::string&))
{
    g_log = log;
    g_on = on;
    g_base = 0;
    const std::string problem = game_code_problem(image_base);
    if (!problem.empty()) {
        if (g_log)
            g_log("body fit: off, the game's code is not what it was made for: " + problem);
        g_on = false;
        return false;
    }
    log_game_code_bytes(image_base);
    g_base = image_base;
    return true;
}
void body_fit_load_converted(const std::wstring& file) { body_fit_load_converted(file, false); }
void body_fit_load_converted(const std::wstring& file, bool fresh)
{
    g_converted.clear();
    for (Repl& r : g_repl) // a reload of the list: slots back first
        if (r.ours) {
            const uint32_t str = str_of(r.hash, r.type);
            if (str != 0xFFFFFFFF && !slot_loaded(str))
                set_handle(str, r.own);
        }
    g_repl.clear();
    g_listed_n = size_t(-1);
    g_repl_of_model_n = size_t(-1);
    g_repl_stems_n = size_t(-1);
    g_need.clear();
    g_need_ready = false; // indices change: rebuilt from the kits at the next tick
    g_repl_cursor = 0;
    g_pass_quiet = true;
    g_model_repl_size = SIZE_MAX;
    {
        const size_t slash = file.find_last_of(L"\\/");
        const std::wstring dir = slash == std::wstring::npos ? std::wstring() : file.substr(0, slash + 1);
        char buf[600] = {};
        WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, buf, sizeof buf, nullptr, nullptr);
        g_dir_utf8 = buf;
        g_list_dir = dir;
    }
    {
        // A conversion was cut off (game closed while esconvert wrote): a file may be half written, so the
        // game's own files are used until convert.cpp has converted again
        const size_t slash = file.find_last_of(L"\\/");
        const std::wstring marker =
            (slash == std::wstring::npos ? std::wstring() : file.substr(0, slash + 1)) + L"convert_running.txt";
        // Used anyway: esconvert swaps finished files in whole (copy + rename), and the run picks up where
        // it stopped (its journal); the flag only makes convert.cpp read the list again once that run is done
        g_list_skipped = !fresh && GetFileAttributesW(marker.c_str()) != INVALID_FILE_ATTRIBUTES;
        if (g_list_skipped && g_log)
            g_log("body fit: the last conversion did not finish (convert_running.txt): it goes on where it stopped");
    }
    if (converted_folder_missing(file))
        return; // 1.0.26: listed files with no folder crashed the game at load; convert.cpp converts again
    FILE* f = _wfopen(file.c_str(), L"r");
    if (!f)
        return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        unsigned long long a = 0, b = 0;
        unsigned rig = 0;
        char path[300] = {};
        unsigned type = 0;
        if (sscanf(line, "replacet %u %llx %u %299[^\r\n]", &type, &a, &rig, path) == 4 && (rig == 1 || rig == 2) &&
            (type == 4 || type == 88)) {
            Repl r;
            r.hash = a;
            r.rig = uint8_t(rig);
            r.path = path;
            r.type = type;
            r.never = never_swap(path);
            r.fresh = fresh;
            g_repl.push_back(r);
            continue;
        }
        if (sscanf(line, "replace %llx %u %299[^\r\n]", &a, &rig, path) == 3 && (rig == 1 || rig == 2)) {
            Repl r;
            r.hash = a;
            r.rig = uint8_t(rig);
            r.path = path;
            r.never = never_swap(path);
            r.fresh = fresh;
            g_repl.push_back(r);
            continue;
        }
        if (sscanf(line, "%llx %llx %u", &a, &b, &rig) == 3 && (rig == 1 || rig == 2))
            g_converted.push_back(RigPair{a, b, uint8_t(rig)});
    }
    fclose(f);
    if (g_log)
        g_log("body fit: " + std::to_string(g_converted.size()) + " converted models and " +
              std::to_string(g_repl.size()) + " converted files listed in converted.txt");
}
namespace {
std::wstring g_reload_file;
std::mutex g_reload_mx;
std::vector<std::pair<std::string, bool>> g_add_lines;
} // namespace
// Parts are fitted one by one while esconvert runs: its lines (convert_live.txt) are added to the
// list as they come. A part already listed is marked fresh (its file was swapped: worn styles using it come off
// and on once the slot is free); a new one is added.
void body_fit_add_lines_later(std::vector<std::string> lines, bool renew)
{
    std::lock_guard<std::mutex> l(g_reload_mx);
    for (std::string& x : lines)
        g_add_lines.emplace_back(std::move(x), renew);
}
static bool parse_repl(const char* line, Repl& r)
{
    unsigned long long a = 0;
    unsigned rig = 0, type = 0;
    char path[300] = {};
    if (sscanf(line, "replacet %u %llx %u %299[^\r\n]", &type, &a, &rig, path) == 4 && (rig == 1 || rig == 2) &&
        (type == 4 || type == 88)) {
        r.type = type;
    } else if (sscanf(line, "replace %llx %u %299[^\r\n]", &a, &rig, path) == 3 && (rig == 1 || rig == 2)) {
        r.type = 4;
    } else {
        return false;
    }
    r.hash = a;
    r.rig = uint8_t(rig);
    r.path = path;
    r.never = never_swap(path);
    return true;
}
static std::vector<uint64_t> g_fresh_models; // Models fitted during a run (g_mx), for the per-style notice
static void add_lines_now(const std::vector<std::pair<std::string, bool>>& lines) // g_mx held
{
    std::unordered_map<uint64_t, size_t> at;
    at.reserve(g_repl.size() * 2);
    const auto key = [](uint64_t h, uint32_t type, uint8_t rig) { return h * 31 + uint64_t(type) * 4 + rig; };
    for (size_t i = 0; i < g_repl.size(); ++i)
        at[key(g_repl[i].hash, g_repl[i].type, g_repl[i].rig)] = i;
    size_t added = 0, renewed = 0;
    bool end_of_run = false;
    for (const auto& [x, renew] : lines) {
        end_of_run = end_of_run || !renew;
        Repl r;
        if (!parse_repl(x.c_str(), r))
            continue;
        r.fresh = true;
        const auto it = at.find(key(r.hash, r.type, r.rig));
        if (it != at.end() && !renew)
            continue; // the list at the end of a run: only what is still missing
        if (r.type == 4 && r.rig == g_rig && g_fresh_models.size() < 20000)
            g_fresh_models.push_back(r.hash);
        if (it == at.end()) {
            at[key(r.hash, r.type, r.rig)] = g_repl.size();
            g_repl.push_back(r);
            ++added;
        } else {
            Repl& o = g_repl[it->second];
            if (o.path != r.path && !o.ours) {
                o.path = r.path;
                o.raw = 0xFFFF;
                g_model_repl_size = SIZE_MAX; // the model a strand part belongs to follows its file name
                g_repl_stems_n = size_t(-1);
            }
            o.failed = false;
            o.fresh = true;
            ++renewed;
        }
    }
    // dev.191: a running conversion hands over files every two seconds, which was a line every two seconds for
    // hours: the counts are summed and written at most once a minute, and at the end of a run.
    static size_t added_sum = 0, renewed_sum = 0;
    static ULONGLONG last_line_ms = 0;
    added_sum += added;
    renewed_sum += renewed;
    const ULONGLONG now = GetTickCount64();
    if (g_log && (added_sum || renewed_sum) && (end_of_run || now - last_line_ms >= 60000)) {
        g_log("body fit: " + std::to_string(added_sum) + " newly fitted files added, " + std::to_string(renewed_sum) +
              " renewed (" + (end_of_run ? "end of a conversion run" : "conversion running, sum of the last minute") +
              ")");
        added_sum = renewed_sum = 0;
        last_line_ms = now;
    }
}
void body_fit_reload_converted_later(const std::wstring& file)
{
    std::lock_guard<std::mutex> l(g_reload_mx);
    g_reload_file = file;
}
void body_fit_set(bool on)
{
    if (on && !g_base)
        return; // the game's code did not pass the check at the start
    if (on && !g_on)
        body_fit_guard_clear_pause();
    g_on = on;
}
bool body_fit_list_skipped() { return g_list_skipped; }
std::vector<uint64_t> body_fit_take_missing_models()
{
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    std::vector<uint64_t> out;
    if (l.owns_lock())
        out.swap(g_missing_models);
    return out;
}
// Every part model of every kit in store 0, for esconvert (--kitmodels): styles whose models are not in
// the shipped list (unnamed in the name list, NPC kits the mod found later) get converted too; esconvert reads the
// real name out of each model file. Returns the number of models written.
// 0.32.338 (Nico: how do I know a style is done?): worn styles and the one looked at in the shop whose models were
// fitted since the last call: (kit, worn)
std::vector<std::pair<uint32_t, bool>> body_fit_take_fresh_styles()
{
    std::vector<uint64_t> fresh;
    std::vector<uint32_t> own;
    {
        std::lock_guard<std::mutex> l(g_mx);
        fresh.swap(g_fresh_models);
        own = g_need_kept_own;
    }
    std::vector<std::pair<uint32_t, bool>> out;
    if (fresh.empty())
        return out;
    std::sort(fresh.begin(), fresh.end());
    const auto has = [&](uint32_t kit) {
        for (uint64_t m : body_fit_kit_models(kit))
            if (std::binary_search(fresh.begin(), fresh.end(), m))
                return true;
        return false;
    };
    for (uint32_t k : own)
        if (has(k))
            out.emplace_back(k, true);
    const std::vector<uint32_t> prev = body_fit_last_previewed();
    if (!prev.empty() && std::find(own.begin(), own.end(), prev.front()) == own.end() && has(prev.front()))
        out.emplace_back(prev.front(), false);
    return out;
}
size_t body_fit_kit_store_size()
{
    if (!g_base)
        return 0;
    std::unordered_map<uint32_t, uintptr_t> index;
    build_index_into(index);
    return index.size();
}
// A kit record's parts (count and array); a record without parts of its own has those of its base kit (up to 3
// deep). kit_rec(kit) answers a kit's record, 0 when unknown.
template <typename Lookup>
void parts_of_kit_record(uintptr_t rec, Lookup&& kit_rec, uint32_t& cnt, uintptr_t& pp)
{
    for (int depth = 0; depth < 4; ++depth) {
        if (!rd(rec + 8, cnt) || !rd(rec + 0x10, pp))
            break;
        uint32_t base = 0;
        if ((cnt && pp) || !rd(rec + 4, base) || !base)
            break;
        const uintptr_t b = kit_rec(base);
        if (!b)
            break;
        rec = b;
    }
}

namespace {
void build_model_repl();
void kit_parts_learn(uint32_t kit, uintptr_t rec);
} // namespace
size_t body_fit_dump_kit_models(const std::wstring& path)
{
    if (!g_base)
        return 0;
    std::unordered_map<uint32_t, uintptr_t> index;
    build_index_into(index);
    auto kit_rec = [&](uint32_t k) -> uintptr_t {
        const auto it = index.find(k);
        return it == index.end() ? 0 : it->second;
    };
    // model -> (a kit using it, whether that kit is one of the mod's styles); variants take their base kit's parts
    std::unordered_map<uint64_t, std::pair<uint32_t, bool>> models;
    for (const auto& [kit, rec0] : index) {
        AppearanceItem it{};
        const bool mine = describe_style(kit, it);
        uintptr_t rec = rec0;
        uint32_t cnt = 0;
        uintptr_t pp = 0;
        parts_of_kit_record(rec, kit_rec, cnt, pp);
        if (!pp || !cnt || cnt > 32)
            continue;
        for (uint32_t i = 0; i < cnt; ++i) {
            uint64_t m = 0;
            if (!rd(pp + size_t(i) * 184 + 8, m) || !m)
                continue;
            auto [e, fresh] = models.emplace(m, std::make_pair(kit, mine));
            if (!fresh && mine && !e->second.second)
                e->second = {kit, true};
        }
    }
    {
        // every kit in the store now: its fitted part models are known for later looks (kit_parts_learn)
        std::lock_guard<std::mutex> l(g_mx);
        if (g_model_repl_size != g_repl.size())
            build_model_repl();
        if (!g_repl.empty())
            for (const auto& [kit, rec] : index)
                kit_parts_learn(kit, rec);
    }
    FILE* f = open_new_version(path);
    if (!f)
        return 0;
    fputs("# <part model> <kit> <m = one of the mod's styles> (ExtendedShops for esconvert --kitmodels)\n", f);
    for (const auto& [m, k] : models)
        fprintf(f, "%016llX %08X %s\n", (unsigned long long)m, k.first, k.second ? "m" : "-");
    put_new_version(f, path);
    return models.size();
}
// Which kits bring their own lashes (1) / brows (2): the model of the first record with parts (variants
// through their base kit), looked up in kFacePartModels. Kit records do not change: one answer per kit, cached.
std::vector<uint8_t> body_fit_face_parts(const std::vector<uint32_t>& kits)
{
    static std::mutex mx;
    static std::unordered_map<uint32_t, uint8_t> cache;
    static std::unordered_map<uint64_t, uint8_t> models;
    std::vector<uint8_t> out(kits.size(), 0);
    if (!g_base)
        return out;
    std::lock_guard<std::mutex> l(mx);
    if (models.empty())
        for (const FacePartModel& f : kFacePartModels)
            models[f.model] = f.flag;
    KitLookup kit_rec;
    for (size_t i = 0; i < kits.size(); ++i) {
        const auto c = cache.find(kits[i]);
        if (c != cache.end()) {
            out[i] = c->second;
            continue;
        }
        uintptr_t rec = kit_rec(kits[i]);
        if (!rec)
            continue; // not in the store now: asked again next time
        uint8_t flag = 0;
        for (int depth = 0; depth < 4 && rec; ++depth) {
            uint32_t cnt = 0, base = 0;
            uintptr_t pp = 0;
            if (!rd(rec + 8, cnt) || !rd(rec + 0x10, pp))
                break;
            if (cnt && pp) {
                for (uint32_t j = 0; j < cnt && j < 16; ++j) {
                    uint64_t m = 0;
                    if (rd(pp + size_t(j) * 184 + 8, m) && m)
                        if (const auto f = models.find(m); f != models.end())
                            flag |= f->second;
                }
                break;
            }
            if (!rd(rec + 4, base) || !base)
                break;
            rec = kit_rec(base);
        }
        if (cache.size() < 20000)
            cache[kits[i]] = flag;
        out[i] = flag;
    }
    return out;
}
// The part models of one kit (a style reported in a shop), variants through their base kit; no lock
std::vector<uint64_t> body_fit_kit_models(uint32_t kit)
{
    std::vector<uint64_t> out;
    if (!g_base)
        return out;
    KitLookup kit_rec;
    uintptr_t rec = kit_rec(kit);
    if (!rec) {
        // Asked for every style of a roll or a list, most of them unloaded on purpose (NPC styles come on demand):
        // research only, once per kit and as a Debug line. dev.53: the hair warm-up after a start asks for ~1000
        // hairstyles again every few minutes, ~25 lines a second that filled the Status tab (Nico 2026-12-15).
        static std::mutex told_mx;
        static std::unordered_set<uint32_t> told;
        bool first = false;
        {
            std::lock_guard<std::mutex> l(told_mx);
            first = told.size() < 20000 && told.insert(kit).second;
        }
        if (g_log && dev_triggers() && first) {
            char line[120];
            snprintf(line, sizeof line, "dev: body fit: kit %08X is not in the kit store", kit);
            g_log(line);
        }
        return out;
    }
    uint32_t cnt = 0;
    uintptr_t pp = 0;
    parts_of_kit_record(rec, kit_rec, cnt, pp);
    if (!pp || !cnt || cnt > 32) {
        if (g_log) {
            char line[120];
            snprintf(line, sizeof line, "body fit: kit %08X has no parts (count %u)", kit, cnt);
            g_log(line);
        }
        return out;
    }
    for (uint32_t i = 0; i < cnt; ++i) {
        uint64_t m = 0;
        if (rd(pp + size_t(i) * 184 + 8, m) && m && std::find(out.begin(), out.end(), m) == out.end())
            out.push_back(m);
    }
    return out;
}
// How many part models a kit draws (variants through their base kit), -1 while it is not in the kit store. Kit
// records do not change: one answer per kit, cached. Quiet: asked by ticks.
int body_fit_kit_model_count(uint32_t kit)
{
    static std::mutex mx;
    static std::unordered_map<uint32_t, int> cache;
    if (!g_base)
        return -1;
    std::lock_guard<std::mutex> l(mx);
    if (const auto c = cache.find(kit); c != cache.end())
        return c->second;
    KitLookup kit_rec;
    const uintptr_t rec = kit_rec(kit);
    if (!rec)
        return -1;
    uint32_t cnt = 0;
    uintptr_t pp = 0;
    parts_of_kit_record(rec, kit_rec, cnt, pp);
    int models = 0;
    if (pp && cnt && cnt <= 32)
        for (uint32_t i = 0; i < cnt; ++i) {
            uint64_t m = 0;
            if (rd(pp + size_t(i) * 184 + 8, m) && m)
                ++models;
        }
    if (cache.size() < 20000)
        cache[kit] = models;
    return models;
}
bool body_fit_kit_property(uint32_t kit, uint32_t key, uint32_t& value)
{
    if (!g_base)
        return false;
    const uintptr_t rec = KitLookup()(kit);
    if (!rec)
        return false;
    uintptr_t props = 0;
    uint16_t n = 0;
    if (!rd(rec + 0x30, props) || !rd(rec + 0x38, n) || !props || !n || n > 64)
        return false;
    for (uint16_t i = 0; i < n; ++i) {
        const uintptr_t e = props + size_t(i) * 24;
        uint32_t k = 0, c = 0;
        uintptr_t v = 0;
        if (!rd(e, k) || k != key)
            continue;
        if (!rd(e + 8, c) || !rd(e + 16, v) || !c || c > 16 || !v)
            return false;
        return rd(v, value);
    }
    return false;
}
namespace {
std::mutex g_prev_mx;
std::vector<std::pair<uint32_t, uint64_t>> g_prev_times;
} // namespace
static std::atomic<uint32_t> g_last_stuck_kit{0}; // see body_fit_stuck_kits
static std::atomic<uint64_t> g_last_stuck_ms{0};
std::vector<uint32_t> body_fit_last_previewed()
{
    std::lock_guard<std::mutex> l(g_prev_mx);
    std::vector<uint32_t> out;
    if (g_prev_times.empty())
        return out;
    // bursts (inserts less than 150 ms apart) of the last 60 s, newest last
    std::vector<std::vector<uint32_t>> bursts;
    const uint64_t now = GetTickCount64();
    for (size_t i = 0; i < g_prev_times.size(); ++i) {
        if (g_prev_times[i].second + 60000 < now)
            continue;
        if (bursts.empty() || i == 0 || g_prev_times[i].second - g_prev_times[i - 1].second > 150)
            bursts.emplace_back();
        bursts.back().push_back(g_prev_times[i].first);
    }
    if (bursts.empty())
        return out;
    // The shop also previews the plain worn look (Nico 23:16: report found only worn kits). Kits in most
    // bursts are the worn look; the newest burst that starts with something else starts with the tile looked at.
    std::unordered_map<uint32_t, int> seen;
    for (const auto& b : bursts) {
        std::unordered_set<uint32_t> once(b.begin(), b.end());
        for (uint32_t k : once)
            ++seen[k];
    }
    const int n = int(bursts.size());
    const auto worn = [&](uint32_t k) { return n >= 3 && seen[k] * 10 >= n * 6; };
    for (size_t bi = bursts.size(); bi-- > 0;) {
        const auto& b = bursts[bi];
        if (b.empty() || worn(b[0]))
            continue;
        for (uint32_t k : b)
            if (!worn(k) && std::find(out.begin(), out.end(), k) == out.end())
                out.push_back(k);
        break;
    }
    for (uint32_t k : bursts.back()) // then the newest burst as it is (a worn style looked at)
        if (std::find(out.begin(), out.end(), k) == out.end())
            out.push_back(k);
    // A worn style taken off the preview for its slots in the last 60 s is what the player sees broken
    if (const uint32_t held = g_last_stuck_kit.load(std::memory_order_relaxed);
        held && now - g_last_stuck_ms.load(std::memory_order_relaxed) < 60000) {
        out.erase(std::remove(out.begin(), out.end(), held), out.end());
        out.insert(out.begin(), held);
    }
    return out;
}
void body_fit_material_test(bool on)
{
    g_material = on;
    std::lock_guard<std::mutex> l(g_mx);
    undo_all(); // the next tick fits again, with or without the material
}
void body_fit_shutdown()
{
    g_tick_running.store(true, std::memory_order_relaxed);
    std::lock_guard<std::mutex> l(g_mx);
    undo_all();
    g_repl_cursor = 0;
    repl_tick(0, 0); // slots that are not in use get their own files back (all at once, no time limit)
    body_fit_guard_clean_end();
}
// After a character switch, slots the new character's own styles hold (both wore the same hair) keep
// the file converted for the other body: Lucia showed Jason's raised hair tie / a box above her head (Nico 19:18).
// These worn kits must come off until the slots are free; repl_tick then gives the slots their own files back.
std::string stem_of(const std::string& path)
{
    std::string n = path.substr(path.find_last_of('\\') + 1);
    n = n.substr(0, n.find('.'));
    if (const size_t pl = n.find('+'); pl != std::string::npos)
        n.resize(pl);
    return n;
}
// The Repl entries (models and their strand parts) of a list of kits. 1.1.3-dev.251: through the model index and the
// sorted stems; it walked all ~13,700 lines once per part and again per line with a new string each, ~9 ms every
// 5 s for the other character's styles (tick step "look: body fit lists, shop ped").
std::unordered_set<size_t> repl_of_kits(const std::vector<uint32_t>& kits, int rig)
{
    std::unordered_set<size_t> out;
    std::vector<std::string> bases;
    const auto add_base = [&](uint64_t m, int slot_rig) {
        if (const std::vector<uint32_t>* slots = repl_slots_of(m, slot_rig))
            for (uint32_t q : *slots) {
                const Repl& r = g_repl[q];
                if (r.type != 4)
                    continue;
                std::string base = stem_of(r.path);
                if (base.size() > 5 && base.compare(base.size() - 5, 5, "_full") == 0)
                    base.resize(base.size() - 5);
                bases.push_back(std::move(base));
            }
    };
    for (uint32_t kit : kits) {
        const uintptr_t rec = kit_record(kit);
        uint32_t cnt = 0;
        uintptr_t pp = 0;
        if (!rec || !rd(rec + 8, cnt) || !rd(rec + 0x10, pp) || !pp)
            continue;
        for (uint32_t i = 0; i < cnt && i < 16; ++i) {
            uint64_t m = 0;
            if (!rd(pp + size_t(i) * 184 + 8, m) || !m)
                continue;
            if (rig)
                add_base(m, rig);
            else
                for (int any = 1; any <= 2; ++any) // the list has bodies 1 and 2 only
                    add_base(m, any);
        }
    }
    if (bases.empty())
        return out;
    if (g_repl_stems_n != g_repl.size()) {
        g_repl_stems_n = g_repl.size();
        g_repl_stems.clear();
        g_repl_stems.reserve(g_repl.size());
        for (size_t q = 0; q < g_repl.size(); ++q)
            g_repl_stems.emplace_back(stem_of(g_repl[q].path), uint32_t(q));
        std::sort(g_repl_stems.begin(), g_repl_stems.end());
    }
    for (const std::string& b : bases)
        for (auto it = std::lower_bound(g_repl_stems.begin(), g_repl_stems.end(), std::make_pair(b, uint32_t(0)));
             it != g_repl_stems.end() && it->first.compare(0, b.size(), b) == 0; ++it)
            if (!rig || g_repl[it->second].rig == rig)
                out.insert(it->second);
    return out;
}
namespace {
bool g_comp_refit = false;
// g_mx held. A model has one slot for everyone: a model the played character keeps, wears or looks at in a shop
// stays with the played character's file, also when the other character keeps the same kit. 1.1.0-dev.120 (Nico
// 15:25 local 12-15): only the played character's KEPT styles counted; Jason's own game hairstyle (French Crop
// A0803A27, put on by Remove Mod Hairstyles) is not kept, Lucia keeps the same kit, so its slot streamed the file
// fitted to her head and Jason wore that.
std::unordered_set<uint64_t> models_the_played_character_needs()
{
    std::vector<uint32_t> kits = g_need_kept_own;
    kits.insert(kits.end(), g_need_worn.begin(), g_need_worn.end());
    for (const auto& [kit, at] : g_need_prev)
        kits.push_back(kit);
    std::unordered_set<uint64_t> out;
    for (size_t q : repl_of_kits(kits, 0))
        out.insert(g_repl[q].hash);
    return out;
}
size_t drop_models_the_played_character_needs(std::unordered_set<size_t>& comp)
{
    if (comp.empty())
        return 0;
    const std::unordered_set<uint64_t> mine = models_the_played_character_needs();
    return std::erase_if(comp, [&](size_t q) { return mine.count(g_repl[q].hash) != 0; });
}
// g_mx held: the played character just put on or looked at a kit; slots it shares with the other character's
// styles go back to the played character's file at once (not only at the next 5 s companion update)
void give_shared_slots_to_played_character(uint32_t kit, const std::unordered_set<uint64_t>* models = nullptr)
{
    if (g_comp.empty())
        return;
    // 1.1.0-dev.125 (Nico 2026-12-15 16:26: the barber lagged going from tile to tile; dev.124 hook times: 2.2 ms per
    // kit the shop puts into a look): at a preview only the looked-at kit's models are new. Working out the models of
    // every kept, worn and previewed kit of the session ran at each of the ~65 kits of each look.
    const size_t n = models ? std::erase_if(g_comp, [&](size_t q) { return models->count(g_repl[q].hash) != 0; })
                            : drop_models_the_played_character_needs(g_comp);
    if (!n)
        return;
    g_pass_redo = true;
    if (g_log) {
        char which[32] = "";
        if (kit)
            std::snprintf(which, sizeof which, " (kit %08X)", kit);
        char line[240];
        std::snprintf(
            line, sizeof line,
            "body fit: %zu parts the other character's styles share with the played character's look%s stream "
            "the played character's files",
            n, which);
        g_log(line);
    }
}
} // namespace
bool body_fit_companion_refit()
{
    std::lock_guard<std::mutex> l(g_mx);
    const bool r = g_comp_refit;
    g_comp_refit = false;
    return r;
}
void body_fit_set_companion_kits(const std::vector<uint32_t>& other, const std::vector<uint32_t>& own)
{
    std::lock_guard<std::mutex> l(g_mx);
    if (!g_base || g_repl.empty()) {
        g_comp.clear();
        return;
    }
    if (!g_rig)
        return; // The set read from needed_models.txt at the start stays until the body is known
    if (g_need_kept_own != own || g_need_kept_other != other) {
        g_need_kept_own = own;
        g_need_kept_other = other;
        need_rebuild();
    }
    const int other_rig = g_rig == 1 ? 2 : 1;
    std::unordered_set<size_t> comp = repl_of_kits(other, other_rig);
    drop_models_the_played_character_needs(comp);
    // The other character's kits made for the played body (Jason's female box braids 8722E103 while
    // Lucia is played): their parts follow their own body too (hidden head poly of the other body), once their
    // slots stream that character's files
    g_comp_refit = false;
    if (!comp.empty()) {
        bool indexed = false;
        for (uint32_t kit : other) {
            bool has = false;
            for (size_t q : repl_of_kits({kit}, other_rig))
                if (comp.count(q) && g_repl[q].ours) {
                    has = true;
                    break;
                }
            if (!has)
                continue;
            if (!indexed) {
                build_index();
                indexed = true;
            }
            const std::unordered_set<size_t> keep = g_comp;
            g_comp = comp; // replaced_now() of the other body reads it
            if (fit_kit(kit, other_rig) > 0)
                g_comp_refit = true;
            g_comp = keep;
        }
    }
    if (comp.size() != g_comp.size() && g_log) {
        char line[160];
        std::snprintf(line, sizeof line,
                      "body fit: %zu parts of the other character's kept styles stream the files converted for that "
                      "character (companion)",
                      comp.size());
        g_log(line);
    }
    g_comp = std::move(comp);
}
// A Repl holds a worn style back: converted for the other body (switch), or fresh from a conversion that ended
// in game while the game still has the slot loaded with the old shape (0.32.203).
namespace {
std::vector<size_t> g_stuck_idx;
}
bool repl_holds(const Repl& r)
{
    if (r.ours && r.rig != g_rig)
        return !g_comp.count(size_t(&r - g_repl.data()));
    // Also a slot that should stream the converted file but never got it because the game loaded it
    // first (worn at the game start: Nico 23:30, NPC beard 2's mustache kept the old shape for good)
    if ((!r.fresh && r.ours) || r.rig != g_rig || r.failed || r.never || !needed(size_t(&r - g_repl.data())))
        return false;
    const uint32_t str = str_of(r.hash, r.type);
    return str != 0xFFFFFFFF && slot_loaded(str);
}
// The worn style last found holding a slot of the wrong shape. A report in the shop named the tile
// before it (Nico 19:05, NPC Hairstyle 559 = AC80C910 worn, report took BA178A12): the held style had just been
// taken off the preview, so it was in no preview burst.
std::vector<uint32_t> body_fit_stuck_kits(EntityHandle ped)
{
    std::vector<uint32_t> out;
    std::lock_guard<std::mutex> l(g_mx);
    g_stuck_idx.clear();
    if (!g_base || g_repl.empty() || !g_rig)
        return out;
    std::vector<size_t> flagged;
    for (size_t q = 0; q < g_repl.size(); ++q) {
        const Repl& r = g_repl[q];
        if ((r.ours && r.rig != g_rig && !g_comp.count(q)) ||
            ((r.fresh || !r.ours) && r.rig == g_rig && !r.failed && !r.never))
            flagged.push_back(q);
    }
    if (flagged.empty())
        return out;
    std::vector<std::string> fstem;
    fstem.reserve(flagged.size());
    for (size_t q : flagged)
        fstem.push_back(stem_of(g_repl[q].path));
    std::vector<uint32_t> kits, parts;
    if (!ped_worn_kits(ped, kits, parts))
        return out;
    for (uint32_t kit : kits) {
        const uintptr_t rec = kit_record(kit);
        uint32_t cnt = 0;
        uintptr_t pp = 0;
        if (!rec || !rd(rec + 8, cnt) || !rd(rec + 0x10, pp) || !pp)
            continue;
        bool hit = false;
        for (uint32_t i = 0; i < cnt && i < 16; ++i) {
            uint64_t m = 0;
            if (!rd(pp + size_t(i) * 184 + 8, m))
                continue;
            for (const Repl& r : g_repl) {
                if (r.hash != m || r.type != 4)
                    continue;
                std::string base = stem_of(r.path);
                if (base.size() > 5 && base.compare(base.size() - 5, 5, "_full") == 0)
                    base.resize(base.size() - 5);
                // the model itself and its strand parts ("<base><suffix>")
                for (size_t fi = 0; fi < flagged.size(); ++fi) {
                    const size_t q = flagged[fi];
                    if (fstem[fi].compare(0, base.size(), base) != 0 || !repl_holds(g_repl[q]))
                        continue;
                    hit = true;
                    g_stuck_idx.push_back(q);
                }
                break;
            }
        }
        if (hit)
            out.push_back(kit);
    }
    if (!out.empty()) {
        g_last_stuck_kit.store(out[0], std::memory_order_relaxed);
        g_last_stuck_ms.store(GetTickCount64(), std::memory_order_relaxed);
    }
    return out;
}
bool body_fit_any_stuck()
{
    std::lock_guard<std::mutex> l(g_mx);
    for (size_t q = 0; q < g_repl.size(); ++q)
        if (g_repl[q].ours && g_repl[q].rig != g_rig && !g_comp.count(q))
            return true;
    for (size_t q : g_stuck_idx)
        if (q < g_repl.size() && repl_holds(g_repl[q]))
            return true;
    return false;
}

// The stuck slots as text for the log (first few model hashes), so a parking that still fails names them
std::string body_fit_stuck_text()
{
    std::lock_guard<std::mutex> l(g_mx);
    std::string out;
    int n = 0, shown = 0;
    for (size_t q : g_stuck_idx) {
        if (q >= g_repl.size() || !repl_holds(g_repl[q]))
            continue;
        ++n;
        if (shown < 4) {
            char w[40];
            snprintf(w, sizeof w, "%s%016llX/%u", shown ? " " : "", (unsigned long long)g_repl[q].hash, g_repl[q].type);
            out += w;
            ++shown;
        }
    }
    return std::to_string(n) + " slots" + (n ? ": " + out : std::string());
}
// The other character's ped standing by: kept styles whose slots should stream the file fitted for that
// character (g_comp) but are loaded with another shape (loaded before the swap, or the file was fitted anew)
namespace {
std::vector<size_t> g_cstuck_idx;
// The other character's style shares a model with what the played character needs (dropped from g_comp) and its
// slot is still loaded with the file fitted for the other character: that ped has to let go before the slot swaps
bool comp_shares(size_t q)
{
    if (q >= g_repl.size() || g_comp.count(q))
        return false;
    const Repl& r = g_repl[q];
    if (!r.ours || r.rig == g_rig || r.failed || r.never)
        return false;
    const uint32_t str = str_of(r.hash, r.type);
    return str != 0xFFFFFFFF && slot_loaded(str);
}
bool comp_holds(size_t q)
{
    if (comp_shares(q))
        return true;
    if (q >= g_repl.size() || !g_comp.count(q))
        return false;
    const Repl& r = g_repl[q];
    if (r.failed || r.never || (r.ours && !r.fresh))
        return false;
    const uint32_t str = str_of(r.hash, r.type);
    return str != 0xFFFFFFFF && slot_loaded(str);
}
} // namespace
std::vector<uint32_t> body_fit_companion_stuck_kits(const std::vector<uint32_t>& kits)
{
    std::vector<uint32_t> out;
    std::lock_guard<std::mutex> l(g_mx);
    g_cstuck_idx.clear();
    if (!g_base || g_repl.empty() || !g_rig)
        return out;
    bool any = false;
    for (size_t q : g_comp)
        if (comp_holds(q)) {
            any = true;
            break;
        }
    for (size_t q = 0; !any && q < g_repl.size(); ++q)
        any = g_repl[q].ours && g_repl[q].rig != g_rig && comp_shares(q);
    if (!any)
        return out; // the usual case, cheap
    const int other_rig = g_rig == 1 ? 2 : 1;
    for (uint32_t kit : kits) {
        bool hit = false;
        for (size_t q : repl_of_kits({kit}, other_rig))
            if (comp_holds(q)) {
                hit = true;
                g_cstuck_idx.push_back(q);
            }
        if (hit)
            out.push_back(kit);
    }
    return out;
}
bool body_fit_companion_shares_slots()
{
    std::lock_guard<std::mutex> l(g_mx);
    if (!g_base || g_repl.empty() || !g_rig)
        return false;
    for (size_t q = 0; q < g_repl.size(); ++q)
        if (g_repl[q].ours && g_repl[q].rig != g_rig && comp_shares(q))
            return true;
    return false;
}
bool body_fit_companion_any_stuck()
{
    std::lock_guard<std::mutex> l(g_mx);
    for (size_t q : g_cstuck_idx)
        if (comp_holds(q))
            return true;
    return false;
}

// Only the shop's own previews (kept_styles calls this after its "mod is dressing" check): the mod's
// re-dressing right after a preview made the worn look the "last preview" and the report named a worn kit
void body_fit_note_shop_preview(uint32_t kit)
{
    std::lock_guard<std::mutex> l(g_prev_mx);
    g_prev_times.emplace_back(kit, GetTickCount64());
    if (g_prev_times.size() > 2000)
        g_prev_times.erase(g_prev_times.begin(), g_prev_times.begin() + 1000);
}
// The slots of one kit (its models and their named strand parts) are brought to the played body's files
// right now, ahead of the pass over the whole list. Nico 17:53: after a switch to Jason "many hairstyles broken"
// (NPC Hairstyle 27, 141, 389, 592, 601, 708): the pass after the switch took 80 s and what was previewed in that
// time loaded half its parts from the files fitted for Lucia's head, and kept them while it stayed loaded.
namespace {
std::unordered_map<uint64_t, std::vector<uint32_t>> g_model_repl; // model -> its entries and its strand parts'
void build_model_repl()
{
    g_model_repl.clear();
    g_model_repl_size = g_repl.size();
    std::vector<std::pair<std::string, uint32_t>> stems;
    stems.reserve(g_repl.size());
    for (size_t q = 0; q < g_repl.size(); ++q)
        stems.emplace_back(stem_of(g_repl[q].path), uint32_t(q));
    std::sort(stems.begin(), stems.end());
    for (size_t q = 0; q < g_repl.size(); ++q) {
        const Repl& r = g_repl[q];
        if (r.type != 4)
            continue;
        std::string base = stem_of(r.path);
        if (base.size() > 5 && base.compare(base.size() - 5, 5, "_full") == 0)
            base.resize(base.size() - 5);
        std::vector<uint32_t>& list = g_model_repl[r.hash];
        list.push_back(uint32_t(q));
        if (base.size() < 8)
            continue;
        for (auto it = std::lower_bound(stems.begin(), stems.end(), std::make_pair(base, uint32_t(0)));
             it != stems.end() && it->first.compare(0, base.size(), base) == 0; ++it)
            if (it->second != q && g_repl[it->second].rig == r.rig)
                list.push_back(it->second);
    }
}
// g_mx held: whether the model and every strand part of it stream the file fitted for this body
bool all_parts_stream_converted(uint64_t model, int rig)
{
    if (g_model_repl_size != g_repl.size())
        build_model_repl();
    const auto it = g_model_repl.find(model);
    if (it == g_model_repl.end())
        return false;
    bool any = false;
    for (uint32_t q : it->second) {
        if (q >= g_repl.size() || g_repl[q].rig != rig)
            continue;
        if (!g_repl[q].ours)
            return false;
        any = true;
    }
    return any;
}
// g_mx held: calls fn(model, Repl index) for every part model of a kit record and of its base kits (up to 3) that
// has a converted file; fn returns true to stop.
template <typename Fn>
void each_repl_from(uintptr_t rec, Fn&& fn)
{
    for (int depth = 0; depth < 4 && rec; ++depth) {
        uint32_t base = 0, cnt = 0;
        uintptr_t parts = 0;
        if (!rd(rec + 4, base) || !rd(rec + 8, cnt) || !rd(rec + 0x10, parts))
            break;
        for (uint32_t i = 0; i < cnt && i < 16 && parts; ++i) {
            uint64_t m = 0;
            if (!rd(parts + size_t(i) * 184 + 8, m) || !m)
                continue;
            const auto it = g_model_repl.find(m);
            if (it == g_model_repl.end())
                continue;
            for (uint32_t q : it->second)
                if (q < g_repl.size() && fn(m, q))
                    return;
        }
        rec = base ? kit_record(base) : 0;
    }
}

// 1.1.0-dev.71: the part models of NPC styles, learned whenever a kit's record was read and kept in
// kit_parts.txt ("<kit> <model> ..."). A shop shows an NPC style before the NPC outfit that brings its kit is
// loaded: without the record the preview could not point the style's slots at the files fitted for the played
// body, then the outfit came and the game loaded the game's own files into them. Those slots stayed "in use by the
// game" while the shop showed the style, and every beard Lucia looked at after a switch sat 1-2 cm too high (log
// 2026-12-15 09:13: 0 of 13 slots of NPC beard 9690EA0F swapped, all held, nobody wearing them). With the learned
// list the slots are swapped at the first look, before the outfit's load reads them. kit_models.txt (written for
// esconvert at each conversion run) seeds it.
std::unordered_map<uint32_t, std::vector<uint64_t>> g_kit_parts;
bool g_kit_parts_read = false;
bool g_kit_parts_dirty = false;
uint64_t g_kit_parts_saved_at = 0;
void kit_parts_read()
{
    if (g_kit_parts_read || g_dir_utf8.empty())
        return;
    g_kit_parts_read = true;
    char line[600];
    if (FILE* f = fopen((g_dir_utf8 + "kit_models.txt").c_str(), "r")) {
        while (fgets(line, sizeof line, f)) {
            unsigned long long m = 0;
            unsigned k = 0;
            if (line[0] != '#' && sscanf(line, "%llx %x", &m, &k) == 2 && m && k) {
                std::vector<uint64_t>& v = g_kit_parts[k];
                if (std::find(v.begin(), v.end(), uint64_t(m)) == v.end() && v.size() < 32)
                    v.push_back(m);
            }
        }
        fclose(f);
    }
    if (FILE* f = fopen((g_dir_utf8 + "kit_parts.txt").c_str(), "r")) {
        while (fgets(line, sizeof line, f)) {
            unsigned k = 0;
            int used = 0;
            if (line[0] == '#' || sscanf(line, "%x%n", &k, &used) != 1 || !k)
                continue;
            std::vector<uint64_t> v;
            const char* at = line + used;
            unsigned long long m = 0;
            while (v.size() < 32 && sscanf(at, " %llx%n", &m, &used) == 1) {
                v.push_back(m);
                at += used;
            }
            if (!v.empty())
                g_kit_parts[k] = std::move(v); // the record read in game wins over the seed
        }
        fclose(f);
    }
}
void kit_parts_save()
{
    if (!g_kit_parts_dirty || g_dir_utf8.empty() || GetTickCount64() - g_kit_parts_saved_at < 10000)
        return;
    g_kit_parts_dirty = false;
    g_kit_parts_saved_at = GetTickCount64();
    if (FILE* f = open_new_version(g_dir_utf8 + "kit_parts.txt")) {
        fputs("# ExtendedShops: part models of styles with fitted files, learned in game (<kit> <model> ...)\n", f);
        for (const auto& [kit, models] : g_kit_parts) {
            fprintf(f, "%08X", kit);
            for (uint64_t m : models)
                fprintf(f, " %016llX", (unsigned long long)m);
            fputc('\n', f);
        }
        put_new_version(f, g_dir_utf8 + "kit_parts.txt");
    }
}
// g_mx held: the part models of a kit record and its base records that have fitted files, remembered for the kit
void kit_parts_learn(uint32_t kit, uintptr_t rec)
{
    std::vector<uint64_t> models;
    for (int depth = 0; depth < 4 && rec; ++depth) {
        uint32_t base = 0, cnt = 0;
        uintptr_t parts = 0;
        if (!rd(rec + 4, base) || !rd(rec + 8, cnt) || !rd(rec + 0x10, parts))
            break;
        for (uint32_t i = 0; i < cnt && i < 16 && parts; ++i) {
            uint64_t m = 0;
            if (rd(parts + size_t(i) * 184 + 8, m) && m && g_model_repl.count(m) &&
                std::find(models.begin(), models.end(), m) == models.end())
                models.push_back(m);
        }
        rec = base ? kit_record(base) : 0;
    }
    if (models.empty())
        return;
    kit_parts_read();
    std::vector<uint64_t>& known = g_kit_parts[kit];
    if (known != models) {
        known = std::move(models);
        g_kit_parts_dirty = true;
    }
}
// g_mx held: each_repl_from for a kit; a kit not in the kit store (its NPC outfit not loaded yet) through the part
// models learned earlier
template <typename Fn>
void each_repl_of_kit(uint32_t kit, uintptr_t rec, Fn&& fn)
{
    if (rec) {
        kit_parts_learn(kit, rec);
        each_repl_from(rec, fn);
        return;
    }
    kit_parts_read();
    const auto known = g_kit_parts.find(kit);
    if (known == g_kit_parts.end())
        return;
    for (uint64_t m : known->second) {
        const auto it = g_model_repl.find(m);
        if (it == g_model_repl.end())
            continue;
        for (uint32_t q : it->second)
            if (q < g_repl.size() && fn(m, q))
                return;
    }
}

// g_mx held, game thread. Returns how many slots changed.
int swap_kit_now(uint32_t kit)
{
    const int rig = g_rig;
    if (!g_base || !rig || g_repl.empty() || !kit)
        return 0;
    if (g_model_repl_size != g_repl.size())
        build_model_repl();
    static uint64_t indexed_at = 0;
    uintptr_t rec = kit_record(kit);
    if (!rec && GetTickCount64() - indexed_at > 1000) {
        indexed_at = GetTickCount64();
        build_index();
        rec = kit_record(kit);
    }
    const PassCount before = g_pass;
    const uint32_t evicted_before = g_evicted;
    const bool quiet = g_pass_quiet;
    g_pass_quiet = true;
    std::vector<size_t> busy_idx;
    g_busy_out = &busy_idx;
    each_repl_of_kit(kit, rec, [&](uint64_t, uint32_t q) {
        repl_one(q, rig);
        return false;
    });
    g_busy_out = nullptr;
    g_pass_quiet = quiet;
    flush_slots();
    const int on = g_pass.on - before.on, back = g_pass.back - before.back, busy = g_pass.busy - before.busy;
    static std::unordered_map<uint32_t, uint64_t> told;
    if (g_log && (on || back || busy) && told.size() < 4000) {
        uint64_t& at = told[kit];
        if (on || back || GetTickCount64() - at > 30000) {
            at = GetTickCount64();
            char line[220];
            std::snprintf(line, sizeof line,
                          "body fit: kit %08X shown: %d of its slots got the converted file first, %d their own again, "
                          "%d are in use by the game (old shape until it lets go), %u unloaded first",
                          kit, on, back, busy, g_evicted - evicted_before);
            g_log(line);
            if (!busy_idx.empty()) {
                char head[48];
                std::snprintf(head, sizeof head, "body fit: kit %08X slots in use:", kit);
                std::string list = head;
                for (size_t q : busy_idx) {
                    const Repl& r = g_repl[q];
                    list += " " + stem_of(r.path).substr(0, 60) + (r.ours ? " (r" : " (want r") +
                            std::to_string(r.rig) + ")";
                    if (list.size() > 200) {
                        g_log(list);
                        list = "body fit:   ";
                    }
                }
                g_log(list);
                g_busy_report = {kit, busy_idx};
            }
        }
    }
    return on + back;
}

// g_mx held: the Repl indices of a kit (its record and up to 3 base records) for one body
void need_add_kit(std::unordered_set<size_t>& out, uint32_t kit, int rig)
{
    if (!kit || !rig)
        return;
    if (g_model_repl_size != g_repl.size())
        build_model_repl();
    uintptr_t rec = kit_record(kit);
    each_repl_of_kit(kit, rec, [&](uint64_t, uint32_t q) {
        if (g_repl[q].rig == rig)
            out.insert(q);
        return false;
    });
}
void need_save()
{
    if (!g_need_dirty || g_dir_utf8.empty() || GetTickCount64() - g_need_saved_at < 10000)
        return;
    g_need_dirty = false;
    g_need_saved_at = GetTickCount64();
    if (FILE* f = open_new_version(g_dir_utf8 + "needed_models.txt")) {
        fputs("# ExtendedShops: converted slots the characters' styles use (read at the next game start)\n", f);
        for (size_t q : g_need)
            if (q < g_repl.size())
                fprintf(f, "%u %016llX %u\n", g_repl[q].type, (unsigned long long)g_repl[q].hash,
                        unsigned(g_repl[q].rig));
        put_new_version(f, g_dir_utf8 + "needed_models.txt");
    }
}
// g_mx held: the wanted set from the worn, kept and previewed kits
void need_rebuild()
{
    if (!g_rig || g_repl.empty())
        return;
    const int other = g_rig == 1 ? 2 : 1;
    std::unordered_set<size_t> out;
    for (uint32_t k : g_need_worn)
        need_add_kit(out, k, g_rig);
    for (uint32_t k : g_need_kept_own)
        need_add_kit(out, k, g_rig);
    for (uint32_t k : g_need_kept_other) // ready for a switch (the companion streams them through g_comp)
        need_add_kit(out, k, other);
    const uint64_t now = GetTickCount64();
    for (auto it = g_need_prev.begin(); it != g_need_prev.end();) {
        if (now - it->second > 180000) {
            it = g_need_prev.erase(it);
            continue;
        }
        need_add_kit(out, it->first, g_rig);
        ++it;
    }
    if (g_need_ready && out == g_need)
        return;
    if (g_log) {
        char line[200];
        std::snprintf(line, sizeof line,
                      "body fit: %zu converted slots in use by the characters' styles (all other slots keep the game's "
                      "own files for NPCs)",
                      out.size());
        g_log(line);
    }
    g_need = std::move(out);
    g_need_ready = true;
    g_need_dirty = true;
    g_pass_redo = true; // a pass now: newly wanted slots on, the rest back
}
// g_mx held, game start: the list saved last session (before the player's kits can be read)
void need_load_saved(int played_rig)
{
    if (g_need_ready || g_repl.empty())
        return;
    FILE* f = fopen((g_dir_utf8 + "needed_models.txt").c_str(), "r");
    if (!f) {
        // 1.0.22: no list from a last session (first start after a conversion finished, the file deleted ...):
        // nothing is wanted until the player's kits are read in game (need_rebuild). Wanting every listed slot
        // of the body instead pointed 6179 slots at converted files in the loading screen, and the game crashed
        // right after, as it streamed the first look (outside report 2026-12-14, Vodka 0.7.2, Lucia, 1.0.21).
        g_need.clear();
        g_need_ready = true;
        if (g_log)
            g_log("body fit: no needed_models.txt from a last session: no converted slot is switched before the "
                  "player is in the game (the worn styles' slots follow then)");
        return;
    }
    std::unordered_map<uint64_t, size_t> at;
    at.reserve(g_repl.size() * 2);
    for (size_t q = 0; q < g_repl.size(); ++q)
        at[g_repl[q].hash * 31 + uint64_t(g_repl[q].type) * 4 + g_repl[q].rig] = q;
    char line[128];
    std::unordered_set<size_t> out;
    while (fgets(line, sizeof line, f)) {
        unsigned type = 0, rig = 0;
        unsigned long long h = 0;
        if (line[0] == '#' || sscanf(line, "%u %llx %u", &type, &h, &rig) != 3)
            continue;
        const auto it = at.find(uint64_t(h) * 31 + uint64_t(type) * 4 + rig);
        if (it != at.end())
            out.insert(it->second);
    }
    fclose(f);
    // The other character's kept styles (lines of the other body) stream their own converted files for
    // the ped standing by, from the start too (g_comp was only known 5 s into the game: their look was loaded by
    // then). Not a model the played character needs as well.
    if (played_rig && g_comp.empty()) {
        std::unordered_set<uint64_t> mine;
        for (size_t q : out)
            if (g_repl[q].rig == played_rig)
                mine.insert(g_repl[q].hash * 131 + g_repl[q].type);
        for (size_t q : out)
            if (g_repl[q].rig != played_rig && !mine.count(g_repl[q].hash * 131 + g_repl[q].type))
                g_comp.insert(q);
    }
    g_need = std::move(out);
    g_need_ready = true;
    if (g_log) {
        char l2[160];
        std::snprintf(l2, sizeof l2, "body fit: %zu converted slots of the last session's styles wanted at the start",
                      g_need.size());
        g_log(l2);
    }
}
} // namespace

// 1.1.0-dev.183: the shop is left. Its previews kept their slots on the played character's files for 180 s, so NPCs
// that let go of a style for the barber's priority could not get it back (log 2026-12-15 21:00:54: three kits
// "stay off ... fitted for the played character" though none was bought). A bought style is kept and worn: its slots
// stay wanted through those lists.
size_t body_fit_forget_shop_previews()
{
    std::lock_guard<std::mutex> l(g_mx);
    const size_t n = g_need_prev.size();
    g_need_prev.clear();
    need_rebuild();
    return n;
}

void body_fit_on_preview(uint32_t kit)
{
    std::lock_guard<std::mutex> l(g_mx);
    // 1.1.3-dev.252: while a look waits for a style's outfit the shop fills it again every frame, ~80 kits a frame
    // (3,700 a second, 167 ms a second in the mod's part, Vodka 2026-12-16 07:43:53). A kit handled in the last
    // 250 ms is left as it is; the first preview of a kit and the tick's passes do the work.
    {
        static std::unordered_map<uint32_t, uint64_t> handled;
        const uint64_t now = GetTickCount64();
        uint64_t& at = handled[kit];
        if (at && now - at < 250)
            return;
        at = now;
        if (handled.size() > 8192)
            handled.clear();
    }
    if (g_rig && g_need_ready) {
        // Wanted before the swap (repl_one only swaps wanted slots). Asked at every preview, not only the first:
        // a shop often shows a style before its NPC outfit brought the kit, and then its record (so its models) is
        // not there yet; the kit was marked as previewed and stayed unwanted, the bought style got the old shape
        // and was parked (log 10:31:02 looked at, 10:31:04 came, 10:31:21 "13 are in use by the game").
        g_need_prev[kit] = GetTickCount64();
        const size_t before = g_need.size();
        need_add_kit(g_need, kit, g_rig);
        if (g_need.size() != before)
            g_need_dirty = true;
        if (!g_comp.empty()) {
            std::unordered_set<uint64_t> models;
            each_repl_of_kit(kit, kit_record(kit), [&](uint64_t, uint32_t q) {
                models.insert(g_repl[q].hash);
                return false;
            });
            if (!models.empty())
                give_shared_slots_to_played_character(kit, &models);
        }
    }
    swap_kit_now(kit);
    // Fitted here, while the shop builds the preview and before the look loads: a stand-in fitted only in the next
    // tick came after the load, the wrong brows showed until something dressed the preview again (Nico 2026-12-15
    // 16:44 "they correct themselves after a while, not at once"). The tick still dresses a worn kit again.
    if (g_rig && g_base && kit && !g_done.count(kit)) {
        // dev.182: the index is made anew at most every 250 ms here. A tab switch puts ~1,350 kits into previews
        // (Vodka 2026-12-15 21:02:17: 25 ms in the mod's part); every kit whose outfit had not brought it yet walked
        // the whole kit store again. A kit still missing is queued, and the tick fits it with a fresh index.
        static uint64_t indexed_at = 0;
        if (!kit_record(kit) && GetTickCount64() - indexed_at >= 250) {
            indexed_at = GetTickCount64();
            build_index();
        }
        if (kit_record(kit)) {
            g_done.insert(kit);
            if (fit_kit(kit, g_rig) > 0 && g_preview_fitted.size() < 64)
                g_preview_fitted.push_back(kit); // if the player wears it too, the tick dresses the player again
            return;
        }
    }
    if (g_preview_queue.size() < 64)
        g_preview_queue.push_back(kit);
}

// The worn kits are fitted here, in the dressing that is about to load the look, instead of in the tick after it:
// the kits whose parts changed come back so the same load puts them on with the new models. Without it they
// were found a second after the load, waited six more seconds for quiet and were taken off and put on again
// in a second load (dev.57, 2026-12-15 08:25: load at :08, fitted at :09, dressed again at :18).
std::vector<uint32_t> body_fit_fit_worn_now(const std::vector<uint32_t>& kits)
{
    std::vector<uint32_t> changed;
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_rig || !g_base || kits.empty())
        return changed;
    bool indexed = false;
    for (uint32_t kit : kits) {
        if (!kit || g_done.count(kit))
            continue;
        if (!indexed) {
            build_index();
            indexed = true;
        }
        g_done.insert(kit);
        g_fit_before.erase(kit); // dressed in this load: nothing to compare with later
        if (fit_kit(kit, g_rig) > 0)
            changed.push_back(kit);
    }
    if (!changed.empty() && g_log) {
        std::string line = "body fit: worn kits fitted before the look loads:";
        char b[12];
        for (uint32_t k : changed) {
            snprintf(b, sizeof b, " %08X", k);
            line += b;
        }
        g_log(line);
    }
    return changed;
}

namespace {
int& last_body_rig()
{
    static int last_rig = -1;
    if (last_rig < 0) {
        last_rig = 0;
        if (FILE* f = fopen((g_dir_utf8 + "last_body.txt").c_str(), "r")) {
            if (fscanf(f, "%d", &last_rig) != 1 || last_rig < 0 || last_rig > 2)
                last_rig = 0;
            fclose(f);
        }
    }
    return last_rig;
}
} // namespace

// body_fit_tick runs only once the player stands in the world (kept_styles returns early during loading
// screens), so the "converted files on before the models stream in" step of 0.32.128 never ran at a game start:
// the player's styles loaded the game's own files in the loading screen and kept them (slot loaded, never swapped;
// three parking tries, "some slots still busy"). This runs every tick from the plugin start, also in loading
// screens, until a body is known: the slots of the body played last point at the converted files before the
// first look is streamed. Called only while a loading screen shows (the streaming system is up then, and a longer
// time budget per tick freezes nothing the player sees).
void body_fit_early_tick(double dt)
{
    std::lock_guard<std::mutex> l(g_mx);
    if (g_rig || !g_on || !g_base || g_repl.empty() || g_list_skipped)
        return;
    const int last_rig = last_body_rig();
    if (!last_rig)
        return;
    need_load_saved(last_rig);
    static uint64_t last_ms = 0; // real time (dt is one frame's time, this runs about twice a second)
    static bool told = false;
    const uint64_t now = GetTickCount64();
    if (now - last_ms < 1000 && !g_repl_cursor)
        return;
    last_ms = now;
    const bool on = repl_tick(last_rig, 250.0);
    if (!told && g_log && !g_repl_cursor) {
        told = true;
        g_log(std::string("body fit: converted files of the ") + (last_rig == 1 ? "female" : "male") +
              " body (played last) switched on before the first look loads" + (on ? "" : " (nothing to switch)"));
    }
}

// 0.32.352 / 0.32.360 (Nico 23:38: NPC Hairstyle 559 stayed the original male shape on Lucia even after a restart):
// the mod's tick only starts once the saved game is read and the player's look is ALREADY streamed (log: save read
// 23:38:48, first tick 23:39:01, "21 still in use by the game" in the very first pass), so body_fit_early_tick came
// too late. The game reads the save's inventory through the item definition lookup the mod hooks (native_hooks,
// on the game's own thread, before the look is streamed): from there the slots of the styles worn and kept last
// session (needed_models.txt, body from last_body.txt, the other character's too) are pointed at the converted
// files. Only until the mod's tick runs; only slots that are not loaded (no RemoveObject, nothing marked failed).
namespace {
std::atomic<bool> g_early_open{false};
void early_hook_pass()
{
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || g_rig || !g_on || !g_base || g_repl.empty() || g_list_skipped)
        return;
    const int last_rig = last_body_rig();
    if (!last_rig)
        return;
    uintptr_t inst = 0;
    if (!rd(g_base + 0x7BC7FC0, inst) || !inst)
        return; // streamer not up yet
    if (!reinterpret_cast<void* (*)(uint32_t)>(g_base + 0x55AEC90)(4) ||
        !reinterpret_cast<void* (*)(uint32_t)>(g_base + 0x55AEC90)(88))
        return;
    need_load_saved(last_rig);
    if (!g_need_ready)
        return; // no saved list: the whole body's list is too much for this
    g_early_thread = true;
    const bool quiet = g_pass_quiet;
    g_pass_quiet = true; // one summary line, not one per slot
    g_repl_cursor = 0;
    repl_tick(last_rig, 0); // the wanted set is small: one pass, a few ms
    g_pass_quiet = quiet;
    g_early_thread = false;
    static int logged = 0;
    static int last_on = -1;
    if (g_log && logged < 4 && g_pass.on != last_on && (g_pass.on || !logged)) {
        ++logged;
        last_on = g_pass.on;
        char line[240];
        snprintf(line, sizeof line,
                 "body fit: save being read: %d slots of the styles worn last session point at the converted files "
                 "now, %d already loaded (they follow in game)",
                 g_pass.on, g_pass.busy);
        g_log(line);
    }
}
} // namespace

void body_fit_open_early() { g_early_open.store(true, std::memory_order_relaxed); }
void body_fit_early_hook()
{
    if (!g_early_open.load(std::memory_order_relaxed))
        return;
    if (g_tick_running.load(std::memory_order_relaxed)) {
        g_early_open.store(false, std::memory_order_relaxed);
        return;
    }
    static std::atomic<uint64_t> last{0};
    static std::atomic_flag busy = ATOMIC_FLAG_INIT;
    const uint64_t now = GetTickCount64();
    if (now - last.load(std::memory_order_relaxed) < 250 || busy.test_and_set())
        return;
    last.store(now, std::memory_order_relaxed);
    early_hook_pass();
    busy.clear();
}

// 0.32.292, every frame (game thread): a pass over the list that is under way goes on with a few ms per frame. It
// only went on inside body_fit_tick, which kept_styles calls twice a second: 15 ms of work per half second.
void body_fit_swap_tick()
{
    g_tick_running.store(true, std::memory_order_relaxed);
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_base || g_repl.empty())
        return;
    if (g_repl_cursor) {
        if (repl_tick(g_pass_rig, 6.0))
            g_pass_redo = true;
        return;
    }
    // file entries of the converted files looked up ahead (both bodies): a pass after a switch then only sets
    // handles. 0.5 ms per frame (dev.67): 1.5 ms cost ~70 ms a second for the first two minutes in game (dev.65 log)
    static size_t warm = 0;
    if (warm >= g_repl.size())
        return;
    LARGE_INTEGER t0, fq, t1;
    QueryPerformanceCounter(&t0);
    QueryPerformanceFrequency(&fq);
    for (; warm < g_repl.size(); ++warm) {
        Repl& r = g_repl[warm];
        if (r.raw == 0xFFFF && !r.failed && !r.never && converted_file_there(r))
            r.raw = raw_entry((g_dir_utf8 + r.path).c_str());
        QueryPerformanceCounter(&t1);
        if (double(t1.QuadPart - t0.QuadPart) * 1000.0 / double(fq.QuadPart) > 0.5) {
            ++warm;
            break;
        }
    }
}

namespace {
// g_mx held: the played body changed
void rig_changed(int rig)
{
    need_load_saved(rig); // A game start / hot reload: the saved wanted list before the first pass
    undo_all();
    g_fit_before.clear(); // another body: everything worn is dressed again
    g_rig = rig;
    g_repl_cursor = 0;
    g_repl_pass_on = false;
    g_pass_quiet = true;
    if (g_base && !g_repl.empty() && rig && repl_tick(rig, 8.0))
        g_pass_redo = true;
}
int g_last_played_rig = 0;
double g_since_fit = 0.0;
} // namespace

// The played model as soon as kept_styles knows it (also in a loading screen and while it dresses, where
// body_fit_tick is not reached): a switch starts the pass at once. True when the played character changed.
bool body_fit_model_seen(uint32_t model)
{
    log_set_character(model == kLucia ? "Lucia" : model == kJason ? "Jason" : nullptr); // for the log's header
    std::lock_guard<std::mutex> l(g_mx);
    const int rig = !g_on ? 0 : model == kLucia ? 1 : model == kJason ? 2 : 0;
    if (!rig)
        return false;
    const bool switched = g_last_played_rig && g_last_played_rig != rig;
    g_last_played_rig = rig;
    if (rig != g_rig) {
        rig_changed(rig);
        g_since_fit = 10.0;
        if (g_log && switched)
            g_log(std::string("body fit: the played character changed to ") + (rig == 1 ? "Lucia" : "Jason") +
                  ": the converted files are switched now, the mod's own NPC outfit requests are given back for a "
                  "moment");
    }
    return switched;
}

std::vector<uint32_t> body_fit_tick(EntityHandle ped, uint32_t model, double dt)
{
    std::vector<uint32_t> reload;
    // Real time. dt is one frame's time, but this runs twice a second: "every 2 s" was about every
    // minute, so a slot the game had in use at a switch got its file a minute or more after it was free
    double& since = g_since_fit;
    static uint64_t last_ms = 0;
    const uint64_t now_ms = GetTickCount64();
    dt = last_ms ? std::min(5.0, double(now_ms - last_ms) / 1000.0) : dt;
    last_ms = now_ms;
    since += dt;
    {
        std::wstring file;
        {
            std::lock_guard<std::mutex> l(g_reload_mx);
            file.swap(g_reload_file);
        }
        if (!file.empty()) {
            std::lock_guard<std::mutex> l(g_mx);
            undo_all();
            g_fit_before.clear();                // new files: what is worn is dressed again to show them
            body_fit_load_converted(file, true); // slots back first, then the new list (game thread)
        }
        std::vector<std::pair<std::string, bool>> add;
        {
            std::lock_guard<std::mutex> l(g_reload_mx);
            add.swap(g_add_lines);
        }
        if (!add.empty() && converted_folder_gone()) {
            // 1.0.28: files of a folder that is not there would be streamed (crash 2026-12-14 20:26 local)
            if (g_log)
                g_log("body fit: " + std::to_string(add.size()) +
                      " fitted files not used: the folder \"converted\" is missing");
            add.clear();
        }
        if (!add.empty()) {
            // dev.195: a part the run named anew (NPC Hairstyle 245's "_braidshort", tied to another style
            // before) belongs to a worn style now: the wanted slots are counted again, not only when the look changes
            std::lock_guard<std::mutex> l(g_mx);
            add_lines_now(add);
            need_rebuild();
        }
    }
    std::lock_guard<std::mutex> l(g_mx);
    const int rig = !g_on ? 0 : model == kLucia ? 1 : model == kJason ? 2 : 0;
    if (rig != g_rig) {
        if (rig) {
            rig_changed(rig);
        } else {
            undo_all();
            g_fit_before.clear();
            g_rig = rig;
        }
        since = 10.0;
    }
    // Converted files go on as early as possible (before the models stream in): until the played body is known,
    // the body of the last session is assumed (last_body.txt beside converted.txt).
    int& last_rig = last_body_rig();
    if (rig && rig != last_rig) {
        last_rig = rig;
        if (FILE* f = open_new_version(g_dir_utf8 + "last_body.txt")) {
            fprintf(f, "%d\n", rig);
            put_new_version(f, g_dir_utf8 + "last_body.txt");
        }
    }
    static double since_repl = 2.0;
    if (!rig && g_base && !g_repl.empty() && ((since_repl += dt) >= 2.0 || g_repl_cursor)) {
        since_repl = 0.0;
        if (g_on && last_rig)
            need_load_saved(last_rig); // the saved wanted list (or none) before any slot is switched
        repl_tick(g_on ? last_rig : 0);
    }
    if (!rig || !g_base)
        return reload;
    static double since_clear = 0.0;
    if ((since_clear += dt) >= 30.0) { // kits stream out and in again: look at them anew now and then
        since_clear = 0.0;
        g_done.clear();
    }
    // A kit the shop previews is often one the player wears (the preview look holds the worn kits too):
    // fitted here, the player kept the look dressed with the old parts (no re-dress was asked) - remembered and
    // dressed again below once it is seen on the player
    static std::vector<uint32_t> preview_changed;
    tick_step("look: refit: previewed kits"); // dev.182: the refit held frames 130-180 ms, steps name the part
    if (!g_preview_queue.empty()) {
        build_index();
        for (uint32_t kit : g_preview_queue)
            if (g_done.insert(kit).second && fit_kit(kit, rig) > 0 &&
                std::find(preview_changed.begin(), preview_changed.end(), kit) == preview_changed.end() &&
                preview_changed.size() < 256)
                preview_changed.push_back(kit);
        g_preview_queue.clear();
    }
    for (uint32_t kit : g_preview_fitted)
        if (std::find(preview_changed.begin(), preview_changed.end(), kit) == preview_changed.end() &&
            preview_changed.size() < 256)
            preview_changed.push_back(kit);
    g_preview_fitted.clear();
    tick_step("look: refit: slots");
    if (g_repl_cursor && !g_repl.empty() && repl_tick(rig)) {
        // a pass that ran over several ticks (0.32.184) ended with replacements: the 2 s tick dresses again
        g_pass_redo = true;
    }
    if (g_pass_redo)
        since = 2.0;
    if (since < 2.0 || g_repl_cursor)
        return reload;
    since = 0.0;
    tick_step("look: refit: wanted slots, saves");
    {
        // The wanted slots follow what the player wears (need_rebuild asks a pass when it changed)
        std::vector<uint32_t> worn, wparts;
        if (ped.valid() && ped_worn_kits(ped, worn, wparts)) {
            std::sort(worn.begin(), worn.end());
            if (worn != g_need_worn || !g_need_ready) {
                g_need_worn = std::move(worn);
                need_rebuild();
                give_shared_slots_to_played_character(0);
            }
        }
        need_save();
        kit_parts_save();
    }
    std::vector<uint32_t> patched_before;
    tick_step("look: refit: slots pass");
    if (const bool redo = g_pass_redo; (g_pass_redo = false, !g_repl.empty() && repl_tick(rig)) || redo) {
        // kits fitted with the other body's stand-in model while the slot was busy: back to the model itself.
        // All patches are taken back and made anew right below; only a worn kit that stands differently after
        // that is dressed again (fit_needs_dressing).
        patched_before = kits_with_patches();
        tick_step("look: refit: parts back");
        undo_all();
    }
    tick_step("look: refit: worn kits");
    std::vector<uint32_t> kits, parts;
    if (!ped.valid() || !ped_worn_kits(ped, kits, parts)) {
        fit_again(patched_before, rig);
        return reload;
    }
    bool indexed = false;
    for (uint32_t kit : kits)
        if (g_done.insert(kit).second &&
            ((indexed || (build_index(), indexed = true)), fit_needs_dressing(kit, fit_kit(kit, rig))))
            reload.push_back(kit);
    // The shop's preview kits were patched too and are not worn: fitted again in the same tick, or the preview
    // drew the female brows/lashes until the shop showed the kit anew (dev.128 log 16:47:29: "13 of 13 parts back
    // to the game's models" 0.4 s after every preview, Nico 16:51 "still takes a while")
    tick_step("look: refit: kits fitted again");
    fit_again(patched_before, rig);
    for (uint32_t kit : preview_changed)
        if (std::find(kits.begin(), kits.end(), kit) != kits.end() &&
            std::find(reload.begin(), reload.end(), kit) == reload.end())
            reload.push_back(kit);
    preview_changed.clear();
    if (!reload.empty() && g_log) {
        std::string line = "body fit: worn kits with changed parts, dressed again:";
        char b[12];
        for (uint32_t k : reload) {
            snprintf(b, sizeof b, " %08X", k);
            line += b;
        }
        g_log(line);
    }
    return reload;
}

} // namespace extshops

namespace extshops {
// 0.32.324 (Nico 19:18 local 12-13: "NPCs bleiben auch korrekt selbst wenn sie die gleiche Frisur tragen?" - no:
// one file per model for everyone, so an NPC of the other body wearing exactly the player's style drew the shape
// fitted for the player). The NPC guard in kept_styles asks these two for each kit an NPC nearby wears.
namespace {
// g_mx held: calls fn(model, repl index) for every part model of a kit and its base kits (up to 3)
template <typename Fn>
void each_kit_repl(uint32_t kit, Fn&& fn)
{
    if (!kit || g_repl.empty())
        return;
    if (g_model_repl_size != g_repl.size())
        build_model_repl();
    uintptr_t rec = kit_record(kit);
    if (!rec) {
        static uint64_t indexed_at = 0;
        if (GetTickCount64() - indexed_at > 5000) {
            indexed_at = GetTickCount64();
            build_index();
            rec = kit_record(kit);
        }
    }
    each_repl_from(rec, fn);
}
} // namespace

uint64_t body_fit_kit_clash(uint32_t kit, int body)
{
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_base || (body != 1 && body != 2))
        return 0;
    uint64_t hit = 0;
    each_kit_repl(kit, [&](uint64_t m, uint32_t q) {
        const Repl& r = g_repl[q];
        if (r.ours && r.rig != body) {
            hit = m;
            return true;
        }
        // 0.32.330 (Nico 19:46: the NPC guard must also cover this): the player needs the fitted file, but the slot
        // is still loaded with the game's own file and this NPC of the other body holds it (RemoveObject refuses
        // while it is worn). The NPC gets its stand-in, lets go, and the slot is unloaded and swapped.
        if (!r.ours && g_rig && r.rig == g_rig && r.rig != body && !r.failed && !r.never && needed(q)) {
            const uint32_t str = str_of(r.hash, r.type);
            if (str != 0xFFFFFFFF && slot_loaded(str)) {
                hit = m;
                return true;
            }
        }
        return false;
    });
    return hit;
}

bool body_fit_take_busy_report(uint32_t& kit, std::vector<size_t>& slots)
{
    std::lock_guard<std::mutex> l(g_mx);
    if (!g_busy_report.kit)
        return false;
    kit = g_busy_report.kit;
    slots = std::move(g_busy_report.idx);
    g_busy_report = {};
    return true;
}

bool body_fit_kit_uses_slots(uint32_t kit, const std::vector<size_t>& slots)
{
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_base)
        return false;
    bool hit = false;
    each_kit_repl(kit, [&](uint64_t, uint32_t q) {
        hit = std::find(slots.begin(), slots.end(), size_t(q)) != slots.end();
        return hit;
    });
    return hit;
}

// 1.1.0-dev.143: the barber builds every tile of a page at once (log 2026-12-15 18:06:05, 20 beards in 0.1 s) and
// the game keeps their far-away detail and _full parts loaded with the old file. The busy report came then, not when
// the tile was looked at seconds later, so the preview of beard 30786CF3 kept those parts (18:07:10): asked again
// for the tile that is looked at now.
bool body_fit_kit_unswapped_slots(uint32_t kit, std::vector<size_t>& slots)
{
    slots.clear();
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_base || !g_rig)
        return false;
    each_kit_repl(kit, [&](uint64_t, uint32_t q) {
        const Repl& r = g_repl[q];
        if (r.rig == g_rig && !r.ours && !r.failed && !r.never)
            slots.push_back(q);
        return false;
    });
    return !slots.empty();
}

bool body_fit_slots_swapped(const std::vector<size_t>& slots)
{
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_base)
        return false;
    return std::all_of(slots.begin(), slots.end(), [](size_t q) {
        if (q >= g_repl.size())
            return true;
        // 1.1.0-dev.123: a slot of the other body's file is done once it is OFF (it counted as done at once, so a
        // held preview of Jason's French Crop was shown again after 1.5 s with the file fitted to Lucia's head)
        const Repl& r = g_repl[q];
        return r.failed || r.never || slot_wanted(q, g_rig) == r.ours;
    });
}

bool body_fit_kit_free(uint32_t kit)
{
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_base)
        return false;
    bool free = true;
    each_kit_repl(kit, [&](uint64_t, uint32_t q) {
        if (g_repl[q].ours || g_need.count(q) || g_comp.count(q)) {
            free = false;
            return true;
        }
        return false;
    });
    return free;
}

} // namespace extshops
