#include "dev/rack_probe.hpp"
#include "dev/dev_triggers.hpp"
#include "game/log.hpp"
#include "game/game_call_mark.hpp"
#include "game/mod_files.hpp"
#include "shop/npc_garments.hpp"

#include <windows.h>

#include <cstdio>
#include <string>

namespace extshops {
namespace {

constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;       // PLAYER::PLAYER_PED_ID() -> Ped
constexpr uint64_t kSetBlackboardHash = 0x30E9A1F2589D3629ull; // PED::_SET_PED_BLACKBOARD_HASH(ped, key, value, -1)
constexpr uint64_t kGetBlackboardHash = 0x6816C417B7191100ull; // PED::_GET_PED_BLACKBOARD_SCRIPT_HASH(ped, key)
constexpr uint32_t kFocusKey = 0xCC31EF4Au;

bool take_request(const wchar_t* name)
{
    const std::wstring path = mod_folder() + name;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return false;
    DeleteFileW(path.c_str());
    return true;
}

void step_focused_colour(const vise::Host& host)
{
    vise::NativeCall p;
    if (invoke_marked(host, "dev", kPlayerPedId, p) != VISE_OK)
        return;
    const vise::NativeHandle ped = p.return_handle();
    vise::NativeCall get;
    get.push_handle(ped);
    get.push_u32(kFocusKey);
    if (invoke_marked(host, "dev", kGetBlackboardHash, get) != VISE_OK)
        return;
    const uint32_t focused = get.return_u32();
    size_t size = 1;
    const uint32_t next = garment_in_group(focused, 1, &size);
    char line[160];
    if (!is_npc_garment(focused) || size < 2) {
        std::snprintf(line, sizeof line, "dev: rack colour: focus key holds %08X, no NPC garment with colours",
                      focused);
        log_text_line(LogArea::Shop, line);
        return;
    }
    vise::NativeCall set;
    set.push_handle(ped);
    set.push_u32(kFocusKey);
    set.push_u32(next);
    set.push_i32(-1);
    const bool written = invoke_marked(host, "dev", kSetBlackboardHash, set) == VISE_OK;
    std::snprintf(line, sizeof line, "dev: rack colour: focus key %08X -> %08X (group of %zu)%s", focused, next, size,
                  written ? "" : ", write failed");
    log_text_line(LogArea::Shop, line);
}

} // namespace

void rack_probe_tick(const vise::Host& host, double dt)
{
    static double since = 0.0;
    since += dt;
    if (!dev_triggers() || since < 0.25)
        return;
    since = 0.0;
    if (take_request(L"rack_colour.request"))
        step_focused_colour(host);
    if (!take_request(L"rack_probe.request"))
        return;
    const int mode = (g_rack_probe_mode.load() + 1) % 3;
    g_rack_probe_mode.store(mode);
    log_text_line(LogArea::Shop, mode == 0   ? "dev: rack probe: racks answered as always"
                                 : mode == 1 ? "dev: rack probe: every second NPC garment left out of the racks"
                                             : "dev: rack probe: first and second NPC garment of each rack swapped");
}

} // namespace extshops
