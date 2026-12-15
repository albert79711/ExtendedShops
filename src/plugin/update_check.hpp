// ExtendedShops - tells the player when a newer release is on GitHub (0.32.35).
//
// Once per game start a background thread asks api.github.com for the latest release of iMex6K/ExtendedShops and
// compares its tag (v1.2.3) with the built-in version. Newer: one small message (notify.cpp). Offline, timeout or
// any error: only a log line. Never blocks the game; no player data is sent (generic User-Agent
// "ExtendedShops/<version>"). A newer release goes on to auto_update.cpp, which downloads and installs it only as the
// player chooses. Pre-releases and drafts are not "latest" on GitHub, so they are ignored.
// ini [ExtendedShops] check_updates=1 (0 = off). A hot reload in the same game does not ask again.
#pragma once

#include <string>

namespace extshops {

void update_check_start(const std::string& version, void (*log)(const std::string&));
// Plugin shutdown: aborts a running request and waits for the thread (the DLL may be unloaded right after).
// From the menu, now (also after a check this session); every outcome in the small window.
void update_check_now(const std::string& version, void (*log)(const std::string&));
// While playing (Nico 2026-12-15): the same quiet check again, every update_check_minutes (default 30) from
// plugin_menu.cpp. A newer version found then gets a small message, never the popup.
void update_check_again(const std::string& version, void (*log)(const std::string&));
void update_check_stop();

} // namespace extshops
