#include "dev/type_probe.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "game/game_image.hpp"
#include "game/log.hpp"
#include "game/state_file.hpp"

namespace extshops {

namespace {

// A pointer counts as leading to a place when it points at it or at most this far before it (the place is a field
// of the struct the pointer points at).
constexpr uint64_t kWindow = 0x200;
// Five walks (three found no way, 2026-12-15): referrers of the type and its anchors, their referrers, theirs ... More places per step than this are not followed.
constexpr int kSteps = 5;
constexpr size_t kMostPlacesPerStep = 400;
// Developer tool, but it runs after every start and load while the developer plays: a small part of a frame (6 ms
// took a quarter of the tick for the minute a walk lasts, felt as lag; Vodka 2026-12-15 08:00).
constexpr double kBudgetMs = 2.0;
constexpr size_t kChunk = 1 << 20;

void say(const char* format, ...)
{
    char line[400];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof line, format, args);
    va_end(args);
    log_text_line(LogArea::Dev, std::string("type probe: ") + line);
}

// A place the walk found: the memory at `at` holds a pointer that leads, `offset` bytes on, to place `parent`
// (-1 = the type itself). hash_site: the type's hash stored apart from the type (a table of types by hash?).
struct Place {
    uint64_t at = 0;
    int parent = -1;
    uint64_t offset = 0;
    int step = 0;
    bool hash_site = false;
    // An anchor is no pointer: a start of the memory the type lies in (its allocation, its region, its 2 MB and
    // 64 KB block). The type was 0x8228 into a 2 MB block at every start seen, so a fixed pointer to such a start
    // plus a fixed distance is a way too. `offset` is the distance from the anchor to the type, added without a read.
    bool anchor = false;
};

// A way found from the exe to the type: the pointer at exe+rva, then the offsets, the last one ends on the type.
struct Chain {
    std::string module; // empty: the game's exe; else the file name of another module (the runner, a DLL)
    uint64_t rva = 0;
    std::vector<uint64_t> offsets;
    bool through_hash = false;
};

struct Probe {
    uint64_t type = 0, hash = 0;
    uintptr_t image = 0, image_end = 0;
    std::vector<Place> places;
    std::vector<std::pair<uint64_t, int>> targets; // address, place index (-1 = the type), sorted
    int step = -1;                                 // -1: no walk running
    uintptr_t next = 0x10000;
    uintptr_t region_end = 0; // end of the region `next` is in (asked of Windows once per region)
    bool region_wanted = false;
    uintptr_t region_module = 0; // the module the region belongs to (0: no module's memory)
    size_t found_this_step = 0, dropped_this_step = 0, image_hits = 0;
    uint64_t started_ms = 0;
};

Probe g_probe;
std::vector<Chain> g_chains; // all found this game start and read from the file of earlier ones
bool g_file_read = false;

std::wstring chains_path(const std::wstring& folder) { return folder + L"type_probe_chains.txt"; }

std::string chain_text(const Chain& c)
{
    char part[40];
    std::snprintf(part, sizeof part, "+%llX", static_cast<unsigned long long>(c.rva));
    std::string text = (c.module.empty() ? std::string("exe") : "mod:" + c.module) + part;
    for (uint64_t off : c.offsets) {
        std::snprintf(part, sizeof part, " >+%llX", static_cast<unsigned long long>(off));
        text += part;
    }
    return text + (c.through_hash ? " (via hash)" : "");
}

void read_chain_file(const std::wstring& folder)
{
    g_file_read = true;
    std::FILE* f = _wfopen(chains_path(folder).c_str(), L"r");
    if (!f)
        return;
    char line[512];
    while (std::fgets(line, sizeof line, f)) {
        Chain c;
        const char* p = line;
        unsigned long long value = 0;
        int used = 0;
        char module[100] = {};
        if (std::sscanf(p, "mod:%99[^+]+%llX%n", module, &value, &used) == 2)
            c.module = module;
        else if (std::sscanf(p, "exe+%llX%n", &value, &used) != 1)
            continue;
        c.rva = value;
        p += used;
        while (std::sscanf(p, " >+%llX%n", &value, &used) == 1) {
            c.offsets.push_back(value);
            p += used;
        }
        c.through_hash = std::strstr(p, "via hash") != nullptr;
        if (!c.offsets.empty())
            g_chains.push_back(c);
    }
    std::fclose(f);
    say("%zu ways from earlier game starts read from type_probe_chains.txt", g_chains.size());
}

void write_chain_file(const std::wstring& folder)
{
    const std::wstring path = chains_path(folder);
    if (std::FILE* f = open_new_version(path)) {
        for (const Chain& c : g_chains)
            std::fprintf(f, "%s\n", chain_text(c).c_str());
        put_new_version(f, path);
    }
}

// Follows a chain in today's memory: where it ends (0 = broken on the way).
uint64_t follow(const Chain& c, uintptr_t image)
{
    const uintptr_t base = c.module.empty() ? image : reinterpret_cast<uintptr_t>(GetModuleHandleA(c.module.c_str()));
    if (!base)
        return 0;
    uint64_t at = base + c.rva;
    for (size_t i = 0; i < c.offsets.size(); ++i) {
        if (!readable(reinterpret_cast<const void*>(at), 8))
            return 0;
        at = *reinterpret_cast<const uint64_t*>(at) + c.offsets[i];
    }
    return at;
}

// The type is found the way the booking checks it: its hash 16 bytes in. A chain through a hash site ends on the
// hash, so the type would be 16 bytes before it.
bool chain_reaches(const Chain& c, uintptr_t image, uint64_t type)
{
    const uint64_t end = follow(c, image);
    return end && (end == type || (c.through_hash && end == type + 0x10));
}

void check_known_chains(const Probe& p)
{
    size_t holding = 0;
    for (const Chain& c : g_chains) {
        const bool holds = chain_reaches(c, p.image, p.type);
        holding += holds ? 1 : 0;
        say("%s %s", holds ? "HOLDS" : "broken", chain_text(c).c_str());
    }
    if (!g_chains.empty())
        say("%zu of %zu known ways lead to the type at %llX", holding, g_chains.size(),
            static_cast<unsigned long long>(p.type));
}

Chain chain_from(const Probe& p, const std::string& module, uint64_t rva, uint64_t offset, int place)
{
    Chain c;
    c.module = module;
    c.rva = rva;
    c.offsets.push_back(offset);
    for (int i = place; i >= 0; i = p.places[i].parent) {
        if (p.places[i].anchor)
            c.offsets.back() += p.places[i].offset; // from the anchor on to the type without a read
        else
            c.offsets.push_back(p.places[i].offset);
        c.through_hash = c.through_hash || p.places[i].hash_site;
    }
    // A hash site is itself the end: its "offset" to the type is not followed.
    if (c.through_hash)
        c.offsets.pop_back();
    return c;
}

// The file name of a module other than the game's exe ("" for the exe itself).
std::string module_name(const Probe& p, uintptr_t module)
{
    if (!module || module == p.image)
        return {};
    char path[MAX_PATH] = {};
    GetModuleFileNameA(reinterpret_cast<HMODULE>(module), path, MAX_PATH);
    const char* slash = std::strrchr(path, '\\');
    return slash ? slash + 1 : path;
}

void note_image_hit(Probe& p, uintptr_t module, uint64_t at, uint64_t offset, int place, const std::wstring& folder)
{
    ++p.image_hits;
    const Chain c = chain_from(p, module_name(p, module), at - module, offset, place);
    for (const Chain& known : g_chains)
        if (known.module == c.module && known.rva == c.rva && known.offsets == c.offsets)
            return;
    if (g_chains.size() >= 200)
        return;
    g_chains.push_back(c);
    say("FOUND way from a module: %s (step %d)", chain_text(c).c_str(), p.step + 1);
    write_chain_file(folder);
}

void set_targets(Probe& p)
{
    p.targets.clear();
    if (p.step == 0)
        p.targets.push_back({p.type, -1});
    for (int i = 0; i < static_cast<int>(p.places.size()); ++i)
        if (p.places[i].step == p.step)
            p.targets.push_back({p.places[i].at, i});
    std::sort(p.targets.begin(), p.targets.end());
    p.next = 0x10000;
    p.region_end = 0;
    p.found_this_step = p.dropped_this_step = 0;
}

// Where a place lies, for the log: the start of its allocation and of its region, and what kind of memory it is.
std::string where_text(uint64_t at)
{
    MEMORY_BASIC_INFORMATION m{};
    if (!VirtualQuery(reinterpret_cast<const void*>(at), &m, sizeof m))
        return "unknown memory";
    char text[160];
    const auto allocation = reinterpret_cast<uintptr_t>(m.AllocationBase);
    std::snprintf(text, sizeof text, "allocation %llX+%llX, region %llX of %llX bytes, %s",
                  static_cast<unsigned long long>(allocation), static_cast<unsigned long long>(at - allocation),
                  static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(m.BaseAddress)),
                  static_cast<unsigned long long>(m.RegionSize),
                  m.Type == MEM_IMAGE    ? "a module"
                  : m.Type == MEM_MAPPED ? "mapped"
                                         : "private");
    return text;
}

