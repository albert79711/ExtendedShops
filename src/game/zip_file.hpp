// ExtendedShops - a .zip in memory (deflate with the fixed codes of RFC 1951, CRC-32), for the problem report's
// archive of logs (plugin/plugin_report.cpp). No Windows calls, so tests/tests.cpp checks it without the game.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace extshops {

struct ZipEntry {
    std::string name; // path inside the archive, '/' between folders, UTF-8
    std::string data;
};

struct ZipTime {
    int year = 1980, month = 1, day = 1, hour = 0, minute = 0, second = 0;
};

uint32_t crc32_of(std::string_view data);
// A raw deflate stream (one block with the fixed codes): text such as logs shrinks to a fifth or less.
std::string deflate_fixed(std::string_view data);
// The whole archive; each entry is deflated, or stored when that is not smaller.
std::string zip_archive(const std::vector<ZipEntry>& entries, const ZipTime& when);

} // namespace extshops
