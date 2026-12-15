#include "game/game_call_mark.hpp"

#include <cstdio>

namespace extshops {

std::string last_game_call_text(uint32_t crashing_thread)
{
    using namespace game_call_mark_parts;
    const uint32_t number = g_number.load(std::memory_order_relaxed);
    if (!number)
        return "none";
    const char* area = g_area.load(std::memory_order_relaxed);
    const char* name = g_name.load(std::memory_order_relaxed);
    const uint64_t hash = g_hash.load(std::memory_order_relaxed);
    const uint32_t thread = g_thread.load(std::memory_order_relaxed);
    const bool came_back = g_returned_number.load(std::memory_order_relaxed) == number;
    char what[64] = "";
    if (hash)
        std::snprintf(what, sizeof what, "%snative 0x%016llX", name ? " " : "", static_cast<unsigned long long>(hash));
    char text[320];
    std::snprintf(text, sizeof text, "%s: %s%s on thread %u%s, %s", area ? area : "?", name ? name : "", what,
                  static_cast<unsigned>(thread),
                  crashing_thread && crashing_thread == thread ? " (the crashing thread)" : "",
                  came_back ? "came back" : "still running");
    return text;
}

} // namespace extshops
