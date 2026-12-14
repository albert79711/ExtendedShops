#include "overlay_toast.hpp"
#include "text.hpp"

#include "mod_picture.hpp"
#include "mod_gui.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <deque>
#include <map>
#include <mutex>
#include <utility>
#include <vector>

namespace extshops {

namespace {

constexpr UINT kShow = WM_APP + 0x51; // lParam = new Text
constexpr UINT_PTR kHideTimer = 1, kFadeTimer = 2;
constexpr BYTE kPanelAlpha = 228;
constexpr COLORREF kPanel = RGB(20, 20, 21); // 0.32.238: the installer's page colour (#141415)
constexpr COLORREF kTitle = RGB(255, 255, 255);
constexpr COLORREF kLine = RGB(205, 205, 210);
constexpr COLORREF kAccent = RGB(232, 74, 160); // the pink of the game's menus

struct Text {
    std::wstring title, line, key;
    UINT ms;
    ULONGLONG at = 0; // when it was asked for
    bool list = false; // a list (worn_styles.cpp): one entry per line, smaller font, no wrapping
    bool big = false;  // 0.32.171: the centered window (bigger text, wider)
    bool first = false; // the start message: goes up before everything that waits (0.32.356)
};
// 0.32.356 (Nico): at game start the "loaded" message comes first. While this is set, messages only wait; the start
// message (first) opens it.
std::atomic<bool> g_hold{false};
bool g_first_came = false; // UI thread: the start message arrived (it may have been dropped as a repeat)
constexpr COLORREF kWarn = RGB(255, 92, 92); // 0.32.171: the part of a line after '\x01', on its own line
constexpr UINT_PTR kWaitTimer = 3;      // looks every 200 ms whether the next waiting message can be shown
constexpr ULONGLONG kMostWaitMs = 60000; // a message that could not be shown for this long is dropped
std::deque<Text*> g_waiting;            // UI thread only
constexpr ULONGLONG kCooldownMs = 10000;   // 0.32.43: the same message at most every 10 s (Nico: a small cooldown)
std::map<std::wstring, ULONGLONG> g_last_shown; // title + line -> when it went up

bool game_in_front()
{
    DWORD front = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &front);
    return front == GetCurrentProcessId();
}

// 0.32.351 (Nico): while the mod's own menu or the random look panel is up, no messages (conversion progress
// and the like) are drawn over them. They wait like behind another program, and old ones are dropped.
std::atomic<bool> g_side_up{false};
bool messages_quiet()
{
    return gui_is_open() || g_side_up.load();
}

HANDLE g_thread = nullptr;
std::atomic<DWORD> g_thread_id{0};
HWND g_window = nullptr; // the first slot's window (ready test)
RECT g_area{};
std::wstring g_logo_file;
int g_corner = 0;
std::vector<uint8_t> g_logo; // RGBA, g_logo_size square
uint32_t g_logo_size = 0;
HBITMAP g_bitmap = nullptr; // build()'s result
SIZE g_size{};

// 0.32.43: up to four messages at once, stacked from the corner (Nico); one window each.
struct Slot {
    HWND window = nullptr;
    HBITMAP bitmap = nullptr;
    SIZE size{};
    POINT place{};
    int fade = 0, step = 0; // constant alpha 0..255; + fading in, - fading out
    bool visible = false;
    ULONGLONG since = 0;    // when it went up (stack order)
    std::wstring title, line, key;
};
constexpr int kSlots = 4;
Slot g_slots[kSlots];

// The largest visible window of this process is the game's.
BOOL CALLBACK find_game_window(HWND h, LPARAM lp)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_LAYERED)
        return TRUE;
    RECT r;
    GetWindowRect(h, &r);
    auto* best = reinterpret_cast<std::pair<HWND, long>*>(lp);
    const long area = (r.right - r.left) * (r.bottom - r.top);
    if (area > best->second)
        *best = {h, area};
    return TRUE;
}


