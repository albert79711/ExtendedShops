#include "ui/input_device.hpp"

#include <windows.h>

#include <vise.hpp>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>

namespace extshops {
namespace {

std::atomic<int> g_device{0};
std::atomic<unsigned long long> g_ignore_keys_until{0}; // The mod's own synthetic keys

struct PadState {
    DWORD packet;
    WORD buttons;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
};
using GetState = DWORD(WINAPI*)(DWORD, PadState*);

GetState pad_reader()
{
    static GetState get = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        HMODULE pad = GetModuleHandleW(L"xinput1_4.dll");
        if (!pad)
            pad = GetModuleHandleW(L"xinput1_3.dll");
        if (pad) {
            // VISE's proxy: the raw state, before any mod hides buttons from the game.
            get = reinterpret_cast<GetState>(reinterpret_cast<void*>(GetProcAddress(pad, "vise_xinput_get_raw_state")));
            if (!get)
                get = reinterpret_cast<GetState>(reinterpret_cast<void*>(GetProcAddress(pad, "XInputGetState")));
        }
    }
    return get;
}

bool pad_active()
{
    const GetState get = pad_reader();
    PadState st{};
    if (!get || get(0, &st) != 0)
        return false;
    constexpr int kDead = 9000;
    return st.buttons != 0 || st.lt > 40 || st.rt > 40 || std::abs(st.lx) > kDead || std::abs(st.ly) > kDead ||
           std::abs(st.rx) > kDead || std::abs(st.ry) > kDead;
}

bool keyboard_or_mouse_active()
{
    static POINT last{};
    POINT p{};
    bool moved = false;
    if (GetCursorPos(&p)) {
        moved = (std::abs(p.x - last.x) + std::abs(p.y - last.y)) > 6 && (last.x || last.y);
        last = p;
    }
    if (moved)
        return true;
    for (int vk = 0x08; vk <= 0xFE; ++vk) {
        if (vk >= 0x10 && vk <= 0x12)
            continue; // shift / ctrl / alt generic codes (the left/right ones are checked)
        if (GetAsyncKeyState(vk) & 0x8000)
            return true;
    }
    return false;
}

// A Sony pad (vendor 054C: DualShock 4, DualSense, Edge) among the HID devices. The game reads it through
// XInput (Steam / DS4Windows), so XInput cannot tell; the raw device list can. Checked every 3 s.
std::atomic<bool> g_playstation{false};

void check_pad_kind()
{
    static ULONGLONG at = 0;
    if (at && GetTickCount64() - at < 3000)
        return;
    at = GetTickCount64();
    UINT n = 0;
    if (GetRawInputDeviceList(nullptr, &n, sizeof(RAWINPUTDEVICELIST)) != 0 || !n || n > 512)
        return;
    RAWINPUTDEVICELIST list[512];
    n = GetRawInputDeviceList(list, &n, sizeof(RAWINPUTDEVICELIST));
    if (n == static_cast<UINT>(-1))
        return;
    bool sony = false;
    for (UINT i = 0; i < n && !sony; ++i) {
        if (list[i].dwType != RIM_TYPEHID)
            continue;
        RID_DEVICE_INFO info{};
        info.cbSize = sizeof info;
        UINT size = sizeof info;
        if (GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) == static_cast<UINT>(-1))
            continue;
        // usage page 1, usage 4 joystick / 5 gamepad
        sony = info.hid.dwVendorId == 0x054C && info.hid.usUsagePage == 1 &&
               (info.hid.usUsage == 4 || info.hid.usUsage == 5);
    }
    g_playstation = sony;
}

// The last presses (pad buttons and keys), to tell which press made the game run a purchase.
void (*g_focus_log)(const std::string&) = nullptr; // set by input_device_set_log
struct Press {
    unsigned long long at;
    char name[40];
    bool mod; // while the mod's own synthetic keys may be in flight
};
std::mutex g_trail_mutex;
Press g_trail[24];
unsigned g_trail_n = 0;

void note_press(const char* name)
{
    std::lock_guard<std::mutex> g(g_trail_mutex);
    Press& p = g_trail[g_trail_n++ % 24];
    p.at = GetTickCount64();
    std::snprintf(p.name, sizeof p.name, "%s", name);
    p.mod = GetTickCount64() < g_ignore_keys_until.load();
}

std::atomic<unsigned long long> g_confirm_at{0};
std::atomic<unsigned long long> g_trail_alive{0};
std::atomic<unsigned long long> g_focus_back_at{0}; // The click that brings the window back is no confirm
std::atomic<unsigned long long> g_vise_key_at{0};   // Last key VISE's window callback delivered
std::atomic<bool> g_vise_keys{false};               // the callback is registered

