// ExtendedShops - which input the player used last: keyboard / mouse or controller (0.32.117, Nico 2026-12-12:
// panels show only the keys of the device in use, switching live). Shared by the tattoo camera and random look panels.
#pragma once

#include <string>

struct vise_host_api_v1;

namespace extshops {

enum class InputDevice { Keyboard = 0, Controller = 1 };

// Polls keyboard, mouse and pad 0 (cheap; call it every tick, any thread that ticks).
void input_device_tick();
// 0.32.177 (Nico 18:37: T typed in another program moved his cursor): true only while a window of the game's own
// process is the foreground window. Every key read (GetAsyncKeyState) and every synthetic key (SendInput) of the
// mod must check this first.
bool game_is_foreground();
// 0.32.195: the presses of the last ms milliseconds (pad buttons, shop keys), oldest first, for the log.
std::string input_device_recent(unsigned ms);
// 0.32.209: read the presses (called every 4 ms from the random look pad thread).
void input_device_press_tick();
void input_device_start_hooks(); // 0.32.222: low-level keyboard/mouse hooks (own thread)
void input_device_stop_hooks();
void input_device_set_log(void (*log)(const std::string&)); // 0.32.221: focus changes
// 0.32.223 (VISE 0.5.0): keys from VISE's game-window callback (register_key, ABI 1.4; only the keys the game window
// really gets, needs VISE's DX12 overlay). While it delivers, the low-level keyboard hook is not used for presses.
void input_device_attach_vise(const vise_host_api_v1* host);
void input_device_detach_vise(const vise_host_api_v1* host);
// 0.32.223: what the GAME sees as a confirm (PAD::IS_CONTROL_PRESSED on the menu/frontend/cursor accept controls),
// whatever device it came from (XInput, SDL3 PlayStation pads under Vodka/LarpCity, keyboard turned into a pad by
// the runner). Call from the script tick.
void input_device_game_tick(const vise_host_api_v1* host);
// Milliseconds since the last confirm press (pad A, Enter, Space, left mouse button; held counts), -1 = not known.
long long input_device_ms_since_confirm();
// The device used last (keyboard until a pad is touched).
InputDevice last_input_device();
// 0.32.138: the tattoo camera's tile hop sends synthetic arrow keys; they must not switch the panels to keyboard.
void input_device_ignore_keys(unsigned ms);
// 0.32.125 (Nico: PlayStation symbols on a PlayStation pad): true when the pad symbols should be PlayStation's.
// Neither the game (an Xbox build, Xbox prompts) nor LarpCity / Vodka have a setting for it, so: [Random]
// pad_symbols = auto (a Sony pad, USB vendor 054C, is plugged in) | xbox | playstation. Implemented in pad_type.cpp.
bool playstation_pad();
void set_pad_symbols(int mode); // 0 auto, 1 xbox, 2 playstation

// 0.32.126: which controller (a Sony pad among the HID devices = PlayStation, else Xbox). Key names for panels:
// PlayStation: cross / circle / square / triangle, L1/R1, L3/R3; Xbox: A/B/X/Y, LB/RB, LS/RS (R3 is fine for both).
enum class PadKind { Xbox = 0, PlayStation = 1 };
PadKind last_pad_kind();
const char* pad_confirm_key(); // "A" or the cross sign (UTF-8)

} // namespace extshops
