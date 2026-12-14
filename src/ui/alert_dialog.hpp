// ExtendedShops - the game's own alert screen (a heading, a text and a button the player presses to close it).
//
// How the game's alert manager is reached and called was worked out and documented by the VISE project (MIT):
// docs/ui/pages.md and core/src/game_ui.cpp there. VISE offers it to Luau scripts only, so the mod calls the game
// itself, the same way.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// Labels of the mod's own for the alert's heading and its one button (texts: item_texts_add).
inline constexpr uint32_t kAlertHeadingLabel = 0xE57D5A40u;
inline constexpr uint32_t kAlertButtonLabel = 0xE57D5A41u;
constexpr bool is_alert_label(uint32_t label) { return label == kAlertHeadingLabel || label == kAlertButtonLabel; }

// Shows the alert with `text`; false when the game build's code does not match or the game made none. One alert
// of the mod's at a time: a second call while one is up replaces it. Script thread.
bool show_alert(uintptr_t image_base, const std::string& text, void (*log)(const std::string&));
// From the hook on the game's handler of the alert's buttons, after the game's own handling: closes the mod's
// alert on any button. `payload` is the game's event (alert handle at +8, action at +0x10).
void alert_button_pressed(uintptr_t image_base, void* manager, const void* payload);

} // namespace extshops
