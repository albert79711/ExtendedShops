// ExtendedShops - the font of the mod's own windows: Roboto, carried inside the mod.
//
// The menu window, the random look panel and the small messages are drawn by the mod itself. They use Roboto
// (Google, Apache-2.0, see docs/THIRD_PARTY_NOTICES.md). The font files are part of the .asi and are loaded for this
// process only: nothing is installed on the player's PC. If Windows refuses them, the windows fall back to Segoe UI.
#pragma once

#include <windows.h>

namespace extshops {

// A font `px` pixels high in the weight asked for (FW_NORMAL, FW_SEMIBOLD, FW_BOLD ...). The caller deletes it.
HFONT ui_font(int px, int weight);

// The height in pixels of a text size given in tenths of the layout unit `u` (10 at 1080p). One place for all of
// the mod's windows: 0.32.395 drew text a fifth larger here, Nico took that back once the font itself was right.
inline int ui_text_px(int u, int tenths) { return u * tenths / 10; }

} // namespace extshops
