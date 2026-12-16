#include "dev/store_trace.hpp"

#include "dev/dev_triggers.hpp"
#include "fit/body_fit.hpp"
#include "game/game_call_mark.hpp"
#include "game/game_image.hpp"
#include "game/safe_lock.hpp"

#include <windows.h>

#include <MinHook.h>

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <vector>

namespace extshops {
namespace {

// Find (module, &index, key {kind, pad, hash64}) is the method every streaming store shares (zdd, zdr, zft, ztd);
// IsLoaded (strIndex) is the streaming manager's loaded bit.
constexpr uint32_t kStoreFindRva = 0x2226C20;
constexpr uint8_t kStoreFindCode[] = {0x4D, 0x8B, 0x48, 0x08, 0x44, 0x8B, 0x99, 0x98, 0x00, 0x00, 0x00};
constexpr uint32_t kIsLoadedRva = 0x4E51F40;
constexpr uint8_t kIsLoadedCode[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x89, 0xCE, 0xE8};
constexpr double kRunSeconds = 600.0;
constexpr size_t kWatchMax = 16;
constexpr size_t kHitMax = 256;
constexpr int kFrames = 5;

struct StoreKey {
    uint32_t kind, pad;
    uint64_t hash;
};
using StoreFind = uint32_t* (*)(void*, uint32_t*, const StoreKey*);
using IsLoaded = uint8_t (*)(uint32_t);

struct Hit {
    uint8_t what = 0; // 1 Find, 2 IsLoaded
    uint64_t key = 0; // the hash (Find) or the strIndex (IsLoaded)
    uint32_t answer = 0;
    uintptr_t frames[kFrames] = {};
    uint32_t count = 0, told = 0;
};

uintptr_t g_base = 0;
std::wstring g_dir;
void (*g_log)(const std::string&) = nullptr;
StoreFind g_orig_store_find = nullptr;
IsLoaded g_orig_is_loaded = nullptr;
bool g_installed = false, g_running = false;
double g_left = 0.0, g_flush = 0.0;
std::array<std::atomic<uint64_t>, kWatchMax> g_hashes{};
std::array<std::atomic<uint32_t>, kWatchMax> g_strs{};
std::vector<uint64_t> g_watch;
std::atomic_flag g_busy = ATOMIC_FLAG_INIT;
std::array<Hit, kHitMax> g_hits{};
size_t g_hit_count = 0;
std::atomic<uint32_t> g_dropped{0};
thread_local bool t_own_lookup = false; // the trace's own Find calls (refresh_watched_slots) are not hits

void log(const std::string& s)
{
    if (g_log)
        g_log("dev: store trace: " + s);
}

void note_hit(uint8_t what, uint64_t key, uint32_t answer)
{
    void* frames[kFrames + 1] = {};
    const USHORT n = RtlCaptureStackBackTrace(1, kFrames, frames, nullptr);
    if (g_busy.test_and_set(std::memory_order_acquire)) {
        g_dropped.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    Hit* slot = nullptr;
    for (size_t i = 0; i < g_hit_count && !slot; ++i) {
        Hit& h = g_hits[i];
        if (h.what == what && h.key == key && !std::memcmp(h.frames, frames, sizeof h.frames))
            slot = &h;
    }
    if (!slot && g_hit_count < kHitMax) {
        slot = &g_hits[g_hit_count++];
        slot->what = what;
        slot->key = key;
        for (int i = 0; i < kFrames; ++i)
            slot->frames[i] = i < n ? reinterpret_cast<uintptr_t>(frames[i]) : 0;
    }
    if (slot) {
        slot->answer = answer;
        ++slot->count;
    } else {
        g_dropped.fetch_add(1, std::memory_order_relaxed);
    }
    g_busy.clear(std::memory_order_release);
}

bool watched_hash(uint64_t h)
{
    for (const auto& w : g_hashes)
        if (w.load(std::memory_order_relaxed) == h && h)
            return true;
    return false;
}

uint32_t* detour_store_find(void* module, uint32_t* out, const StoreKey* key)
{
    GameCallMark mark("dev", "store trace: Find");
    uint32_t* r = g_orig_store_find(module, out, key);
    if (key && !t_own_lookup && watched_hash(key->hash))
        note_hit(1, key->hash, out ? *out : 0xFFFFFFFF);
    return r;
}

uint8_t detour_is_loaded(uint32_t str)
{
    GameCallMark mark("dev", "store trace: IsLoaded");
    const uint8_t r = g_orig_is_loaded(str);
    const uint32_t s = str & 0xFFFFFFF;
    for (const auto& w : g_strs)
        if (w.load(std::memory_order_relaxed) == s && s) {
            note_hit(2, s, r);
            break;
        }
    return r;
}

bool code_matches(uint32_t rva, const uint8_t* code, size_t n)
{
    return !std::memcmp(reinterpret_cast<const void*>(g_base + rva), code, n);
}

template <typename Fn>
bool hook_store_function(uint32_t rva, const uint8_t* code, size_t n, Fn detour, Fn* original)
{
    if (!code_matches(rva, code, n))
        return false;
    void* target = reinterpret_cast<void*>(g_base + rva);
    void* trampoline = nullptr;
    if (MH_CreateHook(target, reinterpret_cast<void*>(detour), &trampoline) != MH_OK)
        return false;
    *original = reinterpret_cast<Fn>(trampoline);
    return MH_EnableHook(target) == MH_OK;
}

bool read_request()
{
    const std::wstring path = g_dir + L"store_trace.request";
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return false;
    g_watch.clear();
    char line[128];
    while (fgets(line, sizeof line, f) && g_watch.size() < kWatchMax) {
        unsigned long long h = 0;
        if (sscanf(line, "%llx", &h) == 1 && h)
            g_watch.push_back(h);
    }
    fclose(f);
    DeleteFileW(path.c_str());
    return true;
}

void refresh_watched_slots()
{
    t_own_lookup = true;
    for (size_t i = 0; i < kWatchMax; ++i) {
        const uint64_t h = i < g_watch.size() ? g_watch[i] : 0;
        g_hashes[i].store(h, std::memory_order_relaxed);
        uint32_t s = h ? body_fit_str_index(h) : 0xFFFFFFFF;
        g_strs[i].store(s == 0xFFFFFFFF ? 0 : (s & 0xFFFFFFF), std::memory_order_relaxed);
    }
    t_own_lookup = false;
}

std::string hash_of_str(uint32_t s)
{
    char t[24] = "?";
    for (size_t i = 0; i < kWatchMax; ++i)
        if (g_strs[i].load() == s && i < g_watch.size())
            snprintf(t, sizeof t, "%016llX", static_cast<unsigned long long>(g_watch[i]));
    return t;
}

// Every hit not logged yet, or come again since: one line per caller chain
void tell_hits(bool all)
{
    std::vector<Hit> copy;
    while (g_busy.test_and_set(std::memory_order_acquire)) {
    }
    for (size_t i = 0; i < g_hit_count; ++i) {
        Hit& h = g_hits[i];
        if (h.count != h.told && (all || !h.told)) {
            copy.push_back(h);
            h.told = h.count;
        }
    }
    g_busy.clear(std::memory_order_release);
    for (const Hit& h : copy) {
        char line[500];
        int at = 0;
        if (h.what == 1)
            at = snprintf(line, sizeof line, "Find %016llX -> index %08X", static_cast<unsigned long long>(h.key),
                          h.answer);
        else
            at = snprintf(line, sizeof line, "IsLoaded str %llu (%s) -> %u", static_cast<unsigned long long>(h.key),
                          hash_of_str(static_cast<uint32_t>(h.key)).c_str(), h.answer);
        at += snprintf(line + at, sizeof line - at, ", %u times, from", h.count);
        for (int i = 0; i < kFrames && h.frames[i]; ++i) {
            const uintptr_t f = h.frames[i];
            if (f > g_base && f - g_base < 0x10000000)
                at += snprintf(line + at, sizeof line - at, " %07llX", static_cast<unsigned long long>(f - g_base));
            else
                at += snprintf(line + at, sizeof line - at, " (outside the game)");
        }
        log(line);
    }
}

void start_trace()
{
    if (!g_installed) {
        const bool find = hook_store_function(kStoreFindRva, kStoreFindCode, sizeof kStoreFindCode, &detour_store_find,
                                              &g_orig_store_find);
        const bool loaded = hook_store_function(kIsLoadedRva, kIsLoadedCode, sizeof kIsLoadedCode, &detour_is_loaded,
                                                &g_orig_is_loaded);
        g_installed = find || loaded;
        log(std::string("hooks: Find ") + (find ? "on" : "not placed") + ", IsLoaded " +
            (loaded ? "on" : "not placed"));
        if (!g_installed)
            return;
    }
    refresh_watched_slots();
    g_running = true;
    g_left = kRunSeconds;
    std::string list;
    for (size_t i = 0; i < g_watch.size(); ++i) {
        char t[64];
        snprintf(t, sizeof t, " %016llX (str %u)", static_cast<unsigned long long>(g_watch[i]), g_strs[i].load());
        list += t;
    }
    log("watching" + list + " for 10 minutes");
}

void stop_trace()
{
    tell_hits(true);
    for (auto& w : g_hashes)
        w.store(0);
    for (auto& w : g_strs)
        w.store(0);
    g_running = false;
    log("done (" + std::to_string(g_hit_count) + " caller chains, " + std::to_string(g_dropped.load()) +
        " hits not kept)");
}

// ---- hash scan (1.1.3): where else the game keeps a model hash. A file "hash_scan.request" (hex hashes, one per
// line) walks the readable memory once, ~2 ms per tick, and logs every place with the bytes around it.
constexpr size_t kScanHashes = 8;
constexpr size_t kScanHitMax = 300;
std::array<uint64_t, kScanHashes> g_scan_inverted{}; // stored inverted: the list itself is no hit
size_t g_scan_count = 0, g_scan_hits = 0;
bool g_scanning = false;
uintptr_t g_scan_at = 0, g_scan_region_end = 0;
bool g_scan_region_readable = false;
std::vector<uint8_t> g_scan_buffer;
DWORD g_scan_started = 0;
uint64_t g_scan_bytes = 0;

bool read_scan_request()
{
    const std::wstring path = g_dir + L"hash_scan.request";
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return false;
    g_scan_count = 0;
    char line[128];
    while (fgets(line, sizeof line, f) && g_scan_count < kScanHashes) {
        unsigned long long h = 0;
        if (sscanf(line, "%llx", &h) == 1 && h)
            g_scan_inverted[g_scan_count++] = ~static_cast<uint64_t>(h);
    }
    fclose(f);
    DeleteFileW(path.c_str());
    return g_scan_count > 0;
}

void tell_scan_hit(uintptr_t at, uint64_t hash, const uint8_t* data, size_t from, size_t to, size_t pos,
                   const MEMORY_BASIC_INFORMATION& mbi)
{
    char line[700];
    int n =
        snprintf(line, sizeof line, "hash scan: %016llX at %llX (%s%s +%llX)", static_cast<unsigned long long>(hash),
                 static_cast<unsigned long long>(at), at >= g_base && at - g_base < 0x10000000 ? "game image " : "",
                 mbi.Type == MEM_IMAGE    ? "image"
                 : mbi.Type == MEM_MAPPED ? "mapped"
                                          : "heap",
                 static_cast<unsigned long long>(at - reinterpret_cast<uintptr_t>(mbi.AllocationBase)));
    if (at >= g_base && at - g_base < 0x10000000)
        n += snprintf(line + n, sizeof line - n, " rva %llX", static_cast<unsigned long long>(at - g_base));
    n += snprintf(line + n, sizeof line - n, ":");
    for (size_t i = from; i < to && n < static_cast<int>(sizeof line) - 4; ++i)
        n += snprintf(line + n, sizeof line - n, i == pos ? " [%02X" : (i == pos + 7 ? "%02X]" : "%02X"), data[i]);
    log(line);
}

void scan_chunk(uintptr_t at, size_t size, const MEMORY_BASIC_INFORMATION& mbi)
{
    g_scan_buffer.resize(size);
    SIZE_T got = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), g_scan_buffer.data(), size, &got))
        return;
    g_scan_bytes += got;
    const uint8_t* d = g_scan_buffer.data();
    for (size_t i = 0; i + 8 <= got; i += 4) {
        uint64_t v;
        std::memcpy(&v, d + i, 8);
        const uint64_t inv = ~v;
        for (size_t k = 0; k < g_scan_count; ++k)
            if (g_scan_inverted[k] == inv && g_scan_hits < kScanHitMax) {
                ++g_scan_hits;
                tell_scan_hit(at + i, v, d, i >= 48 ? i - 48 : 0, i + 56 <= got ? i + 56 : got, i, mbi);
            }
    }
}

