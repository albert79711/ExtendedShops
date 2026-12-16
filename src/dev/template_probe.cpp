// Research probe for the grill templates (dev/template_probe.hpp).
#include "dev/template_probe.hpp"

#include "dev/dev_triggers.hpp"
#include "fit/body_fit.hpp"
#include "game/game_image.hpp"
#include "game/log.hpp"
#include "game/mod_files.hpp"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>

namespace extshops {

namespace {

constexpr size_t kRecordSize = 0x58, kPartSize = 184;
constexpr int kWatchMax = 8;
std::atomic<uint32_t> g_watch[kWatchMax];
std::atomic<uint32_t> g_fills[kWatchMax];
double g_since_file = 0.0, g_since_count = 0.0;

void log(const std::string& text) { log_write(LogLevel::Debug, LogArea::Dev, nullptr, "dev: template probe: " + text); }

bool read(uintptr_t at, void* out, size_t n)
{
    SIZE_T got = 0;
    return at && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), out, n, &got) && got == n;
}

bool write(uintptr_t at, const void* from, size_t n) { return write_game_memory(reinterpret_cast<void*>(at), from, n); }

std::string record_words(uintptr_t rec)
{
    uint32_t w[kRecordSize / 4] = {};
    if (!read(rec, w, sizeof w))
        return "not readable";
    std::string text;
    for (uint32_t x : w) {
        char t[12];
        std::snprintf(t, sizeof t, " %08X", x);
        text += t;
    }
    return text;
}

// One line of the request; the answer for the log.
std::string run_line(const char* line)
{
    char what[16] = {};
    unsigned a = 0, b = 0, c = 0;
    const int got = std::sscanf(line, "%15s %x %x %x", what, &a, &b, &c);
    if (got < 2)
        return {};
    const std::string op = what;
    if (op == "watch") {
        for (auto& w : g_watch) {
            uint32_t none = 0;
            if (w.compare_exchange_strong(none, a))
                return "watching fills of " + std::to_string(a);
        }
        return "watch list full";
    }
    const uintptr_t rec = body_fit_kit_store_record(a);
    if (!rec)
        return "kit not in the store";
    std::string answer;
    if (op == "props" && got >= 3) {
        const uintptr_t from = body_fit_kit_store_record(b);
        uint8_t props[16];
        if (!from || !read(from + 0x30, props, sizeof props) || !write(rec + 0x30, props, sizeof props))
            return "props: not done";
        answer = "props taken from the other kit";
    } else if (op == "palette0") {
        uint32_t count = 0;
        uint64_t parts = 0;
        if (!read(rec + 8, &count, 4) || !read(rec + 0x10, &parts, 8) || !parts || count > 32)
            return "palette0: parts not readable";
        const uint32_t zero = 0;
        for (uint32_t i = 0; i < count; ++i)
            write(parts + size_t(i) * kPartSize + 0x40, &zero, 4);
        answer = "palette names of " + std::to_string(count) + " parts set to 0";
    } else if (op == "colour" && got >= 4) {
        uint32_t colour[2] = {};
        if (!read(rec + 0x1C, colour, sizeof colour))
            return "colour: not readable";
        colour[0] = b;
        colour[1] = (colour[1] & 0xFF000000u) | (c & 0xFFFFFFu);
        write(rec + 0x1C, colour, sizeof colour);
        answer = "colour written";
    } else if (op == "record" && got >= 3) {
        const uintptr_t from = body_fit_kit_store_record(b);
        uint8_t mine[kRecordSize], other[kRecordSize];
        if (!from || !read(rec, mine, sizeof mine) || !read(from, other, sizeof other))
            return "record: not readable";
        std::memcpy(other, mine, 8); // keeps its hash and base kit
        write(rec + 8, other + 8, kRecordSize - 8);
        answer = "record taken from the other kit";
    } else {
        return "unknown line";
    }
    return answer + "; record now:" + record_words(rec);
}

void read_request()
{
    const std::wstring path = mod_folder() + L"template_probe.request";
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f)
        return;
    char line[160];
    while (std::fgets(line, sizeof line, f)) {
        const std::string answer = run_line(line);
        if (!answer.empty()) {
            std::string shown = line;
            while (!shown.empty() && (shown.back() == '\n' || shown.back() == '\r'))
                shown.pop_back();
            log(shown + " -> " + answer);
        }
    }
    std::fclose(f);
    DeleteFileW(path.c_str());
}

void tell_fills()
{
    for (int i = 0; i < kWatchMax; ++i) {
        const uint32_t kit = g_watch[i].load(std::memory_order_relaxed);
        const uint32_t n = g_fills[i].exchange(0, std::memory_order_relaxed);
        if (kit && n) {
            char line[96];
            std::snprintf(line, sizeof line, "kit %08X: %u kit objects filled in the last 10 s", kit, n);
            log(line);
        }
    }
}

} // namespace

void template_probe_note_fill(uint32_t kit)
{
    for (int i = 0; i < kWatchMax; ++i)
        if (g_watch[i].load(std::memory_order_relaxed) == kit) {
            g_fills[i].fetch_add(1, std::memory_order_relaxed);
            return;
        }
}

void template_probe_tick(double dt)
{
    if (!dev_triggers())
        return;
    if ((g_since_file += dt) >= 0.5) {
        g_since_file = 0.0;
        read_request();
    }
    if ((g_since_count += dt) >= 10.0) {
        g_since_count = 0.0;
        tell_fills();
    }
}

} // namespace extshops