// VISE's callback has delivered a key at some point = it works (the overlay's window hook is in).
bool vise_keys_live() { return g_vise_keys.load() && g_vise_key_at.load() != 0; }

void trail_tick()
{
    g_trail_alive = GetTickCount64();
    static WORD pad_was = 0;
    static bool key_was[256] = {};
    const GetState get = pad_reader();
    PadState st{};
    WORD now = 0;
    if (get && get(0, &st) == 0)
        now = st.buttons;
    static const struct {
        WORD bit;
        const char* name;
    } kPad[] = {{0x0001, "pad up"},    {0x0002, "pad down"}, {0x0004, "pad left"}, {0x0008, "pad right"},
                {0x0010, "pad start"}, {0x0020, "pad view"}, {0x0040, "pad LS"},   {0x0080, "pad RS"},
                {0x0100, "pad LB"},    {0x0200, "pad RB"},   {0x1000, "pad A"},    {0x2000, "pad B"},
                {0x4000, "pad X"},     {0x8000, "pad Y"}};
    for (const auto& b : kPad)
        if ((now & b.bit) && !(pad_was & b.bit)) {
            note_press(b.name);
            if (b.bit == 0x1000)
                g_confirm_at = GetTickCount64();
        }
    if (now & 0x1000)
        g_confirm_at = GetTickCount64(); // held counts too (the shop may act on the release)
    pad_was = now;
    // 0.32.221 (Nico: alt-tab out, left click back in, then a purchase nobody saw): focus changes are logged, and
    // the click that brings the window back is caught too (bit 0 = pressed since the last call, between frames).
    static int fg_was = -1;
    const int fg = game_is_foreground() ? 1 : 0;
    if (fg != fg_was) {
        if (fg_was != -1)
            note_press(fg ? "focus back" : "focus lost");
        if (fg_was != -1 && g_focus_log)
            g_focus_log(fg ? "input: the game window got the focus back" : "input: the game window lost the focus");
        fg_was = fg;
        if (fg)
            g_focus_back_at = GetTickCount64();
        if (fg) {
            const bool clicked = (GetAsyncKeyState(VK_LBUTTON) & 0x8001) != 0;
            for (auto& w : key_was)
                w = false;
            if (clicked) {
                // not counted as a confirm press: the click only brings the window back
                note_press("mouse L (focus click)");
                key_was[VK_LBUTTON] = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
                if (g_focus_log)
                    g_focus_log("input: the focus came back with a left click");
            }
            return;
        }
    }
    if (!fg)
        return;
    static const struct {
        int vk;
        const char* name;
    } kKeys[] = {{VK_RETURN, "Enter"},
                 {VK_SPACE, "Space"},
                 {VK_BACK, "Backspace"},
                 {VK_ESCAPE, "Esc"},
                 {VK_LEFT, "Left"},
                 {VK_RIGHT, "Right"},
                 {VK_UP, "Up"},
                 {VK_DOWN, "Down"},
                 {'F', "F"},
                 {'E', "E"},
                 {'Q', "Q"},
                 {'R', "R"},
                 {'C', "C"},
                 {'X', "X"},
                 {VK_TAB, "Tab"},
                 {VK_LBUTTON, "mouse L"},
                 {VK_RBUTTON, "mouse R"}};
    for (const auto& k : kKeys) {
        const SHORT state = GetAsyncKeyState(k.vk);
        const bool down = (state & 0x8000) != 0;
        if ((down && !key_was[k.vk]) || (!down && (state & 1)))
            note_press(k.name);
        if ((down || (state & 1)) &&
            (k.vk == VK_LBUTTON || ((k.vk == VK_RETURN || k.vk == VK_SPACE) && !vise_keys_live())))
            g_confirm_at = GetTickCount64();
        key_was[k.vk] = down;
    }
}

} // namespace

bool game_is_foreground()
{
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    return w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId();
}

void input_device_press_tick() { trail_tick(); }
void input_device_set_log(void (*log)(const std::string&)) { g_focus_log = log; }

