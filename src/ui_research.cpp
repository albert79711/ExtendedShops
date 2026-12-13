// ExtendedShops - developer research: what the game's menus are built from. See ui_research.hpp.
#include "safe_lock.hpp"
#include "ui_research.hpp"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>
#include <utility>

namespace extshops {
namespace {

// Layout source element, as the game's own attribute lookup (RVA 0x5283330) and child walk read it.
constexpr size_t kAttributes = 0x08;     // array of 24-byte attributes
constexpr size_t kAttributeCount = 0x10; // u16
constexpr size_t kFlags = 0x1A;          // bit 0x20: children are an array
constexpr size_t kNextSibling = 0x30;
constexpr size_t kFirstChild = 0x48;
constexpr size_t kChildArray = 0x50;
constexpr size_t kChildArrayCount = 0x58;
constexpr size_t kElementBytes = 0x60;
constexpr uint8_t kArrayFlag = 0x20;

struct Attribute {
    const char* name;
    uint64_t value; // kind 0: text
    uint8_t kind;
    uint8_t pad[7];
};

// The colour store: pointer at this RVA, sorted table of 20-byte entries {name hash, four values}.
constexpr uint32_t kColorStoreRva = 0x09E24DB8u;
constexpr size_t kColorEntries = 0x28;
constexpr size_t kColorCount = 0x30;

constexpr size_t kMostElements = 60000;   // per game session
constexpr size_t kMostPerTree = 3000;
constexpr int kDeepest = 12;
constexpr unsigned kMostChildren = 256;

SafeMutex g_mutex;
std::wstring g_folder;
void (*g_log)(const std::string&) = nullptr;
std::unordered_set<const void*> g_written;
size_t g_elements = 0;
bool g_colors_written = false;

// Memory checks cost a system call each, so a tree's pages are checked once.
struct Pages {
    std::unordered_set<uintptr_t> ok;
    bool readable(const void* p, size_t n)
    {
        const uintptr_t first = reinterpret_cast<uintptr_t>(p) >> 12;
        const uintptr_t last = (reinterpret_cast<uintptr_t>(p) + n - 1) >> 12;
        // Only addresses a program can have: the emulator's memory query answered for others (a crash on 0.22.0).
        if (first < 0x10 || n == 0 || n > 0x100000 || (reinterpret_cast<uintptr_t>(p) >> 47) != 0 ||
            ((reinterpret_cast<uintptr_t>(p) + n - 1) >> 47) != 0)
            return false;
        for (uintptr_t page = first; page <= last; ++page) {
            if (ok.count(page))
                continue;
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery(reinterpret_cast<const void*>(page << 12), &mbi, sizeof mbi) ||
                mbi.State != MEM_COMMIT || mbi.Protect == 0 || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
                return false;
            ok.insert(page);
        }
        return true;
    }
};

// A short printable text at `p`, or nothing.
// printf onto a string.
template <typename... A>
void add(std::string& out, const char* format, A... a)
{
    char line[400];
    const int n = std::snprintf(line, sizeof line, format, a...);
    if (n > 0)
        out.append(line, static_cast<size_t>(n) < sizeof line ? static_cast<size_t>(n) : sizeof line - 1);
}

std::string text_at(Pages& pages, const void* p)
{
    std::string out;
    const char* s = static_cast<const char*>(p);
    for (size_t i = 0; i < 120; ++i) {
        if (!pages.readable(s + i, 1))
            return {};
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == 0)
            return out;
        if (c < 0x20 || c > 0x7E)
            return {};
        out += static_cast<char>(c);
    }
    return out;
}

template <typename T>
T read(const void* base, size_t offset)
{
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(base) + offset, sizeof v);
    return v;
}

