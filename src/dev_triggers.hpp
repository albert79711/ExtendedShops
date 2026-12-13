// ExtendedShops - the test triggers (files such as convert.request or image_dump.request dropped beside the ini)
// only work with developer=1 in the ini: a player's game never looks for them.
#pragma once

#include <atomic>

namespace extshops {

inline std::atomic<bool> g_dev_triggers{false};
inline bool dev_triggers() { return g_dev_triggers.load(std::memory_order_relaxed); }

} // namespace extshops