// low-level keyboard and mouse hooks on a thread of their own. They see every press Windows hands out,
// also short clicks between two frames and the click that brings the window back (polling with GetAsyncKeyState
// missed presses: 2026-12-13 06:29:55 a purchase whose press the mod did not see, so the guard refused it).
namespace {
HANDLE g_hook_thread = nullptr;
DWORD g_hook_thread_id = 0;

LRESULT CALLBACK ll_keyboard(int code, WPARAM w, LPARAM l)
{
    if (code == HC_ACTION && (w == WM_KEYDOWN || w == WM_SYSKEYDOWN)) {
        const auto* k = reinterpret_cast<const KBDLLHOOKSTRUCT*>(l);
        if ((k->vkCode == VK_RETURN || k->vkCode == VK_SPACE) && !(k->flags & LLKHF_INJECTED) && game_is_foreground() &&
            !vise_keys_live()) {
            note_press(k->vkCode == VK_RETURN ? "Enter (hook)" : "Space (hook)");
            g_confirm_at = GetTickCount64();
        }
    }
    return CallNextHookEx(nullptr, code, w, l);
}

LRESULT CALLBACK ll_mouse(int code, WPARAM w, LPARAM l)
{
    if (code == HC_ACTION && w == WM_LBUTTONDOWN) {
        const auto* m = reinterpret_cast<const MSLLHOOKSTRUCT*>(l);
        if (!(m->flags & LLMHF_INJECTED)) {
            if (game_is_foreground()) {
                note_press("mouse L (hook)");
                g_confirm_at = GetTickCount64();
            } else {
                note_press("mouse L, other window in front");
            }
        }
    }
    return CallNextHookEx(nullptr, code, w, l);
}

DWORD WINAPI hook_thread(void*)
{
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&ll_mouse), &self);
    HHOOK kb = SetWindowsHookExW(WH_KEYBOARD_LL, ll_keyboard, self, 0);
    HHOOK ms = SetWindowsHookExW(WH_MOUSE_LL, ll_mouse, self, 0);
    if (g_focus_log)
        g_focus_log(std::string("input: low-level hooks ") + (kb ? "keyboard on" : "keyboard FAILED") + ", " +
                    (ms ? "mouse on" : "mouse FAILED"));
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    }
    if (kb)
        UnhookWindowsHookEx(kb);
    if (ms)
        UnhookWindowsHookEx(ms);
    return 0;
}
} // namespace

void input_device_start_hooks()
{
    if (g_hook_thread)
        return;
    g_hook_thread = CreateThread(nullptr, 0, hook_thread, nullptr, 0, &g_hook_thread_id);
}

void input_device_stop_hooks()
{
    if (!g_hook_thread)
        return;
    PostThreadMessageW(g_hook_thread_id, WM_QUIT, 0, 0);
    WaitForSingleObject(g_hook_thread, 2000);
    CloseHandle(g_hook_thread);
    g_hook_thread = nullptr;
}

// VISE 0.5.0's game-window key callback. Runs on the window thread: no natives, only the trail.
namespace {
vise_handle_t g_key_handle{};

void VISE_CALL on_vise_key(void*, uint32_t vk, int32_t down, uint32_t mods)
{
    if (!down || (mods & VISE_KEY_MOD_REPEAT))
        return;
    const bool first = g_vise_key_at.exchange(GetTickCount64()) == 0;
    if (first && g_focus_log)
        g_focus_log("input: VISE delivers the game window's keys (register_key); keyboard presses come from there now");
    static const struct {
        uint32_t vk;
        const char* name;
    } kNames[] = {{VK_RETURN, "Enter (game window)"},
                  {VK_SPACE, "Space (game window)"},
                  {VK_BACK, "Backspace"},
                  {VK_ESCAPE, "Esc"},
                  {VK_LEFT, "Left"},
                  {VK_RIGHT, "Right"},
                  {VK_UP, "Up"},
                  {VK_DOWN, "Down"},
                  {'F', "F"},
                  {'E', "E"},
                  {'Q', "Q"},
                  {'R', "R"},
                  {'C', "C"},
                  {'X', "X"},
                  {VK_TAB, "Tab"}};
    for (const auto& k : kNames)
        if (k.vk == vk) {
            // the mod's own synthetic keys (arrows, Insert) arrive here too: note_press marks them "mod key time"
            if (vk == VK_RETURN || vk == VK_SPACE) {
                note_press(k.name);
                g_confirm_at = GetTickCount64();
            }
            return;
        }
}
} // namespace

void input_device_attach_vise(const vise_host_api_v1* host)
{
    if (!host || g_vise_keys)
        return;
    const vise::Host h(host);
    const vise_status_t st = h.register_key(&on_vise_key, nullptr, &g_key_handle);
    g_vise_keys = st == VISE_OK;
    if (g_focus_log)
        g_focus_log(st == VISE_OK
                        ? "input: VISE key callback registered (keys arrive once VISE's overlay hooks the window)"
                        : std::string("input: VISE key callback not available (") + vise_status_name(st) +
                              "), low-level keyboard hook stays");
}

