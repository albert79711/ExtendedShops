// 0.32.125/0.32.127: the panels' pad symbols. [Random] pad_symbols = auto | xbox | playstation; auto follows
// last_pad_kind() (input_device.cpp: a Sony pad among the HID devices). Neither the game (an Xbox build) nor
// LarpCity / Vodka have a setting for the prompt style.
#include "input_device.hpp"

#include <atomic>

namespace extshops {
namespace {
std::atomic<int> g_symbols{0};
}

void set_pad_symbols(int mode) { g_symbols = mode; }

bool playstation_pad()
{
    const int mode = g_symbols.load(std::memory_order_relaxed);
    if (mode == 1)
        return false;
    if (mode == 2)
        return true;
    return last_pad_kind() == PadKind::PlayStation;
}

} // namespace extshops
