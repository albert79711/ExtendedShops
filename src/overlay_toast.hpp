// ExtendedShops - a small message of the mod's own over the game's window (0.32.18).
//
// The game hides its message cards while a shop's menu is open, and its hint box there takes the accept key. This
// is a small see-through window of the mod's own, laid over the top right of the game's window for a few seconds:
// the mod's logo, its name and one line, in the dark look of the game's cards. It takes no input (clicks go
// through) and never takes the focus. Same idea as HereWeGoAgain's message window.
#pragma once

#include <string>

namespace extshops {

// `logo_file`: the mod's logo.png (may be missing: no picture then). `corner`: 0 top right, 1 top left,
// 2 bottom right, 3 bottom left.
void overlay_start(const std::wstring& logo_file, int corner);
void overlay_stop();
// Any thread; false when the window is not there.
// Whether the window is there (shown messages then cover nothing and take no keys).
bool overlay_ready();
// `key` (optional): the setting the message is about; a newer message with the same key replaces the shown one
// at once. Up to four messages show at a time, stacked from the corner.
bool overlay_show(const std::string& title, const std::string& line, float seconds, const std::string& key = {});
// A list ('\n' between entries) in a smaller font, for `seconds`; queued like any message.
bool overlay_show_list(const std::string& title, const std::string& lines, float seconds);
// 0.32.47: the debug panel, a window of its own at the right edge below the messages; stays (refreshed by calling
// again) until overlay_panel_hide. Shown only while the game is in front.
bool overlay_panel(const std::string& title, const std::string& lines);
// 0.32.171: one window in the middle of the screen, up until overlay_center_hide (text after '\x01' in red)
bool overlay_center(const std::string& title, const std::string& line);
void overlay_center_hide();
void overlay_panel_hide();
// The random look's panel (left side, middle), until called with an empty title. `text`: lines with '\n'.
bool overlay_side_panel(const std::string& title, const std::string& text);
// 0.32.141: the logo small in the bottom right corner (random look panel hidden, for screenshots).
void overlay_logo_mark(bool show);
// 0.32.137: the corner of the messages (0 top right, 1 top left, 2 bottom right, 3 bottom left), from the mod's menu.
void overlay_set_corner(int corner);
// 0.32.270: the mouse on the side panel. Rows written as "[<sel><type>|label|value|index" can be clicked.
// Called on the mouse hook's thread: ev 0 = the mouse is over row `idx` (part -1 / +1 = its left / right arrow),
// 1 = left click on it, 3 = wheel (`wheel` notches, + = up). nullptr = the panel takes no mouse.
using OverlaySideMouse = void (*)(int ev, int idx, int part, int wheel);
void overlay_side_panel_mouse(OverlaySideMouse fn);

} // namespace extshops
