// ExtendedShops - the colour step of a rack tile in the key bar (see the header).
#include "shop/rack_key_hint.hpp"

#include "game/game_image.hpp"
#include "game/log.hpp"
#include "game/text.hpp"
#include "shop/item_texts.hpp"
#include "shop/native_aliases.hpp"

#include <algorithm>
#include <atomic>
#include <iterator>
#include <cstdarg>
#include <string>
#include <cstdio>
#include <cstring>

namespace extshops {

namespace {

constexpr uint32_t kPromptMark = 0xB21FB560u; // 20 bytes before the text field
constexpr uint64_t kMarkToText = 20;
constexpr uint64_t kShownByte = 12, kHiddenByte = 13; // from the mark (text -8, -7): both 1 shown, both 0 hidden

std::atomic<uint64_t> g_mark{0}; // the prompt object's mark field, 0: not seen in this menu
uint64_t g_text = 0;             // the text the mod put in, while it is there
uint32_t g_label = 0;

uint64_t u64_at(uint64_t at)
{
    uint64_t v = 0;
    std::memcpy(&v, reinterpret_cast<const void*>(at), 8);
    return v;
}

bool looks_like_prompt(uint64_t mark)
{
    if ((mark & 3) || ((mark + kMarkToText) & 7) || mark < 0x10000 ||
        !readable(reinterpret_cast<const void*>(mark), kMarkToText + 8))
        return false;
    uint32_t hash = 0;
    std::memcpy(&hash, reinterpret_cast<const void*>(mark), 4);
    const auto* bytes = reinterpret_cast<const uint8_t*>(mark);
    // Both bytes on or both off, as the barber's remove prompt (round 4134: 1/1 and 0/0 in every notice).
    return hash == kPromptMark && bytes[kShownByte] <= 1 && bytes[kShownByte] == bytes[kHiddenByte];
}

void set_shown(uint64_t mark, bool shown)
{
    auto* bytes = reinterpret_cast<uint8_t*>(mark);
    bytes[kShownByte] = shown ? 1 : 0;
    bytes[kHiddenByte] = shown ? 1 : 0;
    notify_ui_field_changed(mark + kHiddenByte);
    notify_ui_field_changed(mark + kShownByte);
}

void hide_own(uint64_t mark)
{
    if (g_text && u64_at(mark + kMarkToText) == g_text && reinterpret_cast<const uint8_t*>(mark)[kShownByte])
        set_shown(mark, false);
    g_text = 0;
    g_label = 0;
}

[[gnu::format(gnu_printf, 1, 2)]] void say(const char* fmt, ...)
{
    static std::atomic<int> lines{0};
    if (lines.fetch_add(1) >= 40)
        return;
    va_list args;
    va_start(args, fmt);
    const std::string line = format_line(fmt, args);
    va_end(args);
    log_debug(LogArea::Shop, line);
}

// Where the text object holds `label` (0: one of the store's wear prompt labels), within its first bytes.
constexpr size_t kNoPlace = SIZE_MAX;
constexpr size_t kTextBytes = 0x40;
constexpr uint32_t kWearLabels[] = {0xDE0AEB07u, 0x1F0A02D6u, 0xA6082603u, 0x1C9F5A83u};

size_t label_place(uint64_t text, uint32_t label)
{
    if (!text || (text & 3) || text < 0x10000 || !readable(reinterpret_cast<const void*>(text), kTextBytes, true))
        return kNoPlace;
    for (size_t at = 0; at < kTextBytes; at += 4) {
        uint32_t v = 0;
        std::memcpy(&v, reinterpret_cast<const void*>(text + at), 4);
        if (label ? v == label : std::find(std::begin(kWearLabels), std::end(kWearLabels), v) != std::end(kWearLabels))
            return at;
    }
    return kNoPlace;
}

} // namespace

void rack_key_hint_field_notified(uint64_t field)
{
    // Developer research (round 4133: the object was never found): the fields holding the mark, with the bytes read.
    if (log_wants(LogLevel::Debug, LogArea::Shop) && (field & 3) == 0 && field >= 0x10000 &&
        readable(reinterpret_cast<const void*>(field), kMarkToText + 8)) {
        uint32_t hash = 0;
        std::memcpy(&hash, reinterpret_cast<const void*>(field), 4);
        const auto* bytes = reinterpret_cast<const uint8_t*>(field);
        if (hash == kPromptMark)
            say("dev: rack key hint: mark field %llX notified, bytes +12 %u +13 %u, text %llX",
                static_cast<unsigned long long>(field), bytes[kShownByte], bytes[kHiddenByte],
                static_cast<unsigned long long>(u64_at(field + kMarkToText)));
    }
    if (g_mark.load(std::memory_order_relaxed) != field && looks_like_prompt(field)) {
        g_mark.store(field, std::memory_order_relaxed);
        say("dev: rack key hint: prompt object found, mark at %llX", static_cast<unsigned long long>(field));
    }
}

void rack_key_hint_tick(bool menu_open, uint32_t kit)
{
    const uint64_t mark = g_mark.load(std::memory_order_relaxed);
    if (!menu_open) {
        g_mark.store(0, std::memory_order_relaxed); // the menu's memory goes with it
        g_text = 0;
        g_label = 0;
        return;
    }
    if (!mark)
        return;
    if (!looks_like_prompt(mark)) {
        say("dev: rack key hint: mark at %llX is no prompt any more", static_cast<unsigned long long>(mark));
        g_mark.store(0, std::memory_order_relaxed); // not the prompt any more: leave it alone
        g_text = 0;
        return;
    }
    const uint64_t held = u64_at(mark + kMarkToText);
    const bool shown = reinterpret_cast<const uint8_t*>(mark)[kShownByte] != 0;
    if (!kit) {
        hide_own(mark);
        return;
    }
    if (shown && held != g_text)
        return; // the game's own wear prompt for this tile
    const uint32_t label = colour_line_label(kit);
    if (!label || (shown && held == g_text && label == g_label))
        return;
    // The mod makes no text of its own (HUD::_CREATE_LOCALIZED_TEXT takes a third argument from the script's memory:
    // a made-up one crashed rounds 4135/4136). The text the store made last for this prompt holds its label: the
    // colour line's label goes in its place, the UI reads it through the mod's text hook.
    const size_t at = held == g_text && g_label ? label_place(held, g_label) : label_place(held, 0);
    if (at == kNoPlace) {
        static uint64_t dumped = 0; // research (round 4137: no label in the first 0x40 bytes): the text's words once
        if (held != dumped && held && !(held & 7) && readable(reinterpret_cast<const void*>(held), 0x80)) {
            dumped = held;
            std::string words;
            for (uint64_t at = 0; at < 0x80; at += 8) {
                char word[24];
                std::snprintf(word, sizeof word, " %llX", static_cast<unsigned long long>(u64_at(held + at)));
                words += word;
            }
            say("dev: rack key hint: no wear label in the store's text %llX, its 8-byte words:%s",
                static_cast<unsigned long long>(held), words.c_str());
        }
        return;
    }
    std::memcpy(reinterpret_cast<void*>(held + at), &label, 4);
    notify_ui_field_changed(mark + kMarkToText);
    if (!shown)
        set_shown(mark, true);
    g_text = held;
    g_label = label;
    static std::atomic<int> lines{0};
    if (lines.fetch_add(1) < 20) {
        char line[120];
        std::snprintf(line, sizeof line, "rack key hint: colour line of %08X shown in the key bar", kit);
        log_info(LogArea::Shop, line);
    }
}

} // namespace extshops