// One step of the walk: VirtualQuery once per region (its end is kept), 1 MB read per chunk, ~2 ms per tick
void hash_scan_step()
{
    const LARGE_INTEGER t0 = [] {
        LARGE_INTEGER t;
        QueryPerformanceCounter(&t);
        return t;
    }();
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    static MEMORY_BASIC_INFORMATION mbi{};
    for (;;) {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        if ((now.QuadPart - t0.QuadPart) * 1000 / freq.QuadPart >= 2)
            return;
        if (g_scan_at >= g_scan_region_end) {
            if (!VirtualQuery(reinterpret_cast<const void*>(g_scan_at), &mbi, sizeof mbi)) {
                g_scanning = false;
                log("hash scan: done, " + std::to_string(g_scan_hits) + " places in " +
                    std::to_string(g_scan_bytes >> 20) + " MB, " +
                    std::to_string((GetTickCount() - g_scan_started) / 1000) + " s");
                return;
            }
            g_scan_region_end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
            const DWORD p = mbi.Protect & 0xFF;
            g_scan_region_readable = mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
                                     (p == PAGE_READWRITE || p == PAGE_READONLY || p == PAGE_WRITECOPY);
            if (!g_scan_region_readable) {
                g_scan_at = g_scan_region_end;
                continue;
            }
        }
        const size_t chunk = g_scan_region_end - g_scan_at < (1u << 20) ? g_scan_region_end - g_scan_at : (1u << 20);
        scan_chunk(g_scan_at, chunk, mbi);
        g_scan_at += chunk > 8 ? chunk - 4 : chunk; // overlap: a hash across two chunks is found too
        if (chunk <= 8)
            g_scan_at = g_scan_region_end;
    }
}

void hash_scan_tick()
{
    if (g_scanning) {
        hash_scan_step();
        return;
    }
    if (!read_scan_request())
        return;
    g_scanning = true;
    g_scan_at = 0x10000;
    g_scan_region_end = 0;
    g_scan_hits = 0;
    g_scan_bytes = 0;
    g_scan_started = GetTickCount();
    log("hash scan: started for " + std::to_string(g_scan_count) + " hashes");
}

// ---- page watch (1.1.3): which game code reads a place the hash scan found. A file "page_watch.request" (hex
// addresses) guards their pages for 30 s; a vectored handler notes every distinct instruction (RVA) and offset that
// touches them, then the guard is put back after one single step. Research only, taken away at the end and the unload.
constexpr size_t kWatchPages = 4;
constexpr size_t kTouchMax = 200;
constexpr int kTouchFrames = 6;
struct Touch {
    uint32_t rva = 0;
    uint16_t page = 0, offset = 0;
    uint32_t count = 0;
    uint32_t callers[kTouchFrames] = {}; // RVAs of the callers (0: outside the game or not found)
};
std::array<uintptr_t, kWatchPages> g_pages{};
std::array<DWORD, kWatchPages> g_page_protect{};
std::atomic<size_t> g_page_count{0};
std::atomic<bool> g_watching{false};
void* g_handler = nullptr;
double g_watch_left = 0.0;
std::array<Touch, kTouchMax> g_touches{};
size_t g_touch_count = 0;
std::atomic_flag g_touch_busy = ATOMIC_FLAG_INIT;
thread_local int t_rearm_page = -1;

uint32_t rva_of(uintptr_t a) { return a > g_base && a - g_base < 0x10000000 ? static_cast<uint32_t>(a - g_base) : 0; }

// The callers of the touching instruction, unwound from its context with the game's own unwind data
void callers_of(const CONTEXT& at, uint32_t (&out)[kTouchFrames])
{
    CONTEXT c = at;
    for (int i = 0; i < kTouchFrames; ++i) {
        DWORD64 image = 0;
        PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &image, nullptr);
        if (!f) { // a leaf function: the return address is on top of the stack
            if (!c.Rsp)
                return;
            c.Rip = *reinterpret_cast<const DWORD64*>(c.Rsp);
            c.Rsp += 8;
        } else {
            void* handler_data = nullptr;
            DWORD64 frame = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, c.Rip, f, &c, &handler_data, &frame, nullptr);
        }
        if (!c.Rip)
            return;
        out[i] = rva_of(c.Rip);
    }
}

void note_touch(uint32_t rva, size_t page, uintptr_t at, const CONTEXT& ctx)
{
    uint32_t callers[kTouchFrames] = {};
    callers_of(ctx, callers);
    if (g_touch_busy.test_and_set(std::memory_order_acquire))
        return;
    const uint16_t off = static_cast<uint16_t>(at & 0xFFF);
    Touch* t = nullptr;
    for (size_t i = 0; i < g_touch_count && !t; ++i)
        if (g_touches[i].rva == rva && g_touches[i].offset == off && g_touches[i].page == page &&
            !std::memcmp(g_touches[i].callers, callers, sizeof callers))
            t = &g_touches[i];
    if (!t && g_touch_count < kTouchMax) {
        t = &g_touches[g_touch_count++];
        t->rva = rva;
        t->page = static_cast<uint16_t>(page);
        t->offset = off;
        std::memcpy(t->callers, callers, sizeof callers);
    }
    if (t)
        ++t->count;
    g_touch_busy.clear(std::memory_order_release);
}

