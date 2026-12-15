#include "plugin/hot_reload.hpp"

#include "game/game_image.hpp"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <sstream>

namespace extshops {

namespace {

constexpr wchar_t kHandoverMark[] = L"EXTENDEDSHOPS_HANDOVER"; // the block's address, in hex
constexpr uint32_t kHandoverMagic = 0x45534844u;               // "DHSE"
constexpr uint64_t kOldestHandoverMs = 60 * 1000;              // a reload takes 5-10 s

struct HandoverBlock {
    uint32_t magic;
    uint32_t bytes; // of the text after the header
    uint64_t made_ms;
    char text[1];
};

std::wstring g_log_path;
std::mutex g_log_mutex;

} // namespace

const std::vector<uint64_t>* Handover::find(const std::string& name) const
{
    const auto it = values.find(name);
    return it == values.end() ? nullptr : &it->second;
}

std::string handover_to_text(const Handover& h)
{
    std::string out;
    char number[24];
    for (const auto& [name, list] : h.values) {
        out += name;
        for (uint64_t v : list) {
            std::snprintf(number, sizeof number, " %llX", static_cast<unsigned long long>(v));
            out += number;
        }
        out += '\n';
    }
    return out;
}

Handover handover_from_text(const std::string& text)
{
    Handover h;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        std::istringstream words(line);
        std::string name, word;
        if (!(words >> name))
            continue;
        std::vector<uint64_t>& list = h.values[name];
        while (words >> word) {
            char* end = nullptr;
            const unsigned long long v = std::strtoull(word.c_str(), &end, 16);
            if (end && *end == 0)
                list.push_back(v);
        }
    }
    return h;
}

void handover_leave(const Handover& h)
{
    const std::string text = handover_to_text(h);
    const size_t size = sizeof(HandoverBlock) + text.size();
    // Never freed by this copy: the next one frees it after reading. A game that closes takes it with it.
    auto* block = static_cast<HandoverBlock*>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!block)
        return;
    block->magic = kHandoverMagic;
    block->bytes = static_cast<uint32_t>(text.size());
    block->made_ms = GetTickCount64();
    std::memcpy(block->text, text.data(), text.size());
    wchar_t address[24];
    std::swprintf(address, 24, L"%llX", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(block)));
    SetEnvironmentVariableW(kHandoverMark, address);
}

Handover handover_take(bool* found)
{
    if (found)
        *found = false;
    wchar_t address[24] = {};
    if (!GetEnvironmentVariableW(kHandoverMark, address, 24))
        return {};
    SetEnvironmentVariableW(kHandoverMark, nullptr); // taken once
    auto* block = reinterpret_cast<HandoverBlock*>(static_cast<uintptr_t>(std::wcstoull(address, nullptr, 16)));
    if (!block || !readable(block, sizeof(HandoverBlock)) || block->magic != kHandoverMagic ||
        !readable(block->text, block->bytes))
        return {};
    Handover h;
    if (GetTickCount64() - block->made_ms <= kOldestHandoverMs) {
        h = handover_from_text(std::string(block->text, block->bytes));
        if (found)
            *found = true;
    }
    VirtualFree(block, 0, MEM_RELEASE);
    return h;
}

void hot_reload_log_open(const std::wstring& dir)
{
    std::lock_guard<std::mutex> g(g_log_mutex);
    CreateDirectoryW((dir + L"logs").c_str(), nullptr); // beside the logger's area files (game/log.hpp)
    g_log_path = dir + L"logs\\hot_reload.log";
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (GetFileAttributesExW(g_log_path.c_str(), GetFileExInfoStandard, &info) && info.nFileSizeLow > 256 * 1024)
        DeleteFileW(g_log_path.c_str());
}

void hot_reload_log(const std::string& line)
{
    std::lock_guard<std::mutex> g(g_log_mutex);
    if (g_log_path.empty())
        return;
    FILE* f = _wfopen(g_log_path.c_str(), L"ab");
    if (!f)
        return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    std::fprintf(f, "%04u-%02u-%02u %02u:%02u:%02u %s\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
                 line.c_str());
    std::fclose(f);
}

} // namespace extshops
