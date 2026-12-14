// ExtendedShops - research trace for the character wheel's portraits ([Developer] wheel_trace=1, off by default).
//
// Logs the calls the game's scripts make to the PERSCHAR natives, the outfit natives and the character switch
// natives (trace_sites.hpp), each distinct call once with its first arguments and its answer. Shows what the game
// does when it builds a character's look and portrait. Not part of a release.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// Queues the hooks (MinHook must be initialised; the caller applies the queue). Returns how many were queued.
int install_wheel_trace(uintptr_t image_base, void (*log)(const std::string&), std::string& details);

} // namespace extshops
