// ExtendedShops - developer: lists the kits in extracted character kit files.
//
// character_kits_streamed.rpf holds one file per ped model with that model's kit records: every style an NPC can
// wear, also those no shop sells and the kit store only gets while such an NPC is around. With
// [Developer] character_kits=<folder of the extracted files> in the ini the mod reads all of them once and writes
// ExtendedShops_character_kits.txt for tools/ (which model carries which kit of which category).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace extshops {

// Reads every file in `folder` on a thread of its own and writes `report`; `log` gets one line when it is done.
void scan_character_kits(const std::wstring& folder, const std::wstring& report, void (*log)(const std::string&));

// Writes every place one of `keys` stands in the files, with what the bytes there look like.
void search_character_kits(const std::wstring& folder, const std::wstring& report, std::vector<uint32_t> keys,
                           void (*log)(const std::string&));

// The unload: a running scan or search ends after the file it reads, and its thread is waited for.
void character_kit_scan_stop();

} // namespace extshops