// Draws the card into a 32-bit picture with alpha: a dark panel with round corners, a pink bar, the logo, the
// mod's name and the line.
void build(const Text& t)
{
    std::pair<HWND, long> game{nullptr, 0};
    EnumWindows(find_game_window, reinterpret_cast<LPARAM>(&game));
    RECT area{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (game.first) {
        GetClientRect(game.first, &area);
        MapWindowPoints(game.first, nullptr, reinterpret_cast<POINT*>(&area), 2);
    }
    const int screen_h = std::max(360L, area.bottom - area.top);
    const int screen_w = std::max(640L, area.right - area.left);
    const int unit = screen_h / 108; // 10 at 1080p
    const int pad = unit + unit / 2;
    const int logo = unit * 6;
    const int fs = t.big ? 14 : 10; // font scale in tenths
    HFONT title_font = CreateFontW(-(unit * 21 * fs / 100), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                   ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT line_font = CreateFontW(-(t.list ? unit * 15 / 10 : unit * 19 * fs / 100), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                  ANTIALIASED_QUALITY, 0, L"Segoe UI");

    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    // Measure: the line wraps at about a quarter of the screen's width.
    const int max_text = t.list ? std::max(unit * 40, screen_w * 9 / 20)
                                : (t.big ? std::max(unit * 50, screen_w * 2 / 5) : std::max(unit * 26, screen_w / 4));
    // 0.32.171: text after '\x01' is a warning: its own line(s), red
    std::wstring main_line = t.line, warn_line;
    if (const size_t cut = t.line.find(L'\x01'); cut != std::wstring::npos) {
        main_line = t.line.substr(0, cut);
        warn_line = t.line.substr(cut + 1);
    }
    const UINT line_flags = t.list ? DT_NOPREFIX | DT_EXPANDTABS | DT_END_ELLIPSIS : DT_WORDBREAK | DT_NOPREFIX;
    HGDIOBJ old_font = SelectObject(mem, title_font);
    RECT title_r{0, 0, max_text, 0};
    DrawTextW(mem, t.title.c_str(), -1, &title_r, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(mem, line_font);
    RECT line_r{0, 0, max_text, 0};
    DrawTextW(mem, main_line.c_str(), -1, &line_r, DT_CALCRECT | line_flags);
    line_r.right = std::min<LONG>(line_r.right, max_text);
    line_r.bottom = std::min<LONG>(line_r.bottom, screen_h * 3 / 4);
    RECT warn_r{0, 0, 0, 0};
    if (!warn_line.empty()) {
        warn_r = {0, 0, max_text, 0};
        DrawTextW(mem, warn_line.c_str(), -1, &warn_r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        warn_r.right = std::min<LONG>(warn_r.right, max_text);
    }
    const int warn_gap = warn_line.empty() ? 0 : unit / 2;
    const int text_w = std::max({title_r.right, line_r.right, warn_r.right});
    const int text_h = title_r.bottom + unit / 3 + line_r.bottom + warn_gap + warn_r.bottom;
    const int has_logo = g_logo_size ? 1 : 0;
    const int w = unit / 2 + pad + (has_logo ? logo + pad : 0) + text_w + pad + unit;
    const int h = std::max(logo, text_h) + 2 * pad;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp) {
        SelectObject(mem, old_font);
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        DeleteObject(title_font);
        DeleteObject(line_font);
        return;
    }
    HGDIOBJ old_bmp = SelectObject(mem, bmp);
    RECT all{0, 0, w, h};
    HBRUSH panel = CreateSolidBrush(kPanel);
    FillRect(mem, &all, panel);
    DeleteObject(panel);
    RECT bar{0, 0, unit / 2, h};
    HBRUSH accent = CreateSolidBrush(kAccent);
    FillRect(mem, &bar, accent);
    DeleteObject(accent);
    SetBkMode(mem, TRANSPARENT);
    const int text_x = unit / 2 + pad + (has_logo ? logo + pad : 0);
    const int text_y = t.list ? pad : (h - text_h) / 2;
    SelectObject(mem, title_font);
    SetTextColor(mem, kTitle);
    RECT tr{text_x, text_y, text_x + text_w, text_y + title_r.bottom};
    DrawTextW(mem, t.title.c_str(), -1, &tr, DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(mem, line_font);
    SetTextColor(mem, kLine);
    RECT lr{text_x, tr.bottom + unit / 3, text_x + text_w, tr.bottom + unit / 3 + line_r.bottom};
    DrawTextW(mem, main_line.c_str(), -1, &lr, line_flags);
    if (!warn_line.empty()) {
        SetTextColor(mem, kWarn);
        RECT wr{text_x, lr.bottom + warn_gap, text_x + text_w, h};
        DrawTextW(mem, warn_line.c_str(), -1, &wr, DT_WORDBREAK | DT_NOPREFIX);
    }
    GdiFlush();

    // The logo, scaled to its square by nearest pixel, laid over the panel.
    auto* px = static_cast<uint8_t*>(bits); // BGRA
    if (has_logo) {
        const int lx = unit / 2 + pad, ly = t.list ? pad : (h - logo) / 2;
        for (int y = 0; y < logo; ++y)
            for (int x = 0; x < logo; ++x) {
                const uint8_t* s = &g_logo[(static_cast<size_t>(y * g_logo_size / logo) * g_logo_size +
                                            static_cast<size_t>(x * g_logo_size / logo)) * 4];
                uint8_t* d = &px[(static_cast<size_t>(ly + y) * w + lx + x) * 4];
                const int a = s[3];
                d[0] = static_cast<uint8_t>((s[2] * a + d[0] * (255 - a)) / 255);
                d[1] = static_cast<uint8_t>((s[1] * a + d[1] * (255 - a)) / 255);
                d[2] = static_cast<uint8_t>((s[0] * a + d[2] * (255 - a)) / 255);
            }
    }
    // Alpha: the panel see-through a little, round corners cut out; colours premultiplied.
    const int r = unit;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            int a = kPanelAlpha;
            const int cx = x < r ? r - x : (x >= w - r ? x - (w - r - 1) : 0);
            const int cy = y < r ? r - y : (y >= h - r ? y - (h - r - 1) : 0);
            if (cx && cy && cx * cx + cy * cy > r * r)
                a = 0;
            uint8_t* d = &px[(static_cast<size_t>(y) * w + x) * 4];
            d[0] = static_cast<uint8_t>(d[0] * a / 255);
            d[1] = static_cast<uint8_t>(d[1] * a / 255);
            d[2] = static_cast<uint8_t>(d[2] * a / 255);
            d[3] = static_cast<uint8_t>(a);
        }
    SelectObject(mem, old_bmp);
    SelectObject(mem, old_font);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    DeleteObject(title_font);
    DeleteObject(line_font);

    g_bitmap = bmp; // taken over by the slot that shows it
    g_size = {w, h};
    g_area = area;
}

void push(Slot& sl)
{
    if (!sl.bitmap || !sl.window)
        return;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, sl.bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, static_cast<BYTE>(sl.fade), AC_SRC_ALPHA};
    UpdateLayeredWindow(sl.window, screen, &sl.place, &sl.size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

// The shown messages stacked from the corner, oldest nearest to it.
void layout()
{
    const RECT area = g_area;
    const int screen_h = std::max(360L, area.bottom - area.top);
    const int screen_w = std::max(640L, area.right - area.left);
    const int margin_x = screen_w / 40, margin_y = screen_h / 14, gap = screen_h / 140;
    const bool right = g_corner == 0 || g_corner == 2, bottom = g_corner >= 2;
    std::vector<Slot*> order;
    for (Slot& sl : g_slots)
        if (sl.visible)
            order.push_back(&sl);
    std::sort(order.begin(), order.end(), [](const Slot* a, const Slot* b) { return a->since < b->since; });
    int offset = 0;
    for (Slot* sl : order) {
        sl->place = {right ? area.right - margin_x - sl->size.cx : area.left + margin_x,
                     bottom ? area.bottom - margin_y - offset - sl->size.cy : area.top + margin_y + offset};
        offset += sl->size.cy + gap;
        push(*sl);
    }
}

void hide(Slot& sl)
{
    KillTimer(sl.window, kHideTimer);
    KillTimer(sl.window, kFadeTimer);
    sl.fade = 0;
    push(sl);
    ShowWindow(sl.window, SW_HIDE);
    sl.visible = false;
    sl.key.clear();
}

// Puts `t` into `sl` (a free slot, or the one showing the same setting: replaced at once).
void show_in(Slot& sl, const Text& t, bool replace)
{
    build(t);
    if (!g_bitmap)
        return;
    if (sl.bitmap)
        DeleteObject(sl.bitmap);
    sl.bitmap = g_bitmap;
    g_bitmap = nullptr;
    sl.size = g_size;
    sl.title = t.title;
    sl.line = t.line;
    sl.key = t.key;
    const bool was = replace && sl.visible;
    if (!was) {
        sl.since = GetTickCount64();
        sl.fade = 0;
    }
    sl.visible = true;
    if (!was || sl.step < 0) {
        sl.step = 40;
        SetTimer(sl.window, kFadeTimer, 16, nullptr);
    }
    layout();
    SetWindowPos(sl.window, HWND_TOPMOST, sl.place.x, sl.place.y, sl.size.cx, sl.size.cy, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    SetTimer(sl.window, kHideTimer, t.ms, nullptr);
    g_last_shown[t.title + L"\n" + t.line] = GetTickCount64();
    if (g_last_shown.size() > 200)
        g_last_shown.clear();
}

Slot* slot_of(HWND h)
{
    for (Slot& sl : g_slots)
        if (sl.window == h)
            return &sl;
    return nullptr;
}

void wait_tick()
{
    // Only over the game: while another program is in front, messages wait (and the ones up are hidden).
    const bool front = game_in_front() && !messages_quiet();
    if (!front)
        for (Slot& sl : g_slots)
            if (sl.visible)
                hide(sl);
    const ULONGLONG now = GetTickCount64();
    static bool held = false;
    if (g_hold.load()) {
        held = true;
        auto it = std::find_if(g_waiting.begin(), g_waiting.end(), [](const Text* t) { return t->first; });
        if (it == g_waiting.end() && !g_first_came)
            return; // everything waits for the start message
        if (it != g_waiting.end()) {
            Text* t = *it;
            g_waiting.erase(it);
            g_waiting.push_front(t);
        }
        g_hold = false;
    }
    if (held) { // the wait behind the start message does not count as waiting too long
        held = false;
        for (Text* t : g_waiting)
            t->at = now;
    }
    while (!g_waiting.empty() && now - g_waiting.front()->at > kMostWaitMs) {
        delete g_waiting.front();
        g_waiting.pop_front();
    }
    while (front && !g_waiting.empty()) {
        Text* t = g_waiting.front();
        Slot* target = nullptr;
        bool replace = false;
        for (Slot& sl : g_slots)
            if (sl.visible && !t->key.empty() && sl.key == t->key) {
                target = &sl;
                replace = true;
            }
        for (Slot& sl : g_slots)
            if (!target && !sl.visible)
                target = &sl;
        if (!target)
            break; // all four in use: waits for one to go
        g_waiting.pop_front();
        show_in(*target, *t, replace);
        delete t;
    }
}

// ---- 0.32.47: the worn-styles debug panel, a window of its own (right edge, below the message stack) ----
constexpr UINT kPanelMsg = WM_APP + 0x52; // lParam = new Text for the panel, 0 = hide it
HWND g_panel_window = nullptr;
HBITMAP g_panel_bitmap = nullptr;
SIZE g_panel_size{};
POINT g_panel_place{};
bool g_panel_on = false; // asked for (shown while the game is in front)

void push_panel(bool show)
{
    if (!g_panel_window)
        return;
    if (!show || !g_panel_bitmap) {
        ShowWindow(g_panel_window, SW_HIDE);
        return;
    }
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, g_panel_bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_panel_window, screen, &g_panel_place, &g_panel_size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    SetWindowPos(g_panel_window, HWND_TOPMOST, g_panel_place.x, g_panel_place.y, g_panel_size.cx, g_panel_size.cy,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void build_panel(const Text& t)
{
    build(t);
    if (!g_bitmap)
        return;
    if (g_panel_bitmap)
        DeleteObject(g_panel_bitmap);
    g_panel_bitmap = g_bitmap;
    g_bitmap = nullptr;
    g_panel_size = g_size;
    // Right edge, from 45 % down (the messages stack from the top right; the random-look panel is left middle).
    const RECT area = g_area;
    const int screen_h = std::max(360L, area.bottom - area.top);
    const int screen_w = std::max(640L, area.right - area.left);
    const int top = std::max<int>(screen_h / 14, std::min<int>(screen_h * 45 / 100, screen_h * 95 / 100 - g_size.cy));
    g_panel_place = {area.right - screen_w / 40 - g_size.cx, area.top + top};
}

// ---- 0.32.171: one centered window (Nico: the restart hint must not go by itself) ----
constexpr UINT kCenterMsg = WM_APP + 0x55; // lParam = new Text, 0 = hide
HWND g_center_window = nullptr;
HBITMAP g_center_bitmap = nullptr;
SIZE g_center_size{};
POINT g_center_place{};
bool g_center_on = false;
void push_center(bool show)
{
    if (!g_center_window)
        return;
    if (!show || !g_center_bitmap) {
        ShowWindow(g_center_window, SW_HIDE);
        return;
    }
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, g_center_bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_center_window, screen, &g_center_place, &g_center_size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    SetWindowPos(g_center_window, HWND_TOPMOST, g_center_place.x, g_center_place.y, g_center_size.cx, g_center_size.cy,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
void build_center(const Text& t)
{
    build(t);
    if (!g_bitmap)
        return;
    if (g_center_bitmap)
        DeleteObject(g_center_bitmap);
    g_center_bitmap = g_bitmap;
    g_bitmap = nullptr;
    g_center_size = g_size;
    const RECT area = g_area;
    g_center_place = {area.left + (area.right - area.left - g_size.cx) / 2, area.top + (area.bottom - area.top - g_size.cy) / 2};
}

void panel_tick()
{
    if (g_center_window) {
        const bool want_c = g_center_on && game_in_front() && !messages_quiet();
        if ((IsWindowVisible(g_center_window) != FALSE) != want_c)
            push_center(want_c);
    }
    if (!g_panel_window)
        return;
    const bool want = g_panel_on && game_in_front();
    if ((IsWindowVisible(g_panel_window) != FALSE) != want)
        push_panel(want);
}

// ---- 0.32.45/0.32.53: the random look's panel (settings and buttons), left side, middle ----
constexpr UINT kSideMsg = WM_APP + 0x53; // lParam = new std::pair<title, text> (empty title: hide)
HWND g_side_window = nullptr;
HBITMAP g_side_bitmap = nullptr;
SIZE g_side_size{};
POINT g_side_place{};
std::wstring g_side_title, g_side_text; // UI thread only

void side_push(bool show)
{
    if (!g_side_window)
        return;
    if (!show || !g_side_bitmap) {
        ShowWindow(g_side_window, SW_HIDE);
        return;
    }
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, g_side_bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_side_window, screen, &g_side_place, &g_side_size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    SetWindowPos(g_side_window, HWND_TOPMOST, g_side_place.x, g_side_place.y, g_side_size.cx, g_side_size.cy,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

// 0.32.58: the panel is drawn from a small markup, one entry per line (Nico: the panel can look better):
//   ~+text / ~-text  status line with a green / grey dot      =TEXT     small section label
//   ^text            the big current value                    *i|a|b|c  chips, chip i lit
//   >KEY|label       a key cap and what it does               -         a thin separator line
//   anything else    a plain line
std::vector<std::wstring> split(const std::wstring& s, wchar_t sep)
{
    std::vector<std::wstring> out(1);
    for (wchar_t c : s) {
        if (c == sep)
            out.emplace_back();
        else
            out.back() += c;
    }
    return out;
}

void side_build()
{
    if (g_side_title.empty())
        return;
    std::pair<HWND, long> game{nullptr, 0};
    EnumWindows(find_game_window, reinterpret_cast<LPARAM>(&game));
    RECT area{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (game.first) {
        GetClientRect(game.first, &area);
        MapWindowPoints(game.first, nullptr, reinterpret_cast<POINT*>(&area), 2);
    }
    const int screen_h = std::max(360L, area.bottom - area.top), screen_w = std::max(640L, area.right - area.left);
    const int u = std::max(4, screen_h / 108); // 10 at 1080p
    // 0.32.238 (Nico: look like the installer): no pink side bar any more; graphite surfaces, one pink accent
    const int pad = u * 2, bar_w = 0, logo = u * 5;
    auto font = [&](int tenths, int weight) {
        return CreateFontW(-(u * tenths / 10), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    };
    HFONT f_title = font(20, FW_SEMIBOLD), f_status = font(13, FW_NORMAL), f_label = font(12, FW_NORMAL),
          f_big = font(22, FW_SEMIBOLD), f_chip = font(13, FW_NORMAL), f_key = font(13, FW_SEMIBOLD), f_line = font(14, FW_NORMAL),
          f_group = font(14, FW_SEMIBOLD), f_arrow = font(19, FW_SEMIBOLD);
    // the installer's palette (Tailwind zinc steps + pink-600)
    constexpr COLORREF kDim = RGB(133, 133, 139), kText2 = RGB(161, 161, 166), kChipLine = RGB(63, 63, 70),
                       kKeyBg = RGB(35, 35, 37), kRaised = RGB(35, 35, 37), kCard = RGB(25, 25, 27),
                       kGreen = RGB(76, 195, 138), kSep = RGB(38, 38, 40), kText = RGB(237, 237, 237);
    const std::vector<std::wstring> lines = split(g_side_text, L'\n');

    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    SetBkMode(mem, TRANSPARENT);
    auto measure = [&](HFONT f, const std::wstring& t) {
        SelectObject(mem, f);
        SIZE sz{};
        GetTextExtentPoint32W(mem, t.c_str(), static_cast<int>(t.size()), &sz);
        return sz;
    };
    auto text_at = [&](HFONT f, COLORREF c, int x, int y, const std::wstring& t) {
        SelectObject(mem, f);
        SetTextColor(mem, c);
        TextOutW(mem, x, y, t.c_str(), static_cast<int>(t.size()));
    };
    auto round_box = [&](int x, int y, int w, int h, COLORREF fill, COLORREF line) {
        HBRUSH b = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, std::max(1, u / 8), line);
        HGDIOBJ ob = SelectObject(mem, b), op = SelectObject(mem, pen);
        RoundRect(mem, x, y, x + w, y + h, std::min(h, u * 8 / 5), std::min(h, u * 8 / 5)); // rounded-md, no pills
        SelectObject(mem, ob);
        SelectObject(mem, op);
        DeleteObject(b);
        DeleteObject(pen);
    };
    // Key caps share one column width.
    int key_col = u * 3;
    for (const auto& l : lines)
        if (!l.empty() && l[0] == L'>')
            key_col = std::max<int>(key_col, measure(f_key, split(l.substr(1), L'|')[0]).cx + u * 2);

    // Two passes: measure (draw = false), then draw at the measured size.
    int w = 0, h = 0;
    std::wstring bubble_text; // "?text": the tooltip of the row above it
    int bubble_cy = 0, last_row_cy = 0;
    int val_col = u * 9; // 0.32.270: one width for all values between their arrows (measured in the first pass)
    auto layout = [&](bool draw) {
        const int x0 = bar_w + pad;
        int y = pad, right = 0;
        // header: logo, title, status line(s) beside it
        const int head_x = x0 + (g_logo_size ? logo + u * 3 / 2 : 0);
        const SIZE ts = measure(f_title, g_side_title);
        if (draw)
            text_at(f_title, kText, head_x, y, g_side_title);
        int hy = y + ts.cy;
        right = std::max<int>(right, head_x + ts.cx);
        size_t i = 0;
        for (; i < lines.size() && lines[i].size() > 1 && (lines[i][0] == L'~' || lines[i][0] == L'%'); ++i) {
            if (lines[i][0] == L'%') {
                const int frac = std::clamp(_wtoi(lines[i].c_str() + 1), 0, 1000);
                const int bh = std::max(2, u * 4 / 10), bw = u * 16;
                if (draw) {
                    RECT back{head_x, hy + u / 4, head_x + bw, hy + u / 4 + bh};
                    HBRUSH b1 = CreateSolidBrush(kSep);
                    FillRect(mem, &back, b1);
                    DeleteObject(b1);
                    RECT fill{head_x, hy + u / 4, head_x + bw * frac / 1000, hy + u / 4 + bh};
                    HBRUSH b2 = CreateSolidBrush(kAccent);
                    FillRect(mem, &fill, b2);
                    DeleteObject(b2);
                }
                right = std::max(right, head_x + bw);
                hy += bh + u / 2;
                continue;
            }
            const bool on = lines[i][1] == L'+';
            const std::wstring t = lines[i].substr(2);
            const SIZE ss = measure(f_status, t);
            const int dot = u * 6 / 10;
            if (draw) {
                HBRUSH b = CreateSolidBrush(on ? kGreen : kDim);
                HGDIOBJ ob = SelectObject(mem, b), op = SelectObject(mem, GetStockObject(NULL_PEN));
                Ellipse(mem, head_x, hy + (ss.cy - dot) / 2, head_x + dot, hy + (ss.cy - dot) / 2 + dot);
                SelectObject(mem, ob);
                SelectObject(mem, op);
                DeleteObject(b);
                text_at(f_status, on ? kText2 : kDim, head_x + dot + u * 2 / 3, hy, t);
            }
            right = std::max<int>(right, head_x + dot + u * 2 / 3 + ss.cx);
            hy += ss.cy;
        }
        y = std::max(y + logo, hy) + u * 3 / 2;
        for (; i < lines.size(); ++i) {
            const std::wstring& l = lines[i];
            const wchar_t k = l.empty() ? L' ' : l[0];
            const std::wstring rest = l.size() > 1 ? l.substr(1) : std::wstring();
            if (l.empty()) {
                y += u;
            } else if (k == L'-' && l.size() == 1) {
                if (draw) {
                    RECT r{x0, y + u / 2, w - pad - u / 2, y + u / 2 + std::max(1, u / 8)};
                    HBRUSH b = CreateSolidBrush(kSep);
                    FillRect(mem, &r, b);
                    DeleteObject(b);
                }
                y += u * 3 / 2;
            } else if (k == L'%') {
                // a thin progress bar (0..1000), as wide as the panel's text
                const int frac = std::clamp(_wtoi(rest.c_str()), 0, 1000);
                const int bh = std::max(2, u * 4 / 10), bw = u * 22;
                if (draw) {
                    RECT back{x0, y, x0 + bw, y + bh};
                    HBRUSH b1 = CreateSolidBrush(kSep);
                    FillRect(mem, &back, b1);
                    DeleteObject(b1);
                    RECT fill{x0, y, x0 + bw * frac / 1000, y + bh};
                    HBRUSH b2 = CreateSolidBrush(kAccent);
                    FillRect(mem, &fill, b2);
                    DeleteObject(b2);
                }
                right = std::max(right, x0 + bw);
                y += bh + u / 2;
            } else if (k == L'=') {
                const SIZE s2 = measure(f_label, rest);
                if (draw)
                    text_at(f_label, kDim, x0, y, rest);
                right = std::max<int>(right, x0 + s2.cx);
                y += s2.cy + u / 4;
            } else if (k == L'^') {
                const std::wstring t = L"‹  " + rest + L"  ›";
                const SIZE s2 = measure(f_big, t);
                if (draw)
                    text_at(f_big, kText, x0, y, t);
                right = std::max<int>(right, x0 + s2.cx);
                y += s2.cy + u / 3;
            } else if (k == L'*') {
                const std::vector<std::wstring> parts = split(rest, L'|');
                const int lit = _wtoi(parts[0].c_str());
                const int max_x = x0 + u * 36; // same in both passes
                int cx = x0, rows_h = 0;
                for (size_t c = 1; c < parts.size(); ++c) {
                    const SIZE s2 = measure(f_chip, parts[c]);
                    const int cw = s2.cx + u * 2, ch = s2.cy + u * 2 / 3;
                    if (cx > x0 && cx + cw > max_x) {
                        cx = x0;
                        y += ch + u / 2;
                    }
                    const bool on = static_cast<int>(c) - 1 == lit;
                    if (draw) {
                        round_box(cx, y, cw, ch, on ? kAccent : kCard, on ? kAccent : kChipLine);
                        text_at(f_chip, on ? kTitle : kText2, cx + u, y + u / 3, parts[c]);
                    }
                    right = std::max(right, cx + cw);
                    cx += cw + u / 2;
                    rows_h = ch;
                }
                y += rows_h + u / 2;
            } else if (k == L'?') {
                if (!draw) {
                    bubble_text = rest;
                    bubble_cy = last_row_cy;
                }
            } else if (k == L'[' && rest.size() >= 2) {
                // 0.32.102 menu row "[<sel><type>|label|value": type c = tick on, o = tick off, v = value, b = button.
                // 0.32.126 (Nico 14:55: Tailwind-like): every row spans the full panel width, same height, rounded-md;
                // the selected row gets a filled pink "hover" state with a bright left edge, buttons are full-width
                // neutral fields that turn solid pink when selected, values sit right-aligned.
                const bool sel = rest[0] == L'1';
                const wchar_t type = rest[1];
                const std::vector<std::wstring> parts = split(rest.substr(2), L'|');
                std::wstring label = parts.size() > 1 ? parts[1] : std::wstring();
                // 0.32.291 (Nico: "More" showed left / right arrows with nothing to choose): a value that starts with
                // \x03 belongs to a row that only opens; it is shown plain at the right, without arrows
                const bool plain = type == L'v' && parts.size() > 2 && !parts[2].empty() && parts[2][0] == L'\x03';
                const std::wstring value = parts.size() > 2 && type == L'v' ? parts[2].substr(plain ? 1 : 0) : std::wstring();
                // 0.32.274 (Nico: the open hint was far too big): "<pre>\x01<key>\x02<rest>" in a value row's label
                // draws <key> as a small key cap inside the row (same row height)
                std::wstring cap_pre, cap_key;
                // 0.32.363 (Nico: the open key was missing on the category groups): tick rows (groups) too
                if (type == L'v' || type == L'c' || type == L'o') {
                    const size_t k1 = label.find(L'\x01'), k2 = label.find(L'\x02');
                    if (k1 != std::wstring::npos && k2 != std::wstring::npos && k2 > k1) {
                        cap_pre = label.substr(0, k1);
                        cap_key = label.substr(k1 + 1, k2 - k1 - 1);
                        label = label.substr(k2 + 1);
                    }
                }
                // 0.32.238: a group row (tick row with a right mark, no indent) reads as a heading: semibold
                const bool group = (type == L'c' || type == L'o') && parts.size() > 2 && !parts[2].empty() &&
                                   !label.empty() && label[0] != L' ';
                HFONT lf = type == L'b' ? f_key : group ? f_group : f_line;
                const SIZE ls0 = measure(lf, label), vs = measure(f_chip, value);
                const int row = std::max<int>(ls0.cy, vs.cy) + u * 6 / 5, box = ls0.cy * 7 / 10, px = u; // px-3
                SIZE ls = ls0;
                int cap_w = 0, pre_w = 0;
                if (!cap_key.empty()) {
                    const SIZE ks = measure(f_chip, cap_key);
                    pre_w = cap_pre.empty() ? 0 : measure(lf, cap_pre).cx;
                    cap_w = std::max<int>(ks.cx + u * 2 / 3, ks.cy);
                    ls.cx += pre_w + cap_w + u / 2;
                }
                const int rx = x0 - u / 2;
                const int ab = row - u / 3; // 0.32.270: the arrow buttons, big enough for the mouse
                if (!draw && type == L'v' && !plain)
                    val_col = std::max<int>(val_col, vs.cx + u * 2);
                const int row_w = std::max<int>(u * 30, px + box + u + ls.cx + u * 3 + (type == L'v' ? ab * 2 + val_col : vs.cx) + px);
                const int full = std::max(row_w, w - pad - u / 2 - rx);
                if (draw) {
                    // like the installer: buttons = card with a zinc-700 outline, pink fill when selected; the other
                    // rows get a raised surface with a short pink edge under the cursor
                    if (type == L'b')
                        round_box(rx, y, full, row, sel ? kAccent : kCard, sel ? kAccent : kChipLine);
                    else if (sel)
                        round_box(rx, y, full, row, kRaised, kRaised);
                    if (sel && type != L'b') {
                        RECT edge{rx, y + row / 4, rx + std::max(2, u / 5), y + row - row / 4};
                        HBRUSH eb = CreateSolidBrush(kAccent);
                        FillRect(mem, &edge, eb);
                        DeleteObject(eb);
                    }
                    const int cy = y + row / 2;
                    if (type == L'c' || type == L'o') {
                        const bool on = type == L'c';
                        const int bx = rx + px, by = cy - box / 2;
                        HBRUSH b = CreateSolidBrush(on ? kAccent : kCard);
                        HPEN pen = CreatePen(PS_SOLID, std::max(1, u / 8), on ? kAccent : kChipLine);
                        HGDIOBJ ob = SelectObject(mem, b), op = SelectObject(mem, pen);
                        RoundRect(mem, bx, by, bx + box, by + box, box / 3, box / 3);
                        SelectObject(mem, ob);
                        SelectObject(mem, op);
                        DeleteObject(b);
                        DeleteObject(pen);
                        if (on) {
                            HPEN tick = CreatePen(PS_SOLID, std::max(2, u / 5), kTitle);
                            HGDIOBJ ot = SelectObject(mem, tick);
                            MoveToEx(mem, bx + box / 4, by + box / 2, nullptr);
                            LineTo(mem, bx + box * 2 / 5, by + box * 3 / 4);
                            LineTo(mem, bx + box * 3 / 4, by + box / 4);
                            SelectObject(mem, ot);
                            DeleteObject(tick);
                        }
                        int tx = bx + box + u;
                        if (!cap_key.empty()) {
                            if (!cap_pre.empty())
                                text_at(lf, sel || on ? kText : kText2, tx, cy - ls.cy / 2, cap_pre);
                            tx += pre_w;
                            const SIZE ks = measure(f_chip, cap_key);
                            round_box(tx, cy - ks.cy / 2, cap_w, ks.cy, kCard, kChipLine);
                            text_at(f_chip, kText, tx + (cap_w - ks.cx) / 2, cy - ks.cy / 2, cap_key);
                            tx += cap_w + u / 2;
                        }
                        text_at(lf, sel || on ? kText : kText2, tx, cy - ls.cy / 2, label);
                        // 0.32.143: a tick row may carry a small mark on the right (a group's open / closed arrow)
                        if (parts.size() > 2 && !parts[2].empty()) {
                            const SIZE ms = measure(f_chip, parts[2]);
                            text_at(f_chip, sel ? kText : kDim, rx + full - px - ms.cx, cy - ms.cy / 2, parts[2]);
                        }
                    } else if (type == L'b') {
                        text_at(f_key, sel ? kTitle : kText, rx + (full - ls.cx) / 2, cy - ls.cy / 2, label);
                    } else {
                        int lx = rx + px;
                        if (!cap_key.empty()) {
                            if (!cap_pre.empty())
                                text_at(f_line, sel ? kText : kText2, lx, cy - ls.cy / 2, cap_pre);
                            lx += pre_w;
                            const SIZE ks = measure(f_chip, cap_key);
                            const int kh = ks.cy;
                            round_box(lx, cy - kh / 2, cap_w, kh, kCard, kChipLine);
                            text_at(f_chip, kText, lx + (cap_w - ks.cx) / 2, cy - ks.cy / 2, cap_key);
                            lx += cap_w + u / 2;
                        }
                        text_at(f_line, sel ? kText : kText2, lx, cy - ls.cy / 2, label);
                        const int rb = rx + full - px / 3, lb = rb - ab - val_col - ab;
                        const int abx[2] = {lb, rb - ab};
                        for (int side = 0; side < 2 && !plain; ++side) {
                            const std::wstring g = side ? L"\x203A" : L"\x2039";
                            const SIZE gs = measure(f_arrow, g);
                            text_at(f_arrow, sel ? kText : kDim, abx[side] + (ab - gs.cx) / 2, cy - gs.cy / 2 - u / 10, g);
                        }
                        text_at(f_chip, sel ? kText : kText2, plain ? rb - u / 2 - vs.cx : lb + ab + (val_col - vs.cx) / 2,
                                cy - vs.cy / 2, value);
                    }
                }
                right = std::max<int>(right, rx + row_w);
                last_row_cy = y + row / 2;
                y += row + u / 4; // gap-1
            } else if (k == L'>') {
                const std::vector<std::wstring> parts = split(rest, L'|');
                const std::wstring label = parts.size() > 1 ? parts[1] : std::wstring();
                const SIZE ks = measure(f_key, parts[0]), ls = measure(f_line, label);
                const int row = std::max<int>(ks.cy + u * 2 / 3, ls.cy);
                if (draw) {
                    round_box(x0, y + (row - ks.cy - u * 2 / 3) / 2, key_col, ks.cy + u * 2 / 3, kKeyBg, kChipLine);
                    text_at(f_key, kText, x0 + (key_col - ks.cx) / 2, y + (row - ks.cy) / 2, parts[0]);
                    text_at(f_line, kText2, x0 + key_col + u, y + (row - ls.cy) / 2, label);
                }
                right = std::max<int>(right, x0 + key_col + u + ls.cx);
                y += row + u / 2;
            } else {
                const SIZE s2 = measure(f_line, l);
                if (draw)
                    text_at(f_line, kLine, x0, y, l);
                right = std::max<int>(right, x0 + s2.cx);
                y += s2.cy;
            }
        }
        if (!draw) {
            w = right + pad + u / 2;
            h = y - u / 2 + pad;
        }
    };
    layout(false);

    // 0.32.280 (Nico: the tooltip as a speech bubble right of the panel, at the height of its row): the "?text"
    // line. The picture gets wider by the bubble; only the panel and the bubble are opaque.
    HFONT f_bubble = font(14, FW_NORMAL);
    int bub_w = 0, bub_h = 0, bub_x = 0, bub_y = 0;
    const int bub_gap = u * 3 / 2, bub_pad = u * 3 / 2;
    if (!bubble_text.empty()) {
        SelectObject(mem, f_bubble);
        RECT m{0, 0, u * 26, 10000};
        DrawTextW(mem, bubble_text.c_str(), static_cast<int>(bubble_text.size()), &m, DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
        bub_w = (m.right - m.left) + bub_pad * 2;
        bub_h = (m.bottom - m.top) + bub_pad * 2;
        bub_x = w + bub_gap;
        bub_y = std::max(0, bubble_cy - bub_h / 2);
    }
    const int tw = bub_w ? bub_x + bub_w + 1 : w, th = std::max(h, bub_y + bub_h + 1);

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = tw;
    bi.bmiHeader.biHeight = -th;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = w > 0 && h > 0 ? CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (bmp) {
        HGDIOBJ old_bmp = SelectObject(mem, bmp);
        if (bub_w) {
            // the bubble: a raised card with a hairline and a small tip pointing at the row
            round_box(bub_x, bub_y, bub_w, bub_h, kRaised, kChipLine);
            const int tip = u, ty = std::clamp(bubble_cy, bub_y + tip * 2, bub_y + bub_h - tip * 2);
            const POINT tri[3] = {{bub_x - tip, ty}, {bub_x + 1, ty - tip}, {bub_x + 1, ty + tip}};
            HBRUSH tb = CreateSolidBrush(kRaised);
            HGDIOBJ ob = SelectObject(mem, tb), op = SelectObject(mem, GetStockObject(NULL_PEN));
            Polygon(mem, tri, 3);
            SelectObject(mem, ob);
            SelectObject(mem, op);
            DeleteObject(tb);
            RECT tr{bub_x + bub_pad, bub_y + bub_pad, bub_x + bub_w - bub_pad, bub_y + bub_h - bub_pad};
            SelectObject(mem, f_bubble);
            SetTextColor(mem, kText);
            DrawTextW(mem, bubble_text.c_str(), static_cast<int>(bubble_text.size()), &tr, DT_WORDBREAK | DT_NOPREFIX);
        }
        RECT all{0, 0, w, h};
        HBRUSH panel_brush = CreateSolidBrush(kPanel);
        FillRect(mem, &all, panel_brush);
        DeleteObject(panel_brush);
        RECT bar{0, 0, bar_w, h};
        HBRUSH accent = CreateSolidBrush(kAccent);
        FillRect(mem, &bar, accent);
        DeleteObject(accent);
        layout(true);
        GdiFlush();
        auto* px = static_cast<uint8_t*>(bits); // BGRA
        if (g_logo_size) {
            const int lx = bar_w + pad, ly = pad;
            for (int y = 0; y < logo; ++y)
                for (int x = 0; x < logo; ++x) {
                    const uint8_t* s = &g_logo[(static_cast<size_t>(y * g_logo_size / logo) * g_logo_size +
                                                static_cast<size_t>(x * g_logo_size / logo)) * 4];
                    uint8_t* d = &px[(static_cast<size_t>(ly + y) * tw + lx + x) * 4];
                    const int a = s[3];
                    d[0] = static_cast<uint8_t>((s[2] * a + d[0] * (255 - a)) / 255);
                    d[1] = static_cast<uint8_t>((s[1] * a + d[1] * (255 - a)) / 255);
                    d[2] = static_cast<uint8_t>((s[0] * a + d[2] * (255 - a)) / 255);
                }
        }
        const int r = u;
        for (int y = 0; y < th; ++y)
            for (int x = 0; x < tw; ++x) {
                int a = kPanelAlpha;
                uint8_t* d = &px[(static_cast<size_t>(y) * tw + x) * 4];
                if (x >= w || y >= h) {
                    // right of / below the panel: only what the bubble drew shows
                    a = (d[0] | d[1] | d[2]) ? 250 : 0;
                } else {
                    const int cx = x < r ? r - x : (x >= w - r ? x - (w - r - 1) : 0);
                    const int cy = y < r ? r - y : (y >= h - r ? y - (h - r - 1) : 0);
                    if (cx && cy && cx * cx + cy * cy > r * r)
                        a = 0;
                }
                d[0] = static_cast<uint8_t>(d[0] * a / 255);
                d[1] = static_cast<uint8_t>(d[1] * a / 255);
                d[2] = static_cast<uint8_t>(d[2] * a / 255);
                d[3] = static_cast<uint8_t>(a);
            }
        SelectObject(mem, old_bmp);
    }
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    for (HFONT f : {f_title, f_status, f_label, f_big, f_chip, f_key, f_line, f_group, f_arrow, f_bubble})
        DeleteObject(f);
    if (!bmp)
        return;
    if (g_side_bitmap)
        DeleteObject(g_side_bitmap);
    g_side_bitmap = bmp;
    g_side_size = {tw, th};
    // 0.32.185 (Nico 19:13, screenshot): the shop menus put their tag, price and item name in the lower left from
    // about 62 % of the height down: the panel ends above 59 % (and starts below the menu title, 11 %).
    const int bottom_max = screen_h * 59 / 100, top_min = screen_h * 11 / 100;
    const int y = std::max(top_min, std::min((screen_h - h) / 2, bottom_max - h));
    g_side_place = {area.left + screen_w / 40, area.top + y};
}

// 0.32.141 (Nico): the logo small in the bottom right while the random look's panel is hidden (for screenshots).
constexpr UINT kMarkMsg = WM_APP + 0x54; // wParam 1 show, 0 hide
HWND g_mark_window = nullptr;
bool g_mark_on = false;

void mark_push(bool show)
{
    if (!g_mark_window)
        return;
    if (!show || !g_logo_size) {
        ShowWindow(g_mark_window, SW_HIDE);
        return;
    }
    std::pair<HWND, long> game{nullptr, 0};
    EnumWindows(find_game_window, reinterpret_cast<LPARAM>(&game));
    RECT area{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (game.first) {
        GetClientRect(game.first, &area);
        MapWindowPoints(game.first, nullptr, reinterpret_cast<POINT*>(&area), 2);
    }
    const int screen_h = std::max(360L, area.bottom - area.top);
    const int n = std::max(48, screen_h / 9), margin = screen_h / 40;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = n;
    bi.bmiHeader.biHeight = -n;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp) {
        ReleaseDC(nullptr, screen);
        return;
    }
    auto* px = static_cast<uint8_t*>(bits);
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            const uint8_t* src = &g_logo[(static_cast<size_t>(y * g_logo_size / n) * g_logo_size + static_cast<size_t>(x * g_logo_size / n)) * 4];
            uint8_t* d = &px[(static_cast<size_t>(y) * n + x) * 4];
            const int a = src[3] * 230 / 255;
            d[0] = static_cast<uint8_t>(src[2] * a / 255);
            d[1] = static_cast<uint8_t>(src[1] * a / 255);
            d[2] = static_cast<uint8_t>(src[0] * a / 255);
            d[3] = static_cast<uint8_t>(a);
        }
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, bmp);
    POINT place{area.right - n - margin, area.bottom - n - margin}, from{0, 0};
    SIZE size{n, n};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_mark_window, screen, &place, &size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    DeleteObject(bmp);
    SetWindowPos(g_mark_window, HWND_TOPMOST, place.x, place.y, n, n, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void mark_tick()
{
    if (!g_mark_window)
        return;
    const bool want = g_mark_on && game_in_front();
    if ((IsWindowVisible(g_mark_window) != FALSE) != want)
        mark_push(want);
}

void side_tick()
{
    if (!g_side_window)
        return;
    const bool want = !g_side_title.empty() && game_in_front();
    if ((IsWindowVisible(g_side_window) != FALSE) != want)
        side_push(want);
}

LRESULT CALLBACK window_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_TIMER: {
        if (wp == kWaitTimer) {
            wait_tick();
            panel_tick();
            side_tick();
            mark_tick();
            return 0;
        }
        Slot* sl = slot_of(h);
        if (!sl)
            return 0;
        if (wp == kHideTimer) {
            KillTimer(h, kHideTimer);
            sl->step = -40;
            SetTimer(h, kFadeTimer, 16, nullptr);
        } else if (wp == kFadeTimer) {
            sl->fade = std::clamp(sl->fade + sl->step, 0, 255);
            push(*sl);
            if (sl->fade == 255)
                KillTimer(h, kFadeTimer);
            if (sl->fade == 0 && sl->step < 0) {
                hide(*sl);
                layout(); // the others close the gap
            }
        }
        return 0;
    }
    case WM_NCHITTEST:
        return HTTRANSPARENT;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

DWORD WINAPI ui_thread(void*)
{
    if (!g_logo_file.empty()) {
        std::vector<uint8_t> pixels;
        uint32_t size = 128;
        uint32_t height = 128;
        if (decode_png(g_logo_file, pixels, size, height) && size == height) {
            // The decoded rows come out with red and blue the other way round from what the drawing below
            // expects: the same swap the tiles need ([Developer] logo_swap_red_blue), else pink turns blue.
            if (mod_picture_swaps_red_blue())
                for (size_t i = 0; i + 3 < pixels.size(); i += 4)
                    std::swap(pixels[i], pixels[i + 2]);
            g_logo = std::move(pixels);
            g_logo_size = size;
        }
    }
    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ExtendedShopsNotice";
    RegisterClassW(&wc);
    for (Slot& sl : g_slots)
        sl.window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                    wc.lpszClassName, L"ExtendedShops", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                                    instance, nullptr);
    g_panel_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                     wc.lpszClassName, L"ExtendedShops debug", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                                     instance, nullptr);
    g_center_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                      wc.lpszClassName, L"ExtendedShops note", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                                      instance, nullptr);
    g_side_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                    wc.lpszClassName, L"ExtendedShops random look", WS_POPUP, 0, 0, 10, 10, nullptr,
                                    nullptr, instance, nullptr);
    g_mark_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                    wc.lpszClassName, L"ExtendedShops logo", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                                    instance, nullptr);
    MSG msg;
    // The message queue exists now: overlay_show may post.
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    if (g_slots[0].window)
        SetTimer(g_slots[0].window, kWaitTimer, 100, nullptr);
    g_window = g_slots[0].window;
    g_thread_id = GetCurrentThreadId();
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == kSideMsg) {
            auto* p = reinterpret_cast<std::pair<std::wstring, std::wstring>*>(msg.lParam);
            g_side_title = p->first;
            g_side_text = p->second;
            delete p;
            g_side_up = !g_side_title.empty();
            side_build();
            side_push(!g_side_title.empty() && game_in_front());
            continue;
        }
        if (msg.message == kMarkMsg) {
            g_mark_on = msg.wParam != 0;
            mark_push(g_mark_on && game_in_front());
            continue;
        }
        if (msg.message == kCenterMsg) {
            Text* t = reinterpret_cast<Text*>(msg.lParam);
            g_center_on = t != nullptr;
            if (t) {
                build_center(*t);
                delete t;
            }
            push_center(g_center_on && game_in_front() && !messages_quiet());
            continue;
        }
        if (msg.message == kPanelMsg) {
            Text* t = reinterpret_cast<Text*>(msg.lParam);
            g_panel_on = t != nullptr;
            if (t) {
                build_panel(*t);
                delete t;
            }
            push_panel(g_panel_on && game_in_front());
            continue;
        }
        if (msg.message == kShow) {
            Text* t = reinterpret_cast<Text*>(msg.lParam);
            t->at = GetTickCount64();
            g_first_came = g_first_came || t->first;
            // The same message up right now or waiting is not shown again, and at most every 10 s. A message for
            // a setting replaces the waiting one of that setting (and the shown one, at once).
            bool same = false;
            for (const Slot& sl : g_slots)
                same = same || (sl.visible && sl.title == t->title && sl.line == t->line);
            for (auto it = g_waiting.begin(); it != g_waiting.end();) {
                if ((*it)->title == t->title && (*it)->line == t->line)
                    same = true;
                if (!t->key.empty() && (*it)->key == t->key) {
                    delete *it;
                    it = g_waiting.erase(it);
                    continue;
                }
                ++it;
            }
            const auto last = g_last_shown.find(t->title + L"\n" + t->line);
            if (t->key.empty() && last != g_last_shown.end() && t->at - last->second < kCooldownMs)
                same = true;
            if (same) {
                // 0.32.160: a keyed message that is up with the same text stays up (a progress line that has not
                // changed must not run out and fade)
                bool fading = false;
                if (!t->key.empty())
                    for (Slot& sl : g_slots)
                        if (sl.visible && sl.key == t->key) {
                            if (sl.step >= 0)
                                SetTimer(sl.window, kHideTimer, t->ms, nullptr);
                            else
                                fading = true;
                        }
                if (fading) { // already going: shown again at once (replaces it, fades back in)
                    g_waiting.push_back(t);
                    wait_tick();
                    continue;
                }
                delete t;
            } else {
                g_waiting.push_back(t);
                wait_tick();
            }
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    for (Text* t : g_waiting)
        delete t;
    g_waiting.clear();
    g_window = nullptr;
    if (g_center_window)
        DestroyWindow(g_center_window);
    g_center_window = nullptr;
    if (g_panel_window)
        DestroyWindow(g_panel_window);
    g_panel_window = nullptr;
    if (g_panel_bitmap)
        DeleteObject(g_panel_bitmap);
    g_panel_bitmap = nullptr;
    for (Slot& sl : g_slots) {
        if (sl.window)
            DestroyWindow(sl.window);
        if (sl.bitmap)
            DeleteObject(sl.bitmap);
        sl = Slot{};
    }
    if (g_mark_window)
        DestroyWindow(g_mark_window);
    g_mark_window = nullptr;
    if (g_side_window)
        DestroyWindow(g_side_window);
    g_side_window = nullptr;
    if (g_side_bitmap)
        DeleteObject(g_side_bitmap);
    g_side_bitmap = nullptr;
    UnregisterClassW(wc.lpszClassName, instance);
    return 0;
}

} // namespace

void overlay_start(const std::wstring& logo_file, int corner)
{
    if (g_thread)
        return;
    g_logo_file = logo_file;
    g_corner = std::clamp(corner, 0, 3);
    g_thread = CreateThread(nullptr, 0, ui_thread, nullptr, 0, nullptr);
}

void overlay_stop()
{
    const DWORD id = g_thread_id.exchange(0);
    if (id)
        PostThreadMessageW(id, WM_QUIT, 0, 0);
    if (g_thread) {
        WaitForSingleObject(g_thread, 1000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
}

bool overlay_ready() { return g_thread_id.load() != 0 && g_window != nullptr; }

namespace {
bool post_text(const std::string& title, const std::string& line, float seconds, bool list, const std::string& key,
               bool first = false)
{
    const DWORD id = g_thread_id.load();
    if (!id || !g_window)
        return false;
    // Shown when the game is in front; while another program is, it waits there (up to a minute).
    auto* t = new Text{wide(title), wide(line), wide(key), static_cast<UINT>(std::max(1.0f, seconds) * 1000.0f)};
    t->list = list;
    t->first = first;
    if (!PostThreadMessageW(id, kShow, 0, reinterpret_cast<LPARAM>(t))) {
        delete t;
        return false;
    }
    return true;
}
} // namespace

bool overlay_show(const std::string& title, const std::string& line, float seconds, const std::string& key)
{
    return post_text(title, line, seconds, false, key);
}

bool overlay_show_first(const std::string& title, const std::string& line, float seconds)
{
    return post_text(title, line, seconds, false, {}, true);
}
void overlay_hold(bool on) { g_hold = on; }

bool overlay_show_list(const std::string& title, const std::string& lines, float seconds)
{
    return post_text(title, lines, seconds, true, "list:" + title); // a newer list replaces the shown one
}

bool overlay_center(const std::string& title, const std::string& line)
{
    const DWORD id = g_thread_id.load();
    if (!id || !g_window)
        return false;
    auto* t = new Text{};
    t->title = wide(title);
    t->line = wide(line);
    t->big = true;
    if (!PostThreadMessageW(id, kCenterMsg, 0, reinterpret_cast<LPARAM>(t))) {
        delete t;
        return false;
    }
    return true;
}
void overlay_center_hide()
{
    if (const DWORD id = g_thread_id.load())
        PostThreadMessageW(id, kCenterMsg, 0, 0);
}

bool overlay_panel(const std::string& title, const std::string& lines)
{
    const DWORD id = g_thread_id.load();
    if (!id || !g_window)
        return false;
    auto* t = new Text{};
    t->title = wide(title);
    t->line = wide(lines);
    t->list = true;
    if (!PostThreadMessageW(id, kPanelMsg, 0, reinterpret_cast<LPARAM>(t))) {
        delete t;
        return false;
    }
    return true;
}

void overlay_panel_hide()
{
    if (const DWORD id = g_thread_id.load())
        PostThreadMessageW(id, kPanelMsg, 0, 0);
}

bool overlay_side_panel(const std::string& title, const std::string& text)
{
    const DWORD id = g_thread_id.load();
    if (!id)
        return false;
    auto* p = new std::pair<std::wstring, std::wstring>(wide(title), wide(text));
    if (!PostThreadMessageW(id, kSideMsg, 0, reinterpret_cast<LPARAM>(p))) {
        delete p;
        return false;
    }
    return true;
}

void overlay_logo_mark(bool show)
{
    if (const DWORD id = g_thread_id.load())
        PostThreadMessageW(id, kMarkMsg, show ? 1 : 0, 0);
}
void overlay_set_corner(int corner) { g_corner = std::clamp(corner, 0, 3); }

} // namespace extshops