LONG CALLBACK on_page_touched(EXCEPTION_POINTERS* e)
{
    const DWORD code = e->ExceptionRecord->ExceptionCode;
    if (code == STATUS_GUARD_PAGE_VIOLATION && g_watching.load()) {
        const uintptr_t at = e->ExceptionRecord->ExceptionInformation[1];
        for (size_t i = 0; i < g_page_count.load(); ++i)
            if ((at & ~uintptr_t(0xFFF)) == g_pages[i]) {
                note_touch(rva_of(e->ContextRecord->Rip), i, at, *e->ContextRecord);
                t_rearm_page = static_cast<int>(i);
                e->ContextRecord->EFlags |= 0x100; // one step, then the guard goes back on
                return EXCEPTION_CONTINUE_EXECUTION;
            }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (code == STATUS_SINGLE_STEP && t_rearm_page >= 0) {
        const int i = t_rearm_page;
        t_rearm_page = -1;
        DWORD old = 0;
        if (g_watching.load())
            VirtualProtect(reinterpret_cast<void*>(g_pages[i]), 0x1000, g_page_protect[i] | PAGE_GUARD, &old);
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void end_page_watch()
{
    if (!g_handler)
        return;
    g_watching = false;
    for (size_t i = 0; i < g_page_count.load(); ++i) {
        DWORD old = 0;
        VirtualProtect(reinterpret_cast<void*>(g_pages[i]), 0x1000, g_page_protect[i], &old);
    }
    Sleep(50); // a thread inside its single step finds the watch over and leaves the page alone
    RemoveVectoredExceptionHandler(g_handler);
    g_handler = nullptr;
    while (g_touch_busy.test_and_set(std::memory_order_acquire)) {
    }
    for (size_t i = 0; i < g_touch_count; ++i) {
        const Touch& t = g_touches[i];
        char line[300];
        int n = snprintf(line, sizeof line, "page watch: page %u +%03X read by %s%07X, %u times, called from", t.page,
                         t.offset, t.rva ? "" : "(outside the game) ", t.rva, t.count);
        for (int k = 0; k < kTouchFrames; ++k)
            n += snprintf(line + n, sizeof line - n, t.callers[k] ? " %07X" : " -", t.callers[k]);
        log(line);
    }
    log("page watch: done, " + std::to_string(g_touch_count) + " places");
    g_touch_count = 0;
    g_touch_busy.clear(std::memory_order_release);
}

void page_watch_tick(double dt)
{
    if (g_handler) {
        if ((g_watch_left -= dt) <= 0.0)
            end_page_watch();
        return;
    }
    const std::wstring path = g_dir + L"page_watch.request";
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return;
    size_t n = 0;
    char line[64];
    while (fgets(line, sizeof line, f) && n < kWatchPages) {
        unsigned long long a = 0;
        MEMORY_BASIC_INFORMATION mbi{};
        if (sscanf(line, "%llx", &a) == 1 && a && VirtualQuery(reinterpret_cast<void*>(a), &mbi, sizeof mbi) &&
            mbi.State == MEM_COMMIT && (mbi.Protect & 0xFF) == PAGE_READWRITE) {
            g_pages[n] = static_cast<uintptr_t>(a) & ~uintptr_t(0xFFF);
            g_page_protect[n] = mbi.Protect;
            ++n;
        }
    }
    fclose(f);
    DeleteFileW(path.c_str());
    if (!n) {
        log("page watch: no usable page in the request");
        return;
    }
    g_page_count = n;
    g_handler = AddVectoredExceptionHandler(1, &on_page_touched);
    g_watching = true;
    g_watch_left = 30.0;
    for (size_t i = 0; i < n; ++i) {
        DWORD old = 0;
        VirtualProtect(reinterpret_cast<void*>(g_pages[i]), 0x1000, g_page_protect[i] | PAGE_GUARD, &old);
    }
    log("page watch: " + std::to_string(n) + " pages guarded for 30 s");
}

// ---- copy entries (1.1.3): the game finds a ped model's drawable and its +lo/+hi models through a table of its
// archives (lookup 0x257FE90 (groups, table, hash) -> 32 B value {drawable, lo, hi, u32, u32}; table at
// [0x9DC62C8]). A model the mod registered under a new name is not in it, so kits never request it. A file
// "copy_entry.request" with lines "<original> <copy> <copy +lo> <copy +hi>" makes the lookup answer for the copy with
// the original's value and the copy's names.
constexpr uint32_t kAssetLookupRva = 0x257FE90;
constexpr uint8_t kAssetLookupCode[] = {0x48, 0x89, 0xD0, 0x89, 0xCA, 0x4C, 0x89, 0xC1, 0x49, 0x89, 0xC0, 0xE9};
constexpr uint32_t kAssetTableRva = 0x9DC62C8;
constexpr size_t kCopyMax = 64;
// dev.307: what the game is handed for a copy (its registry value, model data object, parts list, strand LODs) must outlive
// this copy of the mod. The game keeps the pointers while the copy model stays loaded, and a hot reload unloads the
// old DLL with its globals: Lucia's copy was drawn from freed memory after the reloads of 08:34-09:02 and she stayed
// bald, although her look was built exactly as with the game's model (dev.306). The memory comes from VirtualAlloc
// and is never given back (a few hundred bytes per copy and reload).
uint8_t* lasting_bytes(size_t size)
{
    static uint8_t* block = nullptr;
    static size_t used = 0, room = 0;
    size = (size + 15) & ~size_t(15);
    if (used + size > room) {
        room = std::max<size_t>(0x10000, size);
        block = static_cast<uint8_t*>(VirtualAlloc(nullptr, room, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        used = 0;
        if (!block)
            return nullptr;
    }
    uint8_t* const at = block + used;
    used += size;
    return at;
}

struct CopyEntry {
    uint64_t key = 0;
    bool player_only = false;  // key is the original: answered with the copy only for the played character's looks
    uint64_t* value = nullptr; // lasting_bytes: drawable, lo, hi, the original's two words
};
using AssetLookup = uint64_t* (*)(uint32_t, void*, uint64_t);
AssetLookup g_orig_asset_lookup = nullptr;
std::array<CopyEntry, kCopyMax> g_copies{};
std::atomic<size_t> g_copy_count{0};
std::atomic<uint32_t> g_copy_answers{0};

void count_lookup_context(uint64_t hash);
bool look_is_for_player();
std::atomic<uint32_t> g_player_answers{0};
std::atomic<uint32_t> g_other_peds{0};
std::atomic<uintptr_t> g_last_match{0};               // holder index << 16 | offset of the ped in it
std::array<std::atomic<uintptr_t>, 3> g_last_other{}; // look, its +0x358, that +0x280
uint32_t g_main_thread = 0;                           // the thread the mod's tick runs on

uint64_t* detour_asset_lookup(uint32_t groups, void* table, uint64_t hash)
{
    GameCallMark mark("dev", "copy entries: asset lookup");
    count_lookup_context(hash);
    uint64_t* r = g_orig_asset_lookup(groups, table, hash);
    const size_t n = g_copy_count.load(std::memory_order_acquire);
    for (size_t i = 0; i < n; ++i)
        if (g_copies[i].key == hash) {
            if (g_copies[i].player_only) {
                if (!r || !look_is_for_player())
                    continue;
                g_player_answers.fetch_add(1, std::memory_order_relaxed);
                return g_copies[i].value;
            }
            if (r)
                continue;
            g_copy_answers.fetch_add(1, std::memory_order_relaxed);
            return g_copies[i].value;
        }
    return r;
}

// ---- ped context (1.1.3): which ped a model lookup is made for. 0x2795BD0 builds one look (its object holds the
// parts); "ped_context.request" hooks it for 30 s, marks the thread while it runs, counts the asset lookups made
// inside it, and looks for the link between the played character's ped and the objects it saw.
constexpr uint32_t kLookBuildRva = 0x2795BD0;
constexpr uint8_t kLookBuildCode[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xCE};
constexpr uint32_t kPlayerPedRva = 0x0AB56E38;
constexpr size_t kLookObjectMax = 64;
using LookBuild = void (*)(void*);
LookBuild g_orig_look_build = nullptr;
thread_local void* t_look_object = nullptr;
std::array<std::atomic<uintptr_t>, kLookObjectMax> g_look_objects{};
std::array<std::atomic<uint32_t>, kLookObjectMax> g_look_threads{};
std::atomic<uint32_t> g_look_calls{0};
std::atomic<uint32_t> g_lookups_inside{0};
std::atomic<uint32_t> g_lookups_outside{0};
std::atomic<bool> g_ped_context_on{false};
double g_ped_context_left = 0.0;
size_t g_look_objects_told = 0;

// look body (1.1.3): does a look object name the body it is built for? "look_body.request" scans each new look
// object for 120 s for the two characters' model hashes and keeps the places it found them at.
struct LookBodySeen {
    std::atomic<uintptr_t> look{0};
    uint32_t jason[4] = {}, lucia[4] = {}; // offsets (+4 so 0 means none)
    uint64_t words[4] = {};                // +0xB0 .. +0xC8
    uint8_t store = 0;                     // +0x10C
    uint32_t french_crop = 0;              // offset+4 of kit A0803A27 in the object (the test hair)
    uint64_t at_ms = 0;
    char owner = 0;        // 'J' / 'L': a kit only that character wears hangs off the object
    uint32_t owner_at = 0; // the pointer's offset
    std::atomic<bool> ready{false};
};
std::array<LookBodySeen, 400> g_look_bodies;
std::atomic<bool> g_look_body_on{false};
size_t g_look_bodies_told = 0;

void scan_look_for_body(uintptr_t at)
{
    for (LookBodySeen& s : g_look_bodies) {
        uintptr_t expected = 0;
        if (s.look.load(std::memory_order_relaxed) == at)
            return;
        if (!s.look.compare_exchange_strong(expected, at))
            continue;
        std::array<uint8_t, 0x1000> b{};
        SIZE_T got = 0;
        ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), b.data(), b.size(), &got);
        int nj = 0, nl = 0;
        for (size_t o = 0; o + 4 <= got; o += 4) {
            uint32_t v = 0;
            std::memcpy(&v, b.data() + o, 4);
            if (v == 0x1545B75Du && nj < 4)
                s.jason[nj++] = uint32_t(o + 4);
            if (v == 0x3F959856u && nl < 4)
                s.lucia[nl++] = uint32_t(o + 4);
            if (v == 0xA0803A27u && !s.french_crop)
                s.french_crop = uint32_t(o + 4);
        }
        // dev.240: the kit list hangs off the object: one pointer step, looking for a kit only Jason (B6FB7B39) or
        // only Lucia (36E0CEE5, 4183C2DD) wears in this save
        for (size_t o = 0; o + 8 <= got && o < 0x800 && !s.owner; o += 8) {
            uint64_t p = 0;
            std::memcpy(&p, b.data() + o, 8);
            if (p < 0x10000 || p > 0x7FFFFFFFFFFF || (p & 3))
                continue;
            std::array<uint8_t, 0x600> c{};
            SIZE_T n = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(p), c.data(), c.size(), &n))
                continue;
            for (size_t q = 0; q + 4 <= n; q += 4) {
                uint32_t v = 0;
                std::memcpy(&v, c.data() + q, 4);
                if (v == 0xB6FB7B39u)
                    s.owner = 'J';
                else if (v == 0x36E0CEE5u || v == 0x4183C2DDu)
                    s.owner = 'L';
                if (s.owner) {
                    s.owner_at = uint32_t(o);
                    break;
                }
            }
        }
        if (got >= 0x110) {
            std::memcpy(s.words, b.data() + 0xB0, sizeof s.words);
            s.store = b[0x10C];
        }
        s.at_ms = GetTickCount64();
        s.ready = true;
        return;
    }
}

// look scan (dev.304): Lucia stayed bald with the own kit in the kit list and in the kit object (dev.303, Nico 08:55),
// so some other part of the look still names the game kit, its base kit or the original model. "look_scan.request"
// (hex values, 8 or 16 digits, one per line) scans the next looks of each body after their build: the look object and
// every block it points to (one step), and logs where each value sits.
constexpr uint64_t kFemaleBodyKey = 0x3639210EAB791B13ull, kMaleBodyKey = 0xAE1C116888BE974Aull;
std::array<uint64_t, 12> g_look_scan_values{};
std::atomic<size_t> g_look_scan_value_count{0};
std::atomic<int> g_look_scans_left{0};
std::atomic<int> g_look_scans_female{0}, g_look_scans_male{0};
SafeMutex g_look_scan_mx;
std::vector<std::string> g_look_scan_lines;

void note_scan_hits(const char* body, const uint8_t* bytes, size_t size, uintptr_t at, long long from, std::string& out)
{
    const size_t n = g_look_scan_value_count.load(std::memory_order_acquire);
    for (size_t o = 0; o + 4 <= size; o += 4)
        for (size_t i = 0; i < n; ++i) {
            const uint64_t v = g_look_scan_values[i];
            bool hit = false;
            if (v > 0xFFFFFFFFull) {
                uint64_t w = 0;
                hit = o + 8 <= size && (std::memcpy(&w, bytes + o, 8), w == v);
            } else {
                uint32_t w = 0;
                std::memcpy(&w, bytes + o, 4);
                hit = w == uint32_t(v);
            }
            if (!hit)
                continue;
            char text[96];
            if (from < 0)
                snprintf(text, sizeof text, " %llX@+%zX", (unsigned long long)v, o);
            else
                snprintf(text, sizeof text, " %llX@+%llX->+%zX", (unsigned long long)v, from, o);
            out += text;
        }
    (void)body;
    (void)at;
}

void scan_look_for_values(const uint8_t* look)
{
    const uint64_t key = *reinterpret_cast<const uint64_t*>(look + 0xB0);
    // dev.305: only looks whose kit list holds one of the values (dev.304 scanned NPC looks first)
    const uint32_t count = *reinterpret_cast<const uint32_t*>(look + 0x18C);
    const uint8_t* const list = *reinterpret_cast<const uint8_t* const*>(look + 0x190);
    if (!list || !count || count > 256 || !readable(list, size_t(count) * 24))
        return;
    bool listed = false;
    const size_t values = g_look_scan_value_count.load(std::memory_order_acquire);
    for (uint32_t e = 0; e < count && !listed; ++e)
        for (size_t i = 0; i < values && !listed; ++i)
            listed = *reinterpret_cast<const uint32_t*>(list + size_t(e) * 24) == uint32_t(g_look_scan_values[i]);
    if (!listed)
        return;
    std::atomic<int>& done = key == kFemaleBodyKey ? g_look_scans_female : g_look_scans_male;
    if ((key != kFemaleBodyKey && key != kMaleBodyKey) || done.load() >= 2)
        return;
    ++done;
    if (g_look_scans_female.load() >= 2 && g_look_scans_male.load() >= 2)
        g_look_scans_left.store(0);
    const char* body = key == kFemaleBodyKey ? "female" : "male";
    std::vector<uint8_t> own(0x1000);
    SIZE_T got = 0;
    ReadProcessMemory(GetCurrentProcess(), look, own.data(), own.size(), &got);
    std::string out;
    note_scan_hits(body, own.data(), got, uintptr_t(look), -1, out);
    std::vector<uint8_t> block(0x2000);
    for (size_t o = 0; o + 8 <= got; o += 8) {
        uint64_t p = 0;
        std::memcpy(&p, own.data() + o, 8);
        if (p < 0x10000 || p > 0x7FFFFFFFFFFFull || (p & 7))
            continue;
        SIZE_T n = 0;
        if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(p), block.data(), block.size(), &n))
            n = 0;
        if (!n)
            continue;
        note_scan_hits(body, block.data(), n, p, (long long)o, out);
    }
    // dev.306: the arrays the build fills from 0x278F750's ninth argument (look +0x2C0 .. +0x308: capacity, count,
    // pointer); Jason's French Crop had the model in the one at +0x2F8, Lucia's copy did not (dev.305)
    for (size_t at = 0x2C0; at <= 0x300; at += 0x10) {
        const uint32_t n = *reinterpret_cast<const uint32_t*>(look + at + 4);
        const uint8_t* const p = *reinterpret_cast<const uint8_t* const*>(look + at + 8);
        char text[64];
        snprintf(text, sizeof text, " | +%zX: %u", at + 8, n);
        out += text;
        const size_t width = at < 0x2E0 ? 16 : 4;
        if (!p || !n || n > 64 || !readable(p, n * width))
            continue;
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t* const w = reinterpret_cast<const uint32_t*>(p + i * width);
            if (width == 16)
                snprintf(text, sizeof text, " %08X.%08X.%08X.%08X", w[0], w[1], w[2], w[3]);
            else
                snprintf(text, sizeof text, " %08X", w[0]);
            out += text;
        }
    }
    char head[160];
    snprintf(head, sizeof head, "look scan: %s look %llX (list +0x190 count %u):", body, (unsigned long long)look,
             *reinterpret_cast<const uint32_t*>(look + 0x18C));
    std::lock_guard<SafeMutex> lock(g_look_scan_mx);
    g_look_scan_lines.push_back(head + (out.empty() ? std::string(" none of the values") : out));
}

