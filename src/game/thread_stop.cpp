#include "game/thread_stop.hpp"
#include "game/log.hpp"

#include <string>

namespace extshops {

bool join_thread_within(HANDLE& thread, DWORD limit_ms, const char* name)
{
    if (!thread)
        return true;
    const bool ended = WaitForSingleObject(thread, limit_ms) == WAIT_OBJECT_0;
    if (!ended)
        log_warn(LogArea::Core, "CORE-W06",
                 std::string("a thread of the mod did not stop in time; the unload went on without it"),
                 {{"thread", name ? name : "?"}, {"waited_ms", std::to_string(limit_ms)}});
    CloseHandle(thread); // a running thread goes on without its handle
    thread = nullptr;
    return ended;
}

} // namespace extshops
