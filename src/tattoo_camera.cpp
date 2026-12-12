#include "tattoo_camera.hpp"

#include "input_device.hpp"
#include "kept_styles.hpp"
#include "native_aliases.hpp"
#include "native_hooks.hpp"
#include "overlay_toast.hpp"
#include "start_message.hpp"
#include "virtual_items.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <map>
#include <unordered_map>
#include <vector>



namespace extshops {
namespace {

std::wstring g_file;
void (*g_log)(const std::string&) = nullptr;
std::map<uint64_t, uint32_t> g_picks; // studio << 32 | NPC tattoo -> game item whose camera it borrows
// 0.32.133/0.32.136: studio << 32 | zone (its first candidate) -> camera picked last; saved (Nico 15:59: his picks
// become the release defaults)
std::map<uint64_t, uint32_t> g_zone_pick;
bool g_was_down[2] = {};
std::string g_title = "ExtendedShops"; // 0.32.70: [Texts] mod_name
bool g_refresh = true; // [ExtendedShops] tattoo_camera_refresh
int g_mode = 1; // [ExtendedShops] tattoo_camera_mode: 1 blackboard (no tile change), 2 menu off the tile and back
bool g_panel_shown = false; // 0.32.97: the camera panel is up
std::string g_panel_text;

// 0.32.76: the studio reads a tile's camera only when the tile gets the focus. After a pick the mod moves the menu
// one tile away and back (synthetic arrow keys) so the new camera shows at once. Directions are tried in turn: a
// move counts when the studio reads the kit properties of another tile; a direction that reads nothing (edge of
// the list) is not undone. Net movement is always zero.
struct Refresh {
    int stage = 0;          // 0 idle, 1 waiting after a move away, 2 waiting after the move back
    int dir = 0;            // index into kDirs
    uint32_t kit = 0;       // the NPC tattoo whose tile is focused
    uint64_t sent_at = 0;
};
Refresh g_r;
const WORD kDirs[4] = {VK_RIGHT, VK_LEFT, VK_DOWN, VK_UP};
const WORD kBack[4] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN};
constexpr uint64_t kWaitMs = 350;

WORD g_key_down = 0; // synthetic key held, released 40 ms later (the game samples keys per frame)
uint64_t g_key_down_at = 0;

void key_event(WORD vk, bool up)
{
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
    in.ki.dwFlags = KEYEVENTF_EXTENDEDKEY | (up ? KEYEVENTF_KEYUP : 0);
    if (!up && !game_is_foreground())
        return; // 0.32.177: never type into another program
    SendInput(1, &in, sizeof(INPUT));
}

void send_key(WORD vk)
{
    if (g_key_down)
        key_event(g_key_down, true);
    key_event(vk, false);
    input_device_ignore_keys(400); // 0.32.138 (Nico 16:07: panel always showed the keyboard keys)
    g_key_down = vk;
    g_key_down_at = GetTickCount64();
}

void key_release_tick()
{
    if (g_key_down && GetTickCount64() - g_key_down_at >= 40) {
        key_event(g_key_down, true);
        g_key_down = 0;
    }
}

const char* dir_name(int d)
{
    static const char* names[4] = {"right", "left", "down", "up"};
    return names[d & 3];
}

void refresh_start(uint32_t kit)
{
    g_r = Refresh{};
    g_r.kit = kit;
    g_r.stage = 1;
    g_r.sent_at = GetTickCount64();
    send_key(kDirs[0]);
}

void refresh_tick()
{
    key_release_tick();
    if (!g_r.stage)
        return;
    uint64_t read_at = 0;
    const uint32_t read = last_kit_property_read(&read_at);
    const bool other_tile = read_at >= g_r.sent_at && read != g_r.kit;
    const bool back_on_tile = read_at >= g_r.sent_at && read == g_r.kit;
    const uint64_t waited = GetTickCount64() - g_r.sent_at;
    char line[200];
    if (g_r.stage == 1) {
        if (other_tile) {
            g_r.stage = 2;
            g_r.sent_at = GetTickCount64();
            send_key(kBack[g_r.dir]);
            return;
        }
        if (waited < kWaitMs)
            return;
        if (++g_r.dir >= 4) {
            if (g_log)
                g_log("tattoo camera: could not move the studio menu off the tile (no direction read another tile)");
            g_r.stage = 0;
            return;
        }
        g_r.sent_at = GetTickCount64();
        send_key(kDirs[g_r.dir]);
        return;
    }
    if (back_on_tile || waited >= kWaitMs) {
        std::snprintf(line, sizeof line, "tattoo camera: menu moved %s and back to show the new camera (%s)",
                      dir_name(g_r.dir), back_on_tile ? "tile read again" : "no read seen after the move back");
        if (g_log)
            g_log(line);
        g_r.stage = 0;
    }
}

void save()
{
    FILE* f = _wfopen(g_file.c_str(), L"w");
    if (!f)
        return;
    std::fprintf(f, "# studio NPC-tattoo camera-item (Page Up / Page Down on an NPC tattoo in the studio)\n");
    for (const auto& [key, item] : g_picks)
        std::fprintf(f, "%08X %08X %08X\n", static_cast<uint32_t>(key >> 32), static_cast<uint32_t>(key), item);
    std::fprintf(f, "tied_hair %d\n", tie_hair_on() ? 1 : 0);
    std::fprintf(f, "# zone studio first-camera-of-zone camera (stays for every NPC tattoo of the zone)\n");
    for (const auto& [key, item] : g_zone_pick)
        std::fprintf(f, "zone %08X %08X %08X\n", static_cast<uint32_t>(key >> 32), static_cast<uint32_t>(key), item);
    std::fclose(f);
}


// 0.32.116: the studio does not pick the camera itself. It writes the focused tile's item into the ped's
// blackboard (PED::_SET_PED_BLACKBOARD_HASH(ped, CC31EF4A, item, -1)); the ped's anim script listens to that key,
// reads the item's kit property 002F77D9 and moves pose and camera (focus trace 2026-12-12 14:35). So the mod writes
// the key itself: first the picked game tattoo (its camera), then the NPC tattoo again, which the anim script reads
// with the mod's pick. No tile change. If the tile is not read again within 0.6 s, the arrow-key way runs instead.
constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;      // PLAYER::PLAYER_PED_ID() -> Ped
constexpr uint64_t kSetBlackboardHash = 0x30E9A1F2589D3629ull; // PED::_SET_PED_BLACKBOARD_HASH(ped, key, value, -1)
constexpr uint64_t kGetBlackboardHash = 0x6816C417B7191100ull; // PED::_GET_PED_BLACKBOARD_SCRIPT_HASH(ped, key)
constexpr uint32_t kTileKey = 0xCC31EF4Au;

struct BbRefresh {
    int stage = 0; // 0 idle, 1 stand-in written, 2 NPC tattoo written again
    uint32_t kit = 0, stand_in = 0;
    uint64_t at = 0;
    vise::NativeHandle ped{};
};
BbRefresh g_bb;
uint32_t g_bb_written = 0; // the stand-in the mod wrote last (the key holds it until the next tile)
uint32_t g_bb_for = 0;     // the NPC tattoo it was written for
uint32_t g_focus_kit = 0;
bool g_focus_own = false; // 0.32.186: the focused tile is one of the mod's items
uint32_t g_focus_key = 0; // 0.32.177: the raw blackboard key (a zone row while the zone list has the focus)
// 0.32.120: the NPC tattoo whose tile has the focus now (from the blackboard key), else 0
bool g_bb_works = true; // off after a refresh the anim script did not answer (then arrow keys)

bool player_ped(const vise::Host& host, vise::NativeHandle& out)
{
    vise::NativeCall c;
    if (host.invoke_native(kPlayerPedId, c) != VISE_OK)
        return false;
    out = c.return_handle();
    return out.lo != 0 || out.hi != 0;
}

bool set_tile_key(const vise::Host& host, vise::NativeHandle ped, uint32_t value)
{
    vise::NativeCall c;
    c.push_handle(ped);
    c.push_u32(kTileKey);
    c.push_u32(value);
    c.push_i32(-1);
    return host.invoke_native(kSetBlackboardHash, c) == VISE_OK;
}

uint32_t get_tile_key(const vise::Host& host, vise::NativeHandle ped)
{
    vise::NativeCall c;
    c.push_handle(ped);
    c.push_u32(kTileKey);
    return host.invoke_native(kGetBlackboardHash, c) == VISE_OK ? c.return_u32() : 0;
}

bool bb_refresh_start(const vise::Host& host, uint32_t kit, uint32_t stand_in)
{
    vise::NativeHandle ped{};
    if (!player_ped(host, ped))
        return false;
    const uint32_t now = get_tile_key(host, ped);
    char line[200];
    std::snprintf(line, sizeof line, "tattoo camera: blackboard key %08X of the player holds %08X (NPC tattoo %08X), "
                  "writing %08X then the tattoo again", kTileKey, now, kit, stand_in);
    if (g_log)
        g_log(line);
    if (now != kit && now != g_bb_written)
        return false; // the anim script follows another ped or tile: arrow keys
    if (!stand_in || !set_tile_key(host, ped, stand_in))
        return false;
    // 0.32.120: the write-back of the NPC tattoo got no new kit-property read (14:49 log): the anim script reads
    // the item's camera inside the game, past the mod's alias. So the key keeps the picked game tattoo, whose
    // camera is the one wanted; the next tile the player moves to overwrites it as usual.
    g_bb_written = stand_in;
    g_bb_for = kit;
    if (g_log)
        g_log("tattoo camera: blackboard key now holds the picked camera's tattoo (no tile change)");
    return true;
}

void bb_refresh_tick(const vise::Host& host)
{
    if (!g_bb.stage)
        return;
    const uint64_t now = GetTickCount64();
    if (g_bb.stage == 1) {
        if (now - g_bb.at < 60)
            return;
        set_tile_key(host, g_bb.ped, g_bb.kit);
        g_bb.stage = 2;
        g_bb.at = now;
        return;
    }
    uint64_t at = 0;
    const uint32_t kit = last_camera_tattoo(&at);
    if (kit == g_bb.kit && at >= g_bb.at) {
        if (g_log)
            g_log("tattoo camera: blackboard refresh worked, the anim script read the tattoo again (no tile change)");
        g_bb.stage = 0;
        return;
    }
    if (now - g_bb.at < 600)
        return;
    char line[160];
    std::snprintf(line, sizeof line, "tattoo camera: blackboard refresh got no new read of %08X (key now %08X), "
                  "arrow keys from now on", g_bb.kit, get_tile_key(host, g_bb.ped));
    if (g_log)
        g_log(line);
    g_bb_works = false;
    const uint32_t k = g_bb.kit;
    g_bb.stage = 0;
    refresh_start(k);
}

void step(const vise::Host& host, int direction)
{
    const uint32_t studio = current_studio();
    const uint32_t kit = g_focus_kit;
    if (!studio || !kit) {
        if (g_log)
            g_log("tattoo camera: key pressed, but no NPC tattoo tile has the focus");
        return;
    }
    const std::vector<uint32_t> candidates = tattoo_camera_candidates(studio);
    if (candidates.empty()) {
        char why[160];
        std::snprintf(why, sizeof why, "tattoo camera: key pressed, but list %08X of studio %08X is in no tattoo zone",
                      last_studio_node(), studio);
        if (g_log)
            g_log(why);
        return;
    }
    const uint32_t now = pose_stand_in(kit);
    const auto it = std::find(candidates.begin(), candidates.end(), now);
    const int n = static_cast<int>(candidates.size());
    int index = it == candidates.end() ? (direction > 0 ? 0 : n - 1)
                                       : (static_cast<int>(it - candidates.begin()) + direction + n) % n;
    const uint32_t zone = candidates.front();
    if (!pose_override()) {
        // 0.32.133: the first press after "game camera" brings back the camera picked last in this zone
        set_pose_override(true);
        if (const auto z = g_zone_pick.find((uint64_t(studio) << 32) | zone); z != g_zone_pick.end()) {
            if (const auto f = std::find(candidates.begin(), candidates.end(), z->second); f != candidates.end())
                index = static_cast<int>(f - candidates.begin());
        }
    }
    const uint32_t pick = candidates[static_cast<size_t>(index)];
    {
        // 0.32.117: the list once per zone, to find more cameras that look the same (Nico 14:37).
        static std::string logged;
        std::string list;
        char one[16];
        for (uint32_t c : candidates) {
            std::snprintf(one, sizeof one, " %08X", c);
            list += one;
        }
        if (list != logged && g_log) {
            logged = list;
            g_log("tattoo camera: candidates of this zone:" + list);
        }
    }
    set_chosen_pose(studio, kit, pick);
    g_picks[(uint64_t(studio) << 32) | kit] = pick;
    save();
    char line[160];
    std::snprintf(line, sizeof line, "tattoo camera: NPC tattoo %08X in studio %08X borrows the camera of %08X (%d of %d)",
                  kit, studio, pick, index + 1, n);
    if (g_log)
        g_log(line);
    const char* name = "";
    switch (pick) {
    case 0x1CFB2342u: name = "face, front right"; break;
    case 0xC92FF404u: name = "face, left cheek"; break;
    case 0x1A6C4856u: name = "face, right cheek"; break;
    case 0x81A63180u: name = "face, mouth"; break;
    case 0x2BED3F5Au: name = "face, nose"; break;
    default: name = "zone view"; break;
    }
    char body[160];
    if (g_refresh)
        std::snprintf(body, sizeof body, "Camera %d of %d (%s).", index + 1, n, name);
    else
        std::snprintf(body, sizeof body, "Camera %d of %d (%s). Move off the tile and back to see it.", index + 1, n,
                      name);
    if (!g_refresh || !g_panel_shown)
        show_shop_hint(host, g_title, body, 2.0f); // 0.32.97: the panel shows the camera
    // 0.32.130: the blackboard write alone moved no camera (Nico 15:36, log: key written, view unchanged): the
    // anim script reads the key only when the studio focuses a tile. Mode 1 now writes the key AND hops the tile,
    // mode 3 = blackboard only (research).
    if (g_refresh && game_is_foreground()) {
        if (g_mode == 1 || g_mode == 3)
            bb_refresh_start(host, kit, pick);
        if (g_mode != 3)
            refresh_start(kit);
    }
}

} // namespace

