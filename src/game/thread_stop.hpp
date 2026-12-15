// ExtendedShops - ending the mod's own threads at an unload (hot reload or the game closing).
//
// Every thread the mod starts has a way to be told to stop (an event or a flag of its unit) and is waited for here
// with a time limit. One that does not end in time is left running and named in a warning (CORE-W06): the unload
// goes on instead of hanging the game, and the module stays loaded (DllMain pins it), so its code is still there.
#pragma once

#include <windows.h>

namespace extshops {

// Waits up to `limit_ms` for the thread to end, then closes the handle and sets it to nullptr. False (and a
// CORE-W06 line naming `name`): it was still running. A null handle is true at once.
bool join_thread_within(HANDLE& thread, DWORD limit_ms, const char* name);

// Whether a thread the mod started has not ended yet (false for a null handle).
inline bool thread_running(HANDLE thread) { return thread && WaitForSingleObject(thread, 0) == WAIT_TIMEOUT; }

} // namespace extshops
