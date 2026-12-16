// ExtendedShops - research trace for per-character model copies (developer=1 only, 1.1.3): which game code looks
// up a watched model in the streaming stores (Find, shared by the drawable, dictionary, fragment and texture stores)
// and asks whether its slot is loaded (IsLoaded). Shows the path from a worn kit part to the streamed model and why a
// model registered by the mod under a new name is never requested. Started by a file "store_trace.request" beside
// the ini (one 64-bit model hash in hex per line; runs 10 minutes); every distinct caller chain is logged once, with
// how often it came. Removed once it has given its answer.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

void store_trace_configure(uintptr_t image_base, const std::wstring& dir, void (*log)(const std::string&));
void store_trace_tick(double dt);
// A request file waits for its hooks (the convert probe holds back until the trace watches its models)
bool store_trace_waiting();
void store_trace_stop(); // the unload: a page watch ends (its guards and handler go)

} // namespace extshops
