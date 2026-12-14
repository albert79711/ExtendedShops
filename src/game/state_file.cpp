#include "game/state_file.hpp"

#include <windows.h>

namespace extshops {

std::FILE* open_new_version(const std::wstring& path) { return _wfopen((path + L".tmp").c_str(), L"w"); }

void put_new_version(std::FILE* f, const std::wstring& path)
{
    const bool ok = !std::ferror(f);
    if (std::fclose(f) == 0 && ok)
        MoveFileExW((path + L".tmp").c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

std::FILE* open_new_version(const std::string& path) { return std::fopen((path + ".tmp").c_str(), "w"); }

void put_new_version(std::FILE* f, const std::string& path)
{
    const bool ok = !std::ferror(f);
    if (std::fclose(f) == 0 && ok)
        MoveFileExA((path + ".tmp").c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

} // namespace extshops
