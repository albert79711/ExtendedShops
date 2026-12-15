// ExtendedShops - NPC styles that are copies of another style (see the header).
#include "shop/style_copies.hpp"

#include "game/safe_lock.hpp"
#include "generated/proven_copies.hpp"
#include "shop/virtual_items.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace extshops {

namespace {

SafeMutex g_mutex;
std::atomic<bool> g_show_proven{false};          // ini compare_identical: proven copies shown to compare them
std::unordered_map<uint32_t, uint32_t> g_marked; // copy -> the group's first style, guarded by g_mutex

uint32_t proven_original(uint32_t kit)
{
    if (g_show_proven.load(std::memory_order_relaxed))
        return 0;
    const ProvenCopy* const end = std::end(kProvenCopies);
    const ProvenCopy* const it = std::lower_bound(std::begin(kProvenCopies), end, kit,
                                                  [](const ProvenCopy& c, uint32_t k) { return c.kit < k; });
    return it != end && it->kit == kit ? it->original : 0;
}

// The keys of a group line of copy_check.txt, in its order: "D12 same Beard colour: KEY name | KEY name ...".
// Only lines of one group (D, H ...) count: a list across groups (U1, U2) is no group of copies.
bool read_same_group(const char* line, std::vector<uint32_t>& keys)
{
    char group[16] = {}, verdict[16] = {};
    if (std::sscanf(line, "%15s %15s", group, verdict) != 2 || std::strcmp(verdict, "same") != 0 || group[0] == 'U')
        return false;
    const char* p = std::strchr(line, ':');
    while (p) {
        ++p;
        while (*p == ' ')
            ++p;
        char* end = nullptr;
        const unsigned long key = std::strtoul(p, &end, 16);
        if (end - p == 8)
            keys.push_back(static_cast<uint32_t>(key));
        p = std::strchr(p, '|');
    }
    return keys.size() > 1;
}

} // namespace

bool is_proven_copy(uint32_t kit) { return proven_original(kit) != 0; }

uint32_t original_of_copy(uint32_t kit)
{
    if (const uint32_t original = proven_original(kit))
        return original;
    std::lock_guard<SafeMutex> g(g_mutex);
    const auto it = g_marked.find(kit);
    return it != g_marked.end() ? it->second : 0;
}

size_t proven_copy_count() { return std::size(kProvenCopies); }

size_t marked_copy_count()
{
    std::lock_guard<SafeMutex> g(g_mutex);
    return g_marked.size();
}

void style_copies_load(const std::wstring& copy_check_file, bool show_proven, void (*log)(const std::string&))
{
    g_show_proven.store(show_proven);
    std::unordered_map<uint32_t, uint32_t> marked;
    if (std::FILE* f = _wfopen(copy_check_file.c_str(), L"r")) {
        static char line[16384]; // a group line names every style of the group; start thread only
        std::vector<uint32_t> keys;
        while (std::fgets(line, sizeof line, f)) {
            keys.clear();
            if (!read_same_group(line, keys))
                continue;
            // The first style that stays in the shops keeps the look; a proven copy points at its own original.
            uint32_t keep = 0;
            for (uint32_t k : keys)
                if (!proven_original(k)) {
                    keep = k;
                    break;
                }
            for (uint32_t k : keys)
                if (keep && k != keep && is_virtual_item(k) && !proven_original(k))
                    marked.emplace(k, keep);
        }
        std::fclose(f);
    }
    // A chain (A marked a copy of B in one group, B of C in another) ends at the style that stays.
    for (auto& [kit, original] : marked)
        for (int i = 0; i < 8; ++i) {
            const auto next = marked.find(original);
            if (next == marked.end() || next->second == kit)
                break;
            original = next->second;
        }
    std::erase_if(marked, [](const auto& m) { return m.first == m.second; });
    const size_t n = marked.size();
    {
        std::lock_guard<SafeMutex> g(g_mutex);
        g_marked = std::move(marked);
    }
    if (log)
        log("style copies: " + std::to_string(std::size(kProvenCopies)) + " proven copies " +
            (show_proven ? "shown to compare (compare_identical=1)" : "left out") + ", " + std::to_string(n) +
            " marked as copies in copy_check.txt hidden");
}

} // namespace extshops
