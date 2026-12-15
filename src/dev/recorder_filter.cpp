// ExtendedShops - developer recorder: which native calls are events (see recorder_filter.hpp).
#include "dev/recorder_filter.hpp"

#include <cstring>

namespace extshops {

RecorderFilter::RecorderFilter(size_t slots) : slots_(slots), slot_(new Slot[slots]) {}

bool RecorderFilter::is_math_native(const char* name)
{
    return name && (std::strncmp(name, "MISC::_QUATERNION", 17) == 0 || std::strncmp(name, "MISC::_VECTOR", 13) == 0);
}

RecorderVerdict RecorderFilter::judge(size_t index, uint64_t now_ms, bool have_result, uint64_t result, uint32_t scene)
{
    if (index >= slots_)
        return RecorderVerdict::Skip;
    Slot& s = slot_[index];
    const bool called_before = s.called.exchange(true, std::memory_order_relaxed);
    const uint64_t prev_ms = s.last_ms.exchange(now_ms, std::memory_order_relaxed);
    const uint64_t prev_result = s.last_result.exchange(result, std::memory_order_relaxed);
    if (scene && s.scene_seen.exchange(scene, std::memory_order_relaxed) != scene)
        return RecorderVerdict::FirstInScene;
    const bool quiet_before = !called_before || now_ms - prev_ms > kQuietMs;
    const bool small_answer_changed =
        have_result && called_before && prev_result != result && result <= 0xFFFF && prev_result <= 0xFFFF;
    if (!quiet_before && !small_answer_changed)
        return RecorderVerdict::Skip;
    if (now_ms < s.muted_until.load(std::memory_order_relaxed))
        return RecorderVerdict::Skip;
    const uint64_t start = s.window_start.load(std::memory_order_relaxed);
    if (now_ms - start >= kWindowMs || now_ms < start) {
        s.window_start.store(now_ms, std::memory_order_relaxed);
        s.window_events.store(0, std::memory_order_relaxed);
    }
    if (s.window_events.fetch_add(1, std::memory_order_relaxed) + 1 > kMostEventsPerWindow) {
        s.muted_until.store(now_ms + kMuteMs, std::memory_order_relaxed);
        s.window_events.store(0, std::memory_order_relaxed);
        return RecorderVerdict::Muted;
    }
    return RecorderVerdict::Event;
}

} // namespace extshops
