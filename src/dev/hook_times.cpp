#include "dev/hook_times.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>

namespace extshops {
namespace {

constexpr size_t kSlots = static_cast<size_t>(Timed::Count);
constexpr const char* kNames[kSlots] = {"tick",
                                        "item lists",
                                        "item lookups",
                                        "item natives",
                                        "unlock tests",
                                        "text lookup",
                                        "UI data",
                                        "menu binding",
                                        "menu binding (mod's part)",
                                        "pictures",
                                        "shop look (mod's part)",
                                        "previewed kit (mod's part)",
                                        "remove tile preview"};
// Below these the mod cannot be what makes the game stutter (one frame at 60 fps: 16.7 ms).
constexpr double kHitchMs = 16.0;      // one call as long as a frame at 60 fps
constexpr double kBusySecondMs = 60.0; // a second in which the hooks took this long in all

std::atomic<bool> g_on{false};
std::atomic<long long> g_ticks[kSlots];
std::atomic<long long> g_longest[kSlots];
std::atomic<unsigned> g_calls[kSlots];
std::atomic<std::string (*)()> g_detail[kSlots];

long long now()
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

double to_ms(long long ticks)
{
    static const double per_ms = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart) / 1000.0;
    }();
    return static_cast<double>(ticks) / per_ms;
}

} // namespace

void hook_times_enable(bool on) { g_on.store(on, std::memory_order_relaxed); }
bool hook_times_on() { return g_on.load(std::memory_order_relaxed); }

void hook_times_detail(Timed slot, std::string (*detail)())
{
    g_detail[static_cast<size_t>(slot)].store(detail, std::memory_order_relaxed);
}

HookTimer::HookTimer(Timed slot) : slot_(slot), start_(g_on.load(std::memory_order_relaxed) ? now() : 0) {}

HookTimer::~HookTimer()
{
    if (!start_)
        return;
    const long long took = now() - start_;
    const size_t i = static_cast<size_t>(slot_);
    g_ticks[i].fetch_add(took, std::memory_order_relaxed);
    g_calls[i].fetch_add(1, std::memory_order_relaxed);
    long long longest = g_longest[i].load(std::memory_order_relaxed);
    while (took > longest && !g_longest[i].compare_exchange_weak(longest, took, std::memory_order_relaxed)) {
    }
}

void hook_times_tick(double dt, void (*log)(const std::string&))
{
    static double since = 0.0;
    since += dt;
    if (since < 1.0 || !g_on.load(std::memory_order_relaxed))
        return;
    since = 0.0;
    long long ticks[kSlots], longest[kSlots];
    unsigned calls[kSlots];
    long long sum = 0;
    for (size_t i = 0; i < kSlots; ++i) {
        ticks[i] = g_ticks[i].exchange(0, std::memory_order_relaxed);
        longest[i] = g_longest[i].exchange(0, std::memory_order_relaxed);
        calls[i] = g_calls[i].exchange(0, std::memory_order_relaxed);
        sum += ticks[i];
    }
    std::string details[kSlots];
    for (size_t i = 0; i < kSlots; ++i)
        if (auto* detail = g_detail[i].load(std::memory_order_relaxed))
            details[i] = detail(); // asked every second, so its counts start anew each time
    long long worst = 0;
    for (size_t i = 0; i < kSlots; ++i)
        worst = std::max(worst, longest[i]);
    // dev.157: an idle game spends ~20-40 ms a second here in many short calls; only a second with a hitch (one call
    // as long as a frame) or a clearly busy second is written, so the log stays quiet while nothing happens.
    if (!log || (to_ms(worst) < kHitchMs && to_ms(sum) < kBusySecondMs))
        return;
    std::string line = "dev: time in the mod's hooks in the last second (game's own functions included):";
    char part[96];
    for (size_t i = 0; i < kSlots; ++i) {
        if (to_ms(ticks[i]) < 0.5)
            continue;
        std::snprintf(part, sizeof part, " %s %.1f ms in %u calls (longest %.1f ms);", kNames[i], to_ms(ticks[i]),
                      calls[i], to_ms(longest[i]));
        line += part;
    }
    for (size_t i = 0; i < kSlots; ++i)
        if (to_ms(ticks[i]) >= 20.0 && !details[i].empty())
            line += " " + std::string(kNames[i]) + " by kind:" + details[i];
    log(line);
}

} // namespace extshops