void tattoo_camera_set_title(const std::string& title)
{
    if (!title.empty())
        g_title = title;
}

void tattoo_camera_set_refresh(bool on)
{
    g_refresh = on;
}

void tattoo_camera_set_mode(int mode)
{
    g_mode = mode == 2 ? 2 : 1;
}

void tattoo_camera_load(const std::wstring& file, void (*log)(const std::string&))
{
    g_file = file;
    g_log = log;
    FILE* f = _wfopen(file.c_str(), L"r");
    if (!f)
        return;
    char line[128];
    size_t n = 0;
    while (std::fgets(line, sizeof line, f)) {
        unsigned studio = 0, kit = 0, item = 0;
        int on = 1;
        if (std::sscanf(line, "zone %x %x %x", &studio, &kit, &item) == 3) {
            g_zone_pick[(uint64_t(studio) << 32) | kit] = item;
            continue;
        }
        if (std::sscanf(line, "tied_hair %d", &on) == 1) {
            set_tie_hair(on != 0);
            continue;
        }
        if (std::sscanf(line, "own_cameras %d", &on) == 1) {
            continue; // 0.32.138: the switch is gone, own cameras are always on
        }
        if (line[0] == '#' || std::sscanf(line, "%x %x %x", &studio, &kit, &item) != 3 || !item)
            continue;
        g_picks[(uint64_t(studio) << 32) | kit] = item;
        set_chosen_pose(studio, kit, item);
        ++n;
    }
    std::fclose(f);
    if (log)
        log("tattoo camera: " + std::to_string(n) + " picked cameras of NPC tattoos and " + std::to_string(g_zone_pick.size()) + " zone cameras read from TattooCameras.txt (own cameras " + (pose_override() ? "on" : "off") + ")");
}

