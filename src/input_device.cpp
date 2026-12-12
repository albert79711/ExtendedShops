#include "input_device.hpp"

#include <windows.h>

#include <atomic>
#include <cstdlib>

namespace extshops {
namespace {

std::atomic<int> g_device{0};
std::atomic<unsigned long long> g_ignore_keys_until{0}; // 0.32.138: the mod's own synthetic keys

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

// 0.32.126: a Sony pad (vendor 054C: DualShock 4, DualSense, Edge) among the HID devices. The game reads it through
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
        sony = info.hid.dwVendorId == 0x054C && info.hid.usUsagePage == 1 && (info.hid.usUsage == 4 || info.hid.usUsage == 5);
    }
    g_playstation = sony;
}

} // namespace

bool game_is_foreground()
{
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    return w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId();
}

void input_device_tick()
{
    static unsigned n = 0;
    if (pad_active()) {
        g_device = 1;
        check_pad_kind();
    }
    else if ((++n & 1) == 0 && game_is_foreground() && GetTickCount64() >= g_ignore_keys_until.load() &&
             keyboard_or_mouse_active())
        g_device = 0;
}

InputDevice last_input_device()
{
    return g_device.load(std::memory_order_relaxed) ? InputDevice::Controller : InputDevice::Keyboard;
}

void input_device_ignore_keys(unsigned ms)
{
    g_ignore_keys_until = GetTickCount64() + ms;
}

PadKind last_pad_kind()
{
    return g_playstation.load(std::memory_order_relaxed) ? PadKind::PlayStation : PadKind::Xbox;
}

const char* pad_confirm_key()
{
    return last_pad_kind() == PadKind::PlayStation ? "\xE2\x9C\x95" : "A"; // cross / A
}

} // namespace extshops