void detour_look_build(void* look);

void look_scan_tick()
{
    const std::wstring path = g_dir + L"look_scan.request";
    if (FILE* f = _wfopen(path.c_str(), L"r")) {
        size_t n = 0;
        char text[64];
        while (n < g_look_scan_values.size() && fgets(text, sizeof text, f)) {
            unsigned long long v = 0;
            if (sscanf(text, "%llx", &v) == 1 && v)
                g_look_scan_values[n++] = v;
        }
        fclose(f);
        DeleteFileW(path.c_str());
        g_look_scan_value_count.store(n, std::memory_order_release);
        g_look_scans_female.store(0);
        g_look_scans_male.store(0);
        g_look_scans_left.store(n ? 1 : 0);
        if (!g_orig_look_build)
            log(std::string("look scan: look build hook ") +
                (hook_store_function(kLookBuildRva, kLookBuildCode, sizeof kLookBuildCode, &detour_look_build,
                                     &g_orig_look_build)
                     ? "on"
                     : "not placed"));
        log("look scan: " + std::to_string(n) + " values, the next 2 looks of each body are scanned");
    }
    std::vector<std::string> lines;
    {
        std::lock_guard<SafeMutex> lock(g_look_scan_mx);
        lines.swap(g_look_scan_lines);
    }
    for (const std::string& line : lines)
        log(line);
}

void detour_look_build(void* look)
{
    GameCallMark mark("dev", "ped context: look build");

    if (g_ped_context_on.load(std::memory_order_relaxed)) {
        g_look_calls.fetch_add(1, std::memory_order_relaxed);
        const uintptr_t at = reinterpret_cast<uintptr_t>(look);
        for (size_t i = 0; i < kLookObjectMax; ++i) {
            uintptr_t expected = 0;
            if (g_look_objects[i].load(std::memory_order_relaxed) == at)
                break;
            if (g_look_objects[i].compare_exchange_strong(expected, at)) {
                g_look_threads[i].store(GetCurrentThreadId());
                break;
            }
        }
    }
    void* before = t_look_object;
    t_look_object = look;
    g_orig_look_build(look);
    t_look_object = before;
    if (g_look_scans_left.load(std::memory_order_relaxed) > 0)
        scan_look_for_values(static_cast<const uint8_t*>(look));
    // dev.238: read after the build (at its start the object was still empty, dev.237)
    if (g_look_body_on.load(std::memory_order_relaxed))
        scan_look_for_body(reinterpret_cast<uintptr_t>(look));
}

std::atomic<uint64_t> g_context_hash{0};
std::atomic<uintptr_t> g_marked_object{0};
bool g_marked_told = false;

void count_lookup_context(uint64_t hash)
{
    if (!g_ped_context_on.load(std::memory_order_relaxed))
        return;
    (t_look_object ? g_lookups_inside : g_lookups_outside).fetch_add(1, std::memory_order_relaxed);
    if (t_look_object && hash == g_context_hash.load(std::memory_order_relaxed)) {
        uintptr_t expected = 0;
        g_marked_object.compare_exchange_strong(expected, reinterpret_cast<uintptr_t>(t_look_object));
    }
}

bool read_bytes(uintptr_t at, void* out, size_t size)
{
    SIZE_T got = 0;
    return at && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), out, size, &got) &&
           got == size;
}

// The ped a look is built for: look +0x358 -> +0x280 (found by the ped context probe, dev.210).
bool look_is_for_player()
{
    if (!t_look_object)
        return false;
    // The look's holders: u32 count at +0x350, pointers from +0x358; one of them holds the ped (dev.210: +0x358 ->
    // +0x280, dev.212: +0x360 -> +0x300).
    const uintptr_t look = reinterpret_cast<uintptr_t>(t_look_object);
    uintptr_t player = 0;
    uint32_t count = 0;
    if (!read_bytes(g_base + kPlayerPedRva, &player, 8) || !player || !read_bytes(look + 0x350, &count, 4))
        return false;
    std::array<uint64_t, 8> holders{};
    const size_t n = std::min<size_t>(count, holders.size());
    if (!n || !read_bytes(look + 0x358, holders.data(), n * 8))
        return false;
    std::array<uint64_t, 0x400 / 8> words{};
    for (size_t i = 0; i < n; ++i) {
        if (!read_bytes(holders[i], words.data(), sizeof words))
            continue;
        for (size_t k = 0; k < words.size(); ++k)
            if (words[k] == player) {
                g_last_match = (i << 16) | (k * 8);
                return true;
            }
    }
    g_other_peds.fetch_add(1, std::memory_order_relaxed);
    g_last_other[0] = look;
    g_last_other[1] = n;
    g_last_other[2] = holders[0];
    return false;
}

// Pointer paths from the ped (three steps: 0x2000, 0x800, 0x400 bytes per step) to the look object or a word equal
// to its key (+8) or to the key of the look it names (+0x198 list, first word).
bool is_pointer(uint64_t p) { return p >= 0x10000 && p <= 0x7FFFFFFFFFFF && !(p & 7); }

void find_paths_from_ped(uintptr_t ped, uintptr_t obj)
{
    uint32_t keys[2] = {};
    read_bytes(obj + 8, &keys[0], 4);
    uint64_t parent_list = 0;
    read_bytes(obj + 0x1A0, &parent_list, 8);
    if (is_pointer(parent_list))
        read_bytes(parent_list, &keys[1], 4);
    std::string paths;
    size_t reads = 0;
    const auto check = [&](const std::vector<uint64_t>& words, const char* prefix) {
        for (size_t k = 0; k < words.size() && paths.size() < 1500; ++k) {
            const uint64_t w = words[k];
            const char* what = nullptr;
            if (w >= obj && w < obj + 0x480)
                what = "obj";
            for (uint32_t key : keys)
                if (key && (static_cast<uint32_t>(w) == key || static_cast<uint32_t>(w >> 32) == key))
                    what = key == keys[0] ? "key" : "parent key";
            if (what) {
                char t[120];
                snprintf(t, sizeof t, " %s+%zX=%s", prefix, k * 8, what);
                paths += t;
            }
        }
    };
    std::vector<uint64_t> a(0x2000 / 8), b(0x800 / 8), c(0x400 / 8);
    if (!read_bytes(ped, a.data(), 0x2000))
        return;
    check(a, "ped");
    for (size_t i = 0; i < a.size(); ++i) {
        if (!is_pointer(a[i]) || a[i] == ped || !read_bytes(a[i], b.data(), 0x800))
            continue;
        ++reads;
        char p1[40];
        snprintf(p1, sizeof p1, "ped+%zX", i * 8);
        check(b, p1);
        for (size_t j = 0; j < b.size(); ++j) {
            if (!is_pointer(b[j]) || b[j] == a[i] || b[j] == ped || !read_bytes(b[j], c.data(), 0x400))
                continue;
            ++reads;
            char p2[60];
            snprintf(p2, sizeof p2, "ped+%zX+%zX", i * 8, j * 8);
            check(c, p2);
        }
    }
    char head[160];
    snprintf(head, sizeof head, "ped context: paths from the ped (%zu places read, keys %08X %08X):", reads, keys[0],
             keys[1]);
    log(head + (paths.empty() ? std::string(" none") : paths));
}

