// ExtendedShops - developer recorder: which native calls of the game's code are worth a line (free of game code, so
// tests/tests.cpp can check it).
//
// The game calls thousands of natives every frame; a line for each would fill gigabytes in minutes. A call is an
// EVENT when its native was quiet for a second before, or when it answers with a small value (a state, a flag, a
// count) that differs from its last answer. Inside a scene the first call of every native is an event too, so a scene
// shows everything the game's code touched in it. A native that still makes more than kMostEventsPerWindow events in
// ten seconds is muted for a minute (one line says so), so one chatty native cannot use up the recording's size.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace extshops {

enum class RecorderVerdict { Skip, Event, FirstInScene, Muted };

class RecorderFilter {
public:
    static constexpr uint64_t kQuietMs = 1000;
    static constexpr uint64_t kWindowMs = 10000;
    static constexpr uint32_t kMostEventsPerWindow = 40;
    static constexpr uint64_t kMuteMs = 60000;

    explicit RecorderFilter(size_t slots);

    // Any thread, never waits. slot: the native's number; now_ms: a millisecond clock; scene: the running scene's
    // number (0: none). Muted is returned once, for the call that crossed the limit; later calls are Skip.
    RecorderVerdict judge(size_t slot, uint64_t now_ms, bool have_result, uint64_t result, uint32_t scene);
    size_t slots() const { return slots_; }

    // Vector and quaternion maths answer something new on every call: never events.
    static bool is_math_native(const char* name);

private:
    struct Slot {
        std::atomic<uint64_t> last_ms{0};
        std::atomic<uint64_t> last_result{0};
        std::atomic<uint64_t> window_start{0};
        std::atomic<uint32_t> window_events{0};
        std::atomic<uint64_t> muted_until{0};
        std::atomic<uint32_t> scene_seen{0};
        std::atomic<bool> called{false};
    };
    size_t slots_;
    std::unique_ptr<Slot[]> slot_;
};

} // namespace extshops