void input_device_detach_vise(const vise_host_api_v1* host)
{
    if (!host || !g_vise_keys.exchange(false))
        return;
    vise::Host(host).unregister_key(g_key_handle);
    g_key_handle = {};
}

// The game's own view of a confirm press. Group 0 (player) and 2 (frontend), the accept controls; joaat of
// the control names (VISE's vise-menu uses the same: joaat("INPUT_GAME_MENU_UP") = 911CB09E is what the game's
// scripts ask for). A press within 600 ms after the focus came back is logged but not counted.
void input_device_game_tick(const vise_host_api_v1* host)
{
    if (!host)
        return;
    const vise::Host h(host);
    static uint64_t pressed_fn = 0;
    static bool tried = false;
    if (!tried) {
        tried = true;
        if (h.resolve_native_name("PAD::IS_CONTROL_PRESSED", &pressed_fn) != VISE_OK)
            pressed_fn = 0;
        if (g_focus_log)
            g_focus_log(pressed_fn
                            ? "input: the game's own accept controls are read each tick (any device)"
                            : "input: PAD::IS_CONTROL_PRESSED not found, the game's accept controls are not read");
    }
    if (!pressed_fn)
        return;
    static const struct {
        uint32_t hash;
        const char* name;
    } kAccept[] = {
        {0x43DBF61Fu, "game: menu accept"},     // INPUT_GAME_MENU_ACCEPT
        {0xC7B5340Au, "game: frontend accept"}, // INPUT_FRONTEND_ACCEPT
        {0x9D2AEA88u, "game: cursor accept"},   // INPUT_CURSOR_ACCEPT
    };
    static bool was[3] = {};
    const unsigned long long now = GetTickCount64();
    for (int i = 0; i < 3; ++i) {
        bool down = false;
        for (const int32_t group : {2, 0}) {
            vise::NativeCall c;
            c.push_i32(group);
            c.push_u32(kAccept[i].hash);
            if (h.invoke_native(pressed_fn, c) == VISE_OK && (c.return_u64() & 0xFF) != 0) {
                down = true;
                break;
            }
        }
        if (down) {
            const bool focus_click = now - g_focus_back_at.load() < 600;
            if (!was[i])
                note_press(focus_click ? (i == 2 ? "game: cursor accept (focus click)" : "game: accept (focus click)")
                                       : kAccept[i].name);
            if (!focus_click && game_is_foreground())
                g_confirm_at = now; // held counts too (the shop may act on the release)
        }
        was[i] = down;
    }
}

long long input_device_ms_since_confirm()
{
    const unsigned long long now = GetTickCount64();
    if (now - g_trail_alive.load() > 1000)
        return -1; // nobody reads the presses: unknown
    const unsigned long long at = g_confirm_at.load();
    return at ? static_cast<long long>(now - at) : 1LL << 40;
}

void input_device_tick()
{
    static unsigned n = 0;
    if (pad_active()) {
        g_device = 1;
        check_pad_kind();
    } else if ((++n & 1) == 0 && game_is_foreground() && GetTickCount64() >= g_ignore_keys_until.load() &&
               keyboard_or_mouse_active())
        g_device = 0;
}

InputDevice last_input_device()
{
    return g_device.load(std::memory_order_relaxed) ? InputDevice::Controller : InputDevice::Keyboard;
}

void input_device_ignore_keys(unsigned ms) { g_ignore_keys_until = GetTickCount64() + ms; }

std::string input_device_recent(unsigned ms)
{
    std::lock_guard<std::mutex> g(g_trail_mutex);
    const unsigned long long now = GetTickCount64();
    std::string out;
    const unsigned n = g_trail_n < 24 ? g_trail_n : 24;
    for (unsigned i = g_trail_n - n; i < g_trail_n; ++i) {
        const Press& p = g_trail[i % 24];
        if (now - p.at > ms)
            continue;
        char part[80];
        std::snprintf(part, sizeof part, "%s%s %.1f s ago%s", out.empty() ? "" : ", ", p.name, (now - p.at) / 1000.0,
                      p.mod ? " (mod key time)" : "");
        out += part;
    }
    return out.empty() ? std::string("none") : out;
}

PadKind last_pad_kind() { return g_playstation.load(std::memory_order_relaxed) ? PadKind::PlayStation : PadKind::Xbox; }

} // namespace extshops