// Where the look object that looked up the watched hash leads: every pointer of it (two steps deep) that reaches the
// played character's ped, and all its words, for reading by hand.
void describe_marked_object(uintptr_t obj)
{
    uintptr_t ped = 0;
    read_bytes(g_base + kPlayerPedRva, &ped, sizeof ped);
    std::vector<uint64_t> body(0x480 / 8);
    if (!read_bytes(obj, body.data(), 0x480)) {
        log("ped context: marked object not readable");
        return;
    }
    std::string words;
    for (size_t i = 0; i < body.size(); ++i)
        if (body[i]) {
            char t[40];
            snprintf(t, sizeof t, " +%zX=%llX", i * 8, static_cast<unsigned long long>(body[i]));
            words += t;
        }
    char head[120];
    snprintf(head, sizeof head, "ped context: object %llX looked up the watched hash; player ped %llX; words:",
             static_cast<unsigned long long>(obj), static_cast<unsigned long long>(ped));
    log(head + words);
    std::string links;
    std::vector<uint64_t> a(0x800 / 8), b(0x400 / 8);
    for (size_t i = 0; i < body.size(); ++i) {
        const uint64_t p = body[i];
        if (p < 0x10000 || p > 0x7FFFFFFFFFFF || !read_bytes(p, a.data(), 0x800))
            continue;
        for (size_t j = 0; j < a.size(); ++j) {
            char t[80];
            if (a[j] == ped) {
                snprintf(t, sizeof t, " obj+%zX+%zX=ped", i * 8, j * 8);
                links += t;
            }
            const uint64_t q = a[j];
            if (j >= 0x200 / 8 || q < 0x10000 || q > 0x7FFFFFFFFFFF || !read_bytes(q, b.data(), 0x400))
                continue;
            for (size_t k = 0; k < b.size(); ++k)
                if (b[k] == ped) {
                    snprintf(t, sizeof t, " obj+%zX+%zX+%zX=ped", i * 8, j * 8, k * 8);
                    links += t;
                }
        }
    }
    // The look's lists: {u32 count, u32 capacity} then a pointer, from +0x188 on.
    for (size_t o = 0x188; o + 16 <= 0x340; o += 16) {
        uint32_t count = 0;
        std::memcpy(&count, reinterpret_cast<const uint8_t*>(body.data()) + o, 4);
        const uint64_t list = body[(o + 8) / 8];
        if (!count || count > 0x400 || list < 0x10000 || list > 0x7FFFFFFFFFFF)
            continue;
        std::vector<uint32_t> items(std::min<size_t>(count * 4, 256));
        if (!read_bytes(list, items.data(), items.size() * 4))
            continue;
        std::string text;
        for (uint32_t w : items) {
            char t[12];
            snprintf(t, sizeof t, " %X", w);
            text += t;
        }
        char head2[80];
        snprintf(head2, sizeof head2, "ped context: list +%zX (%u):", o, count);
        log(head2 + text);
    }
    log("ped context: from the object to the ped:" + (links.empty() ? std::string(" none") : links));
    find_paths_from_ped(ped, obj);
}

// kit swap (1.1.3): the look build resolves each kit of a look in 0x278F750 (look, ..., kit object, ...), the kit
// object's hash at +0x50. The look object names its body at +0xB0 (female 3639210EAB791B13, male AE1C116888BE974A,
// dev.240: Lucia's and Jason's looks). "kit_swap.request" lines "<kit> <own kit for female bodies> <own kit for male
// bodies>" (0: none) let that call resolve the own kit for the body; the kit object gets its own hash back after it,
// so whatever reads the ped's kits later (the save, the mod) sees the game's kit.
constexpr uint32_t kResolveKitRva = 0x278F750;
constexpr uint8_t kResolveKitCode[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
constexpr uint64_t kFemaleLookKey = 0x3639210EAB791B13ull, kMaleLookKey = 0xAE1C116888BE974Aull;
using ResolveKit = uint64_t (*)(uint8_t*, void*, void*, void*, void*, void*, void*, void*, void*, uint8_t*, uint64_t);
ResolveKit g_orig_resolve_kit = nullptr;
struct KitSwap {
    uint32_t kit = 0, female = 0, male = 0;
    bool keep = false; // dev.243: the kit object keeps the own kit after the call (is it read again later?)
};
std::array<KitSwap, 64> g_kit_swaps{};
std::atomic<size_t> g_kit_swap_count{0};
std::atomic<uint32_t> g_kit_swapped_female{0}, g_kit_swapped_male{0}, g_kit_swap_no_body{0};
std::atomic<uint64_t> g_kit_swap_other_key{0};
std::atomic<uint32_t> g_kit_swap_from_build{0};
std::atomic<uintptr_t> g_kit_swap_first{0}, g_kit_swap_build{0}; // research: the first argument and the build's look
std::atomic<uint32_t> g_kit_swap_store{
    0}; // research: the kit store the call looks the kit up in (first argument +0x10C)

uint64_t detour_resolve_kit(uint8_t* look, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7, void* a8,
                            void* a9, uint8_t* kit_object, uint64_t a11)
{
    GameCallMark mark("dev", "kit swap: resolve kit");
    const size_t n = g_kit_swap_count.load(std::memory_order_acquire);
    uint32_t own = 0, kit = 0;
    bool keep = false;
    if (n && kit_object && look) {
        kit = *reinterpret_cast<uint32_t*>(kit_object + 0x50);
        for (size_t i = 0; i < n; ++i)
            if (g_kit_swaps[i].kit == kit) {
                // dev.242: the first argument holds no key (0 in dev.241): the look object of the build this
                // thread runs (0x2795BD0, t_look_object) is asked
                uint64_t key = *reinterpret_cast<uint64_t*>(look + 0xB0);
                g_kit_swap_first.store(reinterpret_cast<uintptr_t>(look), std::memory_order_relaxed);
                g_kit_swap_build.store(reinterpret_cast<uintptr_t>(t_look_object), std::memory_order_relaxed);
                g_kit_swap_store.store(look[0x10C], std::memory_order_relaxed);
                keep = g_kit_swaps[i].keep;
                if (!key && t_look_object) {
                    key = *reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(t_look_object) + 0xB0);
                    g_kit_swap_from_build.fetch_add(1, std::memory_order_relaxed);
                }
                if (key == kFemaleLookKey) {
                    own = g_kit_swaps[i].female;
                    g_kit_swapped_female.fetch_add(own ? 1 : 0, std::memory_order_relaxed);
                } else if (key == kMaleLookKey) {
                    own = g_kit_swaps[i].male;
                    g_kit_swapped_male.fetch_add(own ? 1 : 0, std::memory_order_relaxed);
                } else {
                    g_kit_swap_no_body.fetch_add(1, std::memory_order_relaxed);
                    g_kit_swap_other_key.store(key, std::memory_order_relaxed);
                }
                break;
            }
    }
    if (!own)
        return g_orig_resolve_kit(look, a2, a3, a4, a5, a6, a7, a8, a9, kit_object, a11);
    *reinterpret_cast<uint32_t*>(kit_object + 0x50) = own;
    const uint64_t r = g_orig_resolve_kit(look, a2, a3, a4, a5, a6, a7, a8, a9, kit_object, a11);
    if (!keep)
        *reinterpret_cast<uint32_t*>(kit_object + 0x50) = kit;
    return r;
}

// dev.262: the resolve call alone left Lucia bald (dev.261, Nico 07:53 and 08:02): the kit object was already filled
// from the game kit's record (0x3E4AB30, its only caller is the look build's 0x2791FA0), so the copy model was never
// asked for. Here the kit object is filled from the own kit's record in the first place.
constexpr uint32_t kFillKitObjectRva = 0x3E4AB30;
constexpr uint8_t kFillKitObjectCode[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
using FillKitObject = uint64_t (*)(uint32_t, uint32_t, uint32_t, uint8_t*);
FillKitObject g_orig_fill_kit_object = nullptr;
std::atomic<uint32_t> g_kit_fill_female{0}, g_kit_fill_male{0}, g_kit_fill_no_key{0};

uint32_t own_kit_for_build(uint32_t kit)
{
    const size_t n = g_kit_swap_count.load(std::memory_order_acquire);
    for (size_t i = 0; i < n; ++i)
        if (g_kit_swaps[i].kit == kit) {
            const uint64_t key =
                t_look_object ? *reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(t_look_object) + 0xB0) : 0;
            if (key == kFemaleLookKey) {
                g_kit_fill_female.fetch_add(g_kit_swaps[i].female ? 1 : 0, std::memory_order_relaxed);
                return g_kit_swaps[i].female;
            }
            if (key == kMaleLookKey) {
                g_kit_fill_male.fetch_add(g_kit_swaps[i].male ? 1 : 0, std::memory_order_relaxed);
                return g_kit_swaps[i].male;
            }
            g_kit_fill_no_key.fetch_add(1, std::memory_order_relaxed);
            return 0;
        }
    return 0;
}

// dev.291: what the filled kit object of a swapped kit holds, per body, so the log tells whether Lucia's look gets
// the copy and Jason's the original without asking in game (kit object +0x10: the part's model, from part +8).
struct KitFillSeen {
    std::atomic<uint32_t> kit{0}, part{0}, count{0};
    std::atomic<uint64_t> model{0};
};
KitFillSeen g_fill_seen_female, g_fill_seen_male, g_fill_seen_other;

void note_kit_fill(uint32_t kit, uint32_t part, const uint8_t* kit_object)
{
    const uint64_t key = t_look_object ? *reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(t_look_object) + 0xB0) : 0;
    KitFillSeen& seen = key == kFemaleLookKey ? g_fill_seen_female
                        : key == kMaleLookKey ? g_fill_seen_male
                                              : g_fill_seen_other;
    seen.kit.store(kit, std::memory_order_relaxed);
    seen.part.store(part, std::memory_order_relaxed);
    seen.model.store(*reinterpret_cast<const uint64_t*>(kit_object + 0x10), std::memory_order_relaxed);
    seen.count.fetch_add(1, std::memory_order_relaxed);
}

bool is_listed_kit(uint32_t kit)
{
    const size_t n = g_kit_swap_count.load(std::memory_order_acquire);
    for (size_t i = 0; i < n; ++i)
        if (g_kit_swaps[i].kit == kit || g_kit_swaps[i].female == kit || g_kit_swaps[i].male == kit)
            return true;
    return false;
}

