// ExtendedShops - text between Windows' wide strings and the UTF-8 the mod writes to its log and files.
#pragma once

#include <string>

namespace extshops {

std::string narrow(const std::wstring& w); // UTF-16 -> UTF-8
std::wstring wide(const std::string& s);   // UTF-8 -> UTF-16

} // namespace extshops
