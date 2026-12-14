// ExtendedShops - the learned catalog on disk: plugins\ExtendedShops\catalog.txt.
//
//   list 3C360116      a shop list that sells styles
//   item 0703E410      an item such a shop asked about
// Lines starting with ';' are comments. The built-in seed (catalog_seed.hpp, made from the game's item
// database) is always added; the file only holds what was learned on top of it. Deleting it is safe.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace extshops {

struct Catalog {
    std::vector<uint32_t> lists;
    std::vector<uint32_t> items;
};

// Reads the file; adds the built-in seed.
Catalog load_catalog_file(const std::wstring& path);
bool save_catalog_file(const std::wstring& path, const Catalog& c);

} // namespace extshops