// dev.303: Lucia stayed bald with the copy in her kit object (dev.302): the kit object then names the own kit (+0x30,
// +0x50) while the look's kit list (look +0x190, u32 count at +0x18C, 24 B entries: +0 kit, +8 part) still names the
// game kit, and when the own kit is worn directly (07:01) both name it. The list entry gets the own kit too, so every
// later step of the look reads the same kit as when it is worn directly. 0x27756F0 writes the list anew from the
// look's items at each full build, so the game kit comes back there by itself.
std::atomic<uint32_t> g_kit_list_swapped{0}, g_kit_list_not_found{0};

// dev.308: still bald with list and kit object swapped (dev.303-307), while the own kit worn directly drew at once
// (09:13). The look's items (u32 count at +0x350, inline pointers from +0x358 to blocks of 16 entries of 8 bytes:
// u8 kind, u8, u8 flags, u8, u32 item; 0x2791BB0 matches kind-4 items against the kit list) still name the game
// item, and that is the last difference to wearing the own kit directly.
std::atomic<uint32_t> g_look_items_swapped{0};

void swap_look_items(uint8_t* look, uint32_t kit, uint32_t own)
{
    const uint32_t count = *reinterpret_cast<uint32_t*>(look + 0x350);
    if (!count || count > 16 * 16)
        return;
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t* const block = *reinterpret_cast<uint8_t**>(look + 0x358 + size_t(i >> 4) * 8);
        if (!block || !readable(block, 0x80, true))
            return;
        uint8_t* const entry = block + size_t(i & 15) * 8;
        if (entry[0] == 4 && *reinterpret_cast<uint32_t*>(entry + 4) == kit) {
            *reinterpret_cast<uint32_t*>(entry + 4) = own;
            g_look_items_swapped.fetch_add(1, std::memory_order_relaxed);
        }
    }
}

void swap_look_list_entry(uint32_t kit, uint32_t part, uint32_t own)
{
    if (!t_look_object)
        return;
    uint8_t* const look = static_cast<uint8_t*>(t_look_object);
    const uint32_t count = *reinterpret_cast<uint32_t*>(look + 0x18C);
    uint8_t* const list = *reinterpret_cast<uint8_t**>(look + 0x190);
    if (!list || !count || count > 256 || !readable(list, size_t(count) * 24, true)) {
        g_kit_list_not_found.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t* const entry = reinterpret_cast<uint32_t*>(list + size_t(i) * 24);
        if (entry[0] == kit && entry[2] == part) {
            entry[0] = own;
            g_kit_list_swapped.fetch_add(1, std::memory_order_relaxed);
            swap_look_items(look, kit, own);
            return;
        }
    }
    g_kit_list_not_found.fetch_add(1, std::memory_order_relaxed);
}

uint64_t detour_fill_kit_object(uint32_t store, uint32_t kit, uint32_t a3, uint8_t* kit_object)
{
    GameCallMark mark("dev", "kit swap: fill kit object");
    const uint32_t own = own_kit_for_build(kit);
    if (own)
        swap_look_list_entry(kit, a3, own);
    const uint64_t r = g_orig_fill_kit_object(store, own ? own : kit, a3, kit_object);
    if (is_listed_kit(kit))
        note_kit_fill(own ? own : kit, a3, kit_object);
    // dev.292: the ped's worn list is read from +0x50 (ped_worn_kits, the game's natives, outfits written into the
    // save): with the own kit there the mod saw no hairstyle and dressed Lucia every 0.6 s (dev.291, 08:17). Only the
    // parts come from the own kit; the kit object names the game's kit again, and the resolve hook swaps it per call.
    // dev.302: the own kit stays named in the kit object (dev.292 named the game kit again: Lucia bald, 08:30); the
    // mod reads it back as the game kit (set_worn_kit_original)
    return r;
}

void log_kit_fills_seen()
{
    const std::pair<const char*, KitFillSeen*> bodies[] = {
        {"female", &g_fill_seen_female}, {"male", &g_fill_seen_male}, {"no body key", &g_fill_seen_other}};
    for (const auto& [name, seen] : bodies)
        if (const uint32_t count = seen->count.exchange(0)) {
            char line[200];
            snprintf(line, sizeof line,
                     "kit swap: %s look: %u kit objects of listed kits, last kit %08X part %08X model %016llX", name,
                     count, seen->kit.load(), seen->part.load(), (unsigned long long)seen->model.load());
            log(line);
        }
}

void kit_swap_tick()
{
    const std::wstring path = g_dir + L"kit_swap.request";
    if (FILE* f = _wfopen(path.c_str(), L"r")) {
        size_t n = g_kit_swap_count.load();
        char text[128];
        while (n < g_kit_swaps.size() && fgets(text, sizeof text, f)) {
            unsigned kit = 0, female = 0, male = 0;
            char word[16] = {};
            if (sscanf(text, "%x %x %x %15s", &kit, &female, &male, word) < 3)
                continue;
            // a kit already listed is changed in place, so "keep" can be switched on without a reload
            size_t i = 0;
            while (i < n && g_kit_swaps[i].kit != kit)
                ++i;
            g_kit_swaps[i] = {kit, female, male, strcmp(word, "keep") == 0};
            if (i == n)
                g_kit_swap_count.store(++n, std::memory_order_release);
        }
        fclose(f);
        DeleteFileW(path.c_str());
        if (!g_orig_look_build)
            log(std::string("kit swap: look build hook ") +
                (hook_store_function(kLookBuildRva, kLookBuildCode, sizeof kLookBuildCode, &detour_look_build,
                                     &g_orig_look_build)
                     ? "on"
                     : "not placed"));
        if (!g_orig_resolve_kit) {
            const bool ok = hook_store_function(kResolveKitRva, kResolveKitCode, sizeof kResolveKitCode,
                                                &detour_resolve_kit, &g_orig_resolve_kit);
            log(std::string("kit swap: resolve hook ") + (ok ? "on" : "not placed"));
        }
        if (!g_orig_fill_kit_object) {
            const bool ok = hook_store_function(kFillKitObjectRva, kFillKitObjectCode, sizeof kFillKitObjectCode,
                                                &detour_fill_kit_object, &g_orig_fill_kit_object);
            log(std::string("kit swap: kit object hook ") + (ok ? "on" : "not placed"));
        }
        log("kit swap: " + std::to_string(n) + " kits swapped per body");
        return;
    }
    const uint32_t f = g_kit_swapped_female.exchange(0), m = g_kit_swapped_male.exchange(0),
                   x = g_kit_swap_no_body.exchange(0);
    if (f || m || x) {
        char line[400];
        snprintf(line, sizeof line,
                 "kit swap: own kits resolved for %u female and %u male looks; %u looks of another body (key %016llX); "
                 "%u keys from the build's look object (last first argument %llX, build look %llX, kit store %u)",
                 f, m, x, (unsigned long long)g_kit_swap_other_key.load(), g_kit_swap_from_build.exchange(0),
                 (unsigned long long)g_kit_swap_first.load(), (unsigned long long)g_kit_swap_build.load(),
                 g_kit_swap_store.load());
        log(line);
    }
    const uint32_t ff = g_kit_fill_female.exchange(0), fm = g_kit_fill_male.exchange(0),
                   fx = g_kit_fill_no_key.exchange(0);
    if (ff || fm || fx)
        log("kit swap: kit objects filled from own kits for " + std::to_string(ff) + " female and " +
            std::to_string(fm) + " male looks; " + std::to_string(fx) + " without a body key yet");
    const uint32_t ls = g_kit_list_swapped.exchange(0), ln = g_kit_list_not_found.exchange(0);
    if (ls || ln)
        log("kit swap: look list entries swapped to the own kit: " + std::to_string(ls) + ", not found: " +
            std::to_string(ln) + "; look items swapped: " + std::to_string(g_look_items_swapped.exchange(0)));
    log_kit_fills_seen();
}

void look_body_tick()
{
    const std::wstring path = g_dir + L"look_body.request";
    if (FILE* f = _wfopen(path.c_str(), L"r")) {
        fclose(f);
        DeleteFileW(path.c_str());
        if (!g_orig_look_build) {
            const bool ok = hook_store_function(kLookBuildRva, kLookBuildCode, sizeof kLookBuildCode,
                                                &detour_look_build, &g_orig_look_build);
            log(std::string("look body: look build hook ") + (ok ? "on" : "not placed"));
            if (!ok)
                return;
        }
        for (LookBodySeen& s : g_look_bodies) {
            s.ready = false;
            s.look = 0;
            s.owner = 0;
            s.owner_at = 0;
            s.french_crop = 0;
        }
        g_look_bodies_told = 0;
        g_look_body_on = true;
        log("look body: scanning new look objects");
        return;
    }
    for (; g_look_bodies_told < g_look_bodies.size() && g_look_bodies[g_look_bodies_told].ready.load();
         ++g_look_bodies_told) {
        const LookBodySeen& s = g_look_bodies[g_look_bodies_told];
        char line[500];
        snprintf(
            line, sizeof line,
            "look body: look %llX: Jason's model at +%X +%X +%X, Lucia's at +%X +%X +%X (0 = none, offset+4); "
            "+B0 %016llX %016llX %016llX %016llX, +10C %u, French Crop at +%X, %llu ms ago, owner %c (pointer at +%X)",
            (unsigned long long)s.look.load(), s.jason[0], s.jason[1], s.jason[2], s.lucia[0], s.lucia[1], s.lucia[2],
            (unsigned long long)s.words[0], (unsigned long long)s.words[1], (unsigned long long)s.words[2],
            (unsigned long long)s.words[3], s.store, s.french_crop, (unsigned long long)(GetTickCount64() - s.at_ms),
            s.owner ? s.owner : '-', s.owner_at);
        log(line);
    }
    if (g_look_bodies_told == g_look_bodies.size() && g_look_body_on) {
        g_look_body_on = false;
        log("look body: done");
    }
}

