// ExtendedShops - reads GitHub's answer about a release: the tag, version numbers, the plain values of its JSON and
// the Setup among its files.
// No network and no game here, so the tests can check it (tests/tests.cpp).
#pragma once

#include <string>

namespace extshops {

// Compares "v0.32.35" style versions; < 0, 0, > 0. Exposed for the self-test.
int compare_versions(const std::string& a, const std::string& b);
// The text starts with a version number after any prefix ("v1.0.3", "ExtendedShops-1.0.3").
bool has_version_number(const std::string& text);

// The value of "key":"..." in the JSON body (plain string values only, which is all a tag or URL is).
std::string json_string(const std::string& body, const char* key);

// The Setup of a release as GitHub lists it among the release's files ("assets").
struct SetupAsset {
    std::string name;   // ExtendedShops-Setup-1.0.44.exe
    std::string url;    // browser_download_url
    std::string sha256; // from GitHub's "digest" ("sha256:..."): 64 lower-case hex digits, "" when not listed
    unsigned long long size = 0;
};
// false when the release has no "ExtendedShops-Setup-*.exe" file
bool find_setup_asset(const std::string& release_json, SetupAsset& out);
// Only files of this mod's own GitHub releases are downloaded.
bool is_own_release_download(const std::string& url);

} // namespace extshops
