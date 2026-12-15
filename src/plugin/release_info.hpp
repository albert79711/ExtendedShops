// ExtendedShops - reads GitHub's answer about a release: the tag, version numbers and the plain values of its JSON.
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

} // namespace extshops