void write_element(std::string& f, Pages& pages, const void* element, int depth, size_t& in_tree)
{
    if (depth > kDeepest || in_tree >= kMostPerTree || g_elements >= kMostElements)
        return;
    if (!pages.readable(element, kElementBytes))
        return;
    ++in_tree;
    ++g_elements;
    g_written.insert(element);

    add(f, "%*s<", depth * 2, "");
    const void* const name = read<const void*>(element, 0);
    const std::string name_text = name ? text_at(pages, name) : std::string();
    if (!name_text.empty())
        add(f, "%s", name_text.c_str());
    else
        add(f, "?%p", name);

    const auto* const attributes = read<const Attribute*>(element, kAttributes);
    const unsigned count = read<uint16_t>(element, kAttributeCount);
    if (attributes && count <= 64 && pages.readable(attributes, count * sizeof(Attribute))) {
        for (unsigned i = 0; i < count; ++i) {
            const Attribute& a = attributes[i];
            const std::string key = a.name ? text_at(pages, a.name) : std::string();
            add(f, " %s=", key.empty() ? "?" : key.c_str());
            if (a.kind == 0) {
                const std::string value = a.value ? text_at(pages, reinterpret_cast<const void*>(a.value)) : std::string();
                add(f, "\"%s\"", value.c_str());
            } else {
                float as_float;
                const uint32_t low = static_cast<uint32_t>(a.value);
                std::memcpy(&as_float, &low, sizeof as_float);
                add(f, "(kind %u) %016llX (%g)", a.kind, static_cast<unsigned long long>(a.value), as_float);
            }
        }
    }
    add(f, ">\n");

    unsigned linked = 0;
    for (const void* child = read<const void*>(element, kFirstChild); child && linked < kMostChildren;
         ++linked) {
        if (!pages.readable(child, kElementBytes))
            break;
        write_element(f, pages, child, depth + 1, in_tree);
        child = read<const void*>(child, kNextSibling);
    }
    if (linked == 0 && (read<uint8_t>(element, kFlags) & kArrayFlag) != 0) {
        const auto* const array = read<const void* const*>(element, kChildArray);
        const unsigned children = read<uint32_t>(element, kChildArrayCount);
        if (array && children <= kMostChildren && pages.readable(array, children * sizeof(void*)))
            for (unsigned i = 0; i < children; ++i)
                if (array[i])
                    write_element(f, pages, array[i], depth + 1, in_tree);
    }
}

} // namespace

void ui_research_configure(const std::wstring& folder, void (*log)(const std::string&))
{
    std::lock_guard<SafeMutex> g(g_mutex);
    g_folder = folder;
    g_log = log;
}

void ui_research_layout(void* element)
{
    if (!element)
        return;
    std::lock_guard<SafeMutex> g(g_mutex);
    if (g_folder.empty() || g_elements >= kMostElements || g_written.count(element))
        return;
    // The parser reads every kind of game data (tunables, hair shading ...): only trees of the interface are kept.
    std::string tree;
    Pages pages;
    size_t in_tree = 0;
    const size_t before = g_elements;
    write_element(tree, pages, element, 0, in_tree);
    if (tree.find("fwui") == std::string::npos) {
        g_elements = before; // does not count towards the limit
        if (g_written.size() > 200000)
            g_written.clear();
        return;
    }
    std::FILE* const f = _wfopen((g_folder + L"ExtendedShops_layout.txt").c_str(), L"ab");
    if (!f)
        return;
    SYSTEMTIME t{};
    GetLocalTime(&t);
    std::fprintf(f, "\n# %02u:%02u:%02u.%03u element %p\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, element);
    std::fwrite(tree.data(), 1, tree.size(), f);
    std::fclose(f);
    if (g_log && before < kMostElements && g_elements >= kMostElements)
        g_log("dev: layout dump: the limit of elements is reached, nothing more is written this session");
}

bool ui_research_colors(uintptr_t image_base)
{
    std::lock_guard<SafeMutex> g(g_mutex);
    if (g_folder.empty() || g_colors_written)
        return true;
    Pages pages;
    const void* const cell = reinterpret_cast<const void*>(image_base + kColorStoreRva);
    if (!pages.readable(cell, sizeof(void*)))
        return false;
    const void* const store = read<const void*>(cell, 0);
    if (!store || !pages.readable(store, 0x38))
        return false;
    const uint8_t* const entries = read<const uint8_t*>(store, kColorEntries);
    const unsigned count = read<uint16_t>(store, kColorCount);
    if (!entries || count == 0 || !pages.readable(entries, size_t(count) * 20))
        return false;
    std::FILE* const f = _wfopen((g_folder + L"ExtendedShops_colors.txt").c_str(), L"wb");
    if (!f)
        return false;
    std::fprintf(f, "# the game's colour table: %u entries at %p (name hash, four raw values, the same as numbers)\n",
                 count, static_cast<const void*>(entries));
    for (unsigned i = 0; i < count; ++i) {
        uint32_t v[5];
        float n[4];
        std::memcpy(v, entries + size_t(i) * 20, sizeof v);
        std::memcpy(n, v + 1, sizeof n);
        std::fprintf(f, "%08X  %08X %08X %08X %08X  %g %g %g %g\n", v[0], v[1], v[2], v[3], v[4], n[0], n[1], n[2],
                     n[3]);
    }
    std::fclose(f);
    g_colors_written = true;
    if (g_log)
        g_log("dev: colour table written to ExtendedShops_colors.txt (" + std::to_string(count) + " colours)");
    return true;
}

} // namespace extshops

