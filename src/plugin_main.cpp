// ExtendedShops - VISE plugin entry point.
//
//   init       find the game image, read the settings, install the hooks (native_hooks.cpp, native_aliases.cpp)
//              and start extending the item tables (item_tables.cpp)
//   VISE tick  vise-menu page, item tables, the face tattoo kits and the re-dress after loading
//   rules      style_rules.cpp decides which "no" of the game becomes a "yes"
#include "catalog_file.hpp"
#include "text.hpp"
#include "safe_lock.hpp"
#include "character_kit_scan.hpp"
#include "config.hpp"
#include "npc_outfits.hpp"
#include "game_calls.hpp"
#include "game_image.hpp"
#include "hook_times.hpp"
#include "item_tables.hpp"
#include "tattoo_camera.hpp"
#include "hair_variants.hpp"
#include "skeleton_probe.hpp"
#include "game_dump.hpp"
#include "body_fit.hpp"
#include "convert.hpp"
#include "dev_triggers.hpp"
#include "item_texts.hpp"
#include "shop_tabs.hpp"
#include "kept_styles.hpp"
#include "input_device.hpp"
#include "sound_cue.hpp"
#include "mod_picture.hpp"
#include "native_hooks.hpp"
#include "alert_dialog.hpp"
#include "mod_actions.hpp"
#include "native_aliases.hpp"
#include "start_message.hpp"
#include "update_check.hpp"
#include "ui_research.hpp"
#include "style_dump.hpp"
#include "style_rules.hpp"
#include "virtual_hair.hpp"
#include "virtual_styles.hpp"
#include "virtual_items.hpp"
#include "vise_menu_ext.hpp"
#include "notify.hpp"
#include "overlay_toast.hpp"
#include "mod_gui.hpp"
#include "worn_styles.hpp"
#include "wheel_probe.hpp"
#include "wide_trace.hpp"
#include "portrait_refresh.hpp"

#include <vise.hpp>

#include <atomic>
#include <cstddef>
#include <cstring>
#include <windows.h>
#include <shellapi.h>

#include <cstdio>
#include <cwchar>
#include <sstream>
#include <string>
#include <set>
#include <unordered_set>
#include <vector>

