#include "dev/store_trace.hpp"

#include "dev/dev_triggers.hpp"
#include "fit/body_fit.hpp"
#include "game/game_call_mark.hpp"

#include <windows.h>

#include <MinHook.h>

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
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
        char line[400];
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
struct Touch {
    uint32_t rva = 0;
    uint16_t page = 0, offset = 0;
    uint32_t count = 0;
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

void note_touch(uint32_t rva, size_t page, uintptr_t at)
{
    if (g_touch_busy.test_and_set(std::memory_order_acquire))
        return;
    const uint16_t off = static_cast<uint16_t>(at & 0xFFF);
    Touch* t = nullptr;
    for (size_t i = 0; i < g_touch_count && !t; ++i)
        if (g_touches[i].rva == rva && g_touches[i].offset == off && g_touches[i].page == page)
            t = &g_touches[i];
    if (!t && g_touch_count < kTouchMax) {
        t = &g_touches[g_touch_count++];
        t->rva = rva;
        t->page = static_cast<uint16_t>(page);
        t->offset = off;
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
                const uintptr_t rip = e->ContextRecord->Rip;
                note_touch(rip > g_base && rip - g_base < 0x10000000 ? static_cast<uint32_t>(rip - g_base) : 0, i, at);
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
        char line[160];
        snprintf(line, sizeof line, "page watch: page %u +%03X read by %s%07X, %u times", t.page, t.offset,
                 t.rva ? "" : "(outside the game) ", t.rva, t.count);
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
    hash_scan_tick();
    page_watch_tick(dt);
    if (!g_running) {
        if (read_request())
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
