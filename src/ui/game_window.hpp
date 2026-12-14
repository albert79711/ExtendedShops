// ExtendedShops - the game's window: where it is on the screen, and arrow keys sent to it.
#pragma once

#include <windows.h>

#include <cstdint>

namespace extshops {

// The client area of the game's window in screen coordinates (the largest visible window of this process); the
// whole screen when there is none.
RECT game_client_area();

// A key the mod presses for the player (the tile hops). The game samples keys per frame, so the key is held and
// released 40 ms later: call release_tick() every tick. Nothing is pressed while another program is in front.
class SentKey {
public:
    void send(WORD vk);
    void release_tick();

private:
    WORD down_ = 0;
    uint64_t down_at_ = 0;
};

} // namespace extshops
