// ExtendedShops - tells the player when a newer release is on GitHub (0.32.35).
//
// Once per game start a background thread asks api.github.com for the latest release of iMex6K/ExtendedShops and
// compares its tag (v1.2.3) with the built-in version. Newer: one small message (notify.cpp). Offline, timeout or
// any error: only a log line. Never blocks the game; nothing is downloaded; no player data is sent (generic
// User-Agent "ExtendedShops/<version>"). Pre-releases and drafts are not "latest" on GitHub, so they are ignored.
// ini [ExtendedShops] check_updates=1 (0 = off). A hot reload in the same game does not ask again.
#pragma once

#include <string>

namespace extshops {

void update_check_start(const std::string& version, void (*log)(const std::string&));
// Plugin shutdown: aborts a running request and waits for the thread (the DLL may be unloaded right after).
// 0.32.158: from the menu, now (also after a check this session); every outcome in the small window.
void update_check_now(const std::string& version, void (*log)(const std::string&));
void update_check_stop();

// Compares "v0.32.35" style versions; < 0, 0, > 0. Exposed for the self-test.
int compare_versions(const std::string& a, const std::string& b);

} // namespace extshops