// The starts of the memory the type lies in become targets of the first walk beside the type itself.
void add_anchors(Probe& p)
{
    say("the type lies in %s", where_text(p.type).c_str());
    MEMORY_BASIC_INFORMATION m{};
    if (!VirtualQuery(reinterpret_cast<const void*>(p.type), &m, sizeof m))
        return;
    const uint64_t starts[] = {reinterpret_cast<uintptr_t>(m.AllocationBase),
                               reinterpret_cast<uintptr_t>(m.BaseAddress), p.type & ~0x1FFFFFull, p.type & ~0xFFFFull};
    for (const uint64_t start : starts) {
        const bool known = std::any_of(p.places.begin(), p.places.end(),
                                       [&](const Place& place) { return place.anchor && place.at == start; });
        if (!start || start == p.type || known)
            continue;
        Place anchor;
        anchor.at = start;
        anchor.offset = p.type - start;
        anchor.anchor = true;
        p.places.push_back(anchor);
        say("anchor %llX (the type is +%llX from it)", static_cast<unsigned long long>(start),
            static_cast<unsigned long long>(p.type - start));
    }
}

void start_probe(uint64_t type, uint64_t hash)
{
    Probe& p = g_probe;
    p = Probe{};
    p.type = type;
    p.hash = hash;
    p.image = find_game_image();
    if (p.image) {
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(p.image);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(p.image + dos->e_lfanew);
        p.image_end = p.image + nt->OptionalHeader.SizeOfImage;
    }
    // Room for everything at once: the probe's own lists hold the addresses it looks for and must not move while it
    // walks (an old copy left in freed memory would be found as a pointer).
    p.places.reserve(kSteps * kMostPlacesPerStep + kMostPlacesPerStep + 8);
    p.targets.reserve(kSteps * kMostPlacesPerStep + kMostPlacesPerStep + 9);
    p.step = 0;
    p.started_ms = GetTickCount64();
    const auto* cell = reinterpret_cast<const uint64_t*>(type);
    say("type %llX (exe at %llX): first words %llX %llX %llX %llX %llX %llX", static_cast<unsigned long long>(type),
        static_cast<unsigned long long>(p.image), static_cast<unsigned long long>(cell[0]),
        static_cast<unsigned long long>(cell[1]), static_cast<unsigned long long>(cell[2]),
        static_cast<unsigned long long>(cell[3]), static_cast<unsigned long long>(cell[4]),
        static_cast<unsigned long long>(cell[5]));
    add_anchors(p);
    check_known_chains(p);
    set_targets(p);
}