void ped_context_tick(double dt)
{
    g_main_thread = GetCurrentThreadId();
    const std::wstring path = g_dir + L"ped_context.request";
    if (FILE* f = _wfopen(path.c_str(), L"r")) {
        unsigned long long watched = 0x9B29D574E588E437ull;
        fscanf(f, "%llx", &watched);
        fclose(f);
        DeleteFileW(path.c_str());
        g_context_hash = watched;
        g_marked_object = 0;
        g_marked_told = false;
        if (!g_orig_look_build) {
            const bool ok = hook_store_function(kLookBuildRva, kLookBuildCode, sizeof kLookBuildCode,
                                                &detour_look_build, &g_orig_look_build);
            log(std::string("ped context: look build hook ") + (ok ? "on" : "not placed"));
            if (!ok)
                return;
        }
        if (!g_orig_asset_lookup) {
            const bool ok = hook_store_function(kAssetLookupRva, kAssetLookupCode, sizeof kAssetLookupCode,
                                                &detour_asset_lookup, &g_orig_asset_lookup);
            log(std::string("ped context: lookup hook ") + (ok ? "on" : "not placed"));
        }
        for (auto& o : g_look_objects)
            o.store(0);
        g_look_objects_told = 0;
        g_look_calls = g_lookups_inside = g_lookups_outside = 0;
        g_ped_context_left = 120.0;
        g_ped_context_on = true;
        log("ped context: watching for 120 s");
        return;
    }
    if (!g_ped_context_on)
        return;
    if (!g_marked_told && g_marked_object.load()) {
        g_marked_told = true;
        describe_marked_object(g_marked_object.load());
    }
    g_ped_context_left -= dt;
    if (g_ped_context_left > 0.0)
        return;
    g_ped_context_on = false;
    log("ped context: done, " + std::to_string(g_look_calls.load()) + " look builds, asset lookups inside one " +
        std::to_string(g_lookups_inside.load()) + ", outside " + std::to_string(g_lookups_outside.load()));
}

void copy_entries_tick()
{
    static double told = 0.0;
    const std::wstring path = g_dir + L"copy_entry.request";
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f) {
        const uint32_t answers = g_copy_answers.exchange(0);
        if (answers)
            log("copy entries: " + std::to_string(answers) + " lookups answered for copies");
        const uint32_t player = g_player_answers.exchange(0), others = g_other_peds.exchange(0);
        if (player) {
            char t[120];
            snprintf(t, sizeof t, "copy entries: player found in holder %llu at +%llX",
                     static_cast<unsigned long long>(g_last_match.load() >> 16),
                     static_cast<unsigned long long>(g_last_match.load() & 0xFFFF));
            log(t);
        }
        if (player || others)
            log("copy entries: originals answered with the copy for the played character " + std::to_string(player) +
                " times, left for other peds " + std::to_string(others) + " times");
        if (others) {
            uintptr_t player_ped = 0;
            read_bytes(g_base + kPlayerPedRva, &player_ped, 8);
            uint32_t key = 0;
            read_bytes(g_last_other[0].load() + 8, &key, 4);
            char t[200];
            snprintf(t, sizeof t, "copy entries: last other look %llX (key %08X) holders %llu first %llX, player %llX",
                     static_cast<unsigned long long>(g_last_other[0].load()), key,
                     static_cast<unsigned long long>(g_last_other[1].load()),
                     static_cast<unsigned long long>(g_last_other[2].load()),
                     static_cast<unsigned long long>(player_ped));
            log(t);
        }
        (void)told;
        return;
    }
    if (!g_orig_asset_lookup) {
        const bool ok = hook_store_function(kAssetLookupRva, kAssetLookupCode, sizeof kAssetLookupCode,
                                            &detour_asset_lookup, &g_orig_asset_lookup);
        log(std::string("copy entries: lookup hook ") + (ok ? "on" : "not placed"));
        if (!ok) {
            fclose(f);
            DeleteFileW(path.c_str());
            return;
        }
    }
    if (!g_orig_look_build) {
        const bool ok = hook_store_function(kLookBuildRva, kLookBuildCode, sizeof kLookBuildCode, &detour_look_build,
                                            &g_orig_look_build);
        log(std::string("copy entries: look build hook ") + (ok ? "on" : "not placed"));
    }
    uintptr_t reg = 0;
    std::memcpy(&reg, reinterpret_cast<const void*>(g_base + kAssetTableRva), sizeof reg);
    char line[200];
    while (fgets(line, sizeof line, f)) {
        unsigned long long orig = 0, copy = 0, lo = 0, hi = 0;
        char who[16] = {};
        const int fields = sscanf(line, "%llx %llx %llx %llx %15s", &orig, &copy, &lo, &hi, who);
        if (fields < 4 || !reg)
            continue;
        const bool player_only = fields == 5 && !std::strcmp(who, "player");
        uint32_t groups = 0;
        void* table = nullptr;
        std::memcpy(&groups, reinterpret_cast<const void*>(reg), sizeof groups);
        std::memcpy(&table, reinterpret_cast<const void*>(reg + 8), sizeof table);
        const uint64_t* v = g_orig_asset_lookup(groups, table, orig);
        const size_t n = g_copy_count.load();
        char out[300];
        if (!v || n >= kCopyMax) {
            snprintf(out, sizeof out, "copy entries: %016llX has no entry (or the list is full)", orig);
            log(out);
            continue;
        }
        CopyEntry& e = g_copies[n];
        if (!e.value)
            e.value = reinterpret_cast<uint64_t*>(lasting_bytes(4 * sizeof(uint64_t)));
        if (!e.value)
            continue;
        e.key = player_only ? orig : copy;
        e.player_only = player_only;
        e.value[0] = copy;
        e.value[1] = v[1] ? lo : 0;
        e.value[2] = v[2] ? hi : 0;
        e.value[3] = v[3];
        g_copy_count.store(n + 1, std::memory_order_release);
        snprintf(out, sizeof out,
                 "copy entries: %016llX answers like %016llX%s (original value %016llX %016llX %016llX %016llX)", copy,
                 orig, player_only ? " for the played character" : "", static_cast<unsigned long long>(v[0]),
                 static_cast<unsigned long long>(v[1]), static_cast<unsigned long long>(v[2]),
                 static_cast<unsigned long long>(v[3]));
        log(out);
    }
    fclose(f);
    DeleteFileW(path.c_str());
}

// ---- registry lookup (1.1.3): "registry_lookup.request" lines "<table> <hash>": table m = models (0x257FE90),
// 0..3 = the registry's other tables (0x257FF60: 0 and 1 a part's sets, 2 its strand group). Logs the value found
// and, where a word of it points into memory, the 0x80 bytes there.
constexpr uint32_t kRegistryTableLookupRva = 0x257FF60;
constexpr uint8_t kRegistryTableLookupCode[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xD6, 0x44, 0x89, 0xC2};
using RegistryTableLookup = uint64_t* (*)(void*, uint64_t, uint32_t);
// 0x874510(u16 entry of the model's value +0x1C, component): the list of an archive entry's component, e.g.
// A2C6E7B9 (read for a model's parts in 0x278CFF0): {?, u32 count, u32* items}.
constexpr uint32_t kEntryComponentRva = 0x874510;
constexpr uint8_t kEntryComponentCode[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x89, 0xD6, 0xE8};
using EntryComponent = uint8_t* (*)(uint32_t, uint32_t);
// 0x694620(hash, 0): the data object a model hash has in the map at 0x92510C8 (0x278C190 reads its +0x10 list of
// part resource hashes: the hair strands).
constexpr uint32_t kModelDataRva = 0x694620;
constexpr uint8_t kModelDataCode[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x58};
using ModelData = uint8_t* (*)(uint64_t, uint32_t);

void log_words(const char* what, uintptr_t at, size_t size)
{
    std::vector<uint64_t> words(size / 8);
    if (!read_bytes(at, words.data(), size)) {
        log(std::string("registry lookup: ") + what + " not readable");
        return;
    }
    std::string text = std::string("registry lookup: ") + what + ":";
    for (uint64_t w : words) {
        char t[24];
        snprintf(t, sizeof t, " %016llX", static_cast<unsigned long long>(w));
        text += t;
    }
    log(text);
}

void registry_lookup_tick()
{
    const std::wstring path = g_dir + L"registry_lookup.request";
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return;
    uintptr_t reg = 0;
    std::memcpy(&reg, reinterpret_cast<const void*>(g_base + kAssetTableRva), sizeof reg);
    const bool code_ok =
        code_matches(kRegistryTableLookupRva, kRegistryTableLookupCode, sizeof kRegistryTableLookupCode) &&
        code_matches(kAssetLookupRva, kAssetLookupCode, sizeof kAssetLookupCode);
    char line[200];
    while (code_ok && reg && fgets(line, sizeof line, f)) {
        char table[8] = {};
        unsigned long long hash = 0;
        if (sscanf(line, "%7s %llx", table, &hash) != 2)
            continue;
        uint64_t* value = nullptr;
        if (table[0] == 'c') {
            unsigned entry = 0, component = 0;
            if (sscanf(line, "%*s %x %x", &entry, &component) != 2 ||
                !code_matches(kEntryComponentRva, kEntryComponentCode, sizeof kEntryComponentCode))
                continue;
            auto get = reinterpret_cast<EntryComponent>(g_base + kEntryComponentRva);
            const uint8_t* list = get(entry, component);
            uint32_t count = 0;
            uint64_t items = 0;
            if (list) {
                read_bytes(reinterpret_cast<uintptr_t>(list) + 4, &count, 4);
                read_bytes(reinterpret_cast<uintptr_t>(list) + 8, &items, 8);
            }
            char what[120];
            snprintf(what, sizeof what, "entry %04X component %08X: list %llX, %u items", entry, component,
                     static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(list)), count);
            if (!list || !count || !items) {
                log(std::string("registry lookup: ") + what);
                continue;
            }
            std::vector<uint32_t> words(std::min<uint32_t>(count, 64));
            read_bytes(items, words.data(), words.size() * 4);
            std::string text = std::string("registry lookup: ") + what + ":";
            for (uint32_t w : words) {
                char t[12];
                snprintf(t, sizeof t, " %08X", w);
                text += t;
            }
            log(text);
            continue;
        }
        if (table[0] == 'd') {
            if (!code_matches(kModelDataRva, kModelDataCode, sizeof kModelDataCode))
                continue;
            auto get = reinterpret_cast<ModelData>(g_base + kModelDataRva);
            const uintptr_t data = reinterpret_cast<uintptr_t>(get(hash, 0));
            char what[80];
            snprintf(what, sizeof what, "data of %016llX at %llX", hash, static_cast<unsigned long long>(data));
            if (!data) {
                log(std::string("registry lookup: ") + what + " (none)");
                continue;
            }
            log_words(what, data, 0x40);
            uint64_t list = 0;
            read_bytes(data + 0x10, &list, 8);
            if (list >= 0x10000 && list <= 0x7FFFFFFFFFFF)
                log_words("  its list", list, 0x100);
            continue;
        }
        if (table[0] == 'm') {
            uint32_t groups = 0;
            void* entries = nullptr;
            std::memcpy(&groups, reinterpret_cast<const void*>(reg), sizeof groups);
            std::memcpy(&entries, reinterpret_cast<const void*>(reg + 8), sizeof entries);
            auto lookup = reinterpret_cast<AssetLookup>(g_base + kAssetLookupRva);
            value = lookup(groups, entries, hash);
        } else {
            auto lookup = reinterpret_cast<RegistryTableLookup>(g_base + kRegistryTableLookupRva);
            value = lookup(reinterpret_cast<void*>(reg), hash, static_cast<uint32_t>(atoi(table)));
        }
        char what[80];
        snprintf(what, sizeof what, "table %s %016llX value at %llX", table, hash,
                 static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(value)));
        if (!value) {
            log(std::string("registry lookup: ") + what + " (none)");
            continue;
        }
        log_words(what, reinterpret_cast<uintptr_t>(value) - 8, 0x40);
        uint64_t words[4] = {};
        read_bytes(reinterpret_cast<uintptr_t>(value), words, sizeof words);
        for (uint64_t w : words)
            if (w >= 0x10000 && w <= 0x7FFFFFFFFFFF) {
                char t[64];
                snprintf(t, sizeof t, "  at %llX", static_cast<unsigned long long>(w));
                log_words(t, w, 0x80);
            }
    }
    if (!code_ok)
        log("registry lookup: the lookup functions are not as expected, nothing read");
    fclose(f);
    DeleteFileW(path.c_str());
}

