// ExtendedShops - where the mod's files live under plugins\ExtendedShops\ (1.1.0): the one place that names the
// subfolders. At the top only the ini, ExtendedShops.log, the Setup's files (installed.txt, the uninstaller, the
// pictures) and the developer's *.request files; data\ what the player made, converter\ the converter with its
// files, cache\ what the mod learned from the game (made again when deleted), reports\ reports to read or send,
// dev\ developer dumps, logs\ and update\ as before. plugin/folder_migration.hpp moves the files of earlier versions.
#pragma once

#include <string>

namespace extshops {

enum class ModPlace { Top, Data, Converter, Cache, Reports, Dev };

// plugins\ExtendedShops\ with the backslash; set once at the start, before any other unit asks.
void mod_files_set_folder(const std::wstring& folder);
const std::wstring& mod_folder();

// The folder of a place, with the backslash; made when missing. A place whose files could not be moved there
// (mod_files_keep_at_top) answers the top folder for the rest of the session.
std::wstring mod_place(ModPlace place);

// A file of a place. Where the file is only in the other of the two places (still at the top after a move that
// failed, or in the place while its files stay at the top), that one is answered, so nothing of the player's is
// missed; the next start tries the move again.
std::wstring mod_file(ModPlace place, const std::wstring& name);

// The files of a place stay at the top this session (the converter's, while the game holds them).
void mod_files_keep_at_top(ModPlace place);

const wchar_t* mod_place_folder_name(ModPlace place); // L"data\\", L"" for the top

} // namespace extshops
