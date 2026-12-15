#include "plugin/release_info.hpp"

#include "game/sha256.hpp"

#include <cctype>
#include <cstring>
#include <vector>

namespace extshops {

namespace {

std::vector<int> parts(const std::string& v)
{
    std::vector<int> out;
    size_t i = 0;
    while (i < v.size() && !std::isdigit(static_cast<unsigned char>(v[i])))
        ++i; // "v", "ExtendedShops-" ...
    while (i < v.size() && std::isdigit(static_cast<unsigned char>(v[i]))) {
        int n = 0;
        while (i < v.size() && std::isdigit(static_cast<unsigned char>(v[i])))
            n = n * 10 + (v[i++] - '0');
        out.push_back(n);
        if (i < v.size() && v[i] == '.')
            ++i;
        else
            break; // "-wip", " (WIP)" and so on end the number
    }
    return out;
}

} // namespace

bool has_version_number(const std::string& text) { return !parts(text).empty(); }

// The value of "key":"..." in the JSON body (plain string values only, which is all a tag or URL is).
std::string json_string(const std::string& body, const char* key)
{
    const std::string k = std::string("\"") + key + "\"";
    size_t p = body.find(k);
    if (p == std::string::npos)
        return {};
    p = body.find(':', p + k.size());
    if (p == std::string::npos)
        return {};
    p = body.find('"', p);
    if (p == std::string::npos)
        return {};
    const size_t e = body.find('"', p + 1);
    if (e == std::string::npos || e - p > 200)
        return {};
    return body.substr(p + 1, e - p - 1);
}

int compare_versions(const std::string& a, const std::string& b)
{
    const std::vector<int> x = parts(a), y = parts(b);
    for (size_t i = 0; i < x.size() || i < y.size(); ++i) {
        const int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
        if (p != q)
            return p < q ? -1 : 1;
    }
    return 0;
}

namespace {

// The objects of the JSON array "key": [ {...}, {...} ], each as its own text. Strings are skipped as a whole, so a
// brace inside a release note does not count.
std::vector<std::string> json_objects_in_array(const std::string& body, const char* key)
{
    std::vector<std::string> out;
    const std::string k = std::string("\"") + key + "\"";
    size_t p = body.find(k);
    if (p == std::string::npos)
        return out;
    p = body.find_first_not_of(" \t\r\n:", p + k.size());
    if (p == std::string::npos || body[p] != '[')
        return out;
    int depth = 0;
    size_t start = 0;
    for (size_t i = p + 1; i < body.size(); ++i) {
        const char c = body[i];
        if (c == '"') {
            for (++i; i < body.size() && body[i] != '"'; ++i)
                if (body[i] == '\\')
                    ++i;
        } else if (c == '{' || c == '[') {
            if (depth++ == 0)
                start = i;
        } else if (c == '}' || c == ']') {
            if (depth == 0)
                break; // the end of the array
            if (--depth == 0)
                out.push_back(body.substr(start, i - start + 1));
        }
    }
    return out;
}

unsigned long long json_number(const std::string& body, const char* key)
{
    const std::string k = std::string("\"") + key + "\"";
    size_t p = body.find(k);
    if (p == std::string::npos)
        return 0;
    p = body.find_first_not_of(" \t\r\n:", p + k.size());
    unsigned long long n = 0;
    while (p < body.size() && std::isdigit(static_cast<unsigned char>(body[p])) && n < (1ull << 50))
        n = n * 10 + static_cast<unsigned>(body[p++] - '0');
    return n;
}

bool starts_with_no_case(const std::string& text, const char* start)
{
    return _strnicmp(text.c_str(), start, std::strlen(start)) == 0;
}

} // namespace

bool find_setup_asset(const std::string& release_json, SetupAsset& out)
{
    for (const std::string& asset : json_objects_in_array(release_json, "assets")) {
        const std::string name = json_string(asset, "name");
        if (!starts_with_no_case(name, "ExtendedShops-Setup-") || name.size() < 24 ||
            _stricmp(name.c_str() + name.size() - 4, ".exe") != 0)
            continue;
        out.name = name;
        out.url = json_string(asset, "browser_download_url");
        out.sha256 = sha256_from_text(json_string(asset, "digest"));
        out.size = json_number(asset, "size");
        return true;
    }
    return false;
}

bool is_own_release_download(const std::string& url)
{
    return starts_with_no_case(url, "https://github.com/iMex6K/ExtendedShops/releases/download/") &&
           url.find("..") == std::string::npos;
}

} // namespace extshops