// 0.32.97 (Nico 2026-12-12 13:45): a panel that stays while an NPC tattoo tile of a studio zone has the focus (the
// random look's side panel, left middle; random mode has it while on, the camera keys only work with it off): the
// current camera and the keys. A tile has the focus from the moment the studio reads its kit properties until it
// reads another kit's (debounced, the shop also reads worn kits now and then).
const char* camera_name(uint32_t pick)
{
    switch (pick) {
    case 0x1CFB2342u: return "face, front right";
    case 0xC92FF404u: return "face, left cheek";
    case 0x1A6C4856u: return "face, right cheek";
    case 0x81A63180u: return "face, mouth";
    case 0x2BED3F5Au: return "face, nose";
    default: return "";
    }
}


void panel_tick()
{
    static uint64_t tried = 0;
    const uint64_t now = GetTickCount64();
    const uint32_t kit = g_focus_kit;
    const uint32_t studio = current_studio();
    // 0.32.120 (Nico 14:52: only on the mod's items): the camera part exactly while the blackboard key names an NPC
    // tattoo. 0.32.154 (Nico 17:13): the hair part wherever the studio ties the hair back (Head & Neck, Back,
    // Piercings), to switch between the tied-back hair and the own hairstyle.
    const bool pad = last_input_device() == InputDevice::Controller;
    // 0.32.177 (Nico 18:35, screenshot): not on the studio's zone list (Head & Neck / Torso / ...): there the
    // blackboard key names the focused zone row, inside a tab it names the focused tile's item.
    static const uint32_t kMenuNodes[] = {0x619B75BFu, 0x0A88CBC6u, 0x3F83FAF0u, 0x70A61001u, 0x12D4399Au, 0x0B11EA18u,
                                          0xD3205979u, 0x1EDAB085u, 0x46FFBF1Eu, 0xEFDD9DB8u, 0x362DF68Bu, 0xB4A6AD3Eu,
                                          0x04E63643u, 0x9AB9D8BEu, 0x7F75D3F1u, 0x9CA4DAC5u, 0x69913662u, 0x527E858Au,
                                          0xB647D44Bu, 0x0AC93C74u};
    const bool on_tile = g_focus_key != 0 && std::find(std::begin(kMenuNodes), std::end(kMenuNodes), g_focus_key) ==
                                                 std::end(kMenuNodes);
    {
        static int logged = -1;
        if (studio && g_log && logged != (on_tile ? 1 : 0)) {
            logged = on_tile ? 1 : 0;
            char line[120];
            std::snprintf(line, sizeof line, "tattoo studio: focus key %08X = %s", g_focus_key, on_tile ? "a tile" : "a menu row (no panel)");
            g_log(line);
        }
    }
    // 0.32.186 (Nico 18:21): the hair switch only on the mod's own tattoos and piercings, not on the game's items
    g_focus_own = kit != 0 || virtual_style_index(g_focus_key) != SIZE_MAX;
    const bool hair = studio && on_tile && g_focus_own && !shop_closed_since_preview() && !random_look_on() && studio_head_neck_open() && tie_hair_possible();
    bool cam = studio && kit && !random_look_on() && !shop_closed_since_preview(); // 0.32.177: gone once the studio closes
    std::string head, body, keys;
    if (cam) {
        const std::vector<uint32_t> candidates = tattoo_camera_candidates(studio);
        if (candidates.empty()) {
            cam = false;
        } else {
            const uint32_t cur = pose_stand_in(kit);
            const auto it = std::find(candidates.begin(), candidates.end(), cur);
            const std::string count = it == candidates.end()
                                          ? std::to_string(candidates.size()) + " cameras"
                                          : "Camera " + std::to_string(it - candidates.begin() + 1) + " of " +
                                                std::to_string(candidates.size());
            // 0.32.126: a thin bar under the count shows where the camera sits in the zone's list
            const int frac = it == candidates.end() ? 0
                                                    : static_cast<int>((it - candidates.begin() + 1) * 1000 / candidates.size());
            head += "~+" + count + "\n%" + std::to_string(frac) + "\n";
            // 0.32.130 (Nico 15:36): no "like a game tattoo" name, a short line on what the panel does
            const std::string name = it == candidates.end() ? std::string() : camera_name(cur);
            if (!name.empty())
                body += "=Camera\n^" + name + "\n";
            body += "Chooses how the studio shows this NPC tattoo.\nYour choice is kept for this tattoo.\n";
            keys += pad ? ">D-pad \xE2\x86\x91|Next camera\n>D-pad \xE2\x86\x93|Previous camera\n"
                        : ">Page Up|Next camera\n>Page Down|Previous camera\n";
        }
    }
    if (hair) {
        const bool on = tie_hair_on();
        head += std::string(on ? "~+Hair tied back" : "~-Own hairstyle") + "\n";
        if (!cam)
            body += "Ties the hair back in the previews so face,\nneck and ears can be seen.\n";
        keys += std::string(pad ? ">L3|" : ">T|") + (on ? "Show own hairstyle" : "Tie the hair back") + "\n";
    }
    set_tie_hair_keys(hair);
    bool want = cam || hair;
    std::string text;
    if (want) {
        text = head + body + "-\n" + keys;
        if (!text.empty() && text.back() == '\n')
            text.pop_back();
    }
    if (!want) {
        if (g_panel_shown && random_look_on()) {
            g_panel_shown = false; // the random look's panel took the place, do not hide that one
            g_panel_text.clear();
        } else if (g_panel_shown && overlay_side_panel("", "")) {
            g_panel_shown = false;
            g_panel_text.clear();
        }
        return;
    }
    if (g_panel_shown && text == g_panel_text)
        return;
    if (now - tried < 150)
        return;
    tried = now;
    if (overlay_side_panel(g_title + (cam ? ": tattoo camera" : ": tattoo studio"), text)) {
        if (!g_panel_shown && g_log)
            g_log("tattoo camera: panel shown");
        g_panel_shown = true;
        g_panel_text = text;
    }
}