bool region_wanted(const MEMORY_BASIC_INFORMATION& m)
{
    if (m.State != MEM_COMMIT || (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
        return false;
    // Every module's data (the game's exe, the runner, DLLs): a pointer there has a fixed place in its module.
    if (m.Type == MEM_IMAGE)
        return m.Protect == PAGE_READONLY || m.Protect == PAGE_READWRITE || m.Protect == PAGE_WRITECOPY;
    return (m.Type == MEM_PRIVATE || m.Type == MEM_MAPPED) && m.Protect == PAGE_READWRITE;
}

bool inside(uint64_t at, const void* data, size_t bytes)
{
    const auto from = reinterpret_cast<uint64_t>(data);
    return at >= from && at < from + bytes;
}

// The probe's own lists, its read buffer and the thread's stack hold the very addresses it looks for.
bool is_probes_own(const Probe& p, uint64_t at, const std::vector<uint64_t>& buffer)
{
    static uint64_t stack_low = 0, stack_high = 0;
    if (!stack_high) {
        ULONG_PTR low = 0, high = 0;
        GetCurrentThreadStackLimits(&low, &high);
        stack_low = low;
        stack_high = high;
    }
    return (at >= stack_low && at < stack_high) || inside(at, buffer.data(), buffer.size() * sizeof(uint64_t)) ||
           inside(at, p.places.data(), p.places.capacity() * sizeof(Place)) ||
           inside(at, p.targets.data(), p.targets.capacity() * sizeof(p.targets[0]));
}

void look_at_word(Probe& p, uint64_t at, uint64_t value, const std::wstring& folder,
                  const std::vector<uint64_t>& buffer)
{
    const bool maybe_hash = p.step == 0 && value == p.hash;
    const bool maybe_pointer =
        !p.targets.empty() && value + kWindow >= p.targets.front().first && value <= p.targets.back().first;
    if ((!maybe_hash && !maybe_pointer) || is_probes_own(p, at, buffer))
        return;
    if (maybe_hash && at != p.type + 0x10 && p.places.size() < kMostPlacesPerStep) {
        p.places.push_back(Place{at, -1, 0, 1, true});
        say("hash also stored at %llX (not the type)", static_cast<unsigned long long>(at));
    }
    if (!maybe_pointer)
        return;
    auto it = std::lower_bound(p.targets.begin(), p.targets.end(), std::make_pair(value, -2));
    for (; it != p.targets.end() && it->first - value <= kWindow; ++it) {
        // An anchor counts only when pointed at exactly: graphics DLLs hold hundreds of values just below
        // 1D00000000 (2026-12-15 08:09), none of them a way.
        if (it->second >= 0 && p.places[it->second].anchor && it->first != value)
            continue;
        // The game's exe (whatever kind of memory the runner loaded it into) or another module
        const uintptr_t module = at >= p.image && at < p.image_end ? p.image : p.region_module;
        if (module) {
            note_image_hit(p, module, at, it->first - value, it->second, folder);
            continue;
        }
        if (p.step + 1 >= kSteps)
            continue;
        if (p.found_this_step >= kMostPlacesPerStep) {
            ++p.dropped_this_step;
            continue;
        }
        ++p.found_this_step;
        p.places.push_back(Place{at, it->second, it->first - value, p.step + 1, false});
    }
}

double ms_since(const LARGE_INTEGER& from)
{
    LARGE_INTEGER now, frequency;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&frequency);
    return 1000.0 * static_cast<double>(now.QuadPart - from.QuadPart) / static_cast<double>(frequency.QuadPart);
}

// The places a walk found, for reading the log afterwards: where each lies and what it points at.
void log_places_of_step(const Probe& p, int step)
{
    int told = 0;
    for (size_t i = 0; i < p.places.size() && told < 40; ++i) {
        const Place& place = p.places[i];
        if (place.step != step || place.anchor)
            continue;
        ++told;
        say("  place %zu at %llX points +%llX before %s; it lies in %s", i, static_cast<unsigned long long>(place.at),
            static_cast<unsigned long long>(place.offset),
            place.parent < 0 ? "the type" : ("place " + std::to_string(place.parent)).c_str(),
            where_text(place.at).c_str());
    }
}

void finish_step(Probe& p)
{
    say("step %d done: %zu places point near the step before (%zu more not followed), %zu pointers in modules so far, "
        "%llu ms",
        p.step + 1, p.found_this_step, p.dropped_this_step, p.image_hits,
        static_cast<unsigned long long>(GetTickCount64() - p.started_ms));
    log_places_of_step(p, p.step + 1);
    ++p.step;
    if (p.step >= kSteps) {
        say("done for type %llX: %zu ways from a module known now (type_probe_chains.txt)",
            static_cast<unsigned long long>(p.type), g_chains.size());
        p.step = -1;
        return;
    }
    set_targets(p);
}

void walk_a_little(Probe& p, const std::wstring& folder)
{
    static std::vector<uint64_t> buffer(kChunk / sizeof(uint64_t));
    LARGE_INTEGER started;
    QueryPerformanceCounter(&started);
    while (p.step >= 0 && ms_since(started) < kBudgetMs) {
        // Windows is asked once per region (dev.53): VirtualQuery inside a large region looks through it to its
        // end, so a query per chunk cost several ms each.
        if (p.next >= p.region_end) {
            MEMORY_BASIC_INFORMATION m{};
            if (p.next >= 0x7FFFFFFF0000ull || !VirtualQuery(reinterpret_cast<void*>(p.next), &m, sizeof m)) {
                finish_step(p);
                continue;
            }
            p.region_end = reinterpret_cast<uintptr_t>(m.BaseAddress) + m.RegionSize;
            p.region_wanted = region_wanted(m);
            p.region_module = m.Type == MEM_IMAGE ? reinterpret_cast<uintptr_t>(m.AllocationBase) : 0;
        }
        if (!p.region_wanted) {
            p.next = p.region_end;
            continue;
        }
        const size_t bytes = std::min<size_t>(kChunk, p.region_end - p.next);
        SIZE_T got = 0;
        if (ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(p.next), buffer.data(), bytes, &got))
            for (size_t i = 0; i < got / sizeof(uint64_t); ++i) {
                const uint64_t at = p.next + i * sizeof(uint64_t);
                look_at_word(p, at, buffer[i], folder, buffer);
            }
        p.next += bytes;
    }
}

} // namespace

void type_probe_tick(uint64_t type, uint64_t hash, const std::wstring& folder)
{
    if (!g_file_read)
        read_chain_file(folder);
    Probe& p = g_probe;
    if (type && type != p.type && readable(reinterpret_cast<const void*>(type), 0x30)) {
        if (p.step >= 0 && p.type)
            say("type moved to %llX before the probe of %llX ended: starting over",
                static_cast<unsigned long long>(type), static_cast<unsigned long long>(p.type));
        start_probe(type, hash);
    }
    if (p.step >= 0 && p.type)
        walk_a_little(p, folder);
}

} // namespace extshops
