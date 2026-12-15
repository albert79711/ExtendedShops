#include "game/mod_files.hpp"

#include <windows.h>

#include <atomic>

namespace extshops {

namespace {

constexpr int kPlaces = 6;
std::wstring g_folder;
std::atomic<bool> g_made[kPlaces];
std::atomic<bool> g_at_top[kPlaces];

int index_of(ModPlace place) { return static_cast<int>(place); }

bool exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

} // namespace

void mod_files_set_folder(const std::wstring& folder)
{
    g_folder = folder;
    if (!g_folder.empty() && g_folder.back() != L'\\')
        g_folder += L'\\';
    for (int i = 0; i < kPlaces; ++i) {
        g_made[i] = false;
        g_at_top[i] = false;
    }
}

const std::wstring& mod_folder() { return g_folder; }

const wchar_t* mod_place_folder_name(ModPlace place)
{
    switch (place) {
    case ModPlace::Data:
        return L"data\\";
    case ModPlace::Converter:
        return L"converter\\";
    case ModPlace::Cache:
        return L"cache\\";
    case ModPlace::Reports:
        return L"reports\\";
    case ModPlace::Dev:
        return L"dev\\";
    case ModPlace::Top:
        break;
    }
    return L"";
}

void mod_files_keep_at_top(ModPlace place) { g_at_top[index_of(place)] = true; }

std::wstring mod_place(ModPlace place)
{
    const int i = index_of(place);
    if (place == ModPlace::Top || g_at_top[i])
        return g_folder;
    const std::wstring dir = g_folder + mod_place_folder_name(place);
    if (!g_made[i].exchange(true))
        CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

std::wstring mod_file(ModPlace place, const std::wstring& name)
{
    const std::wstring path = mod_place(place) + name;
    if (place == ModPlace::Top || exists(path))
        return path;
    // the other of the two places: the top while the place is used, the place while its files stay at the top
    const std::wstring other =
        g_at_top[index_of(place)] ? g_folder + mod_place_folder_name(place) + name : g_folder + name;
    return exists(other) ? other : path;
}

} // namespace extshops