// ---- model data of copies (1.1.3): a hair model lists its strand parts in the data object 0x694620 finds for its
// hash (+0x10: u32 header, then the part hashes; 0x278C190 reads it). "model_data.request" lines
// "<copy> <original> <original part>=<copy part> ...": the copy answers with the original's object, the part hashes
// swapped for the copy's.
constexpr size_t kModelDataMax = 16;
constexpr size_t kModelObjectSize = 0x40, kModelListSize = 0x110;

struct CopyModelData {
    uint64_t copy = 0;
    uint8_t* object = nullptr; // lasting_bytes: kModelObjectSize
    uint8_t* list = nullptr;   // lasting_bytes: kModelListSize
};
std::array<CopyModelData, kModelDataMax> g_model_data{};
std::atomic<size_t> g_model_data_count{0};
std::atomic<uint32_t> g_model_data_answers{0};
ModelData g_orig_model_data = nullptr;

uint8_t* detour_model_data(uint64_t hash, uint32_t flags)
{
    GameCallMark mark("dev", "copy entries: model data");
    const size_t n = g_model_data_count.load(std::memory_order_acquire);
    for (size_t i = 0; i < n; ++i)
        if (g_model_data[i].copy == hash) {
            g_model_data_answers.fetch_add(1, std::memory_order_relaxed);
            return g_model_data[i].object;
        }
    return g_orig_model_data(hash, flags);
}

// ---- strand LODs of copies: 0x2BD1980(out, strand hash) finds a strand's LOD hashes ({pointer, count 3}); a line
// "lods <copy strand> <original strand> <copy lod1> <copy lod2> <copy lod3>" in model_data.request answers for the
// copy with its own LODs.
constexpr uint32_t kStrandLodsRva = 0x2BD1980;
constexpr uint8_t kStrandLodsCode[] = {0x56, 0x57, 0x44, 0x8B, 0x0D};
struct StrandLodList {
    void* items;
    uint32_t count, pad;
};
using StrandLods = void (*)(StrandLodList*, uint64_t);
struct CopyLods {
    uint64_t copy = 0;
    uint64_t* lods = nullptr; // lasting_bytes: 3 hashes (see lasting_bytes)
};
std::array<CopyLods, 64> g_copy_lods{};
std::atomic<size_t> g_copy_lods_count{0};
std::atomic<uint32_t> g_lods_answers{0};
StrandLods g_orig_strand_lods = nullptr;

void detour_strand_lods(StrandLodList* out, uint64_t hash)
{
    GameCallMark mark("dev", "copy entries: strand lods");
    const size_t n = g_copy_lods_count.load(std::memory_order_acquire);
    for (size_t i = 0; i < n; ++i)
        if (g_copy_lods[i].copy == hash) {
            g_lods_answers.fetch_add(1, std::memory_order_relaxed);
            out->items = g_copy_lods[i].lods;
            out->count = 3;
            out->pad = 0;
            return;
        }
    g_orig_strand_lods(out, hash);
}

void add_copy_lods(const char* line)
{
    if (!g_orig_strand_lods) {
        const bool ok = hook_store_function(kStrandLodsRva, kStrandLodsCode, sizeof kStrandLodsCode,
                                            &detour_strand_lods, &g_orig_strand_lods);
        log(std::string("model data: strand lod hook ") + (ok ? "on" : "not placed"));
        if (!ok)
            return;
    }
    unsigned long long copy = 0, orig = 0, l1 = 0, l2 = 0, l3 = 0;
    const size_t n = g_copy_lods_count.load();
    if (sscanf(line, "lods %llx %llx %llx %llx %llx", &copy, &orig, &l1, &l2, &l3) != 5 || n >= g_copy_lods.size())
        return;
    StrandLodList list{};
    g_orig_strand_lods(&list, orig);
    uint64_t* const lods = reinterpret_cast<uint64_t*>(lasting_bytes(3 * sizeof(uint64_t)));
    if (!lods)
        return;
    lods[0] = l1;
    lods[1] = l2;
    lods[2] = l3;
    g_copy_lods[n] = {copy, lods};
    g_copy_lods_count.store(n + 1, std::memory_order_release);
    char t[200];
    uint64_t first = 0;
    if (list.items && list.count)
        read_bytes(reinterpret_cast<uintptr_t>(list.items), &first, 8);
    snprintf(t, sizeof t, "model data: strand %016llX gets lods like %016llX (original: %u lods, first %016llX)", copy,
             orig, list.count, static_cast<unsigned long long>(first));
    log(t);
}

void add_model_data(const char* line);

void add_model_data(const char* line)
{
    std::istringstream in(line);
    std::string copy_text, orig_text, pair;
    if (!(in >> copy_text >> orig_text))
        return;
    const uint64_t copy = std::strtoull(copy_text.c_str(), nullptr, 16);
    const uint64_t orig = std::strtoull(orig_text.c_str(), nullptr, 16);
    const size_t n = g_model_data_count.load();
    const uintptr_t data = reinterpret_cast<uintptr_t>(g_orig_model_data(orig, 0));
    CopyModelData& d = g_model_data[std::min(n, kModelDataMax - 1)];
    uint64_t list = 0;
    if (n < kModelDataMax && !d.object) {
        d.object = lasting_bytes(kModelObjectSize);
        d.list = lasting_bytes(kModelListSize);
    }
    if (n >= kModelDataMax || !data || !d.object || !d.list || !read_bytes(data, d.object, kModelObjectSize) ||
        !read_bytes(data + 0x10, &list, 8) || !read_bytes(list, d.list, kModelListSize)) {
        log("model data: no data for " + orig_text + " (or the list is full)");
        return;
    }
    int swapped = 0;
    while (in >> pair) {
        const size_t eq = pair.find('=');
        if (eq == std::string::npos)
            continue;
        const uint64_t from = std::strtoull(pair.substr(0, eq).c_str(), nullptr, 16);
        const uint64_t to = std::strtoull(pair.substr(eq + 1).c_str(), nullptr, 16);
        for (size_t at = 4; at + 8 <= kModelListSize; at += 4) {
            uint64_t w = 0;
            std::memcpy(&w, d.list + at, 8);
            if (w == from) {
                std::memcpy(d.list + at, &to, 8);
                ++swapped;
                break;
            }
        }
    }
    const uint64_t own_list = reinterpret_cast<uintptr_t>(d.list);
    std::memcpy(d.object + 0x10, &own_list, 8);
    d.copy = copy;
    g_model_data_count.store(n + 1, std::memory_order_release);
    uint32_t header = 0;
    std::memcpy(&header, d.list, 4);
    log("model data: " + copy_text + " answers like " + orig_text + ", " + std::to_string(swapped) +
        " parts swapped (list header " + std::to_string(header) + ")");
}

void model_data_tick()
{
    const uint32_t answers = g_model_data_answers.exchange(0);
    if (answers)
        log("model data: " + std::to_string(answers) + " lookups answered for copies");
    const uint32_t lods = g_lods_answers.exchange(0);
    if (lods)
        log("model data: " + std::to_string(lods) + " strand lod lookups answered for copies");
    const std::wstring path = g_dir + L"model_data.request";
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return;
    if (!g_orig_model_data) {
        const bool ok = hook_store_function(kModelDataRva, kModelDataCode, sizeof kModelDataCode, &detour_model_data,
                                            &g_orig_model_data);
        log(std::string("model data: hook ") + (ok ? "on" : "not placed"));
    }
    char line[600];
    while (g_orig_model_data && fgets(line, sizeof line, f)) {
        if (!std::strncmp(line, "lods ", 5))
            add_copy_lods(line);
        else
            add_model_data(line);
    }
    fclose(f);
    DeleteFileW(path.c_str());
}

} // namespace

void store_trace_configure(uintptr_t image_base, const std::wstring& dir, void (*log_fn)(const std::string&))
{
    g_base = image_base;
    g_dir = dir;
    if (!g_dir.empty() && g_dir.back() != L'\\')
        g_dir += L'\\';
    g_log = log_fn;
}

bool store_trace_waiting()
{
    return dev_triggers() && !g_running &&
           GetFileAttributesW((g_dir + L"store_trace.request").c_str()) != INVALID_FILE_ATTRIBUTES;
}

void store_trace_tick(double dt)
{
    if (!g_base || !dev_triggers())
        return;
    // 1.1.3-dev.251: the request files are looked for twice a second, not every frame (seven file opens a frame
    // cost ~27 ms a second with developer=1); a running scan or watch goes on every frame.
    static double since_files = 0.0;
    const bool files_due = (since_files += dt) >= 0.5;
    if (files_due)
        since_files = 0.0;
    if (files_due || g_scanning)
        hash_scan_tick();
    if (files_due || g_handler)
        page_watch_tick(g_handler ? dt : 0.5);
    if (files_due) {
        copy_entries_tick();
        registry_lookup_tick();
        model_data_tick();
        ped_context_tick(0.5);
        look_body_tick();
        kit_swap_tick();
        look_scan_tick();
    }
    if (!g_running) {
        if (files_due && read_request())
            start_trace();
        return;
    }
    if ((g_flush += dt) >= 2.0) {
        g_flush = 0.0;
        refresh_watched_slots(); // a model the mod registered since gets its slot watched too
        tell_hits(false);
    }
    if ((g_left -= dt) <= 0.0)
        stop_trace();
}

void store_trace_stop() { end_page_watch(); }

} // namespace extshops