void tattoo_camera_tick(const vise::Host& host)
{
    input_device_tick();
    refresh_tick();
    bb_refresh_tick(host);
    {
        static uint64_t polled = 0;
        if (GetTickCount64() - polled >= 100) {
            polled = GetTickCount64();
            uint32_t focus = 0;
            g_focus_key = 0;
            vise::NativeHandle ped{};
            if (current_studio() && player_ped(host, ped)) {
                const uint32_t key = get_tile_key(host, ped);
                g_focus_key = key;
                focus = is_virtual_tattoo(key) ? key : (key && key == g_bb_written ? g_bb_for : 0);
            }
            if (g_r.stage && g_focus_kit)
                focus = g_focus_kit; // 0.32.130: the tile hop shows the neighbour for a moment, keep the panel
            g_focus_kit = focus;
            set_tattoo_camera_keys(focus != 0 && !random_look_on());
        }
    }
    if (g_r.stage || g_bb.stage)
        return; // no new pick while the camera is refreshed
    // Test hook: a file camera_refresh.request beside the ini refreshes the focused NPC tattoo's camera once
    // through the blackboard (live test without a key press).
    static uint64_t checked = 0;
    if (!g_file.empty() && GetTickCount64() - checked > 1000) {
        checked = GetTickCount64();
        const std::wstring req = g_file.substr(0, g_file.find_last_of(L'\\') + 1) + L"camera_refresh.request";
        if (GetFileAttributesW(req.c_str()) != INVALID_FILE_ATTRIBUTES) {
            DeleteFileW(req.c_str());
            uint64_t at = 0;
            const uint32_t kit = last_camera_tattoo(&at);
            const uint32_t studio = current_studio();
            const uint32_t pick = kit ? pose_stand_in(kit) : 0;
            if (g_log)
                g_log("tattoo camera: refresh test asked (studio " + std::to_string(studio != 0) + ")");
            if (kit && studio && !bb_refresh_start(host, kit, pick) && g_log)
                g_log("tattoo camera: refresh test could not start");
        }
    }
    panel_tick();
    // Keyboard: Page Up = next, Page Down = previous. Controller (0.32.85, Nico: like the random look): hold R3 +
    // D-pad right = next, left = previous; the pad thread in kept_styles.cpp hides the combo from the game.
    const int keys[2] = {VK_PRIOR, VK_NEXT};
    const uint32_t pad = take_tattoo_camera_pad();
    for (int i = 0; i < 2; ++i) {
        const bool down = game_is_foreground() && (GetAsyncKeyState(keys[i]) & 0x8000) != 0;
        if ((down && !g_was_down[i]) || (pad & (i == 0 ? 1u : 2u)))
            step(host, i == 0 ? 1 : -1);
        g_was_down[i] = down;
    }
    // 0.32.154: T (keyboard) / L3 (pad) = tied-back hair on / off while the studio ties it (panel shown)
    static bool t_was = false;
    const bool t = game_is_foreground() && (GetAsyncKeyState('T') & 0x8000) != 0;
    if (g_panel_shown && g_focus_own && !random_look_on() && studio_head_neck_open() && tie_hair_possible() &&
        ((t && !t_was) || (pad & 8u))) {
        set_tie_hair(!tie_hair_on());
        save();
        if (g_log)
            g_log(std::string("tattoo studio: tied-back hair ") + (tie_hair_on() ? "on" : "off") + " (T / L3)");
        // 0.32.189: on: move at once; off: the hair tick takes the tied kits off the player first, then asks
        if (tie_hair_on() && g_refresh && game_is_foreground() && !g_r.stage)
            refresh_start(g_focus_kit ? g_focus_kit : g_focus_key); // the next preview shows it
    }
    t_was = t;
    if (take_hair_refresh_request() && g_refresh && game_is_foreground() && !g_r.stage && current_studio())
        refresh_start(g_focus_kit ? g_focus_kit : g_focus_key);
    // 0.32.138 (Nico 16:08): no sticky zone camera and no H / X reset any more; each NPC tattoo keeps its own pick.
}

} // namespace extshops
