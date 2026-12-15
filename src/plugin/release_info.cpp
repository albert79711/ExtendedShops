#include "plugin/release_info.hpp"

#include <cctype>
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

} // namespace extshops
