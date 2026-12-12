// ExtendedShops - the message that tells the player the mod is loaded.
//
// Shown once per game session, a few seconds after the loading screen is gone and the player can move: as one of
// the game's message cards with the mod's logo (hud_card.cpp) when the logo is loaded, else in the game's hint box
// (VISE::_SHOW_HINT, VISE 0.3.1 and newer).
#pragma once

#include <vise.hpp>

#include <string>

namespace extshops {

// No loading screen, and the player has a character.
bool player_in_game(const vise::Host& host);

// The game's hint box (VISE::_SHOW_HINT); false when this VISE has none or the game turned the hint down.
bool show_hint(const vise::Host& host, const std::string& title, const std::string& body, float seconds);
// The hint box for a message inside a shop's menu (the cards are hidden there); closes after `seconds` or when the
// player presses accept. shop_hint_tick: every tick.
bool show_shop_hint(const vise::Host& host, const std::string& title, const std::string& body, float seconds);
void shop_hint_tick(const vise::Host& host);
// Whether an accept press belongs to the hint box right now (open, or just closed by that press).
bool shop_hint_takes_accept();
// A short message that takes no input and does not cover the screen: one of the game's message cards with the
// mod's logo; without the logo the objective line (VISE::_SHOW_OBJECTIVE), then the hint box.
bool show_message(const vise::Host& host, const std::string& title, const std::string& body, float seconds,
                  void (*log)(const std::string&) = nullptr);

// 0.32.28: only small messages: the logo card (not in a shop), the mod's own window, the objective line (not in a
// shop); never the hint box or an alert. `how` names the way it was shown.
bool show_small(const vise::Host& host, const std::string& title, const std::string& body, float seconds, bool in_shop,
                const char** how);

// Call every tick. `log` gets one line when the message was shown or could not be.
void start_message_tick(const vise::Host& host, uintptr_t image_base, double dt, const std::string& title, const std::string& body,
                        void (*log)(const std::string&));

} // namespace extshops