// ---- 0.32.240 research: the game's pause menu list (for an own icon on the mod's pause row) ------------------------
// Read only through ReadProcessMemory (an unreadable address fails instead of faulting: VirtualQuery is no safe guard
// under the runners, two crashes in 0.22.x). Every element list with 5..10 children handed to the parser is written
// with raw bytes and attributes, before and after the call, to ExtendedShops_pause_layout.txt. Nothing is changed.
namespace extshops {
namespace {
SafeMutex g_pause_mutex;
std::wstring g_pause_folder;
void (*g_pause_log)(const std::string&) = nullptr;
int g_pause_lists = 0;
std::atomic<uint64_t> g_pause_list_ms{0}; // 0.32.252: when the pause list was last parsed
constexpr uint32_t kViseRowLabel = 0x4C415251u; // VISE's text key of plugin pause rows (vise.log "label=")

bool rd(const void* p, void* out, size_t n)
{
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    if (a < 0x10000 || (a >> 47) != 0 || ((a + n) >> 47) != 0)
        return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), p, out, n, &got) && got == n;
}

std::string safe_text(const void* p)
{
    std::string out;
    char block[16];
    const char* s = static_cast<const char*>(p);
    for (size_t at = 0; at < 128; at += sizeof block) {
        if (!rd(s + at, block, sizeof block)) {
            for (size_t i = 0; i < sizeof block; ++i) { // the text may end right before a page that cannot be read
                char c;
                if (!rd(s + at + i, &c, 1))
                    return {};
                if (c == 0)
                    return out;
                if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E)
                    return {};
                out += c;
            }
            continue;
        }
        for (char c : block) {
            if (c == 0)
                return out;
            if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E)
                return {};
            out += c;
        }
    }
    return out;
}

std::vector<const void*> children_of(const uint8_t (&e)[kElementBytes])
{
    std::vector<const void*> out;
    const void* child = read<const void*>(e, kFirstChild);
    for (unsigned n = 0; child && n < 64; ++n) {
        uint8_t c[kElementBytes];
        if (!rd(child, c, sizeof c))
            break;
        out.push_back(child);
        child = read<const void*>(c, kNextSibling);
        if (child == reinterpret_cast<const void*>(~uintptr_t(0)))
            break;
    }
    if (out.empty() && (read<uint8_t>(e, kFlags) & kArrayFlag) != 0) {
        const void* array = read<const void*>(e, kChildArray);
        const uint32_t count = read<uint32_t>(e, kChildArrayCount);
        if (array && count && count <= 64) {
            std::vector<const void*> ptrs(count);
            if (rd(array, ptrs.data(), count * sizeof(void*)))
                for (const void* p : ptrs)
                    if (p && p != reinterpret_cast<const void*>(~uintptr_t(0)))
                        out.push_back(p);
        }
    }
    return out;
}