namespace {

std::string g_mod_name = "ExtendedShops", g_other_mod_text, g_removed_text;
int g_self_test = 0; // [Developer] self_test=1
bool g_price_rows = true; // [Developer] price_rows=0: cost natives answered for another item again
bool g_menu_look_fix = true; // [Developer] menu_look_fix=0 switches it off
bool g_companion_look = true; // [Developer] companion_look=0
bool g_start_refresh = true; // [Developer] start_refresh=0
bool g_tidy_old_styles = true; // [Developer] tidy_old_styles=0
bool g_unworn_grillz = true; // [Developer] unworn_grillz=0
bool g_tattoo_hair = true; // [ExtendedShops] tattoo_hair=0
uint32_t g_tattoo_hair_jason = 0x1DB87671u, g_tattoo_hair_lucia = 0xBF6FF707u; // tattoo_hair_jason / _lucia (hex)
bool g_applied_fix = true; // [Developer] applied_fix=0
bool g_wheel_look = true; // [Developer] wheel_look=0
bool g_makeup_replace = true; // [Developer] makeup_replace=0
bool g_per_save = false; // [Developer] per_save=1
bool g_outfit_repair = false; // [Developer] outfit_repair=1: see kept_styles repair_other_characters_outfit

extshops::KeptStylesOptions kept_options(const extshops::RuleSettings& s)
{
    return {s.enabled && s.npc_styles, s.enabled && s.redress_after_load, s.developer, s.other_look_mods, g_mod_name,
            g_other_mod_text, g_removed_text, s.remove_alert, s.developer ? g_self_test : 0, g_price_rows, g_menu_look_fix, g_outfit_repair, g_per_save, g_applied_fix, g_companion_look, g_wheel_look, g_makeup_replace, g_start_refresh, g_tidy_old_styles, g_unworn_grillz,
            g_tattoo_hair, g_tattoo_hair_jason, g_tattoo_hair_lucia, s.enabled && s.cross_character && s.missing_tabs};
}

constexpr const char* kName = "ExtendedShops";
constexpr const char* kVersion = "0.32.360";
constexpr const char* kAuthor = "iMex6K";
void write_tags_off(); // 0.32.102

HMODULE g_module = nullptr;
const vise_host_api_v1* g_host = nullptr;
vise_handle_t g_tick{};
std::wstring g_dir; // plugins\ExtendedShops\ (with the trailing backslash)
std::wstring g_ini;
std::string g_start_title, g_start_text, g_ready_text;
extshops::StyleRules g_rules;
uintptr_t g_image_base = 0;
int g_body_fit = 1;               // [ExtendedShops] body_fit
bool g_body_fit_material = true;  // grills get a material set their new model draws (developer switch)
bool g_hooked = false;

// ---- log file: plugins\ExtendedShops\ExtendedShops.log -----------------------------------------------------------

CRITICAL_SECTION g_log_lock;
HANDLE g_log = INVALID_HANDLE_VALUE;

void log_line(const std::string& text)
{
    EnterCriticalSection(&g_log_lock);
    if (g_log != INVALID_HANDLE_VALUE) {
        SYSTEMTIME t;
        GetLocalTime(&t);
        char stamp[32];
        std::snprintf(stamp, sizeof stamp, "%02u:%02u:%02u ", t.wHour, t.wMinute, t.wSecond);
        const std::string line = stamp + text + "\r\n";
        DWORD written = 0;
        WriteFile(g_log, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
    }
    LeaveCriticalSection(&g_log_lock);
}

void host_log(vise_log_level_t level, const std::string& text)
{
    vise::Host(g_host).log(level, std::string("[ExtendedShops] ") + text);
    log_line(text);
}

// A new log per game session; a version VISE swaps in while the game runs (enable_plugin_watch) appends to it.
// The mark is an environment variable: it lives as long as the game's process and is seen by every copy of the mod.
void open_log()
{
    static constexpr wchar_t kLoadedMark[] = L"EXTENDEDSHOPS_LOADED";
    const bool reloaded = GetEnvironmentVariableW(kLoadedMark, nullptr, 0) > 0;
    SetEnvironmentVariableW(kLoadedMark, L"1");
    const std::wstring path = g_dir + L"ExtendedShops.log";
    if (!reloaded) // keep the last session's log
        MoveFileExW(path.c_str(), (g_dir + L"ExtendedShops.previous.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    g_log = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, reloaded ? OPEN_ALWAYS : CREATE_ALWAYS,
                        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (reloaded && g_log != INVALID_HANDLE_VALUE)
        SetFilePointer(g_log, 0, nullptr, FILE_END);
}

// The data folder, plugins\ExtendedShops\. With enable_plugin_watch VISE runs a copy of the .asi from
// plugins\.vise-hot\, so that folder is stepped out of first.
std::wstring plugin_directory()
{
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(g_module, path, MAX_PATH);
    std::wstring dir(path);
    dir.resize(dir.find_last_of(L"\\/") + 1);
    const std::wstring hot = L"\\.vise-hot\\";
    if (dir.size() >= hot.size() && _wcsicmp(dir.c_str() + dir.size() - hot.size(), hot.c_str()) == 0)
        dir.resize(dir.size() - hot.size() + 1);
    return dir + L"ExtendedShops\\";
}

// ---- the random look: [Random] in the ini, the beard switch is one of the menu's -------------------------------------

extshops::RandomLookOptions g_random;

void apply_random_options(const extshops::RuleSettings& s)
{
    g_random.beard = s.random_beard;
    extshops::kept_styles_set_random(g_random);
}

void load_random_options(const extshops::RuleSettings& s)
{
    const auto num = [](const wchar_t* key, int def, int lo, int hi) {
        const int v = static_cast<int>(GetPrivateProfileIntW(L"Random", key, def, g_ini.c_str()));
        return v < lo ? lo : v > hi ? hi : v;
    };
    g_random.tattoos_max = num(L"tattoos_max", 8, 0, 30);
    g_random.piercings_max = num(L"piercings_max", 4, 0, 12);
    g_random.npc_weight = num(L"npc_weight", 150, 1, 10000);
    g_random.makeup_chance = num(L"makeup_chance", 80, 0, 100);
    g_random.better_random = num(L"better_random", 1, 0, 1) != 0; // 0.32.202
    g_random.only_es = num(L"only_es_styles", 0, 0, 1) != 0;      // 0.32.237
    g_random.hair_length = num(L"hair_length", 0, 0, 3);              // 0.32.253
    g_random.dreads = num(L"dreads", 0, 0, 2);
    g_random.hair_colour = num(L"hair_colour", 0, 0, 7);          // 0.32.340
    g_random.loop_seconds = num(L"loop_seconds", 3, 1, 3600);
    // 0.32.65 (Nico): 3 s; an ini still on an old default (10, 5) is moved once.
    if ((g_random.loop_seconds == 10 || g_random.loop_seconds == 5) &&
        GetPrivateProfileIntW(L"Random", L"loop_3s_done", 0, g_ini.c_str()) == 0) {
        g_random.loop_seconds = 3;
        WritePrivateProfileStringW(L"Random", L"loop_seconds", L"3", g_ini.c_str());
    }
    WritePrivateProfileStringW(L"Random", L"loop_5s_done", nullptr, g_ini.c_str());
    WritePrivateProfileStringW(L"Random", L"loop_3s_done", L"1", g_ini.c_str());
    g_random.replace_all = num(L"replace_all", 1, 0, 1) != 0;
    // Controller buttons by name, '+' for several ("none" = off).
    const auto buttons = [&](const wchar_t* key, const wchar_t* def) -> uint16_t {
        wchar_t text[64] = {};
        GetPrivateProfileStringW(L"Random", key, L"", text, 64, g_ini.c_str());
        if (!text[0]) {
            WritePrivateProfileStringW(L"Random", key, def, g_ini.c_str());
            wcscpy_s(text, def);
        }
        static const std::pair<const wchar_t*, uint16_t> names[] = {
            {L"up", 0x0001}, {L"down", 0x0002}, {L"left", 0x0004}, {L"right", 0x0008}, {L"start", 0x0010},
            {L"menu", 0x0010}, {L"back", 0x0020}, {L"view", 0x0020}, {L"l3", 0x0040}, {L"r3", 0x0080},
            {L"lb", 0x0100}, {L"rb", 0x0200}, {L"a", 0x1000}, {L"b", 0x2000}, {L"x", 0x4000}, {L"y", 0x8000}};
        uint16_t bits = 0;
        wchar_t* ctx = nullptr;
        for (wchar_t* t = wcstok_s(text, L"+ ", &ctx); t; t = wcstok_s(nullptr, L"+ ", &ctx))
            for (const auto& [name, bit] : names)
                if (_wcsicmp(t, name) == 0)
                    bits |= bit;
        return bits;
    };
    // Older combos (0.32.17 View + D-pad, 0.32.25 RB + up, down) are replaced once.
    {
        wchar_t probe[8] = {};
        GetPrivateProfileStringW(L"Random", L"pad_toggle", L"", probe, 8, g_ini.c_str());
        if (!probe[0])
            for (const wchar_t* k : {L"pad_hold", L"pad_new", L"pad_loop", L"pad_off", L"pad_first", L"pad_second"})
                WritePrivateProfileStringW(L"Random", k, nullptr, g_ini.c_str());
    }
    g_random.pad_hold = buttons(L"pad_hold", L"r3");
    g_random.pad_toggle = buttons(L"pad_toggle", L"up");
    g_random.pad_new = buttons(L"pad_new", L"right");
    g_random.pad_loop = buttons(L"pad_loop", L"left");
    g_random.pad_next = buttons(L"pad_next", L"up");
    g_random.pad_prev = buttons(L"pad_prev", L"down");
    g_random.pad_hide = buttons(L"pad_hide", L"down");
    g_random.pad_back = buttons(L"pad_back", L"left");
    g_random.pad_keep = buttons(L"pad_keep", L"right");
    g_random.pad_style = buttons(L"pad_style", L"lb");
    g_random.pad_underwear = buttons(L"pad_underwear", L"rb");
    // 0.32.210 (Nico): report a wrong style in a shop: R3 + this / a keyboard combo ([Convert] report_key 0..3)
    g_random.pad_report = buttons(L"pad_report", L"down");
    g_random.report_key = std::clamp(int(GetPrivateProfileIntW(L"Convert", L"report_key", 0, g_ini.c_str())), 0, 3);
    // 0.32.360 (Nico): the random look's keyboard combo is a setting (Controls tab)
    g_random.key_mod = std::clamp(int(GetPrivateProfileIntW(L"Random", L"key_mod", 0, g_ini.c_str())), 0, 5);
    g_random.key_vk = int(GetPrivateProfileIntW(L"Random", L"key_vk", 'R', g_ini.c_str()));
    if (!((g_random.key_vk >= 'A' && g_random.key_vk <= 'Z') || (g_random.key_vk >= VK_F1 && g_random.key_vk <= VK_F12)))
        g_random.key_vk = 'R';
    // 0.32.110 (Nico: he meant the PS5 cross = Xbox A): the 0.32.106 default x becomes a once.
    if (GetPrivateProfileIntW(L"Random", L"pad_switch_a_done", 0, g_ini.c_str()) == 0) {
        WritePrivateProfileStringW(L"Random", L"pad_switch", L"a", g_ini.c_str());
        WritePrivateProfileStringW(L"Random", L"pad_switch_a_done", L"1", g_ini.c_str());
    }
    g_random.pad_include = buttons(L"pad_switch", L"a");
    {
        // 0.32.125: pad symbols in the panels: auto | xbox | playstation
        wchar_t text[16] = {};
        GetPrivateProfileStringW(L"Random", L"pad_symbols", L"", text, 16, g_ini.c_str());
        if (!text[0]) {
            WritePrivateProfileStringW(L"Random", L"pad_symbols", L"auto", g_ini.c_str());
            wcscpy_s(text, L"auto");
        }
        extshops::set_pad_symbols(_wcsicmp(text, L"xbox") == 0 ? 1 : (_wcsicmp(text, L"playstation") == 0 || _wcsicmp(text, L"ps") == 0) ? 2 : 0);
    } // A (cross on a PS5 pad) switches the panel menu's row
    {
        // clean | natural | balanced | glam | bold | inked | punk | wild
        wchar_t text[32] = {};
        GetPrivateProfileStringW(L"Random", L"style", L"", text, 32, g_ini.c_str());
        if (!text[0]) {
            WritePrivateProfileStringW(L"Random", L"style", L"balanced", g_ini.c_str());
            wcscpy_s(text, L"balanced");
        }
        static const wchar_t* names[] = {L"clean", L"natural", L"balanced", L"glam", L"bold", L"inked", L"punk", L"wild"};
        g_random.style = 2;
        for (int i = 0; i < 8; ++i)
            if (_wcsicmp(text, names[i]) == 0)
                g_random.style = i;
        // 0.32.259: the panel's style and the rows below it ("index;custom,tattoos,face,piercings,makeup,grill,theme")
        wchar_t set[96] = {};
        GetPrivateProfileStringW(L"Random", L"style_settings", L"", set, 96, g_ini.c_str());
        if (const wchar_t* semi = wcschr(set, L';')) {
            const int idx = _wtoi(set);
            if (idx >= 0 && idx < static_cast<int>(extshops::RandomStyle::Count)) {
                g_random.style = idx;
                std::string rest;
                for (const wchar_t* c = semi + 1; *c; ++c)
                    rest += static_cast<char>(*c);
                extshops::kept_styles_set_style_settings(idx, rest);
            }
        }
    }
    // 0.32.58: sound volume, face camera (make-up / piercings only); written once so they can be found.
    const auto num_once = [&](const wchar_t* key, int def, int lo, int hi) {
        if (static_cast<int>(GetPrivateProfileIntW(L"Random", key, -12345, g_ini.c_str())) == -12345)
            WritePrivateProfileStringW(L"Random", key, std::to_wstring(def).c_str(), g_ini.c_str());
        return num(key, def, lo, hi);
    };
    g_random.sound = num_once(L"sound_volume", 50, 0, 100);
    extshops::sound_cue_volume(g_random.sound);
    g_random.face_camera = num_once(L"face_camera", 1, 0, 1) != 0;
    g_random.face_distance = static_cast<float>(num_once(L"face_distance_cm", 75, 30, 300)) / 100.0f;
    g_random.face_height = static_cast<float>(num_once(L"face_height_cm", 62, 20, 120)) / 100.0f;
    g_random.face_fov = num_once(L"face_fov", 40, 15, 90);
    g_random.underwear_auto = num_once(L"underwear_with_random", 0, 0, 1) != 0;
    {
        // kit types the underwear switch takes off, comma separated (the log names each worn kit's type)
        wchar_t text[96] = {};
        GetPrivateProfileStringW(L"Random", L"underwear_types", L"", text, 96, g_ini.c_str());
        // 0.32.75: by type only the trousers came off (the tops are type 0 like the body) and nothing is under them;
        // off until the tattoo studio's underwear is known (research log "shop look probe").
        if (!text[0] || wcscmp(text, L"1,3,5,6,7,8,9,11") == 0) {
            WritePrivateProfileStringW(L"Random", L"underwear_types", L"none", g_ini.c_str());
            wcscpy_s(text, L"none");
        }
        uint32_t bits = 0;
        wchar_t* ctx = nullptr;
        for (wchar_t* t = wcstok_s(text, L", ", &ctx); t; t = wcstok_s(nullptr, L", ", &ctx)) {
            const int v = _wtoi(t);
            if (v >= 0 && v < 32)
                bits |= 1u << v;
        }
        g_random.underwear_types = bits;
    }
    g_random.inc_hair = num_once(L"everything_hair", 1, 0, 1) != 0;
    g_random.inc_hair_colour = num_once(L"everything_hair_colour", 1, 0, 1) != 0;
    g_random.inc_makeup = num_once(L"everything_makeup", 1, 0, 1) != 0;
    g_random.inc_tattoos = num_once(L"everything_tattoos", 1, 0, 1) != 0;
    g_random.inc_piercings = num_once(L"everything_piercings", 1, 0, 1) != 0;
    g_random.inc_grillz = num_once(L"everything_grillz", 1, 0, 1) != 0;
    {
        // 0.32.102: the tags of "Everything" ([Random] tags_off = keys of the tags that are off). First time: from the
        // old everything_* switches and the beard switch.
        wchar_t text[1024] = {};
        GetPrivateProfileStringW(L"Random", L"tags_off", L"\x01", text, 1024, g_ini.c_str());
        uint32_t bits = 0x3FFFF;
        if (text[0] == 1) {
            const bool zones = g_random.inc_tattoos;
            const bool old[] = {g_random.inc_hair, g_random.inc_hair_colour, s.random_beard, s.random_beard, g_random.inc_makeup};
            for (int i = 0; i < 5; ++i)
                if (!old[i])
                    bits &= ~(1u << i);
            if (!zones)
                bits &= ~(0x7FFu << 5);
            if (!g_random.inc_piercings)
                bits &= ~(1u << 16);
            if (!g_random.inc_grillz)
                bits &= ~(1u << 17);
        } else {
            std::wstring list = std::wstring(L",") + text + L",";
            for (wchar_t& c : list)
                c = static_cast<wchar_t>(towlower(c) == L' ' ? L',' : towlower(c));
            for (int i = 0; i < extshops::kRandomTagCount; ++i) {
                const std::string k = extshops::random_tag_key(i);
                if (list.find(L"," + std::wstring(k.begin(), k.end()) + L",") != std::wstring::npos)
                    bits &= ~(1u << i);
            }
        }
        // 0.32.253 (Nico): Jason's beard tags on by default (once), Lucia's own bits off by default.
        if (GetPrivateProfileIntW(L"Random", L"beard_default_done", 0, g_ini.c_str()) == 0) {
            bits |= 0xCu;
            WritePrivateProfileStringW(L"Random", L"beard_default_done", L"1", g_ini.c_str());
        }
        g_random.lucia_beard = static_cast<uint32_t>(num(L"lucia_beard", 0, 0, 3));
        g_random.tags = bits;
        extshops::kept_styles_tags_loaded();
        write_tags_off();
    }
    g_random.grill_mouth = num_once(L"grill_mouth", 1, 0, 1) != 0;
    g_random.panel = num(L"panel", 1, 0, 1) != 0;
    if (GetPrivateProfileIntW(L"Random", L"panel", static_cast<UINT>(-1), g_ini.c_str()) == static_cast<UINT>(-1))
        WritePrivateProfileStringW(L"Random", L"panel", L"1", g_ini.c_str());
    g_random.pad_messages = num(L"pad_messages", 1, 0, 1) != 0;
    if (GetPrivateProfileIntW(L"Random", L"pad_messages", static_cast<UINT>(-1), g_ini.c_str()) == static_cast<UINT>(-1))
        WritePrivateProfileStringW(L"Random", L"pad_messages", L"1", g_ini.c_str());
    // Written once with comments, so the keys can be found.
    if (GetPrivateProfileIntW(L"Random", L"tattoos_max", -1, g_ini.c_str()) == static_cast<UINT>(-1)) {
        WritePrivateProfileStringW(L"Random", L"tattoos_max", std::to_wstring(g_random.tattoos_max).c_str(), g_ini.c_str());
        WritePrivateProfileStringW(L"Random", L"piercings_max", std::to_wstring(g_random.piercings_max).c_str(), g_ini.c_str());
        WritePrivateProfileStringW(L"Random", L"replace_all", g_random.replace_all ? L"1" : L"0", g_ini.c_str());
    }
    if (GetPrivateProfileIntW(L"Random", L"loop_seconds", 0, g_ini.c_str()) == 0)
        WritePrivateProfileStringW(L"Random", L"loop_seconds", std::to_wstring(g_random.loop_seconds).c_str(), g_ini.c_str());
    if (GetPrivateProfileIntW(L"Random", L"makeup_chance", static_cast<UINT>(-1), g_ini.c_str()) == static_cast<UINT>(-1))
        WritePrivateProfileStringW(L"Random", L"makeup_chance", std::to_wstring(g_random.makeup_chance).c_str(), g_ini.c_str());
    if (GetPrivateProfileIntW(L"Random", L"npc_weight", 0, g_ini.c_str()) == 0) {
        WritePrivateProfileStringW(L"Random", L"npc_chance", nullptr, g_ini.c_str()); // 0.32.11's key
        WritePrivateProfileStringW(L"Random", L"npc_weight", std::to_wstring(g_random.npc_weight).c_str(), g_ini.c_str());
    }
    apply_random_options(s);
}

void menu_message(const std::string& line, const std::string& key = {});
// The menu sets a toggle from code too (on_random_state): that echo is no use of the menu and gets no message.
std::atomic<int> g_menu_echo{0};
void VISE_CALL on_underwear(void*, int32_t on)
{
    extshops::kept_styles_underwear(on != 0);
    menu_message(on ? "Underwear only: on" : "Underwear only: off, clothes back", "underwear");
}

void VISE_CALL on_loop_speed(void*)
{
    static const int steps[] = {3, 5, 10, 20, 30};
    const int now = extshops::kept_styles_loop_seconds();
    int next = steps[0];
    for (int v : steps)
        if (v > now) {
            next = v;
            break;
        }
    extshops::kept_styles_set_loop_seconds(next);
    WritePrivateProfileStringW(L"Random", L"loop_seconds", std::to_wstring(next).c_str(), g_ini.c_str());
    menu_message("Random look loop: every " + std::to_string(next) + " s", "loop-speed");
}

void write_tags_off()
{
    std::string off;
    for (int i = 0; i < extshops::kRandomTagCount; ++i)
        if (!extshops::kept_styles_random_tag(i))
            off += (off.empty() ? "" : ",") + std::string(extshops::random_tag_key(i));
    WritePrivateProfileStringW(L"Random", L"tags_off", std::wstring(off.begin(), off.end()).c_str(), g_ini.c_str());
}

void VISE_CALL on_random_tag(void* user, int32_t on)
{
    if (g_menu_echo.load())
        return;
    const int tag = static_cast<int>(reinterpret_cast<intptr_t>(user));
    extshops::kept_styles_set_random_tag(tag, on != 0);
    write_tags_off();
}

void VISE_CALL on_random_style(void*)
{
    extshops::kept_styles_random_style_next();
    menu_message(std::string("Random look style: ") + extshops::kept_styles_random_style_name(), "random-style");
}

void VISE_CALL on_random_look(void*)
{
    extshops::kept_styles_random_look();
    menu_message("New random look", "random-new");
}
// 0.32.54: what the debug page's mod info reports.
std::atomic<bool> g_info_random_on{false}, g_info_random_loop{false}, g_info_worn_on{false};
bool g_info_hot_loaded = false;
SYSTEMTIME g_info_loaded_at{};
void VISE_CALL on_random_loop(void*, int32_t on)
{
    g_info_random_loop = on != 0;
    extshops::kept_styles_random_loop(on != 0);
    if (g_menu_echo.load() == 0)
        menu_message(on ? "Random look changes on its own: on" : "Random look changes on its own: off", "random-loop");
}
void VISE_CALL on_random_mode(void*, int32_t on)
{
    g_info_random_on = on != 0;
    extshops::kept_styles_random_mode(on != 0);
    if (g_menu_echo.load() == 0)
        menu_message(on ? "Random look: on (your look is saved)" : "Random look: off (your look comes back)", "random-mode");
}
// The controller (or the loop toggle) changed the random mode: the menu's toggles are set on the next tick, outside
// any menu callback.
std::atomic<int> g_random_menu_state{-1}; // bit 0 mode, bit 1 loop; -1 = nothing to do
void on_random_state(bool on, bool loop)
{
    g_info_random_on = on;
    g_info_random_loop = loop;
    g_random_menu_state = (on ? 1 : 0) | (loop ? 2 : 0);
}

// ---- settings changed from the menu --------------------------------------------------------------------------------

void apply_settings(const extshops::RuleSettings& s)
{
    g_rules.configure(s);
    extshops::g_dev_triggers = s.developer;
    extshops::save_switches(g_ini, s);
    extshops::kept_styles_set_options(kept_options(s));
    extshops::set_npc_style_prices(s.prices, s.price_range);
    apply_random_options(s);
}

template <bool extshops::RuleSettings::*Field>
void VISE_CALL on_toggle(void* user, int32_t on)
{
    auto s = g_rules.settings();
    s.*Field = on != 0;
    apply_settings(s);
    if (user)
        menu_message(std::string(static_cast<const char*>(user)) + (on ? ": on" : ": off"), static_cast<const char*>(user));
}


void VISE_CALL on_version(void*)
{
    menu_message(std::string("Version ") + kVersion + " loaded" + (g_info_hot_loaded ? " (hot reload)" : ""), "version");
}

bool g_dump_requested = false;
void VISE_CALL on_dump(void*)
{
    g_dump_requested = true;
    menu_message("Writing style data");
}

void VISE_CALL on_body_fit(void*, int32_t on)
{
    g_body_fit = on != 0;
    extshops::body_fit_set(on != 0);
    WritePrivateProfileStringW(L"ExtendedShops", L"body_fit", on ? L"1" : L"0", g_ini.c_str());
}
void VISE_CALL on_body_fit_material(void*)
{
    g_body_fit_material = !g_body_fit_material;
    extshops::body_fit_material_test(g_body_fit_material);
    menu_message(g_body_fit_material ? "Grill material fix on" : "Grill material fix off");
}
void VISE_CALL on_worn_styles(void*, int32_t on)
{
    g_info_worn_on = on != 0;
    extshops::worn_styles_set(on != 0);
}

// 0.32.54 (Nico): version, where the mod runs, its state and every ini switch, in the small window (as list pages)
// and in the log, for bug reports.
bool g_gui_info_open = false; // the About page lists the mod info
std::string g_gui_note;       // what the last menu action answered, shown on the About page for a while
ULONGLONG g_gui_note_at = 0;
std::string mod_info_lines()
{
    const extshops::RuleSettings& s = g_rules.settings();
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring exe_name = exe;
    if (const size_t slash = exe_name.find_last_of(L"\\/"); slash != std::wstring::npos)
        exe_name = exe_name.substr(slash + 1);
    char loaded[32];
    snprintf(loaded, sizeof loaded, "%02u:%02u:%02u", g_info_loaded_at.wHour, g_info_loaded_at.wMinute,
             g_info_loaded_at.wSecond);
    std::string lines;
    lines += std::string("Version: ") + kVersion + "\n";
    lines += std::string("Loaded at: ") + loaded + (g_info_hot_loaded ? " (hot reload)" : " (game start)") + "\n";
    lines += "Game: " + extshops::narrow(exe_name) + "\n";
    lines += "Folder: " + extshops::narrow(g_dir) + "\n";
    size_t styles = 0;
    const bool all_loaded = extshops::npc_outfits_loaded(&styles);
    lines += "NPC styles loaded: " + std::to_string(styles) + (all_loaded ? " (all)" : "") + "\n";
    lines += "Kept NPC styles (both characters): " + std::to_string(extshops::kept_style_kits().size()) + "\n";
    lines += std::string("Random look: ") + (g_info_random_on ? "on" : "off") + ", loop " +
             (g_info_random_loop ? "on" : "off") + "\n";
    lines += std::string("Worn styles panel: ") + (g_info_worn_on ? "on" : "off") + "\n";
    lines += std::string("Another look mod active: ") + (extshops::other_mod_changes_look() ? "yes" : "no") + "\n";
    lines += "ini switches (ExtendedShops.ini)\n";
    lines += extshops::describe_switches(s);
    return lines;
}
void VISE_CALL on_mod_info(void*)
{
    const std::string lines = mod_info_lines();
    log_line("mod info:\n" + lines);
    extshops::overlay_show_list(std::string("ExtendedShops ") + kVersion + " - mod info", lines, 12.0f);
}

// ---- vise-menu page ------------------------------------------------------------------------------------------------

bool g_vise_pages = false; // [Developer] vise_menu_pages (0.32.137): the old full pages instead of one entry
void VISE_CALL on_open_gui(void*) { extshops::gui_open(false); }

// ---- the game's own pause menu (VISE 0.5.0, ABI 1.5 "pause_menu") -------------------------------------------------
// 0.32.228 (Nico): an "ExtendedShops" row in the game's pause menu that opens the mod's own window. Accept on the row
// opens the window over the paused game; while it is open this row owns the pause menu's commands (Back, Accept, ...),
// so the pause menu does not react under the window. Closing the window gives the pause menu back on this row.
// Callbacks come on the game's UI thread: they only flip flags, the plugin tick does the rest.
vise_handle_t g_pause_entry{};
bool g_pause_return = false; // [Developer] pause_return (0.32.275)
std::atomic<uint64_t> g_pause_select_at{0}; // GetTickCount64 of the last Accept on the row, 0 = none waiting
std::atomic<bool> g_pause_owned{false};     // the window was opened from the row and holds the pause commands
std::atomic<uint64_t> g_pause_release_at{0}; // window closed: commands still swallowed until then (the closing press)

// 0.32.239 (Nico 08:49: in the barber's menu "Facial Hair Style" opened the mod's window; log 08:45:57-08:49:53: 13
// "row chosen" while a shop menu was open, none before the pause menu was first used that session): VISE reports an
// Accept in a shop's menu as a selection of this row. With a shop menu open the selection is not this row's: passed
// on to VISE and the game untouched.
std::atomic<int> g_pause_foreign{0};

int32_t VISE_CALL on_pause_select(void*, vise_handle_t)
{
    // 0.32.295 (Nico 18:30: the row opened the game's Controls page): the shop guard (a style shop's ped still
    // there up to 15 min after its last preview) also held after leaving the shop, so the pause row's own select was
    // passed on and the game ran the copied Settings action. The pause menu is built anew each time it opens (the
    // layout parser sees VISE put the row in): a select after that and after the shop's last preview is this row's.
    const uint64_t now = GetTickCount64();
    const uint64_t pause_built = extshops::pause_list_parsed_ms();
    const uint64_t since_preview = extshops::ms_since_last_preview();
    const uint64_t last_preview = since_preview < now ? now - since_preview : 0;
    const bool pause_newer = pause_built && pause_built > last_preview;
    if (!pause_newer && (extshops::shop_menu_open() || extshops::shop_menu_open_for_guard())) {
        g_pause_foreign.fetch_add(1);
        return 0;
    }
    g_pause_select_at = now;
    g_pause_owned = true;
    extshops::gui_open_over_pause_menu();
    return 1; // handled: no VISE default page, no cloned Settings action
}

int32_t VISE_CALL on_pause_command(void*, vise_handle_t, const vise_pause_command_v1*)
{
    if ((extshops::shop_menu_open() || extshops::shop_menu_open_for_guard()) && !g_pause_owned.load())
        return 0;
    if (!g_pause_owned.load())
        return GetTickCount64() < g_pause_release_at.load() ? 1 : 0;
    // the window should be up within a moment; if the tick never opens it, the pause menu must not stay deaf
    if (!extshops::gui_is_open() && GetTickCount64() - g_pause_select_at.load() > 3000)
        return 0;
    return 1;
}

void register_pause_entry(const vise_host_api_v1* host)
{
    const vise::Host h(host);
    if (!h.has_pause_menu()) {
        log_line("pause menu: VISE has no pause menu entries (needs VISE 0.5.0 or newer), no row added");
        return;
    }
    const std::string label = g_mod_name.empty() ? std::string("ExtendedShops") : g_mod_name;
    const vise_status_t st = h.register_pause_entry(label, &on_pause_select, &on_pause_command, nullptr, &g_pause_entry);
    log_line(st == VISE_OK ? "pause menu: row \"" + label + "\" added"
                           : std::string("pause menu: row not added (") + vise_status_name(st) + ")");
}

// Plugin thread, every frame (after gui_tick).
void pause_entry_tick()
{
    if (!vise_handle_valid(g_pause_entry))
        return;
    static bool page_active = false, was_open = false;
    const vise::Host h(g_host);
    const bool open = extshops::gui_is_open();
    if (static int told = 0; g_pause_foreign.load() > told) {
        told = g_pause_foreign.load();
        if (told <= 20)
            log_line("pause menu: VISE reported the row as chosen while a shop menu is open (" + std::to_string(told) +
                     "): not this row, passed on to the game");
    }
    if (g_pause_owned && !page_active) {
        page_active = h.set_pause_page_active(g_pause_entry, true) == VISE_OK;
        const uint64_t waited = GetTickCount64() - g_pause_select_at.load();
        log_line(std::string("pause menu: row chosen, window ") + (open ? "open" : "opening") + " after " +
                 std::to_string(waited) + " ms, pause commands " + (page_active ? "held" : "NOT held"));
    }
    if (g_pause_owned && was_open && !open) {
        // closed: back to the pause menu, on this row, game still paused
        g_pause_release_at = GetTickCount64() + 400;
        g_pause_owned = false;
        if (page_active)
            h.set_pause_page_active(g_pause_entry, false);
        page_active = false;
        // 0.32.275 (Nico 13:15: after one visit the row stayed drawn as highlighted, also once left): the row never
        // opened a page of its own (the select is answered as handled), so VISE's "back to the entry" put the row's
        // focus on a second time. The pause menu still has its focus on the row; nothing more is done.
        // [Developer] pause_return=1 = the old call.
        if (g_pause_return) {
            const vise_status_t st = h.return_to_pause_entry(g_pause_entry);
            log_line(std::string("pause menu: window closed, back to the pause menu (") + vise_status_name(st) + ")");
        } else {
            log_line("pause menu: window closed, the pause menu has the keys again");
        }
    } else if (g_pause_owned && !open && GetTickCount64() - g_pause_select_at.load() > 3000) {
        g_pause_owned = false; // never opened (should not happen): give the commands back
        if (page_active)
            h.set_pause_page_active(g_pause_entry, false);
        page_active = false;
        log_line("pause menu: window did not open within 3 s, pause commands given back");
    } else if (!g_pause_owned && page_active) {
        h.set_pause_page_active(g_pause_entry, false);
        page_active = false;
    }
    was_open = open;
}

bool g_menu_done = false;
int g_menu_tries = 0;
double g_since_menu_try = 0.0;
const vise_menu_ext_v1* g_menu_ext = nullptr;
vise_menu_ext_handle_t g_menu_page = 0;
vise_menu_ext_handle_t g_menu_tags_page = 0; // 0.32.102: random look tags
size_t g_tag_items[32];
vise_menu_ext_handle_t g_menu_debug_page = 0; // 0.32.54: debug & developer tools
vise_menu_ext_handle_t g_menu_convert_page = 0; // 0.32.13x: fit styles to the body (converter)
std::vector<vise_menu_ext_handle_t> g_convert_items;
uint64_t g_convert_items_bytes = ~0ull; // sizes the convert page shows (rebuilt when the measure is done)
std::vector<vise_menu_ext_handle_t> g_menu_items;
size_t g_random_mode_item = SIZE_MAX, g_random_loop_item = SIZE_MAX;
size_t g_include_items[6] = {SIZE_MAX, SIZE_MAX, SIZE_MAX, SIZE_MAX, SIZE_MAX, SIZE_MAX}; // 0.32.98

vise_menu_ext_handle_t* next_handle()
{
    g_menu_items.push_back(0);
    return &g_menu_items.back();
}

// ---- Fit styles to the body: converter page (0.32.13x, Nico: choose kinds with count and size, background, progress)
void VISE_CALL on_convert_kind(void* user, int32_t on) { extshops::convert_set_kind(static_cast<int>(reinterpret_cast<intptr_t>(user)), on != 0); }
void VISE_CALL on_convert_start(void*) { extshops::convert_start(); }
void VISE_CALL on_convert_delete(void*) { extshops::convert_delete(); }
std::string convert_size_text(uint64_t b)
{
    char t[32];
    if (!b)
        return "size is being measured";
    if (b >= 1024ull * 1024 * 1024)
        snprintf(t, sizeof t, "about %.1f GB", b / (1024.0 * 1024 * 1024));
    else
        snprintf(t, sizeof t, "about %.0f MB", b / (1024.0 * 1024) + 0.5);
    return t;
}
void register_convert_items()
{
    if (!g_menu_ext || !g_menu_convert_page)
        return;
    for (vise_menu_ext_handle_t item : g_convert_items)
        if (item)
            g_menu_ext->unregister_item(item);
    g_convert_items.clear();
    const char* cp = "extendedshops_convert";
    static std::string labels[extshops::kConvKinds];
    const char* names[extshops::kConvKinds] = {"Hairstyles", "Piercings", "Grillz", "Make-up, brows, nails & beards"};
    uint64_t sum = 0;
    for (int k = 0; k < extshops::kConvKinds; ++k) {
        sum += extshops::convert_bytes(k);
        labels[k] = std::string("Fit ") + names[k] + ": " + std::to_string(extshops::convert_count(k)) + " models, " +
                    convert_size_text(extshops::convert_bytes(k));
        g_convert_items.push_back(0);
        g_menu_ext->register_toggle(cp, labels[k].c_str(),
                                    "On: Start converts these too. The disk size is what the converted copies need in plugins\\ExtendedShops\\converted",
                                    extshops::convert_kind_wanted(k) ? 1 : 0, &on_convert_kind,
                                    reinterpret_cast<void*>(static_cast<intptr_t>(k)), &g_convert_items.back());
    }
    g_convert_items_bytes = sum;
    g_convert_items.push_back(0);
    g_menu_ext->register_action(cp, "Start fitting the chosen styles",
                                "Converts the chosen NPC styles made for the other body from your own game files, in the "
                                "background at low priority (progress in the small window). Run it again after a game update",
                                &on_convert_start, nullptr, &g_convert_items.back());
    g_convert_items.push_back(0);
    g_menu_ext->register_action(cp, "Switch the fitted styles off",
                                "The game's own models are used again (the converted files are replaced by the next Start)",
                                &on_convert_delete, nullptr, &g_convert_items.back());
}


// The loader can unload this copy while the game runs: vise-menu must not keep callbacks into it.
void unregister_menu()
{
    if (!g_menu_ext)
        return;
    for (vise_menu_ext_handle_t item : g_menu_items)
        if (item)
            g_menu_ext->unregister_item(item);
    for (vise_menu_ext_handle_t item : g_convert_items)
        if (item)
            g_menu_ext->unregister_item(item);
    g_convert_items.clear();
    if (g_menu_convert_page)
        g_menu_ext->unregister_submenu(g_menu_convert_page);
    g_menu_convert_page = 0;
    if (g_menu_debug_page)
        g_menu_ext->unregister_submenu(g_menu_debug_page);
    if (g_menu_tags_page)
        g_menu_ext->unregister_submenu(g_menu_tags_page);
    g_menu_tags_page = 0;
    if (g_menu_page)
        g_menu_ext->unregister_submenu(g_menu_page);
    g_menu_items.clear();
    g_menu_page = 0;
    g_menu_debug_page = 0;
    g_menu_ext = nullptr;
}

void try_register_menu(double dt)
{
    // vise-menu may load after us: try every 2 s for about a minute.
    g_since_menu_try += dt;
    if (g_menu_tries > 0 && g_since_menu_try < 2.0)
        return;
    g_since_menu_try = 0.0;
    if (++g_menu_tries > 30) {
        g_menu_done = true;
        return;
    }
    HMODULE menu = GetModuleHandleW(L"vise-menu.asi");
    if (!menu)
        return;
    auto get_ext = reinterpret_cast<vise_menu_get_ext_v1_fn>(
        reinterpret_cast<void*>(GetProcAddress(menu, "vise_menu_get_ext_v1")));
    const vise_menu_ext_v1* ext = get_ext ? get_ext() : nullptr;
    if (!ext || ext->size < offsetof(vise_menu_ext_v1, is_menu_open) || ext->abi_major != 1)
        return;

    using S = extshops::RuleSettings;
    // 0.32.54 (Nico): normal options on the main page, debug and developer tools on a page of their own.
    // vise-menu has no nested pages and no section rows inside a plugin page, so the debug page is a second
    // submenu, registered right after the main one so that both stand together in the list.
    // vise-menu cuts labels at 80 and descriptions at 240 characters.
    const char* page = "extendedshops";
    const char* debug = "extendedshops_debug";
    const S& s = g_rules.settings();
    g_menu_items.reserve(128); // handles are written through pointers into this vector
    g_menu_ext = ext;
    if (!g_vise_pages) {
        // 0.32.137 (Nico): the mod has its own menu window; the VISE menu only opens it (one entry on its
        // Extensions page). [Developer] vise_menu_pages=1 brings the old pages back.
        const std::string label = std::string("ExtendedShops ") + kVersion;
        if (ext->register_action("", label.c_str(),
                                 "Opens the ExtendedShops menu: shop options, random look, body fit, messages and tools",
                                 &on_open_gui, nullptr, next_handle()) != VISE_OK) {
            // an older vise-menu without entries on its own page: a page with the one entry
            g_menu_items.pop_back();
            if (ext->register_submenu(page, label.c_str(), "Opens the ExtendedShops menu", &g_menu_page) == VISE_OK)
                ext->register_action(page, "Open the ExtendedShops menu", "Shop options, random look, body fit, messages and tools",
                                     &on_open_gui, nullptr, next_handle());
        }
        g_menu_done = true;
        log_line("added the menu entry to vise-menu (opens the mod's own menu window)");
        return;
    }
    // 0.32.54 (Nico): the loaded version stands in both page titles and as the first row.
    const std::string main_title = std::string("ExtendedShops ") + kVersion;
    const std::string debug_title = std::string("ExtendedShops ") + kVersion + " - Debug & Developer";
    const std::string version_row = std::string("Loaded version: ") + kVersion;
    if (ext->register_submenu(page, main_title.c_str(), "Shop options and random look", &g_menu_page) != VISE_OK)
        return;
    const char* tags = "extendedshops_tags";
    const std::string tags_title = std::string("ExtendedShops ") + kVersion + " - Random look tags";
    if (ext->register_submenu(tags, tags_title.c_str(), "What \"Everything\" of the random look rolls: the shops' categories",
                              &g_menu_tags_page) != VISE_OK)
        g_menu_tags_page = 0;
    {
        const std::string convert_title = std::string("ExtendedShops ") + kVersion + " - Fit styles to the body";
        if (ext->register_submenu("extendedshops_convert", convert_title.c_str(),
                                  "NPC hair, piercings and grillz made for the other body, fitted to Jason or Lucia from your own game files",
                                  &g_menu_convert_page) != VISE_OK)
            g_menu_convert_page = 0;
    }
    if (ext->register_submenu(debug, debug_title.c_str(),
                              "Test and debug tools for bug reports. Not needed for normal play",
                              &g_menu_debug_page) != VISE_OK)
        g_menu_debug_page = 0;

    ext->register_action(page, version_row.c_str(),
                         "The ExtendedShops version that is loaded now. Select it to see it in a message",
                         &on_version, nullptr, next_handle());
    // -- shops (0.32.57: names and descriptions checked against what each switch really does)
    ext->register_toggle(page, "ExtendedShops is on",
                         "Main switch. Off: the shops sell only what the game sells and bought NPC styles are not put "
                         "back on after loading",
                         s.enabled, &on_toggle<&S::enabled>, const_cast<char*>("ExtendedShops is on"), next_handle());
    ext->register_toggle(page, "Shops sell locked styles",
                         "Styles that need a magazine, a story chapter, an edition or a pack can be bought without it",
                         s.unlock_locked_styles, &on_toggle<&S::unlock_locked_styles>, const_cast<char*>("Shops sell locked styles"), next_handle());
    ext->register_toggle(page, "Shops sell NPC styles",
                         "Hair, beards, tattoos, piercings, makeup, nails, grillz and hair colors only NPCs wear, as "
                         "extra shop items",
                         s.npc_styles, &on_toggle<&S::npc_styles>, const_cast<char*>("Shops sell NPC styles"), next_handle());
    ext->register_toggle(page, "Shops sell the other character's styles",
                         "Jason's styles in Lucia's shops and the other way round. A few are made for one body and can "
                         "look wrong",
                         s.cross_character, &on_toggle<&S::cross_character>, const_cast<char*>("Shops sell the other character's styles"), next_handle());
    ext->register_toggle(page, "NPC styles have prices",
                         "On: an NPC style costs as much as a similar shop item. Off: NPC styles are free. The game's own "
                         "styles keep their prices",
                         s.prices, &on_toggle<&S::prices>, const_cast<char*>("NPC styles have prices"), next_handle());
    ext->register_toggle(page, "Every shop has every style",
                         "On: every shop sells all of the mod's styles. Off: like in the game, each shop sells its own "
                         "fixed part of them",
                         s.all_styles_everywhere, &on_toggle<&S::all_styles_everywhere>, const_cast<char*>("Every shop has every style"), next_handle());

    // -- random look
    ext->register_toggle(page, "Random look",
                         "On: your look is saved and a random look put on (free). Off: your look comes back. "
                         "Controller: hold R3 + D-pad up = on/off; while on: right = new look, left = loop, up/down = what is randomized, R3 + down = hide the panel",
                         0, &on_random_mode, nullptr, next_handle());
    g_random_mode_item = g_menu_items.size() - 1;
    ext->register_action(page, "Random look: new look now",
                         "Puts on another random look now (switches Random look on if it is off)",
                         &on_random_look, nullptr, next_handle());
    ext->register_action(page, "Random look: next style",
                         "Clean, Natural, Balanced, Glam (make-up), Bold, Inked (tattoos), Punk (piercings), Wild. Start value: [Random] style in the ini",
                         &on_random_style, nullptr, next_handle());
    ext->register_toggle(page, "Underwear only",
                         "Takes the clothes off so tattoos can be seen (saved first); off puts them back. Controller while random look is on: R3 + RB",
                         0, &on_underwear, nullptr, next_handle());
    ext->register_action(page, "Random look: loop speed",
                         "How often the loop puts on a new look: 3, 5, 10, 20 or 30 s, one step each press (saved in the ini)",
                         &on_loop_speed, nullptr, next_handle());
    if (g_menu_tags_page) {
        // 0.32.102 (Nico: the shops' categories): one switch per tag of "Everything", the same as the panel's menu
        static std::string labels[extshops::kRandomTagCount];
        for (int i = 0; i < extshops::kRandomTagCount; ++i) {
            labels[i] = extshops::random_tag_title(i);
            ext->register_toggle(tags, labels[i].c_str(),
                                 "On: \"Everything\" rolls this too. Saved in the ini. In game: the random look panel's menu "
                                 "(D-pad up / down, X)",
                                 extshops::kept_styles_random_tag(i) ? 1 : 0, &on_random_tag,
                                 reinterpret_cast<void*>(static_cast<intptr_t>(i)), next_handle());
            g_tag_items[i] = g_menu_items.size() - 1;
        }
    }
    ext->register_toggle(page, "Random look changes on its own", "A new random look again and again until switched off. How often: Random look: loop speed",
                         0, &on_random_loop, nullptr, next_handle());
    g_random_loop_item = g_menu_items.size() - 1;

    ext->register_toggle(page, "Fit styles to the body",
                         "NPC styles made for the other body (a man's grill on Lucia ...) use the model for this body where "
                         "the game has one: every grill, some piercings and hairstyles",
                         g_body_fit != 0, &on_body_fit, nullptr, next_handle());

    register_convert_items();
    // -- debug & developer (own page; falls back to the main page if vise-menu refused the second page)
    const char* dbg = g_menu_debug_page ? debug : page;
    ext->register_action(dbg, "Mod info and settings",
                         "Version, game, folder, loaded NPC styles, random look and panel state and every ini switch, "
                         "in the small window and in ExtendedShops.log",
                         &on_mod_info, nullptr, next_handle());
    ext->register_toggle(dbg, g_menu_debug_page ? "Worn styles panel is shown" : "Worn styles panel (debug)",
                         "On: a panel at the right edge lists every style you wear (name, number, kind, game or NPC "
                         "style). Saved to ExtendedShops_worn_styles.txt for bug reports",
                         0, &on_worn_styles, nullptr, next_handle());
    if (s.developer) {
        ext->register_action(dbg, "Dev: write style data", "Writes ExtendedShops_dump.txt for the generators in tools/",
                             &on_dump, nullptr, next_handle());
        ext->register_action(dbg, "Dev: body fit - grill material on/off", "Default on: swapped grills whose color would be black get a material set the new model draws",
                             &on_body_fit_material, nullptr, next_handle());
    }
    g_menu_done = true;
    log_line("added a page to vise-menu");
}

// ---- the mod's own menu window (0.32.137, mod_gui.cpp) -------------------------------------------------------------
// Nico 2026-12-12: a centered window with the banner; on the first start with the mod it is the setup (his defaults
// preselected, every setting explained), later it opens from the one VISE menu entry. This part builds its pages from
// the live settings and carries out what is chosen; mod_gui.cpp draws and reads the keys.

bool g_setup_done = true;     // [ExtendedShops] setup_done: the first-start setup was finished
int g_notify_level = 2;       // [ExtendedShops] notifications
int g_notice_corner = 0;      // [ExtendedShops] notice_corner
bool g_check_updates = true;  // [ExtendedShops] check_updates
int g_pad_symbols = 0;        // [Random] pad_symbols: 0 auto, 1 xbox, 2 playstation
double g_gui_build_wait = 0.0;
std::string g_convert_line;   // a running conversion's progress, read from convert_progress.txt
int g_convert_frac = -1;

struct GuiSwitch {
    const char* id;
    bool extshops::RuleSettings::*field;
    const char* label;
    const char* help;
    bool rec; // the recommended value (preset Complete)
};
const GuiSwitch kGuiSwitches[] = {
    {"enabled", &extshops::RuleSettings::enabled, "ExtendedShops is on",
     "The main switch. Off: the shops sell only what the game sells, and bought NPC styles are not put back on after "
     "loading a save.", true},
    {"locked", &extshops::RuleSettings::unlock_locked_styles, "Shops sell locked styles",
     "Styles that normally need a magazine, a story chapter, an edition or a pack can be bought right away.", true},
    {"npc", &extshops::RuleSettings::npc_styles, "Shops sell NPC styles",
     "Hair, beards, tattoos, piercings, makeup, nails, grillz and hair colors that only NPCs wear in the game show up "
     "as extra items in the shops.", true},
    {"cross", &extshops::RuleSettings::cross_character, "Shops sell the other character's styles",
     "Jason's styles in Lucia's shops and the other way round. A few are made for one body and can look a bit off "
     "(see NPC style conversion).", true},
    {"prices", &extshops::RuleSettings::prices, "NPC styles have prices",
     "On: an NPC style costs as much as a similar shop item. Off: NPC styles are free. The game's own styles always "
     "keep their prices.", false},
    {"every", &extshops::RuleSettings::all_styles_everywhere, "Every shop has every style",
     "On: every shop sells all of the mod's styles. Off: like in the game, each shop sells its own part of them.", true},
};

const char* kStyleKeys[] = {"clean", "natural", "balanced", "glam", "bold", "inked", "punk", "wild"};
const int kLoopSteps[] = {3, 5, 10, 20, 30};
const char* kNotifyNames[] = {"Off", "Problems only", "Problems and actions"};
const char* kCornerNames[] = {"Top right", "Top left", "Bottom right", "Bottom left"};
const char* kPadNames[] = {"Automatic", "Xbox", "PlayStation"};
// 0.32.210: "report a wrong style" buttons (with R3 held) and keys
const std::pair<const char*, uint16_t> kReportPads[] = {{"R3 + D-pad down", 0x0002}, {"R3 + Y / triangle", 0x8000}, {"R3 + X / square", 0x4000}, {"Off", 0}};
const wchar_t* kReportPadIni[] = {L"down", L"y", L"x", L"none"};
const char* kReportKeys[] = {"Ctrl + Shift + C", "Ctrl + Shift + X", "Ctrl + Shift + V", "Off"};

// 0.32.144 (Nico 2026-12-12 16:36): one-click presets on the menu's start page; Immersive is preselected.
struct GuiPreset {
    const char* name;
    const char* help;
    bool locked, npc, cross, prices, every, convert;
};
const GuiPreset kPresets[] = {
    {"Immersive",
     "Everything on, NPC styles fitted to your body (converted from your game files in the background). Styles cost money "
     "and every shop sells its own part of them, like in the game. No styles of the other character.",
     true, true, false, true, false, true},
    {"Complete",
     "Like Immersive, but every style is free, every shop sells everything, and the other character's styles are in "
     "the shops too.",
     true, true, true, false, true, true},
    {"Lite",
     "Without fitting NPC styles to the body (nothing is converted, no extra disk space). Everything in every shop, free, "
     "the other character's styles included.",
     true, true, true, false, true, false},
};
constexpr int kPresetCount = 3;
constexpr int kRecommendedPreset = 1; // 0.32.355 (Nico 2026-12-13 23:53): Complete is the recommended one, no longer Immersive
bool g_fresh_ini = false;          // the ini did not exist before this start: a new install
bool g_convert_on_finish = false;  // the setup's preset wants the styles fitted: started when the setup is done

bool converted_files_present()
{
    FILE* f = _wfopen((g_dir + L"converted.txt").c_str(), L"r");
    if (!f)
        return false;
    char line[128] = {};
    const bool any = fgets(line, sizeof line, f) && std::strncmp(line, "# converted models deleted", 26) != 0;
    fclose(f);
    return any;
}

// The preset the switches match now, -1 for none (custom).
int matching_preset()
{
    const extshops::RuleSettings& s = g_rules.settings();
    bool all_conv = true, no_conv = true;
    for (int k = 0; k < extshops::kConvKinds; ++k) {
        all_conv = all_conv && extshops::convert_kind_wanted(k);
        no_conv = no_conv && !extshops::convert_kind_wanted(k);
    }
    for (int i = 0; i < kPresetCount; ++i) {
        const GuiPreset& p = kPresets[i];
        if (s.enabled && s.unlock_locked_styles == p.locked && s.npc_styles == p.npc && s.cross_character == p.cross &&
            s.prices == p.prices && s.all_styles_everywhere == p.every && g_body_fit != 0 && (p.convert ? all_conv : no_conv))
            return i;
    }
    return -1;
}

int style_index()
{
    const char* name = extshops::kept_styles_random_style_name();
    for (int i = 0; i < 8; ++i)
        if (name && _stricmp(name, kStyleKeys[i]) == 0)
            return i;
    return 2;
}

std::string size_text(uint64_t b)
{
    char t[32];
    if (!b)
        return "size not measured yet";
    if (b >= 1024ull * 1024 * 1024)
        snprintf(t, sizeof t, "about %.1f GB", b / (1024.0 * 1024 * 1024));
    else
        snprintf(t, sizeof t, "about %.0f MB", b / (1024.0 * 1024) + 0.5);
    return t;
}

void ini_write(const wchar_t* section, const wchar_t* key, const std::wstring& v)
{
    WritePrivateProfileStringW(section, key, v.c_str(), g_ini.c_str());
}

extshops::GuiRow toggle_row(const char* id, const std::string& label, const std::string& help, bool on, bool rec,
                            const std::string& note = {})
{
    extshops::GuiRow r;
    r.kind = extshops::GuiKind::Toggle;
    r.id = id;
    r.label = label;
    r.help = help;
    r.on = on;
    r.value = note;
    r.recommended = rec ? "On" : "Off";
    r.changed = on != rec;
    return r;
}
extshops::GuiRow choice_row(const char* id, const std::string& label, const std::string& help, const std::string& value,
                            const std::string& rec)
{
    extshops::GuiRow r;
    r.kind = extshops::GuiKind::Choice;
    r.id = id;
    r.label = label;
    r.help = help;
    r.value = value;
    r.recommended = rec;
    r.changed = !rec.empty() && value != rec;
    return r;
}
extshops::GuiRow action_row(const char* id, const std::string& label, const std::string& help)
{
    extshops::GuiRow r;
    r.kind = extshops::GuiKind::Action;
    r.id = id;
    r.label = label;
    r.help = help;
    return r;
}
extshops::GuiRow section_row(const std::string& label)
{
    extshops::GuiRow r;
    r.kind = extshops::GuiKind::Section;
    r.label = label;
    return r;
}
extshops::GuiRow info_row(const std::string& label, const std::string& value)
{
    extshops::GuiRow r;
    r.kind = extshops::GuiKind::Info;
    r.label = label;
    r.value = value;
    return r;
}

struct GuiHelpKind {
    const char* id;
    const char* label;
    const char* help;
    uint32_t ask; // kept_styles_help_remove: StyleGroup bits, 0x100 hairstyles only, 0x200 hair colours only
};
constexpr uint32_t help_bit(extshops::StyleGroup g) { return 1u << static_cast<unsigned>(g); }
const GuiHelpKind kGuiHelpKinds[] = {
    {"help_hair", "Remove the mod's hairstyle", "The NPC hairstyle (or the other character's) comes off; your own hair comes back.",
     help_bit(extshops::StyleGroup::Hair) | 0x100u},
    {"help_hair_colour", "Remove the mod's hair colour", "The NPC hair colour comes off.",
     help_bit(extshops::StyleGroup::Hair) | 0x200u},
    {"help_beard", "Remove the mod's beard", "NPC beards and the other character's beards come off.",
     help_bit(extshops::StyleGroup::FacialHair)},
    {"help_brows", "Remove the mod's eyebrows", "NPC eyebrows come off.", help_bit(extshops::StyleGroup::Brows)},
    {"help_makeup", "Remove the mod's make-up", "NPC make-up comes off.", help_bit(extshops::StyleGroup::Makeup)},
    {"help_tattoos", "Remove the mod's tattoos", "NPC tattoos (face tattoos too) and the other character's tattoos come off.",
     help_bit(extshops::StyleGroup::Tattoos)},
    {"help_piercings", "Remove the mod's piercings", "NPC piercings and the other character's piercings come off.",
     help_bit(extshops::StyleGroup::Piercings)},
    {"help_grills", "Remove the mod's grillz", "NPC grillz and the other character's grillz come off.",
     help_bit(extshops::StyleGroup::Grills)},
    {"help_nails", "Remove the mod's nails", "NPC nails come off.", help_bit(extshops::StyleGroup::Nails)},
};

// 0.32.360 (Nico): the Controls tab. The random look opens with a keyboard combo of at least two keys and with a
// controller combo (hold one button, press another); both can be changed here.
const char* kKeyModNames[] = {"Ctrl + Shift", "Ctrl + Alt", "Shift + Alt", "Ctrl", "Alt", "Off"};
const std::pair<const char*, uint16_t> kHoldPads[] = {{"R3", 0x0080}, {"L3", 0x0040}, {"View / Share", 0x0020}};
const wchar_t* kHoldPadIni[] = {L"r3", L"l3", L"view"};
const std::pair<const char*, uint16_t> kTogglePads[] = {{"D-pad up", 0x0001}, {"D-pad left", 0x0004}, {"D-pad right", 0x0008},
                                                        {"Y / triangle", 0x8000}, {"X / square", 0x4000}};
const wchar_t* kTogglePadIni[] = {L"up", L"left", L"right", L"y", L"x"};
std::string key_name(int vk)
{
    if (vk >= VK_F1 && vk <= VK_F12)
        return "F" + std::to_string(vk - VK_F1 + 1);
    return std::string(1, static_cast<char>(vk));
}
int hold_pad_index()
{
    for (int i = 0; i < 3; ++i)
        if (kHoldPads[i].second == g_random.pad_hold)
            return i;
    return 0;
}
int toggle_pad_index()
{
    for (int i = 0; i < 5; ++i)
        if (kTogglePads[i].second == g_random.pad_toggle)
            return i;
    return 0;
}
std::string random_key_text()
{
    return g_random.key_mod == 5 ? "Off" : std::string(kKeyModNames[g_random.key_mod]) + " + " + key_name(g_random.key_vk);
}
std::string random_pad_text() { return std::string(kHoldPads[hold_pad_index()].first) + " + " + kTogglePads[toggle_pad_index()].first; }

std::vector<extshops::GuiPage> build_gui_pages(bool setup)
{
    using extshops::GuiPage;
    const extshops::RuleSettings& s = g_rules.settings();
    const extshops::RuleSettings def;
    std::vector<GuiPage> pages;

    {
        // 0.32.152 (Nico): the presets as four pictures side by side, name and points on the picture
        GuiPage start{"Start", "Pick how you want to play. Left / right to look, select to use it.", {}};
        const int active = matching_preset();
        static const std::vector<std::string> bullets[4] = {
            {"All NPC styles in the shops", "Fitted to your body (converted once)", "Styles cost money",
             "Each shop sells its own part", "Only your character's styles"},
            {"All NPC styles in the shops", "Fitted to your body (converted once)", "Everything is free",
             "Every shop sells everything", "Jason's and Lucia's styles"},
            {"No conversion, no extra disk space", "Everything is free",
             "Every shop sells everything", "Jason's and Lucia's styles"},
            {"Every setting your way", "The next pages explain each one", "Change it any time later"},
        };
        extshops::GuiRow cards;
        cards.kind = extshops::GuiKind::Cards;
        cards.id = "preset";
        for (int i = 0; i < 4; ++i) {
            extshops::GuiCard c;
            c.title = i < kPresetCount ? kPresets[i].name : "Custom";
            c.badge = i == kRecommendedPreset ? "Recommended" : "";
            c.bullets = bullets[i];
            c.picture = i;
            if (i == 2)
                c.warning = "Many more hairstyles, piercings and grillz look broken (floating or in the wrong place)";
            c.active = i < kPresetCount ? i == active : active < 0;
            c.help = i < kPresetCount ? kPresets[i].help : "Set every option yourself: the next pages show each setting with an explanation.";
            if (i < kPresetCount && kPresets[i].convert)
                c.help += setup ? " The conversion starts when the setup is done." : " The conversion starts at once if it has not run yet.";
            cards.cards.push_back(std::move(c));
        }
        cards.card = setup && active < 0 ? kRecommendedPreset : (active < 0 ? 3 : active);
        start.rows.push_back(std::move(cards));
        pages.push_back(std::move(start));
    }

    GuiPage shops{"Settings", "What the barbers, tattoo studios and nail salons sell.", {}};
    for (const GuiSwitch& w : kGuiSwitches)
        shops.rows.push_back(toggle_row(w.id, w.label, w.help, s.*(w.field), w.rec));
    // 0.32.356 (Nico): the Random look tab and its sound volume row are gone; the one way to open the random look's
    // panel without a controller stays, as a button here
    shops.rows.push_back(section_row("Random look"));
    shops.rows.push_back(action_row("random_panel_open", "Open the random look panel",
                                    "Switches Random look on (your look is saved first) and shows its panel at the left: new "
                                    "look, style, loop speed, underwear and the categories. B / circle or Esc there ends it "
                                    "and your own look comes back. Shortcuts: see the Controls tab."));
    pages.push_back(std::move(shops));

    if (!setup) {
        GuiPage ctl{"Controls", "Keys and controller buttons of the mod. Left / right changes a combo.", {}};
        ctl.rows.push_back(section_row("Open / close Random look (anywhere in the game)"));
        ctl.rows.push_back(choice_row("key_mod", "Keyboard: hold",
                                      "The keys to hold for the Random look combo. Now: " + random_key_text() + ". Off: no "
                                      "keyboard combo.",
                                      kKeyModNames[g_random.key_mod], "Ctrl + Shift"));
        ctl.rows.push_back(choice_row("key_vk", "Keyboard: press",
                                      "The key to press while the keys above are held (A to Z, F1 to F12). Now: " +
                                      random_key_text() + ".",
                                      key_name(g_random.key_vk), "R"));
        ctl.rows.push_back(choice_row("pad_hold", "Controller: hold",
                                      "The button to hold for all controller combos of the mod. Now: " + random_pad_text() + ".",
                                      kHoldPads[hold_pad_index()].first, "R3"));
        ctl.rows.push_back(choice_row("pad_toggle", "Controller: press",
                                      "The button to press while the hold button is held. Now: " + random_pad_text() + ".",
                                      kTogglePads[toggle_pad_index()].first, "D-pad up"));
        const std::string hold = kHoldPads[hold_pad_index()].first;
        ctl.rows.push_back(section_row("In the Random look panel"));
        ctl.rows.push_back(info_row("Move / change", "Arrow keys or D-pad"));
        ctl.rows.push_back(info_row("Select", "Enter or A / cross"));
        ctl.rows.push_back(info_row("Hide the panel", "H or " + hold + " + D-pad down"));
        ctl.rows.push_back(info_row("End Random look", "Esc, Backspace or B / circle"));
        int rp = 3;
        for (int i = 0; i < 4; ++i)
            if (kReportPads[i].second == g_random.pad_report)
                rp = i;
        static const char* parts[] = {"D-pad down", "Y / triangle", "X / square"};
        ctl.rows.push_back(section_row("Report a wrong style (in a shop)"));
        ctl.rows.push_back(choice_row("report_pad", "Controller",
                                      "A style that still looks wrong (floating earring, hair in the face): look at it in the "
                                      "shop and press this. It is fitted first, the converter tries several ways and keeps "
                                      "the one that sits best; listed in plugins\\ExtendedShops\\reported_styles.txt.",
                                      rp < 3 ? hold + " + " + parts[rp] : "Off", hold + " + D-pad down"));
        ctl.rows.push_back(choice_row("report_key", "Keyboard", "The same on the keyboard.",
                                      kReportKeys[std::clamp(g_random.report_key, 0, 3)], "Ctrl + Shift + C"));
        pages.push_back(std::move(ctl));
    }

    // 0.32.152 (Nico): "NPC style conversion", with what it does and why on the page
    GuiPage fit{"NPC style conversion", "Makes NPC styles made for the other body fit Jason or Lucia.", {}};
    {
        extshops::GuiRow t;
        t.kind = extshops::GuiKind::Text;
        t.label = "Why: many NPC hairstyles, piercings and grillz exist only for a man's or a woman's body. On the other "
                  "character they float, clip or sit in the wrong place.";
        fit.rows.push_back(t);
        t.label = "What: the mod converts these models to your character's body from your own game files, once, in the "
                  "background. Nothing is downloaded or shared.";
        fit.rows.push_back(t);
    }
    fit.rows.push_back(toggle_row("body_fit", "Use the game's own model for this body first",
                                  "Where the game already has the same style for your body (every grill, some piercings and "
                                  "hairstyles), that one is used at once, no conversion needed.",
                                  g_body_fit != 0, true));
    fit.rows.push_back(section_row("Convert from your game files"));
    {
        const char* names[extshops::kConvKinds] = {"Hairstyles", "Piercings", "Grillz", "Make-up, brows, nails & beards"};
        static const char* ids[extshops::kConvKinds] = {"conv0", "conv1", "conv2", "conv3"};
        for (int k = 0; k < extshops::kConvKinds; ++k)
            fit.rows.push_back(toggle_row(ids[k], names[k],
                                          std::string("On: \"Start fitting\" converts the ") + names[k] +
                                              " made for the other body too. The size is the disk space the fitted copies "
                                              "need (plugins\\ExtendedShops\\converted).",
                                          extshops::convert_kind_wanted(k), true,
                                          extshops::convert_sizes_real()
                                              ? std::to_string(extshops::convert_count(k)) + " fitted, " +
                                                    (extshops::convert_bytes(k) ? size_text(extshops::convert_bytes(k)).substr(6) + " on disk" : std::string("nothing on disk"))
                                              : std::to_string(extshops::convert_count(k)) + " models, " + size_text(extshops::convert_bytes(k))));
    }
    if (extshops::convert_running()) {
        extshops::GuiRow r;
        r.kind = extshops::GuiKind::Progress;
        r.label = "Fitting in the background";
        r.value = g_convert_line.empty() ? "starting" : g_convert_line;
        r.progress = g_convert_frac;
        fit.rows.push_back(r);
    } else {
        fit.rows.push_back(action_row("conv_start", "Start fitting the chosen styles",
                                      "Converts the chosen styles from your own game files in the background at low "
                                      "priority; you can keep playing. Progress shows here and in the small window. Run it "
                                      "again after a game update."));
    }
    fit.rows.push_back(action_row("conv_off", "Switch the fitted styles off",
                                  "The game's own models are used again. The fitted files stay: \"Start fitting\" uses "
                                  "them again at once and only converts what is missing."));
    fit.rows.push_back(action_row("conv_redo", "Delete fitted styles and convert again",
                                  "Deletes every fitted style and converts all chosen styles anew from your game files "
                                  "(e.g. after a game or mod update). Runs in the background."));
    fit.rows.push_back(action_row("conv_wipe", "Delete fitted styles",
                                  "Deletes every fitted style; the game's own models are used. The files on disk go at the "
                                  "next game start."));
    pages.push_back(std::move(fit));

    GuiPage msg{"Messages", "The mod's small message window and the buttons it shows.", {}};
    msg.rows.push_back(choice_row("notify", "Messages",
                                  "Off: no messages. Problems only: when something did not work. Problems and actions: "
                                  "also what the mod did (styles put back, a style bought ...).",
                                  kNotifyNames[std::clamp(g_notify_level, 0, 2)], "Problems and actions"));
    msg.rows.push_back(choice_row("corner", "Message corner", "Where the small messages show up on the screen.",
                                  kCornerNames[std::clamp(g_notice_corner, 0, 3)], "Top right"));
    msg.rows.push_back(choice_row("pad_symbols", "Button symbols",
                                  "Which controller buttons the mod's panels and this menu show. Automatic: PlayStation "
                                  "symbols when a PlayStation controller is plugged in.",
                                  kPadNames[std::clamp(g_pad_symbols, 0, 2)], "Automatic"));
    pages.push_back(std::move(msg));

    // 0.32.241 (Nico): a Help page that takes the mod's styles off the current character at once, should something
    // not work. Same steps as the shops' remove tiles (kept list, inventory unequip, ped, stored outfit).
    if (!setup) {
        GuiPage help{"Help", "If a style of the mod sticks or looks wrong: take it off here, right now, no shop needed.", {}};
        extshops::GuiRow t;
        t.kind = extshops::GuiKind::Text;
        t.label = "Takes off the current character's NPC styles and the other character's styles that ExtendedShops "
                  "added. The game's own styles you own are kept. Buy a style in a shop to wear it again.";
        help.rows.push_back(t);
        help.rows.push_back(section_row("Everything"));
        help.rows.push_back(action_row("help_all", "Remove all styles of the mod",
                                       "Hair, hair colour, beard, brows, make-up, tattoos, piercings, grillz and nails of "
                                       "the mod come off the current character at once and stay off."));
        help.rows.push_back(section_row("One kind"));
        for (const GuiHelpKind& k : kGuiHelpKinds)
            help.rows.push_back(action_row(k.id, k.label, k.help));
        pages.push_back(std::move(help));
    }

    if (setup) {
        GuiPage fin{"Done", "You can change all of this later: VISE menu > ExtendedShops.", {}};
        fin.rows.push_back(action_row("finish", "Save and start playing",
                                      "Keeps the settings as they are now and closes this window. It opens again any time "
                                      "from the VISE menu (F4) > ExtendedShops."));
        fin.rows.push_back(action_row("reset_all", "Reset everything to the recommended settings",
                                      "Every setting on every page goes back to its recommended value."));
        pages.push_back(std::move(fin));
    } else {
        GuiPage about{"About", "Version and tools for bug reports.", {}};
        about.rows.push_back(info_row("Loaded version", std::string(kVersion) + (g_info_hot_loaded ? " (hot reload)" : "")));
        size_t styles = 0;
        const bool all = extshops::npc_outfits_loaded(&styles);
        about.rows.push_back(info_row("NPC styles loaded", std::to_string(styles) + (all ? " (all)" : "")));
        if (!g_gui_note.empty() && GetTickCount64() - g_gui_note_at < 20000)
            about.rows.push_back(info_row("Last action", g_gui_note));
        about.rows.push_back(action_row("report", "Report a problem: write a report file",
                                        "Writes a report into plugins\\ExtendedShops\\reports (one file per report, older ones "
                                        "stay) and opens that folder: version, game and runner, settings, worn styles and the "
                                        "end of the log. Nothing is sent: write what happened at the top and attach the file to "
                                        "your report (GitHub issue, Discord ...)."));
        about.rows.push_back(action_row("mod_info", g_gui_info_open ? "Hide mod info and settings" : "Show mod info and settings",
                                        "Version, game, folder, loaded NPC styles and every ini switch, listed at the end of "
                                        "this page (and written to ExtendedShops.log for bug reports)."));
        about.rows.push_back(toggle_row("worn", "Worn styles panel",
                                        "A panel at the right edge lists every style you wear (name, number, kind). Also "
                                        "written to ExtendedShops_worn_styles.txt for bug reports.",
                                        g_info_worn_on.load(), false));
        about.rows.back().recommended.clear();
        about.rows.back().changed = false;
        about.rows.push_back(action_row("reset_all", "Reset everything to the recommended settings",
                                        "Every setting on every page goes back to its recommended value."));
        about.rows.push_back(section_row("Updates"));
        about.rows.push_back(toggle_row("updates", "Look for updates at game start",
                                        "Asks GitHub once per game start whether a newer ExtendedShops release exists and says "
                                        "so in a message. Nothing is downloaded.",
                                        g_check_updates, true));
        about.rows.push_back(action_row("update_now", "Check for updates now",
                                        "Asks GitHub right now whether a newer ExtendedShops release exists; the answer shows in "
                                        "the small window. Nothing is downloaded."));
        if (g_gui_info_open) {
            // 0.32.356 (Nico): the mod info inside the menu, not in the small window behind it
            about.rows.push_back(section_row("Mod info and settings"));
            std::istringstream in(mod_info_lines());
            for (std::string line; std::getline(in, line);) {
                if (line.empty())
                    continue;
                const size_t c = line.find(": ");
                const size_t e = line.find(" = ");
                if (c != std::string::npos)
                    about.rows.push_back(info_row(line.substr(0, c), line.substr(c + 2)));
                else if (e != std::string::npos)
                    about.rows.push_back(info_row(line.substr(0, e), line.substr(e + 3)));
                else
                    about.rows.push_back(section_row(line));
            }
        }
        if (s.developer) {
            about.rows.push_back(section_row("Developer"));
            about.rows.push_back(action_row("dev_dump", "Write style data", "Writes ExtendedShops_dump.txt for the generators in tools/."));
        }
        pages.push_back(std::move(about));
    }
    return pages;
}

void apply_preset(int i)
{
    if (i < 0 || i >= kPresetCount)
        return;
    const GuiPreset& p = kPresets[i];
    auto s = g_rules.settings();
    s.enabled = true;
    s.unlock_locked_styles = p.locked;
    s.npc_styles = p.npc;
    s.cross_character = p.cross;
    s.prices = p.prices;
    s.all_styles_everywhere = p.every;
    apply_settings(s);
    if (g_body_fit != 1)
        on_body_fit(nullptr, 1);
    for (int k = 0; k < extshops::kConvKinds; ++k)
        extshops::convert_set_kind(k, p.convert);
    log_line(std::string("menu window: preset ") + p.name);
}

void start_fitting_if_needed()
{
    if (!extshops::convert_running() && !converted_files_present()) {
        log_line("menu window: the preset wants the styles fitted, starting");
        extshops::convert_start();
    }
}

void reset_to_recommended()
{
    apply_preset(kRecommendedPreset);
    while (style_index() != 2)
        extshops::kept_styles_random_style_next();
    ini_write(L"Random", L"style", L"balanced");
    extshops::kept_styles_set_loop_seconds(3);
    ini_write(L"Random", L"loop_seconds", L"3");
    g_random.panel = true;
    ini_write(L"Random", L"panel", L"1");
    g_random.sound = 50;
    extshops::sound_cue_volume(50);
    ini_write(L"Random", L"sound_volume", L"50");
    extshops::kept_styles_set_random(g_random);
    g_pad_symbols = 0;
    extshops::set_pad_symbols(0);
    ini_write(L"Random", L"pad_symbols", L"auto");
    for (int i = 0; i < extshops::kRandomTagCount; ++i)
        extshops::kept_styles_set_random_tag(i, true);
    write_tags_off();
    g_notify_level = 2;
    extshops::notify_configure(g_rules.settings().enabled ? 2 : 0, g_start_title, &log_line);
    ini_write(L"ExtendedShops", L"notifications", L"2");
    g_notice_corner = 0;
    extshops::overlay_set_corner(0);
    ini_write(L"ExtendedShops", L"notice_corner", L"0");
    g_check_updates = true;
    ini_write(L"ExtendedShops", L"check_updates", L"1");
    log_line("menu window: everything reset to the recommended settings");
}

int step_in(const int* steps, int n, int now, int dir)
{
    int i = 0;
    while (i < n - 1 && steps[i] < now)
        ++i;
    if (steps[i] != now && dir > 0)
        return steps[i];
    return steps[std::clamp(i + dir, 0, n - 1)];
}

// 0.32.158 (Nico): a file the player attaches to a bug report; nothing is sent anywhere.
std::string file_tail(const std::wstring& path, size_t max_bytes)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return "(not found: " + extshops::narrow(path) + ")\n";
    LARGE_INTEGER size{};
    GetFileSizeEx(f, &size);
    const long long from = size.QuadPart > static_cast<long long>(max_bytes) ? size.QuadPart - static_cast<long long>(max_bytes) : 0;
    LARGE_INTEGER at{};
    at.QuadPart = from;
    SetFilePointerEx(f, at, nullptr, FILE_BEGIN);
    std::string out(static_cast<size_t>(size.QuadPart - from), '\0');
    DWORD got = 0;
    ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &got, nullptr);
    CloseHandle(f);
    out.resize(got);
    if (from > 0) {
        const size_t nl = out.find('\n');
        if (nl != std::string::npos)
            out.erase(0, nl + 1);
        out = "(... earlier part left out ...)\n" + out;
    }
    return out;
}

void write_problem_report()
{
    const extshops::RuleSettings& s = g_rules.settings();
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring exe_dir = exe;
    exe_dir = exe_dir.substr(0, exe_dir.find_last_of(L"\\/") + 1);
    SYSTEMTIME now{};
    GetLocalTime(&now);
    char when[64];
    snprintf(when, sizeof when, "%04u-%02u-%02u %02u:%02u:%02u", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute,
             now.wSecond);
    size_t styles = 0;
    const bool all = extshops::npc_outfits_loaded(&styles);
    const int preset = matching_preset();
    std::string r;
    r += "ExtendedShops problem report\n============================\n\n";
    r += "WHAT HAPPENED? (please write it here: what you did, what you expected, what you saw instead)\n\n\n\n";
    r += "----------------------------------------------------------------------------------------------\n";
    r += std::string("Written: ") + when + "\n";
    r += std::string("ExtendedShops: ") + kVersion + (g_info_hot_loaded ? " (hot reload)" : "") + "\n";
    r += "Game / runner: " + extshops::narrow(exe) + "\n";
    r += "Mod folder: " + extshops::narrow(g_dir) + "\n";
    r += std::string("Preset: ") + (preset >= 0 ? kPresets[preset].name : "Custom") + "\n";
    r += "NPC styles loaded: " + std::to_string(styles) + (all ? " (all)" : "") + "\n";
    r += "Kept NPC styles: " + std::to_string(extshops::kept_style_kits().size()) + "\n";
    r += std::string("Random look: ") + (g_info_random_on ? "on" : "off") + "\n";
    r += std::string("Another look mod active: ") + (extshops::other_mod_changes_look() ? "yes" : "no") + "\n";
    r += std::string("Conversion running: ") + (extshops::convert_running() ? "yes" : "no") + "\n\n";
    r += "== Switches ==\n" + extshops::describe_switches(s) + "\n";
    r += "== ExtendedShops.ini ==\n" + file_tail(g_ini, 64 * 1024) + "\n";
    r += "== Worn styles (last written list) ==\n" + file_tail(g_dir + L"ExtendedShops_worn_styles.txt", 32 * 1024) + "\n";
    r += "== vise.log (end) ==\n" + file_tail(exe_dir + L"vise.log", 24 * 1024) + "\n";
    r += "== ExtendedShops.log (end) ==\n" + file_tail(g_dir + L"ExtendedShops.log", 400 * 1024) + "\n";
    // 0.32.356 (Nico): a folder of its own, one file per report, and the folder opens with the new file marked
    const std::wstring folder = g_dir + L"reports\\";
    CreateDirectoryW(folder.c_str(), nullptr);
    wchar_t stamp[64];
    swprintf(stamp, 64, L"%04u-%02u-%02u_%02u%02u%02u", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
    const std::wstring path = folder + L"ExtendedShops_report_" + stamp + L".txt";
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) {
        menu_message("The report file could not be written", "report");
        return;
    }
    fwrite(r.data(), 1, r.size(), f);
    fclose(f);
    log_line("menu window: problem report written (" + std::to_string(r.size() / 1024) + " KB)");
    menu_message("Report saved in plugins\\ExtendedShops\\reports. Nothing was sent: attach it to your report", "report");
    ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"/select,\"" + path + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
}

void finish_setup()
{
    if (!g_setup_done)
        log_line("menu window: first-start setup finished");
    g_setup_done = true;
    ini_write(L"ExtendedShops", L"setup_done", L"1");
    if (g_convert_on_finish && matching_preset() >= 0 && kPresets[matching_preset()].convert)
        start_fitting_if_needed();
    g_convert_on_finish = false;
    // the setup showed the body fit page: no extra hint about it later
    ini_write(L"Convert", L"asked", L"1");
}

void gui_do(const extshops::GuiInput& in)
{
    const std::string& id = in.id;
    const int dir = in.dir;
    const auto flip = [&](bool now) { return dir == 0 ? !now : dir > 0; };
    if (id == "__closed") {
        if (dir == 1 || !g_setup_done) {
            finish_setup();
            menu_message("Settings saved. Change them any time: VISE menu > ExtendedShops", "gui-setup");
        }
        return;
    }
    for (const GuiSwitch& w : kGuiSwitches)
        if (id == w.id) {
            auto s = g_rules.settings();
            s.*(w.field) = flip(s.*(w.field));
            apply_settings(s);
            return;
        }
    if (id == "preset") {
        const int i = dir;
        if (i == 3) {
            extshops::gui_set_page(1); // Custom: on to the settings
        } else {
            apply_preset(i);
            if (kPresets[i].convert) {
                if (extshops::gui_in_setup())
                    g_convert_on_finish = true;
                else
                    start_fitting_if_needed();
            }
            if (extshops::gui_in_setup())
                extshops::gui_set_page(4); // the setup's last page: Start, Settings, Fit, Messages, Done
        }
        g_gui_build_wait = 0.0;
        return;
    }
    if (id == "random_panel_open") {
        g_info_random_on = true;
        extshops::kept_styles_open_panel();
        extshops::gui_close(); // the panel takes the keys
        return;
    }
    if (id == "random_mode") {
        const bool on = flip(g_info_random_on.load());
        g_info_random_on = on;
        extshops::kept_styles_random_mode(on);
    } else if (id == "random_new") {
        extshops::kept_styles_random_look();
    } else if (id == "random_loop") {
        const bool on = flip(g_info_random_loop.load());
        g_info_random_loop = on;
        extshops::kept_styles_random_loop(on);
    } else if (id == "underwear") {
        extshops::kept_styles_underwear(flip(extshops::kept_styles_underwear_on()));
    } else if (id == "random_style") {
        for (int i = 0; i < (dir < 0 ? 7 : 1); ++i)
            extshops::kept_styles_random_style_next();
        const std::string key = kStyleKeys[style_index()];
        ini_write(L"Random", L"style", std::wstring(key.begin(), key.end()));
    } else if (id == "loop_speed") {
        const int next = step_in(kLoopSteps, 5, extshops::kept_styles_loop_seconds(), dir < 0 ? -1 : 1);
        extshops::kept_styles_set_loop_seconds(next);
        ini_write(L"Random", L"loop_seconds", std::to_wstring(next));
    } else if (id == "random_panel") {
        g_random.panel = flip(g_random.panel);
        extshops::kept_styles_set_random(g_random);
        ini_write(L"Random", L"panel", g_random.panel ? L"1" : L"0");
    } else if (id == "pad_symbols") {
        g_pad_symbols = (g_pad_symbols + (dir < 0 ? 2 : 1)) % 3;
        extshops::set_pad_symbols(g_pad_symbols);
        static const wchar_t* keys[] = {L"auto", L"xbox", L"playstation"};
        ini_write(L"Random", L"pad_symbols", keys[g_pad_symbols]);
    } else if (id == "tags_all") {
        int on_count = 0;
        for (int i = 0; i < extshops::kRandomTagCount; ++i)
            on_count += extshops::kept_styles_random_tag(i) ? 1 : 0;
        const bool on = on_count != extshops::kRandomTagCount;
        for (int i = 0; i < extshops::kRandomTagCount; ++i)
            extshops::kept_styles_set_random_tag(i, on);
        write_tags_off();
    } else if (id.rfind("tag", 0) == 0) {
        const int i = std::atoi(id.c_str() + 3);
        if (i >= 0 && i < extshops::kRandomTagCount) {
            extshops::kept_styles_set_random_tag(i, flip(extshops::kept_styles_random_tag(i)));
            write_tags_off();
        }
    } else if (id == "body_fit") {
        on_body_fit(nullptr, flip(g_body_fit != 0) ? 1 : 0);
    } else if (id.rfind("conv", 0) == 0 && id.size() == 5) {
        const int k = id[4] - '0';
        extshops::convert_set_kind(k, flip(extshops::convert_kind_wanted(k)));
    } else if (id == "conv_start") {
        extshops::convert_start();
    } else if (id == "conv_off") {
        extshops::convert_delete();
    } else if (id == "conv_redo") {
        extshops::convert_wipe(true);
    } else if (id == "conv_wipe") {
        extshops::convert_wipe(false);
    } else if (id == "notify") {
        g_notify_level = std::clamp(g_notify_level + (dir < 0 ? -1 : 1), 0, 2);
        extshops::notify_configure(g_rules.settings().enabled ? g_notify_level : 0, g_start_title, &log_line);
        ini_write(L"ExtendedShops", L"notifications", std::to_wstring(g_notify_level));
    } else if (id == "key_mod") {
        g_random.key_mod = (g_random.key_mod + (dir < 0 ? 5 : 1)) % 6;
        ini_write(L"Random", L"key_mod", std::to_wstring(g_random.key_mod));
        extshops::kept_styles_set_random(g_random);
    } else if (id == "key_vk") {
        // A..Z, then F1..F12, round and round
        int k = g_random.key_vk >= VK_F1 ? 26 + g_random.key_vk - VK_F1 : g_random.key_vk - 'A';
        k = (k + (dir < 0 ? 37 : 1)) % 38;
        g_random.key_vk = k < 26 ? 'A' + k : VK_F1 + (k - 26);
        ini_write(L"Random", L"key_vk", std::to_wstring(g_random.key_vk));
        extshops::kept_styles_set_random(g_random);
    } else if (id == "pad_hold") {
        const int i = (hold_pad_index() + (dir < 0 ? 2 : 1)) % 3;
        g_random.pad_hold = kHoldPads[i].second;
        ini_write(L"Random", L"pad_hold", kHoldPadIni[i]);
        extshops::kept_styles_set_random(g_random);
    } else if (id == "pad_toggle") {
        const int i = (toggle_pad_index() + (dir < 0 ? 4 : 1)) % 5;
        g_random.pad_toggle = kTogglePads[i].second;
        ini_write(L"Random", L"pad_toggle", kTogglePadIni[i]);
        extshops::kept_styles_set_random(g_random);
    } else if (id == "report_pad") {
        int rp = 3;
        for (int i = 0; i < 4; ++i)
            if (kReportPads[i].second == g_random.pad_report)
                rp = i;
        rp = (rp + (dir < 0 ? 3 : 1)) % 4;
        g_random.pad_report = kReportPads[rp].second;
        ini_write(L"Random", L"pad_report", kReportPadIni[rp]);
        extshops::kept_styles_set_report_keys(g_random.pad_report, g_random.report_key);
    } else if (id == "report_key") {
        g_random.report_key = (g_random.report_key + (dir < 0 ? 3 : 1)) % 4;
        ini_write(L"Convert", L"report_key", std::to_wstring(g_random.report_key));
        extshops::kept_styles_set_report_keys(g_random.pad_report, g_random.report_key);
    } else if (id == "corner") {
        g_notice_corner = (g_notice_corner + (dir < 0 ? 3 : 1)) % 4;
        extshops::overlay_set_corner(g_notice_corner);
        ini_write(L"ExtendedShops", L"notice_corner", std::to_wstring(g_notice_corner));
    } else if (id == "updates") {
        g_check_updates = flip(g_check_updates);
        ini_write(L"ExtendedShops", L"check_updates", g_check_updates ? L"1" : L"0");
    } else if (id == "finish") {
        extshops::gui_close();
    } else if (id == "reset_all") {
        reset_to_recommended();
    } else if (id == "update_now") {
        extshops::update_check_now(kVersion, &log_line);
        menu_message("Checking for updates ...", "update-now");
    } else if (id == "report") {
        write_problem_report();
    } else if (id == "mod_info") {
        g_gui_info_open = !g_gui_info_open;
        if (g_gui_info_open)
            log_line("mod info:\n" + mod_info_lines());
    } else if (id == "worn") {
        on_worn_styles(nullptr, flip(g_info_worn_on.load()) ? 1 : 0);
    } else if (id == "dev_dump") {
        g_dump_requested = true;
    } else if (id == "help_all") {
        extshops::kept_styles_help_remove(0xFFu);
        log_line("menu window: help: remove all styles of the mod");
        menu_message("Taking all styles of the mod off ...", "help-remove");
    } else if (id.rfind("help_", 0) == 0) {
        for (const GuiHelpKind& k : kGuiHelpKinds)
            if (id == k.id) {
                extshops::kept_styles_help_remove(k.ask);
                log_line(std::string("menu window: help: ") + k.label);
                menu_message(std::string(k.label) + " ...", "help-remove");
            }
    }
    g_gui_build_wait = 0.0; // show the change at once
}

// Plugin thread, every frame.
void gui_main_tick(double dt)
{
    const vise::Host host(g_host);
    // first start with the mod: the setup, a few seconds after the player is in the game
    if (!g_setup_done && !extshops::gui_is_open()) {
        static double since = 0.0, in_game = 0.0;
        since += dt;
        if (since >= 0.5) {
            in_game = extshops::player_in_game(host) ? in_game + since : 0.0;
            since = 0.0;
            if (in_game >= 6.0) {
                in_game = -1e9; // once per load of the mod
                log_line("menu window: first start with the mod, the setup opens");
                if (g_fresh_ini) {
                    apply_preset(kRecommendedPreset); // a new install starts with the recommended preset
                    g_convert_on_finish = true;
                }
                extshops::gui_open(true);
            }
        }
    }
    const bool vise_open = g_menu_ext && g_menu_ext->size >= sizeof(vise_menu_ext_v1) && g_menu_ext->is_menu_open &&
                           g_menu_ext->is_menu_open() != 0;
    for (const extshops::GuiInput& in : extshops::gui_tick(host, dt, vise_open))
        gui_do(in);
    pause_entry_tick();
    if (!extshops::gui_is_open())
        return;
    // a running conversion's progress
    if (extshops::convert_running()) {
        static double read = 0.0;
        if ((read += dt) >= 0.5) {
            read = 0.0;
            if (FILE* f = _wfopen((g_dir + L"convert_progress.txt").c_str(), L"r")) {
                unsigned done = 0, total = 0;
                unsigned long long bytes = 0;
                char st[64] = {};
                if (fscanf(f, "%u %u %llu %63s", &done, &total, &bytes, st) >= 4) {
                    g_convert_frac = total ? static_cast<int>(1000ull * done / total) : -1;
                    g_convert_line = std::string(st) == "converting"
                                         ? std::to_string(done) + " of " + std::to_string(total) + " models, " + size_text(bytes).substr(6)
                                         : std::string("reading the game files");
                }
                fclose(f);
            }
        }
    } else {
        g_convert_line.clear();
        g_convert_frac = -1;
    }
    // the pages, from the live settings, ten times a second (and at once after a change)
    g_gui_build_wait -= dt;
    if (g_gui_build_wait > 0.0)
        return;
    g_gui_build_wait = 0.1;
    extshops::gui_set_content("ExtendedShops", kVersion, build_gui_pages(extshops::gui_in_setup()));
}

// ---- learned catalog: plugins\ExtendedShops\catalog.txt -----------------------------------------------------------

double g_since_catalog_save = 0.0;

void save_catalog_if_changed(double dt)
{
    g_since_catalog_save += dt;
    if (g_since_catalog_save < 10.0)
        return;
    g_since_catalog_save = 0.0;
    extshops::Catalog c;
    if (g_rules.take_catalog_if_changed(c.lists, c.items))
        extshops::save_catalog_file(g_dir + L"catalog.txt", c);
}

// ---- tick ----------------------------------------------------------------------------------------------------------

uint32_t g_saved_hair_template = 0;
double g_since_tables = 0.0;
// ini npc_outfit_keep_seconds / npc_outfits_max (0.32.15): how long an outfit loaded on demand stays after its styles
// were last wanted, and how many such outfits are held at most (0 = no limit).
int g_outfit_keep_seconds = 90;
int g_outfits_max = 60;
// 0.32.40: every use of the mod's vise-menu entries gets a word in the small window (Nico). Any thread.
void menu_message(const std::string& line, const std::string& key)
{
    extshops::overlay_show(g_start_title, line, 3.0f, key); // the same setting again replaces its message at once
    if (extshops::gui_is_open()) { // messages do not show over the menu (0.32.351): the About page shows the last one
        g_gui_note = line;
        g_gui_note_at = GetTickCount64();
        g_gui_build_wait = 0.0;
    }
}

bool g_hot_reloaded = false; // 0.32.33: loaded again into a running game (Nico: say when it is ready again)
// [Developer] skeleton_probe (0.32.20, default 1 with developer=1): logs the player's skeleton parts (grill/hair fit research)
bool g_skeleton_probe = true;

void VISE_CALL on_tick(void*, double dt)
{
    const extshops::RuleSettings& s = g_rules.settings();
    extshops::hook_times_tick(dt, &log_line); // before the timer below: this tick is in the next second's line
    const extshops::HookTimer timer(extshops::Timed::Tick);
    extshops::tick_began();
    struct TickEnd {
        ~TickEnd() { extshops::tick_ended(); }
    } tick_end;
    extshops::input_device_game_tick(g_host); // 0.32.223: the game's own accept controls, before anything acts on them
    if (!g_menu_done)
        try_register_menu(dt);
    extshops::tick_step("menu window");
    gui_main_tick(dt);
    extshops::tick_step("menu state");
    if (const int st = g_random_menu_state.exchange(-1); st >= 0 && g_menu_ext && g_menu_ext->set_toggle_state) {
        ++g_menu_echo; // a callback the menu may call for this is no use of the menu
        if (g_random_mode_item < g_menu_items.size() && g_menu_items[g_random_mode_item])
            g_menu_ext->set_toggle_state(g_menu_items[g_random_mode_item], st & 1);
        if (g_random_loop_item < g_menu_items.size() && g_menu_items[g_random_loop_item])
            g_menu_ext->set_toggle_state(g_menu_items[g_random_loop_item], (st >> 1) & 1);
        --g_menu_echo;
    }
    if (const int sec = extshops::kept_styles_take_loop_change(); sec > 0)
        WritePrivateProfileStringW(L"Random", L"loop_seconds", std::to_wstring(sec).c_str(), g_ini.c_str());
    if (const int lb = extshops::kept_styles_take_lucia_beard_change(); lb >= 0)
        WritePrivateProfileStringW(L"Random", L"lucia_beard", std::to_wstring(lb).c_str(), g_ini.c_str());
    if (const std::string ss = extshops::kept_styles_take_style_settings_change(); !ss.empty())
        WritePrivateProfileStringW(L"Random", L"style_settings", std::wstring(ss.begin(), ss.end()).c_str(), g_ini.c_str());
    if (const int hp = extshops::kept_styles_take_hair_pref_change(); hp >= 0) {
        WritePrivateProfileStringW(L"Random", L"hair_length", std::to_wstring(hp & 15).c_str(), g_ini.c_str());
        WritePrivateProfileStringW(L"Random", L"dreads", std::to_wstring(hp >> 4).c_str(), g_ini.c_str());
    }
    if (const int hc = extshops::kept_styles_take_hair_colour_change(); hc >= 0)
        WritePrivateProfileStringW(L"Random", L"hair_colour", std::to_wstring(hc).c_str(), g_ini.c_str());
    if (const int o = extshops::kept_styles_take_only_es_change(); o >= 0)
        WritePrivateProfileStringW(L"Random", L"only_es_styles", o ? L"1" : L"0", g_ini.c_str());
    if (const int b = extshops::kept_styles_take_better_change(); b >= 0)
        WritePrivateProfileStringW(L"Random", L"better_random", b ? L"1" : L"0", g_ini.c_str());
    if (const int ch = extshops::kept_styles_take_tag_change(); ch >= 0) {
        // 0.32.102: a tag switched in the panel menu: ini and menu follow
        // 0.32.134: a group row switches many tags at once: every toggle follows its tag
        write_tags_off();
        for (int tag = 0; tag < extshops::kRandomTagCount; ++tag)
            if (g_menu_ext && g_menu_ext->set_toggle_state && g_menu_tags_page && g_tag_items[tag] < g_menu_items.size() &&
                g_menu_items[g_tag_items[tag]]) {
                ++g_menu_echo;
                g_menu_ext->set_toggle_state(g_menu_items[g_tag_items[tag]], extshops::kept_styles_random_tag(tag) ? 1 : 0);
                --g_menu_echo;
            }
    }
    if (const int ch = extshops::kept_styles_take_include_change(); ch >= 0) {
        // 0.32.98: a kind switched in or out of "Everything" on the controller: ini and menu follow.
        static const wchar_t* keys[] = {L"everything_hair", L"everything_hair_colour", L"everything_makeup",
                                        L"everything_tattoos", L"everything_piercings", L"everything_grillz"};
        const int kind = ch & 255;
        const bool on = (ch & 256) != 0;
        if (kind < 6) {
            WritePrivateProfileStringW(L"Random", keys[kind], on ? L"1" : L"0", g_ini.c_str());
            if (g_menu_ext && g_menu_ext->set_toggle_state && g_include_items[kind] < g_menu_items.size() &&
                g_menu_items[g_include_items[kind]]) {
                ++g_menu_echo;
                g_menu_ext->set_toggle_state(g_menu_items[g_include_items[kind]], on ? 1 : 0);
                --g_menu_echo;
            }
        }
    }
    save_catalog_if_changed(dt);
    const bool npc_styles = s.enabled && s.npc_styles;
    extshops::tick_step("NPC outfits");
    extshops::set_npc_tiles_always(npc_styles && s.npc_outfits && s.npc_tiles_always && !s.preload_npc_outfits);
    {
        extshops::NpcOutfitWishes wishes{npc_styles && s.npc_outfits, npc_styles && s.face_tattoos,
                                         npc_styles && s.preload_npc_outfits};
        wishes.keep_seconds = g_outfit_keep_seconds;
        wishes.max_models = g_outfits_max;
        extshops::npc_outfits_tick(g_image_base, dt, wishes, &log_line);
    }
    // NPC piercings get a metal once their kits are in the store (they come and go with NPC outfits).
    if (npc_styles && s.piercing_metal) {
        static double since = 0.0;
        since += dt;
        if (since >= 2.0) {
            since = 0.0;
            extshops::tick_step("piercing metal");
            size_t in_store = 0;
            const size_t changed = extshops::give_npc_piercings_material(g_image_base, 0x2CD39019u, &in_store);
            if (changed)
                log_line("NPC piercings: " + std::to_string(changed) + " got silver as their metal (" +
                         std::to_string(in_store) + " NPC piercings in the kit store)");
        }
    }
    extshops::tick_step("kept styles");
    extshops::kept_styles_tick(vise::Host(g_host), dt);
    extshops::tick_step("shop hint");
    extshops::shop_hint_tick(vise::Host(g_host));
    {
        static bool said = false;
        static double waited = 0.0;
        waited += dt;
        if (!said && (extshops::overlay_ready() || waited > 30.0)) {
            said = true;
            log_line(extshops::overlay_ready() ? "shop notices: the mod's own window is ready"
                                               : "shop notices: no own window (off in the ini or not made), the hint box is used");
        }
    }
    extshops::tick_step("notices");
    extshops::worn_styles_tick(vise::Host(g_host), dt);
    extshops::wheel_probe_tick(vise::Host(g_host), dt);
    extshops::wide_trace_tick(dt);
    extshops::tick_step("wheel portrait");
    extshops::portrait_refresh_tick(vise::Host(g_host), dt);
    extshops::game_dump_tick(dt);
    extshops::tick_step("converter");
    extshops::convert_tick(dt);
    {
        uint64_t sum = 0;
        for (int k = 0; k < extshops::kConvKinds; ++k)
            sum += extshops::convert_bytes(k);
        if (g_menu_convert_page && sum != g_convert_items_bytes)
            register_convert_items(); // the measured sizes arrived
    }
    extshops::tick_step("messages");
    extshops::notify_tick(vise::Host(g_host), dt, extshops::shop_menu_open() || extshops::ms_since_last_preview() < 8000);
    extshops::tick_step("tattoo camera");
    if (npc_styles)
        extshops::tattoo_camera_tick(vise::Host(g_host));
    extshops::tick_step("hair variants");
    if (npc_styles)
        extshops::hair_variants_tick(vise::Host(g_host));
    extshops::tick_step("store checks, logo");
    // 0.32.149: hairstyles of NPCs near the player that the mod does not list yet (Nico: long grey dreads seen on
    // the street, not in the shop): logged once each and written to unlisted_hair.txt with the player's model.
    if (npc_styles) {
        static double since = 0.0;
        static std::unordered_set<uint32_t> seen;
        since += dt;
        if (since >= 15.0 && extshops::player_in_game(vise::Host(g_host))) {
            since = 0.0;
            std::vector<uint32_t> fresh;
            for (uint32_t kit : extshops::unlisted_hair_in_store(g_image_base))
                if (seen.insert(kit).second)
                    fresh.push_back(kit);
            if (!fresh.empty()) {
                SYSTEMTIME t;
                GetLocalTime(&t);
                std::string list;
                for (uint32_t kit : fresh) {
                    char w[12];
                    std::snprintf(w, sizeof w, " %08X", kit);
                    list += w;
                }
                log_line("hairstyles of NPCs nearby that the mod does not list: " + std::to_string(fresh.size()) +
                         " new (" + std::to_string(seen.size()) + " this session):" + list.substr(0, 400));
                if (FILE* f = _wfopen((g_dir + L"unlisted_hair.txt").c_str(), L"a")) {
                    for (uint32_t kit : fresh)
                        std::fprintf(f, "%08X %04d-%02d-%02d %02d:%02d:%02d\n", kit, t.wYear, t.wMonth, t.wDay,
                                     t.wHour, t.wMinute, t.wSecond);
                    std::fclose(f);
                }
            }
        }
    }
    // 0.32.206 (Nico 21:49: every style the mod offers must be loadable by the mod, never only with NPCs nearby):
    // self-check. A style no model file of the mod brings that is missing from the kit store has no load path:
    // listed in no_load_path.txt (one line per style, rewritten when the list grows) and counted in the log.
    if (npc_styles) {
        static double since = 0.0;
        static std::set<uint32_t> no_path;
        since += dt;
        if (since >= 30.0 && extshops::player_in_game(vise::Host(g_host))) {
            since = 0.0;
            const size_t before = no_path.size();
            size_t without_model = 0;
            auto check = [&](uint32_t kit) {
                if (extshops::is_reset_item(kit) || extshops::npc_kit_has_model(kit))
                    return;
                ++without_model;
                if (!extshops::kit_in_store_now(kit))
                    no_path.insert(kit);
            };
            for (uint32_t kit : extshops::kVirtualHairKits)
                check(kit);
            for (const extshops::AppearanceItem& v : extshops::kVirtualStyleKits)
                check(v.hash);
            if (no_path.size() != before) {
                if (FILE* f = _wfopen((g_dir + L"no_load_path.txt").c_str(), L"w")) {
                    for (uint32_t kit : no_path)
                        std::fprintf(f, "%08X%s\n", kit, extshops::is_virtual_hair(kit) ? " hair" : "");
                    std::fclose(f);
                }
                log_line("load path check: " + std::to_string(no_path.size()) + " offered NPC styles were missing from "
                         "the kit store with no model file the mod can load (no_load_path.txt); " +
                         std::to_string(without_model) + " styles have no model file of the mod");
            }
        }
    }
    if (s.developer && g_skeleton_probe) {
        extshops::tick_step("skeleton probe");
        extshops::skeleton_probe_tick(g_image_base, dt, &log_line);
    }
    // The logo is in the game's picture store two seconds after the player is in the game: the start message's
    // card shows it, and the first shop menu need not wait for it.
    if (s.enabled && s.logo) {
        static double since = 0.0, in_game = 0.0;
        static bool loaded = false;
        since += dt;
        if (!loaded && since >= 0.5) {
            in_game = extshops::player_in_game(vise::Host(g_host)) ? in_game + since : 0.0;
            since = 0.0;
            if (in_game >= 2.0) {
                loaded = true;
                extshops::load_logo();
            }
        }
    }
    if (s.enabled && s.logo) {
        static double since = 0.0;
        static int last = INT32_MIN;
        static bool last_there = true;
        since += dt;
        if (since >= 1.0 && extshops::mod_picture_key()) {
            since = 0.0;
            bool there = true;
            const int holders = extshops::mod_picture_watch(&there);
            if (!there && last_there)
            {
                log_line("logo: no longer in the game's texture store, tiles and messages go without it");
                extshops::notify(extshops::Notice::Problem, "logo",
                                 "The mod's logo was dropped by the game. If the game gets unstable, save and restart.");
            }
            static int last_users = INT32_MIN;
            const int users = extshops::mod_picture_texture_users();
            if (holders != last || users != last_users)
                log_line("logo: dictionary holders " + std::to_string(holders) + ", texture users " + std::to_string(users) +
                         (last_users != INT32_MIN ? " (were " + std::to_string(last) + ", " + std::to_string(last_users) + ")" : ""));
            last_users = users;
            static bool dumped = false;
            if (s.developer && !dumped) {
                dumped = true;
                log_line("dev: logo dictionary:" + extshops::mod_picture_dump());
            }
            last = holders;
            last_there = there;
        }
    }
    if (g_self_test == 15) {
        // 0.32.20: the mod's own small window and a message card, once, 10 s after the player is in the game.
        static double in_game = 0.0;
        static bool done = false;
        in_game = extshops::player_in_game(vise::Host(g_host)) ? in_game + dt : 0.0;
        if (!done && in_game > 10.0) {
            done = true;
            log_line(std::string("self-test 15: own window ") +
                     (extshops::overlay_show(g_start_title, "Self-test: a small message over the game", 6.0f) ? "shown" : "NOT shown (window missing or game not in front)"));
            extshops::notify(extshops::Notice::Problem, "self-test", "Self-test: a problem message");
        }
    }
    if (g_self_test == 7 && s.developer) {
        // A message card with the logo every 12 s, three times: the holders line above shows what a card does.
        static double since = 8.0;
        static int shown = 0;
        since += dt;
        if (shown < 3 && since >= 12.0 && extshops::mod_picture_held() && extshops::player_in_game(vise::Host(g_host))) {
            since = 0.0;
            ++shown;
            log_line("self-test 7: card " + std::to_string(shown));
            extshops::show_message(vise::Host(g_host), g_start_title, "Self-test card " + std::to_string(shown), 4.0f, &log_line);
        }
    }
    if (g_hot_reloaded) {
        // Once the mod's window is up and the player is in the game: a short word that the reload is done.
        static double waited = 0.0;
        waited += dt;
        if ((extshops::overlay_ready() || waited > 10.0) && extshops::player_in_game(vise::Host(g_host))) {
            g_hot_reloaded = false;
            const std::string text = std::string("Reloaded: version ") + kVersion + " is ready";
            log_line(extshops::show_message(vise::Host(g_host), g_start_title, text, 5.0f, nullptr)
                         ? "hot reload: message shown" : "hot reload: message not shown");
        }
    }
    if (!(s.enabled && s.start_message))
        extshops::overlay_hold(false); // no start message: nothing waits for it
    if (s.enabled && s.start_message)
        extshops::start_message_tick(vise::Host(g_host), g_image_base, dt, g_start_title, g_start_text, &log_line);
    // Once per game session: every NPC style is loaded. Not before the start message has had its time.
    if (s.enabled && s.ready_message && npc_styles && s.npc_outfits && s.preload_npc_outfits) {
        static bool done = GetEnvironmentVariableW(L"EXTENDEDSHOPS_READY_SHOWN", nullptr, 0) != 0;
        static double since = 0.0, in_game = 0.0;
        since += dt;
        if (!done && since >= 1.0) {
            in_game = extshops::player_in_game(vise::Host(g_host)) ? in_game + since : 0.0;
            since = 0.0;
            size_t styles = 0;
            if (in_game >= 15.0 && extshops::npc_outfits_loaded(&styles) && styles) {
                done = true;
                SetEnvironmentVariableW(L"EXTENDEDSHOPS_READY_SHOWN", L"1");
                std::string text = g_ready_text;
                if (const size_t at = text.find("{count}"); at != std::string::npos)
                    text.replace(at, 7, std::to_string(styles));
                log_line("all NPC styles loaded: " + std::to_string(styles));
                extshops::show_message(vise::Host(g_host), g_start_title, text, 6.0f, &log_line);
            }
        }
    }
    if (s.developer) {
        static double since_colors = 0.0;
        static bool colors = false;
        since_colors += dt;
        if (!colors && since_colors > 5.0) {
            since_colors = 0.0;
            colors = extshops::ui_research_colors(g_image_base);
        }
    }
    if (s.developer) {
        static double since_core = 0.0;
        static bool dumped = false;
        since_core += dt;
        if (!dumped && since_core > 20.0) {
            dumped = true;
            // the hair and face tattoo templates, an NPC hairstyle, one real piercing per piercing category
            for (uint32_t key : {0x89A8D826u, 0x803DEA88u, 0x5A5DFD5Bu, 0x1A6C4856u, 0x02D135CBu, 0x3F900803u, 0x1CFB2342u,
                                 0x2FED94F6u, 0x1A212810u, 0x0DCFC490u, 0x01C26B79u})
                extshops::developer_dump_ui_entry(g_image_base, key);
        }
    }

    const uint32_t hair = extshops::virtual_template(extshops::kVirtualHairKits[0]);
    if (hair && hair != g_saved_hair_template) {
        g_saved_hair_template = hair;
        extshops::save_hair_template(g_ini, hair);
    }
    if (static double since = 0.0; (since += dt) >= 1.0) {
        since = 0.0;
        extshops::logo_research_tick();
    }
    g_since_tables += dt;
    if (g_since_tables >= 1.0 && s.enabled && s.npc_styles && s.book_npc_styles) {
        g_since_tables = 0.0;
        extshops::item_tables_tick(g_image_base);
    }
    if (g_dump_requested) {
        g_dump_requested = false;
        log_line("writing style data ...");
        extshops::dump_style_data(vise::Host(g_host), g_dir + L"ExtendedShops_dump.txt");
        log_line("style data written to ExtendedShops_dump.txt");
    }
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = instance;
        DisableThreadLibraryCalls(instance);
        // Never unloaded, also when VISE swaps in a new version: game threads can still return into our
        // hook code for a moment after the hooks are disabled.
        HMODULE pinned = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(&DllMain), &pinned);
        InitializeCriticalSection(&g_log_lock);
    }
    return TRUE;
}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    vise::fill_info(info, kName, kVersion, kAuthor);
    // 0.32.223: built with VISE 0.5.0's headers (ABI 1.5), but needs only ABI 1.1: newer calls (register_key) are
    // checked by slot. Declaring 1.1 keeps the mod loading on VISE 0.4.0 (a host refuses a plugin newer than itself).
    if (info)
        info->abi_minor = 1;
    vise::Host h(host);
    if (!host || host->abi_major != VISE_ABI_MAJOR || host->abi_minor < 1)
        return VISE_ERR_ABI_MISMATCH;
    g_host = host;

    g_dir = plugin_directory();
    CreateDirectoryW(g_dir.c_str(), nullptr);
    open_log();
    log_line(std::string("ExtendedShops ") + kVersion);
    extshops::tick_watch_start([](const char* text) { log_line(text); });

    // plugins\AllStyles\AllStyles.ini: the settings of the mod's earlier name, taken over once.
    const std::wstring plugins = g_dir.substr(0, g_dir.size() - std::wstring(L"ExtendedShops\\").size());
    g_ini = g_dir + L"ExtendedShops.ini";
    g_fresh_ini = GetFileAttributesW(g_ini.c_str()) == INVALID_FILE_ATTRIBUTES;
    extshops::worn_styles_configure(g_dir + L"ExtendedShops_worn_styles.txt", &log_line);
    extshops::wheel_probe_configure(g_dir, &log_line);
    extshops::wide_trace_configure(g_dir);
    const extshops::RuleSettings s = extshops::load_settings(g_ini, plugins + L"AllStyles\\AllStyles.ini");
    g_rules.configure(s);
    extshops::g_dev_triggers = s.developer;
    g_rules.set_logger(&log_line);
    extshops::input_device_set_log(&log_line);
    extshops::input_device_start_hooks();
    extshops::set_partner_tab_titles(extshops::load_text(g_ini, L"jason_tab", L"Jason"),
                                     extshops::load_text(g_ini, L"lucia_tab", L"Lucia"));
    g_mod_name = extshops::load_text(g_ini, L"mod_name", L"ExtendedShops");
    g_other_mod_text = extshops::load_text(
        g_ini, L"other_mod_message",
        L"Another mod changes the character's look. Bought NPC styles are not put back on until the game is restarted.");
    // The shops' menu entry that takes the mod's styles off again (mod_actions.hpp).
    extshops::item_texts_add(extshops::kAlertHeadingLabel, g_mod_name);
    extshops::item_texts_add(extshops::kAlertButtonLabel, extshops::load_text(g_ini, L"alert_button", L"OK"));
    g_removed_text = extshops::load_text(g_ini, L"removed_message", L"The mod's styles were taken off this character.");
    {
        // Each entry's title; its tile reads the same, the barbers' has a text of its own.
        const struct {
            const wchar_t* key;
            const wchar_t* text;
        } titles[] = {{L"remove_entry", L"Remove Mod Styles"},
                      {L"remove_tattoos", L"Remove Mod Tattoos"},
                      {L"remove_piercings", L"Remove Mod Piercings"},
                      {L"remove_grillz", L"Remove Mod Grillz"},
                      {L"remove_nails", L"Remove Mod Nails"},
                      {L"remove_beard_tile", L"Clean Shaven"}};
        static_assert(std::size(titles) == std::size(extshops::kResetActions));
        size_t i = 0;
        for (const extshops::ResetAction& a : extshops::kResetActions) {
            const auto title = extshops::load_text(g_ini, titles[i].key, titles[i].text);
            if (a.node)
                extshops::item_texts_add(a.node, title);
            extshops::item_texts_add(extshops::name_label_of(a.item),
                                     a.shop == extshops::ResetShop::Barber && a.node ? extshops::load_text(g_ini, L"remove_tile", L"Remove all mod styles") : title);
            if (a.all_item)
                extshops::item_texts_add(extshops::name_label_of(a.all_item),
                                         a.item == 0xE57D5A32u ? extshops::load_text(g_ini, L"remove_all_tattoos", L"Remove All Tattoos")
                                                               : extshops::load_text(g_ini, L"remove_all_piercings", L"Remove All Piercings"));
            ++i;
        }
    }
    // "{version}" in the text stands for the mod's version, so the ini never goes out of date.
    g_start_title = extshops::load_text(g_ini, L"mod_name", L"ExtendedShops");
    g_start_text = extshops::load_text(g_ini, L"start_message", L"Version {version} loaded");
    // 0.32.33: the start message was already shown in this game session, so this load is a hot reload.
    g_hot_reloaded = GetEnvironmentVariableW(L"EXTENDEDSHOPS_GREETED", nullptr, 0) != 0;
    // 0.32.356 (Nico): at game start the "loaded" message comes first, every other message of the mod after it
    extshops::overlay_hold(!g_hot_reloaded);
    g_info_hot_loaded = g_hot_reloaded;
    GetLocalTime(&g_info_loaded_at);
    g_ready_text = extshops::load_text(g_ini, L"ready_message", L"All {count} NPC styles are ready");
    if (const size_t at = g_start_text.find("{version}"); at != std::string::npos)
        g_start_text.replace(at, 9, kVersion);
    extshops::hair_variants_configure(s.hair_variant_tiles, s.hair_variant_native, &log_line);
    extshops::item_texts_configure(extshops::load_text(g_ini, L"mod_name", L"ExtendedShops"),
                                   extshops::load_text(g_ini, L"npc_tab", L"NPCs"), s.compare_hair,
                                   extshops::load_text(g_ini, L"hair_variant", L"Variant"));
    extshops::item_texts_add(extshops::kEmptyPromptLabel, "");
    extshops::item_texts_add(extshops::kNpcHairVariantTabNode, extshops::load_text(g_ini, L"variants_tab", L"Variants"));
    for (uint32_t tab : {extshops::kBeardColorOwnTabNode, extshops::kGrillzOwnTabNode})
        extshops::item_texts_add(tab, extshops::load_text(g_ini, L"own_tab", L"Standard"));
    g_saved_hair_template = extshops::load_hair_template(g_ini);
    if (g_saved_hair_template)
        extshops::set_hair_template(g_saved_hair_template);
    extshops::set_npc_style_prices(s.prices, s.price_range);
    g_self_test = GetPrivateProfileIntW(L"Developer", L"self_test", 0, g_ini.c_str());
    extshops::set_face_camera(static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"face_camera", 0, g_ini.c_str())));
    g_price_rows = GetPrivateProfileIntW(L"Developer", L"price_rows", 1, g_ini.c_str()) != 0;
    g_menu_look_fix = GetPrivateProfileIntW(L"Developer", L"menu_look_fix", 1, g_ini.c_str()) != 0;
    g_companion_look = GetPrivateProfileIntW(L"Developer", L"companion_look", 1, g_ini.c_str()) != 0;
    {
        // [ExtendedShops] npc_guard (0.32.324, default 1): NPCs of the other body never wear a file fitted for the player
        int guard = GetPrivateProfileIntW(L"ExtendedShops", L"npc_guard", -1, g_ini.c_str());
        if (guard < 0) {
            guard = 1;
            WritePrivateProfileStringW(L"ExtendedShops", L"npc_guard", L"1", g_ini.c_str());
        }
        extshops::kept_styles_set_npc_guard(guard != 0);
    }
    g_start_refresh = GetPrivateProfileIntW(L"Developer", L"start_refresh", 1, g_ini.c_str()) != 0;
    g_tidy_old_styles = GetPrivateProfileIntW(L"Developer", L"tidy_old_styles", 1, g_ini.c_str()) != 0;
    g_unworn_grillz = GetPrivateProfileIntW(L"Developer", L"unworn_grillz", 1, g_ini.c_str()) != 0;
    g_tattoo_hair = GetPrivateProfileIntW(L"ExtendedShops", L"tattoo_hair", 1, g_ini.c_str()) != 0;
    {
        const auto hex = [&](const wchar_t* key, uint32_t fallback) {
            wchar_t b[32] = {};
            GetPrivateProfileStringW(L"ExtendedShops", key, L"", b, 32, g_ini.c_str());
            const uint32_t v = static_cast<uint32_t>(std::wcstoul(b, nullptr, 16));
            return v ? v : fallback;
        };
        g_tattoo_hair_jason = hex(L"tattoo_hair_jason", 0x1DB87671u);
        g_tattoo_hair_lucia = hex(L"tattoo_hair_lucia", 0xBF6FF707u);
    }
    g_applied_fix = GetPrivateProfileIntW(L"Developer", L"applied_fix", 1, g_ini.c_str()) != 0;
    g_wheel_look = GetPrivateProfileIntW(L"Developer", L"wheel_look", 1, g_ini.c_str()) != 0;
    g_makeup_replace = GetPrivateProfileIntW(L"Developer", L"makeup_replace", 1, g_ini.c_str()) != 0;
    extshops::set_use_up_enabled(GetPrivateProfileIntW(L"Developer", L"use_up_old", 1, g_ini.c_str()) != 0);
    extshops::set_logo_fallback(GetPrivateProfileIntW(L"Developer", L"logo_fallback", 1, g_ini.c_str()) != 0);
    extshops::set_pin_logo_slots(GetPrivateProfileIntW(L"Developer", L"pin_logo_slots", 1, g_ini.c_str()) != 0);
    extshops::set_logo_own_entry(GetPrivateProfileIntW(L"Developer", L"logo_own_entry", 1, g_ini.c_str()) != 0);
    extshops::set_wheel_trace(GetPrivateProfileIntW(L"Developer", L"wheel_trace", 0, g_ini.c_str()) != 0);
    // 0.32.221: purchase black box (what the game did in the 5 s before each purchase), on with developer=1
    const bool purchase_box = GetPrivateProfileIntW(L"Developer", L"purchase_trace", g_rules.settings().developer ? 1 : 0,
                                                    g_ini.c_str()) != 0;
    extshops::wide_trace_set_purchase_box(purchase_box);
    extshops::set_wide_trace(GetPrivateProfileIntW(L"Developer", L"wide_trace", 0, g_ini.c_str()) != 0 ||
                             extshops::wide_trace_focus_requested(g_dir) || purchase_box);
    extshops::portrait_refresh_configure(GetPrivateProfileIntW(L"Developer", L"wheel_portrait", 1, g_ini.c_str()) != 0,
                                         &log_line);
    g_skeleton_probe = GetPrivateProfileIntW(L"Developer", L"skeleton_probe", 0, g_ini.c_str()) != 0; // 0.32.189+: off by default (research done)
    g_per_save = GetPrivateProfileIntW(L"Developer", L"per_save", 0, g_ini.c_str()) != 0;
    g_outfit_repair = GetPrivateProfileIntW(L"Developer", L"outfit_repair", 0, g_ini.c_str()) != 0;
    extshops::kept_styles_on_random_state(&on_random_state);
    extshops::kept_styles_configure(kept_options(s),
                                    g_dir + L"KeptStyles.txt", &log_line);
    load_random_options(s);
    {
        const extshops::Catalog c = extshops::load_catalog_file(g_dir + L"catalog.txt");
        g_rules.load_catalog(c.lists, c.items);
    }
    if (s.developer) {
        extshops::set_kit_dump_path(g_dir + L"ExtendedShops_kits.txt");
        wchar_t folder[MAX_PATH] = {};
        GetPrivateProfileStringW(L"Developer", L"character_kits", L"", folder, MAX_PATH, g_ini.c_str());
        // Once per game session: a reload of the mod does not read the files again.
        if (folder[0] && GetEnvironmentVariableW(L"EXTENDEDSHOPS_KITS_LISTED", nullptr, 0) == 0) {
            SetEnvironmentVariableW(L"EXTENDEDSHOPS_KITS_LISTED", L"1");
            extshops::scan_character_kits(folder, g_dir + L"ExtendedShops_character_kits.txt", &log_line);
        }
        if (folder[0] && GetEnvironmentVariableW(L"EXTENDEDSHOPS_KITS_SEARCHED", nullptr, 0) == 0) {
            SetEnvironmentVariableW(L"EXTENDEDSHOPS_KITS_SEARCHED", L"1");
            std::vector<uint32_t> keys(std::begin(extshops::kVirtualHairKits), std::end(extshops::kVirtualHairKits));
            for (const extshops::AppearanceItem& a : extshops::kVirtualStyleKits)
                keys.push_back(a.hash);
            extshops::search_character_kits(folder, g_dir + L"ExtendedShops_character_kit_places.txt", std::move(keys), &log_line);
        }
    }

    {
        // Research into the menus' layout and colours: files only, nothing in the game is changed.
        const bool research =
            s.developer && GetPrivateProfileIntW(L"Developer", L"layout_dump", 0, g_ini.c_str()) != 0;
        extshops::ui_research_configure(research ? g_dir : std::wstring(), &log_line);
        extshops::set_layout_research(research);
        // 0.32.240 (Nico: own icon on the pause row): the pause menu's list, read only
        const bool pause = !research && s.developer &&
                           GetPrivateProfileIntW(L"Developer", L"pause_dump", 1, g_ini.c_str()) != 0;
        extshops::pause_research_configure(pause ? g_dir : std::wstring(), &log_line);
        extshops::set_pause_research(pause);
        // 0.32.256 (Nico): the mod's pause row shows the mod's logo instead of the Settings icon
        const bool icon = GetPrivateProfileIntW(L"ExtendedShops", L"pause_icon", 1, g_ini.c_str()) != 0;
        g_pause_return = GetPrivateProfileIntW(L"Developer", L"pause_return", 0, g_ini.c_str()) != 0;
        const bool rename = GetPrivateProfileIntW(L"ExtendedShops", L"pause_row_name", 1, g_ini.c_str()) != 0;
        extshops::pause_icon_configure(icon, &log_line, rename);
        extshops::set_pause_research(icon || rename); // the same parser detour carries it
    }
    {
        // [Developer] hook_times (default: on with developer=1). With developer=0 and hook_times=1 the log shows what
        // the mod costs a player: the hooks' time each second and the tick's steps every 10 s, without the developer
        // log lines that take time themselves.
        const bool times = GetPrivateProfileIntW(L"Developer", L"hook_times", s.developer ? 1 : 0, g_ini.c_str()) != 0;
        extshops::hook_times_enable(times);
        extshops::tick_step_times_enable(times);
    }
    extshops::set_game_calls_host(host);
    g_image_base = extshops::find_game_image();
    {
        // [ExtendedShops] body_fit (0.32.62, default 1): styles made for the other body use this body's model where the
        // game has one (grills, some piercings and hairstyles)
        g_body_fit = GetPrivateProfileIntW(L"ExtendedShops", L"body_fit", -1, g_ini.c_str());
        if (g_body_fit < 0) {
            g_body_fit = 1;
            WritePrivateProfileStringW(L"ExtendedShops", L"body_fit", L"1", g_ini.c_str());
        }
        extshops::body_fit_configure(g_image_base, g_body_fit != 0, &log_line);
        // [ExtendedShops] purchase_guard (0.32.209, default 1): a shop purchase without a confirm press is refused
        int guard = GetPrivateProfileIntW(L"ExtendedShops", L"purchase_guard", -1, g_ini.c_str());
        if (guard < 0) {
            guard = 1;
            WritePrivateProfileStringW(L"ExtendedShops", L"purchase_guard", L"1", g_ini.c_str());
        }
        extshops::set_purchase_guard(guard != 0);
        if (!g_hot_reloaded) // 0.32.320: a "Delete fitted styles" of the last session removes the files now
            extshops::convert_early_cleanup(g_ini.substr(0, g_ini.find_last_of(L'\\') + 1), &log_line);
        extshops::body_fit_load_converted(g_ini.substr(0, g_ini.find_last_of(L'\\') + 1) + L"converted.txt");
        if (!g_hot_reloaded) // 0.32.352: converted files on in the start screens (the tick starts after the save's look streamed)
            extshops::body_fit_start_early_thread();
        extshops::game_dump_configure(g_image_base, g_ini.substr(0, g_ini.find_last_of(L'\\') + 1), &log_line);
        extshops::convert_configure(g_ini.substr(0, g_ini.find_last_of(L'\\') + 1), g_ini, g_image_base, &log_line);
    }
    if (!g_image_base) {
        host_log(VISE_LOG_ERROR, "game image 1.0.2.1 not found - plugin disabled");
        return VISE_ERR_UNAVAILABLE;
    }
    extshops::tattoo_camera_load(g_dir + L"TattooCameras.txt", &log_line);
    if (static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"tattoo_camera_refresh", -1, g_ini.c_str())) == -1)
        WritePrivateProfileStringW(L"ExtendedShops", L"tattoo_camera_refresh", L"1", g_ini.c_str());
    extshops::tattoo_camera_set_refresh(
        GetPrivateProfileIntW(L"ExtendedShops", L"tattoo_camera_refresh", 1, g_ini.c_str()) != 0);
    if (static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"tattoo_camera_mode", -1, g_ini.c_str())) == -1)
        WritePrivateProfileStringW(L"ExtendedShops", L"tattoo_camera_mode", L"1", g_ini.c_str());
    extshops::tattoo_camera_set_mode(
        static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"tattoo_camera_mode", 1, g_ini.c_str())));
    extshops::tattoo_camera_set_title(g_start_title);
    extshops::set_logo_file(g_dir + L"logo.png", s.mod_symbol ? g_dir + L"symbol.png" : std::wstring());
    extshops::mod_picture_swap_red_blue(GetPrivateProfileIntW(L"Developer", L"logo_swap_red_blue", 1, g_ini.c_str()) != 0);
    extshops::mod_picture_fill(static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"logo_size", 75, g_ini.c_str())));
    g_outfit_keep_seconds = static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"npc_outfit_keep_seconds", 90, g_ini.c_str()));
    g_outfits_max = static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"npc_outfits_max", 60, g_ini.c_str()));
    {
        // 0.32.18: messages when the mod does something notable or hits a problem (notify.cpp); written with their
        // defaults when missing, so they can be found.
        if (static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"notifications", -1, g_ini.c_str())) == -1)
            WritePrivateProfileStringW(L"ExtendedShops", L"notifications", L"2", g_ini.c_str());
        const int level = static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"notifications", 2, g_ini.c_str()));
        extshops::notify_configure(s.enabled ? level : 0, g_start_title, &log_line);
        // Inside shop menus the game shows no message cards: the mod's own small window instead (overlay_toast.cpp).
        // shop_notices: 1 own window (default), 0 the game's hint box. notice_corner: 0 top right, 1 top left,
        // 2 bottom right, 3 bottom left.
        if (static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"shop_notices", -1, g_ini.c_str())) == -1)
            WritePrivateProfileStringW(L"ExtendedShops", L"shop_notices", L"1", g_ini.c_str());
        if (static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"notice_corner", -1, g_ini.c_str())) == -1)
            WritePrivateProfileStringW(L"ExtendedShops", L"notice_corner", L"0", g_ini.c_str());
        if (GetPrivateProfileIntW(L"ExtendedShops", L"shop_notices", 1, g_ini.c_str()) != 0)
            extshops::overlay_start(g_dir + L"logo.png",
                                    static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"notice_corner", 0, g_ini.c_str())));
    }
    {
        // 0.32.137: the mod's own menu window (mod_gui.cpp); its setup opens on the first start with the mod
        g_setup_done = GetPrivateProfileIntW(L"ExtendedShops", L"setup_done", 0, g_ini.c_str()) == 1;
        g_vise_pages = GetPrivateProfileIntW(L"Developer", L"vise_menu_pages", 0, g_ini.c_str()) != 0;
        g_notify_level = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"notifications", 2, g_ini.c_str())), 0, 2);
        g_notice_corner = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"notice_corner", 0, g_ini.c_str())), 0, 3);
        g_check_updates = GetPrivateProfileIntW(L"ExtendedShops", L"check_updates", 1, g_ini.c_str()) != 0;
        wchar_t text[16] = {};
        GetPrivateProfileStringW(L"Random", L"pad_symbols", L"auto", text, 16, g_ini.c_str());
        g_pad_symbols = _wcsicmp(text, L"xbox") == 0 ? 1 : (_wcsicmp(text, L"playstation") == 0 || _wcsicmp(text, L"ps") == 0) ? 2 : 0;
        extshops::gui_start(&log_line);
    }
    {
        // 0.32.35: once per game start, ask GitHub in the background whether a newer release exists (update_check.cpp).
        if (static_cast<int>(GetPrivateProfileIntW(L"ExtendedShops", L"check_updates", -1, g_ini.c_str())) == -1)
            WritePrivateProfileStringW(L"ExtendedShops", L"check_updates", L"1", g_ini.c_str());
        if (GetPrivateProfileIntW(L"ExtendedShops", L"check_updates", 1, g_ini.c_str()) != 0)
            extshops::update_check_start(kVersion, &log_line);
        else
            log_line("update check: off (check_updates=0)");
    }
    const extshops::HookReport r = extshops::install_hooks(g_image_base, g_rules, &log_line);
    extshops::wide_trace_arm_focus(g_dir);
    log_line(r.details);
    g_hooked = r.installed > 0;
    if (g_hooked && s.enabled && s.npc_styles && s.book_npc_styles)
        extshops::start_item_tables(g_image_base, &log_line);
    if (r.installed != r.wanted)
        extshops::notify(extshops::Notice::Problem, "hooks",
                         std::to_string(r.wanted - r.installed) + " of " + std::to_string(r.wanted) +
                             " hooks failed: some features are off (see ExtendedShops.log)");
    if (r.installed != r.wanted)
        host_log(VISE_LOG_WARN, std::to_string(r.installed) + " of " + std::to_string(r.wanted) +
                                    " hooks installed, see ExtendedShops.log");

    const vise_status_t st = h.register_tick(&on_tick, nullptr, &g_tick);
    extshops::input_device_attach_vise(host); // 0.32.223: VISE 0.5.0 game-window keys
    register_pause_entry(host);               // 0.32.228: own row in the game's pause menu
    if (st != VISE_OK)
        host_log(VISE_LOG_WARN, std::string("register_tick failed (no menu page): ") + vise_status_name(st));
    host_log(VISE_LOG_INFO, std::string(kVersion) + " loaded");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    vise::Host h(host);
    // The tick goes first: nothing below may be torn down while a tick could still run on it.
    if (vise_handle_valid(g_tick)) {
        h.unregister_tick(g_tick);
        g_tick = {};
    }
    extshops::update_check_stop();
    extshops::tick_watch_stop();
    extshops::input_device_detach_vise(host);
    if (vise_handle_valid(g_pause_entry)) {
        h.unregister_pause_entry(g_pause_entry);
        g_pause_entry = {};
    }
    extshops::input_device_stop_hooks();
    extshops::kept_styles_shutdown();
    extshops::convert_shutdown();
    extshops::body_fit_shutdown(); // the game's own models back into the kit store (a hot reload keeps the game running)
    extshops::gui_stop();
    extshops::overlay_stop();
    unregister_menu();
    if (g_hooked) {
        extshops::stop_item_tables();
        extshops::remove_hooks();
    }
    g_hooked = false;
    // Under the log's lock: a background thread may be in the middle of a line.
    EnterCriticalSection(&g_log_lock);
    if (g_log != INVALID_HANDLE_VALUE)
        CloseHandle(g_log);
    g_log = INVALID_HANDLE_VALUE;
    LeaveCriticalSection(&g_log_lock);
}
