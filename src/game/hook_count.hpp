// ExtendedShops - counts the calls of the mod's hooks without touching their detours (developer=1 only, 1.1.3: the
// start watch, dev/start_watch.hpp).
//
// While counting is on, a hook installer hands MinHook a small stub of machine code in place of its detour: the stub
// notes the calling thread, adds one to the hook's count and jumps on to the detour. Nothing else changes; with the
// counting off (every player's game) the detour is handed over as it is.
//
// The stubs live in one page made executable at hook_count_seal(), which install_hooks calls right before it enables
// the hooks: no stub is written after that (a later hook gets its plain detour). The page is never freed, since a game
// thread may be inside a stub at any time (the module is pinned for the same reason).
#pragma once

#include <cstddef>
#include <cstdint>

namespace extshops {

void hook_count_enable(bool on); // before the first hook is installed

// The function MinHook should jump to for `detour`: a counting stub while counting is on and room is left, else
// `detour` itself. `name` must live as long as the module (a string literal or a table's text).
void* hook_counted(void* detour, const char* name);

// Makes the stubs executable; no stub is made after it. Called once, before MH_ApplyQueued.
void hook_count_seal();

struct HookCount {
    const char* name;
    uint64_t calls;
    uint32_t last_thread; // the thread of the last call (any call may have changed it since)
};

size_t hook_count_size();
HookCount hook_count_at(size_t i);

} // namespace extshops