// 0.32.246: element kinds seen in the first file: flags dword at +0x18; bit 0x200000 = a text value (text at +0x50,
// length at +0x58), bit 0x10000 = attributes at +0x08 (count +0x10); otherwise children (+0x48 first, +0x30 next).
constexpr uint32_t kTextNode = 0x200000u;
void write_pause_element(std::string& f, const void* element, int depth, bool& row_seen, int& budget)
{
    uint8_t e[kElementBytes];
    if (depth > 14 || --budget < 0 || !rd(element, e, sizeof e))
        return;
    const void* name = read<const void*>(e, 0);
    const std::string nt = name ? safe_text(name) : std::string();
    const uint32_t flags = read<uint32_t>(e, 0x18);
    add(f, "%*s<%s", depth * 2, "", nt.empty() ? "?" : nt.c_str());
    if (flags & 0x10000u) {
        const void* attrs = read<const void*>(e, kAttributes);
        const unsigned count = read<uint16_t>(e, kAttributeCount);
        if (attrs && count && count <= 16) {
            std::vector<Attribute> a(count);
            if (rd(attrs, a.data(), count * sizeof(Attribute)))
                for (const Attribute& x : a) {
                    const std::string key = x.name ? safe_text(x.name) : std::string();
                    const std::string vt = x.kind == 0 ? safe_text(reinterpret_cast<const void*>(x.value)) : std::string();
                    if (x.kind == 0)
                        add(f, " %s=\"%s\"", key.c_str(), vt.c_str());
                    else
                        add(f, " %s=(k%u)%llX", key.c_str(), x.kind, static_cast<unsigned long long>(x.value));
                    if (static_cast<uint32_t>(x.value) == kViseRowLabel)
                        row_seen = true;
                }
        }
    }
    if (flags & kTextNode) {
        const void* text = read<const void*>(e, 0x50);
        const uint32_t len = read<uint32_t>(e, 0x58);
        std::string t;
        if (text && len && len < 400) {
            t.resize(len);
            if (!rd(text, t.data(), len))
                t = "?";
        }
        for (char& c : t)
            if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E)
                c = '.';
        add(f, ">%s</>\n", t.c_str());
        if (t.find("4C415251") != std::string::npos || t.find("4c415251") != std::string::npos)
            row_seen = true;
        return;
    }
    add(f, "> @%p flags %08X\n", element, flags);
    for (const void* c : children_of(e))
        write_pause_element(f, c, depth + 1, row_seen, budget);
}
} // namespace

uint64_t pause_list_parsed_ms() { return g_pause_list_ms.load(); }

void pause_research_configure(const std::wstring& folder, void (*log)(const std::string&))
{
    std::lock_guard<SafeMutex> g(g_pause_mutex);
    g_pause_folder = folder;
    g_pause_log = log;
}

void pause_research(void* element, bool after)
{
    if (!element)
        return;
    // the list VISE puts its row into: the number of children changes during the call
    // (the parser calls itself for nested lists: a stack per thread)
    static thread_local std::vector<std::pair<const void*, size_t>> stack;
    if (g_pause_folder.empty())
        return;
    uint8_t e[kElementBytes];
    const size_t n = rd(element, e, sizeof e) ? children_of(e).size() : 0;
    if (!after) {
        if (stack.size() < 64)
            stack.emplace_back(element, n);
        return;
    }
    size_t before_count = n;
    while (!stack.empty()) {
        const auto top = stack.back();
        stack.pop_back();
        if (top.first == element) {
            before_count = top.second;
            break;
        }
    }
    if (before_count == n || n < 3 || n > 16)
        return;
    g_pause_list_ms = GetTickCount64();
    std::lock_guard<SafeMutex> g(g_pause_mutex);
    if (g_pause_lists >= 6)
        return;
    ++g_pause_lists;
    std::string f;
    SYSTEMTIME t{};
    GetLocalTime(&t);
    add(f, "\n# %02u:%02u:%02u.%03u list %p: %u children before the parse, %u after (a row was put in)\n", t.wHour,
        t.wMinute, t.wSecond, t.wMilliseconds, element, static_cast<unsigned>(before_count), static_cast<unsigned>(n));
    bool row_seen = false;
    int budget = 6000;
    write_pause_element(f, element, 0, row_seen, budget);
    if (row_seen)
        f += "# ^ holds VISE's pause row label 4C415251\n";
    if (std::FILE* out = _wfopen((g_pause_folder + L"ExtendedShops_pause_layout.txt").c_str(), L"ab")) {
        std::fwrite(f.data(), 1, f.size(), out);
        std::fclose(out);
    }
    if (g_pause_log)
        g_pause_log(std::string("dev: pause research: the list VISE put a row into was written (") +
                    (row_seen ? "our label found" : "label not seen") + ")");
}
} // namespace extshops
