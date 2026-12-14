// ExtendedShops - writing a state file so that a crash in the middle never leaves it half written: the new text goes
// to "<name>.tmp", which then replaces the old file in one step.
#pragma once

#include <cstdio>
#include <string>

namespace extshops {

std::FILE* open_new_version(const std::wstring& path); // nullptr: the file cannot be written
void put_new_version(std::FILE* f, const std::wstring& path);
// The same for a path in the process's own 8-bit encoding (what fopen takes).
std::FILE* open_new_version(const std::string& path);
void put_new_version(std::FILE* f, const std::string& path);

} // namespace extshops
