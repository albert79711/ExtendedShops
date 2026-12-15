#include "ui/mod_gui.hpp"
#include "game/thread_stop.hpp"
#include "game/game_call_mark.hpp"
#include "game/log.hpp"
#include "ui_font.hpp"
#include "game/text.hpp"

#include "generated/gui_banner.hpp"
#include "generated/gui_presets.hpp"
#include "generated/gui_tips.hpp"
#include "ui/input_device.hpp"
#include "ui/game_window.hpp"
#include "ui/markdown.hpp"
#include "ui/notes_view.hpp"

#include <cmath>
#include <windows.h>
#include <objidl.h>
#include <wincodec.h>

#include <algorithm>
#include <cstdlib>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>

namespace extshops {

namespace {

void (*g_log)(const std::string&) = nullptr;
void log(const std::string& s)
{
    if (g_log)
        g_log("menu window: " + s);
}

// ---- shared state (mutex) -----------------------------------------------------------------------------------------

std::atomic<int> g_info_visible{20}; // lines the info window shows at once
std::atomic<int> g_notes_most{0};    // the changelog: how far it can scroll (pixels), from the last drawing
std::atomic<int> g_notes_page{400};  // the changelog: the height shown at once (pixels)
std::atomic<int> g_notes_step{40};   // the changelog: one step of up / down (pixels)
std::atomic<int> g_visible{9};       // rows in the list at once (the rest scrolls); 0.32.280: from the screen height

struct State {
    bool open = false, setup = false;
    bool waiting_vise = false; // opened from the VISE menu, which is still open
    int page = 0;
    std::vector<int> cursor;       // per page: the selected row
    std::vector<int> scroll;       // per page: the first row shown (left column)
    std::vector<int> scroll_right; // per page: the first row shown in the right column (two-column pages)
    std::vector<int> card;         // per page: the picked card of a Cards row (-1 = the row's own pick)
    std::string title, version;
    std::vector<GuiPage> pages;
    InputDevice device = InputDevice::Keyboard;
    PadKind pad = PadKind::Xbox;
    // A window over the menu that only shows text (the mod info) and can only be closed
    bool info_open = false;
    std::string info_title;
    std::vector<std::string> info_lines;
    int info_scroll = 0;
    // The changelog full screen (Nico 2026-12-15: like GitHub's release page)
    bool notes_open = false;
    std::string notes_title;
    std::vector<MarkdownBlock> notes;
    int notes_scroll = 0;           // pixels
    std::string hint_key, hint_pad; // The random look's combos, shown on the card left of the menu
    uint64_t serial = 0;            // + 1 on every change the window must draw
};
std::mutex g_mutex;
State g_state;

std::atomic<bool> g_open_flag{false};
std::atomic<int> g_open_request{0}; // 1 open, 2 open as setup, 3 close

bool selectable(const GuiRow& r)
{
    return r.kind == GuiKind::Toggle || r.kind == GuiKind::Choice || r.kind == GuiKind::Action ||
           r.kind == GuiKind::Cards || (r.kind == GuiKind::Info && r.focus);
}

int picked_card(const State& s, int page, const GuiRow& r)
{
    const int n = static_cast<int>(r.cards.size());
    int c = page < static_cast<int>(s.card.size()) ? s.card[page] : -1;
    if (c < 0)
        c = r.card;
    return n ? std::clamp(c, 0, n - 1) : 0;
}

// The first row of a page's right column, or -1 for a page in one column
int right_column_start(const GuiPage& page)
{
    const int n = static_cast<int>(page.rows.size());
    return page.right_from > 0 && page.right_from < n ? page.right_from : -1;
}

struct ColumnSpan {
    int lo = 0, hi = 0; // rows [lo, hi)
};

ColumnSpan column_span(const GuiPage& page, int column)
{
    const int n = static_cast<int>(page.rows.size());
    const int split = right_column_start(page);
    if (split < 0)
        return {0, n};
    return column ? ColumnSpan{split, n} : ColumnSpan{0, split};
}

int column_of(const GuiPage& page, int row)
{
    const int split = right_column_start(page);
    return split >= 0 && row >= split ? 1 : 0;
}

// The first row shown in a column, kept inside the column
int scroll_of(const State& s, int page, int column)
{
    if (page < 0 || page >= static_cast<int>(s.pages.size()))
        return 0;
    const std::vector<int>& v = column ? s.scroll_right : s.scroll;
    const ColumnSpan span = column_span(s.pages[page], column);
    const int sc = page < static_cast<int>(v.size()) ? v[page] : 0;
    return std::clamp(sc, span.lo, std::max(span.lo, span.hi - g_visible.load(std::memory_order_relaxed)));
}

// Mutex held. Keeps the page's cursor on a selectable row and in view.
void fix_cursor(State& s, int page, int dir)
{
    if (page < 0 || page >= static_cast<int>(s.pages.size()))
        return;
    s.cursor.resize(s.pages.size(), -1);
    s.scroll.resize(s.pages.size(), 0);
    s.scroll_right.resize(s.pages.size(), 0);
    s.card.resize(s.pages.size(), -1);
    const GuiPage& pg = s.pages[page];
    const auto& rows = pg.rows;
    const int n = static_cast<int>(rows.size());
    int& c = s.cursor[page];
    if (n == 0) {
        c = -1;
        return;
    }
    if (c < 0 || c >= n)
        c = dir < 0 ? n - 1 : 0;
    if (!selectable(rows[c])) {
        int i = c;
        for (int k = 0; k < n && !selectable(rows[i]); ++k)
            i = (i + (dir < 0 ? -1 : 1) + n) % n;
        c = selectable(rows[i]) ? i : -1;
    }
    const int kVisible = g_visible.load(std::memory_order_relaxed);
    for (int column = 0; column < 2; ++column) {
        int& sc = column ? s.scroll_right[page] : s.scroll[page];
        const ColumnSpan span = column_span(pg, column);
        if (c >= span.lo && c < span.hi) {
            // a section right above the cursor stays in view with it
            const int top = (c > span.lo && rows[c - 1].kind == GuiKind::Section) ? c - 1 : c;
            if (top < sc)
                sc = top;
            if (c >= sc + kVisible)
                sc = c - kVisible + 1;
        }
        sc = std::clamp(sc, span.lo, std::max(span.lo, span.hi - kVisible));
    }
}

// Mutex held. X / square or Tab on a two-column page: to the row of the other column at the same height, or the
// nearest one that can be picked.
void switch_column(State& s)
{
    if (s.page < 0 || s.page >= static_cast<int>(s.pages.size()) || s.page >= static_cast<int>(s.cursor.size()))
        return;
    const GuiPage& pg = s.pages[s.page];
    const int c = s.cursor[s.page];
    if (right_column_start(pg) < 0 || c < 0)
        return;
    const int from = column_of(pg, c), to = 1 - from;
    const ColumnSpan span = column_span(pg, to);
    const int want = scroll_of(s, s.page, to) + (c - scroll_of(s, s.page, from));
    int best = -1;
    for (int i = span.lo; i < span.hi; ++i)
        if (selectable(pg.rows[i]) && (best < 0 || std::abs(i - want) < std::abs(best - want)))
            best = i;
    if (best < 0)
        return;
    s.cursor[s.page] = best;
    fix_cursor(s, s.page, 1);
    ++s.serial;
}

// dev.156 (Nico): up / down stay inside the column the cursor is in; X / square or Tab changes the column
void move_cursor(State& s, int dir)
{
    if (s.page < 0 || s.page >= static_cast<int>(s.pages.size()))
        return;
    const GuiPage& pg = s.pages[s.page];
    const auto& rows = pg.rows;
    if (rows.empty())
        return;
    s.cursor.resize(s.pages.size(), -1);
    int i = s.cursor[s.page] < 0 ? 0 : s.cursor[s.page];
    const ColumnSpan span = column_span(pg, column_of(pg, i));
    const int n = span.hi - span.lo;
    if (n <= 0)
        return;
    for (int k = 0; k < n; ++k) {
        i = span.lo + (i - span.lo + dir + n) % n;
        if (selectable(rows[i]))
            break;
    }
    if (!selectable(rows[i]))
        return;
    s.cursor[s.page] = i;
    fix_cursor(s, s.page, dir);
    ++s.serial;
}

// ---- drawing (UI thread) ------------------------------------------------------------------------------------------

// 0.32.238 (Nico: look like the installer): the installer's graphite ramp (Tailwind zinc steps) with one accent, the
// pink of the game's shop menus (pink-600). No gradients, no glow, no pill badges, no capitals; 4 px grid (u = 10 px).
constexpr COLORREF kPanel = RGB(20, 20, 21);   // #141415 page
constexpr COLORREF kPanel2 = RGB(25, 25, 27);  // #19191b cards, help box
constexpr COLORREF kRaised = RGB(35, 35, 37);  // #232325 selected row, key caps
constexpr COLORREF kBorder = RGB(38, 38, 40);  // hairline
constexpr COLORREF kControl = RGB(63, 63, 70); // zinc-700: outlines of buttons and key caps, track off
constexpr COLORREF kWhite = RGB(255, 255, 255);
constexpr COLORREF kText = RGB(237, 237, 237);  // #ededed
constexpr COLORREF kText2 = RGB(161, 161, 166); // #a1a1a6
constexpr COLORREF kDim = RGB(133, 133, 139);   // #85858b muted
constexpr COLORREF kAccent = RGB(219, 39, 119); // pink-600
constexpr COLORREF kGood = RGB(76, 195, 138);   // #4cc38a
constexpr COLORREF kWarn = RGB(245, 165, 36);
constexpr COLORREF kTrackOff = kControl;
constexpr BYTE kAlpha = 244;

HANDLE g_thread = nullptr;
std::atomic<DWORD> g_thread_id{0};
HWND g_window = nullptr;
constexpr UINT kRedraw = WM_APP + 0x61;
constexpr UINT_PTR kTimer = 1;

std::vector<uint8_t> g_banner; // BGRA, scaled to g_banner_w x g_banner_h
int g_banner_w = 0, g_banner_h = 0;

// Embedded JPEG bytes, decoded and scaled by WIC straight to BGRA (the order a DIB wants).
bool decode_image(const uint8_t* data, size_t size, int w, int h, std::vector<uint8_t>& px)
{
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* factory = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* conv = nullptr;
    IWICBitmapScaler* scaler = nullptr;
    px.assign(static_cast<size_t>(w) * h * 4, 0);
    const bool ok =
        SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory,
                                   reinterpret_cast<void**>(&factory))) &&
        SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromMemory(const_cast<BYTE*>(data), static_cast<DWORD>(size))) &&
        SUCCEEDED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnLoad, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(factory->CreateBitmapScaler(&scaler)) &&
        SUCCEEDED(
            scaler->Initialize(conv, static_cast<UINT>(w), static_cast<UINT>(h), WICBitmapInterpolationModeFant)) &&
        SUCCEEDED(scaler->CopyPixels(nullptr, static_cast<UINT>(w) * 4, static_cast<UINT>(px.size()), px.data()));
    for (IUnknown* p :
         {static_cast<IUnknown*>(scaler), static_cast<IUnknown*>(conv), static_cast<IUnknown*>(frame),
          static_cast<IUnknown*>(decoder), static_cast<IUnknown*>(stream), static_cast<IUnknown*>(factory)})
        if (p)
            p->Release();
    if (SUCCEEDED(com))
        CoUninitialize();
    return ok;
}

std::vector<uint8_t> g_pics[4]; // the preset cards' pictures, kGuiPresetPicWidth x kGuiPresetPicHeight BGRA
bool g_pics_tried = false;

void decode_pictures()
{
    if (g_pics_tried)
        return;
    g_pics_tried = true;
    for (int i = 0; i < 4; ++i)
        if (!decode_image(kGuiPresetPics[i], kGuiPresetPicSizes[i], kGuiPresetPicWidth, kGuiPresetPicHeight, g_pics[i]))
            g_pics[i].clear();
}

bool decode_banner(int w, int h)
{
    if (w == g_banner_w && h == g_banner_h && !g_banner.empty())
        return true;
    std::vector<uint8_t> px;
    const bool ok = decode_image(kGuiBanner, sizeof kGuiBanner, w, h, px);
    if (!ok) {
        static bool said = false;
        if (!said)
            log_warn(LogArea::Ui, "UI-W02", "the banner could not be decoded (window without it)");
        said = true;
        g_banner.clear();
        g_banner_w = g_banner_h = 0;
        return false;
    }
    g_banner = std::move(px);
    g_banner_w = w;
    g_banner_h = h;
    return true;
}

bool game_in_front()
{
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    return w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId();
}

struct Keys {
    std::wstring move, change, select, page_l, page_r, close, column;
};
Keys keys_for(InputDevice d, PadKind p, bool setup)
{
    Keys k;
    k.move = L"\x2191\x2193";
    k.change = L"\x2190\x2192";
    if (d == InputDevice::Keyboard) {
        k.select = L"Enter";
        k.page_l = L"Q";
        k.page_r = L"E";
        k.close = L"Esc";
        k.column = L"Tab";
    } else if (p == PadKind::PlayStation) {
        k.select = L"\x2715";
        k.page_l = L"L1";
        k.page_r = L"R1";
        k.close = L"\x25CB";
        k.column = L"\x25A1";
    } else {
        k.select = L"A";
        k.page_l = L"LB";
        k.page_r = L"RB";
        k.close = L"B";
        k.column = L"X";
    }
    (void)setup;
    return k;
}

class Painter {
public:
    Painter(HDC dc, int u) : dc_(dc), u_(u) { SetBkMode(dc_, TRANSPARENT); }
    ~Painter()
    {
        for (auto& f : fonts_)
            DeleteObject(f.second);
    }
    HFONT font(int tenths, int weight)
    {
        const int key = tenths * 10000 + weight;
        for (auto& f : fonts_)
            if (f.first == key)
                return f.second;
        HFONT f = ui_font(ui_text_px(u_, tenths), weight);
        fonts_.push_back({key, f});
        return f;
    }
    SIZE measure(HFONT f, const std::wstring& t)
    {
        SelectObject(dc_, f);
        SIZE s{};
        GetTextExtentPoint32W(dc_, t.c_str(), static_cast<int>(t.size()), &s);
        return s;
    }
    // dev.152 (two columns): a text cut with "..." so that it is at most `most` wide
    std::wstring fitted(HFONT f, std::wstring t, int most)
    {
        if (most <= 0)
            return std::wstring();
        if (measure(f, t).cx <= most)
            return t;
        while (!t.empty() && measure(f, t + L"\x2026").cx > most)
            t.pop_back();
        return t + L"\x2026";
    }
    void text(HFONT f, COLORREF c, int x, int y, const std::wstring& t)
    {
        SelectObject(dc_, f);
        SetTextColor(dc_, c);
        TextOutW(dc_, x, y, t.c_str(), static_cast<int>(t.size()));
    }
    // Wrapped text in a box; returns the height used.
    int wrapped(HFONT f, COLORREF c, RECT r, const std::wstring& t, bool draw = true)
    {
        SelectObject(dc_, f);
        SetTextColor(dc_, c);
        RECT m = r;
        DrawTextW(dc_, t.c_str(), static_cast<int>(t.size()), &m, DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
        if (draw)
            DrawTextW(dc_, t.c_str(), static_cast<int>(t.size()), &r, DT_WORDBREAK | DT_NOPREFIX | DT_END_ELLIPSIS);
        return m.bottom - m.top;
    }
    void box(int x, int y, int w, int h, int radius, COLORREF fill, COLORREF line)
    {
        HBRUSH b = CreateSolidBrush(fill);
        HPEN p = line == CLR_INVALID ? static_cast<HPEN>(GetStockObject(NULL_PEN))
                                     : CreatePen(PS_SOLID, std::max(1, u_ / 8), line);
        HGDIOBJ ob = SelectObject(dc_, b), op = SelectObject(dc_, p);
        RoundRect(dc_, x, y, x + w, y + h, radius * 2, radius * 2);
        SelectObject(dc_, ob);
        SelectObject(dc_, op);
        DeleteObject(b);
        if (line != CLR_INVALID)
            DeleteObject(p);
    }
    void fill(int x, int y, int w, int h, COLORREF c)
    {
        RECT r{x, y, x + w, y + h};
        HBRUSH b = CreateSolidBrush(c);
        FillRect(dc_, &r, b);
        DeleteObject(b);
    }
    void ellipse(int x, int y, int d, COLORREF c)
    {
        HBRUSH b = CreateSolidBrush(c);
        HGDIOBJ ob = SelectObject(dc_, b), op = SelectObject(dc_, GetStockObject(NULL_PEN));
        Ellipse(dc_, x, y, x + d, y + d);
        SelectObject(dc_, ob);
        SelectObject(dc_, op);
        DeleteObject(b);
    }
    // A key cap; returns its width.
    int keycap(int x, int y, int h, const std::wstring& t, bool draw = true)
    {
        HFONT f = font(12, FW_SEMIBOLD);
        const SIZE s = measure(f, t);
        const int w = std::max(h, static_cast<int>(s.cx) + u_ * 3 / 2);
        if (draw) {
            box(x, y, w, h, u_ * 4 / 10, kRaised, kControl);
            text(f, kText, x + (w - s.cx) / 2, y + (h - s.cy) / 2, t);
        }
        return w;
    }

private:
    HDC dc_;
    int u_;
    std::vector<std::pair<int, HFONT>> fonts_;
};

HBITMAP g_bitmap = nullptr;
SIZE g_size{};
POINT g_place{};

// Short tips beside the menu, each stays a few seconds, then the next one
const wchar_t* const kTips[] = {
    L"Random look is great for screenshots: roll until you like it, take the picture, and your own look comes back "
    L"when you close the panel.",
    L"Want a wild style just for tonight? Open Random look, pick a preset like Max ink, and end it whenever you like. "
    L"Nothing is bought.",
    L"Like a random look? \"Save this look\" in the panel keeps it as your own.",
    L"Random look opens anywhere with a key combo or a controller combo. Both can be changed on the Controls tab.",
    L"In the barber's NPC tab one tile holds all variants of a hairstyle: D-pad up / down switches between them.",
    L"In the tattoo studio the camera follows the tattoo you look at. Move it yourself with the D-pad.",
    L"A style looks wrong or will not go away? The Remove styles tab takes the mod's styles off at once, no shop "
    L"needed.",
    L"Every shop has tiles to remove the mod's styles of that kind again.",
    L"Something broken? About > \"Report a problem on GitHub\" packs the logs into a zip and opens the bug report "
    L"form. Nothing is sent until you submit it.",
    L"Presets are only a start: every switch on the Settings tab can be changed at any time.",
    L"The conversion fits NPC styles to Jason's and Lucia's bodies. It runs once in the background while you play.",
};
constexpr int kTipCount = static_cast<int>(sizeof kTips / sizeof kTips[0]);
// the picture of each tip (number in tools/gen_gui_tips.py; 0 is the Random look card's)
constexpr int kTipPicture[kTipCount] = {1, 2, 3, 4, 5, 6, 7, 8, 7, 9, 10};
constexpr ULONGLONG kTipMs = 9000;
// which tip, and how far its time has run (in half seconds: the progress bar's steps)
int tip_now() { return static_cast<int>(GetTickCount64() / 500); }
int tip_index() { return static_cast<int>(GetTickCount64() / kTipMs % kTipCount); }
// a side picture at the size it is drawn (decoded and scaled by WIC, kept until the size changes)
struct SidePic {
    std::vector<uint8_t> px;
    int w = 0, h = 0;
};
SidePic g_side_pics[kGuiTipPicCount];
const SidePic* side_picture(int i, int w, int h)
{
    if (i < 0 || i >= kGuiTipPicCount || w <= 0 || h <= 0)
        return nullptr;
    SidePic& sp = g_side_pics[i];
    if (sp.w != w || sp.h != h) {
        sp.w = w;
        sp.h = h;
        if (!decode_image(kGuiTipPics[i], kGuiTipPicSizes[i], w, h, sp.px))
            sp.px.clear();
    }
    return sp.px.empty() ? nullptr : &sp;
}
int g_drawn_tip = -1;

void render(const State& s)
{
    const RECT area = game_client_area();
    const int sw = std::max(640L, area.right - area.left), sh = std::max(360L, area.bottom - area.top);
    const int u = std::max(5, std::min(sh / 108, sw / 160)); // 10 at 1080p
    // 0.32.280 (Nico: full screen, like the game's own menus): the window covers the whole game picture. Banner and
    // title on top, the tabs under them, the list on the left, the help for the chosen row on the right, the key
    // hints at the bottom.
    const int W = sw, H = sh;
    // 0.32.353 (Nico: "das Menü ist falsch", with a picture of the window before 0.32.287): the whole picture stays
    // covered, but the content is the old window again, a column in the middle: the banner as wide as the column,
    // title and intro under it, the tabs, the list (the preset cards) over the full width, the help box under it.
    const int edge = std::max(u * 3, sw * 7 / 100); // the key hints' distance from the right edge
    // dev.152: the column is wider (two-column pages), the banner keeps its old size in the middle above it
    const int col_w = std::min(W - 2 * edge, u * 120);
    const int pad = (W - col_w) / 2; // left / right margin of the content
    const int top = std::max(u * 2, sh * 5 / 100);
    const int banner_w = std::min(col_w, u * 100);
    const int banner_x = pad + (col_w - banner_w) / 2;
    const int banner_h = banner_w * static_cast<int>(kGuiBannerHeight) / static_cast<int>(kGuiBannerWidth);
    const int head_h = u * 7; // title + intro under the banner
    const int row_h = u * 44 / 10, row_gap = u * 4 / 10;
    const int tabs_h = u * 4;
    const int foot_h = u * 5;
    const int list_top = top + banner_h + u * 2 + head_h + u + tabs_h + u * 2;
    const int foot_y = H - top - foot_h;
    const int help_h = u * 13;
    const int kVisible = std::clamp((foot_y - u * 2 - help_h - u * 2 - list_top) / (row_h + row_gap), 4, 30);
    g_visible = kVisible;
    const int list_h = kVisible * (row_h + row_gap);
    const int list_w = col_w;
    const int help_x = pad - u, help_w = col_w + u; // the help box under the list, as wide as the rows

    const bool have_banner = decode_banner(banner_w, banner_h);
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp) {
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        return;
    }
    HGDIOBJ old_bmp = SelectObject(mem, bmp);
    auto* px = static_cast<uint8_t*>(bits);
    {
        Painter p(mem, u);
        p.fill(0, 0, W, H, kPanel);
        GdiFlush();
        // banner top left at its own shape (0.32.238: no fade)
        if (have_banner) {
            for (int y = 0; y < banner_h && top + y < H; ++y)
                for (int x = 0; x < banner_w && banner_x + x < W; ++x) {
                    const uint8_t* b = &g_banner[(static_cast<size_t>(y) * banner_w + x) * 4];
                    uint8_t* d = &px[(static_cast<size_t>(top + y) * W + banner_x + x) * 4];
                    d[0] = b[0];
                    d[1] = b[1];
                    d[2] = b[2];
                }
        }
        int y = top + banner_h + u * 2;
        // title + the page's intro, right of the banner
        const GuiPage* page = s.page >= 0 && s.page < static_cast<int>(s.pages.size()) ? &s.pages[s.page] : nullptr;
        {
            const int hx = pad;
            HFONT tf = p.font(30, FW_SEMIBOLD);
            const std::wstring title = wide(s.setup ? "Welcome to " + s.title : s.title);
            p.text(tf, kText, hx, y, title);
            const SIZE ts = p.measure(tf, title);
            {
                // beside the title in quiet text: the setup step, else the version
                HFONT cf = p.font(13, FW_NORMAL);
                const std::wstring side =
                    s.setup ? L"Step " + std::to_wstring(s.page + 1) + L" of " + std::to_wstring(s.pages.size())
                            : (s.version.empty() ? std::wstring() : wide(s.version));
                const SIZE cs = p.measure(cf, side);
                p.text(cf, kDim, hx + ts.cx + u * 3 / 2, y + ts.cy - cs.cy - u * 3 / 10, side);
            }
            std::wstring intro = page ? wide(page->intro) : std::wstring();
            if (s.waiting_vise)
                intro = L"Close the VISE menu to use this window";
            HFONT inf = p.font(16, FW_NORMAL);
            p.text(inf, s.waiting_vise ? kAccent : kText2, hx, y + ts.cy + u / 4, intro);
            y = top + banner_h + u * 2 + head_h + u;
        }
        // tabs: key cap, pills, key cap
        {
            const Keys k = keys_for(s.device, s.pad, s.setup);
            HFONT f = p.font(14, FW_SEMIBOLD);
            const int cap_h = tabs_h * 3 / 4;
            const int lw = p.keycap(pad, y + (tabs_h - cap_h) / 2, cap_h, k.page_l);
            int x = pad + lw + u;
            const int right_w = p.keycap(0, 0, cap_h, k.page_r, false);
            for (size_t i = 0; i < s.pages.size(); ++i) {
                std::wstring name = wide(s.pages[i].name);
                if (s.setup)
                    name = std::to_wstring(i + 1) + L"  " + name;
                const SIZE ns = p.measure(f, name);
                const int pw = ns.cx + u * 2;
                const bool on = static_cast<int>(i) == s.page;
                if (x + pw > W - pad - right_w - u)
                    break;
                // Plain tabs, the open one in primary text with a 2 px pink line under it
                p.text(f, on ? kText : kText2, x + (pw - ns.cx) / 2, y + (tabs_h - ns.cy) / 2, name);
                if (on)
                    p.fill(x + u / 2, y + tabs_h - std::max(2, u / 5), pw - u, std::max(2, u / 5), kAccent);
                x += pw + u / 2;
            }
            p.keycap(W - pad - right_w, y + (tabs_h - cap_h) / 2, cap_h, k.page_r);
            p.fill(pad, y + tabs_h, W - 2 * pad, std::max(1, u / 10), kBorder);
            y += tabs_h + u * 2;
        }
        // rows
        const int list_y = y;
        const GuiRow* selected = nullptr;
        int selected_card = -1;
        if (page) {
            const int cur = s.page < static_cast<int>(s.cursor.size()) ? s.cursor[s.page] : -1;
            HFONT lf = p.font(16, FW_NORMAL), lfb = p.font(16, FW_SEMIBOLD), vf = p.font(15, FW_SEMIBOLD),
                  sf = p.font(13, FW_SEMIBOLD), nf = p.font(13, FW_NORMAL);
            // dev.152 (Nico: buttons hidden at the bottom): a page can put its later rows into a right column; each
            // column scrolls on its own
            const int columns = right_column_start(*page) < 0 ? 1 : 2;
            const int col_gap = u * 3;
            for (int column = 0; column < columns; ++column) {
                const ColumnSpan span = column_span(*page, column);
                const int first = scroll_of(s, s.page, column);
                const int rw = columns == 1 ? list_w + u : (list_w + u - col_gap) / 2;
                const int rx = pad - u + column * (rw + col_gap);
                y = list_y;
                for (int i = first; i < span.hi && i < first + kVisible; ++i) {
                    const GuiRow& r = page->rows[i];
                    const bool sel = i == cur;
                    if (sel)
                        selected = &r;
                    const int cy = y + row_h / 2;
                    const std::wstring label = wide(r.label);
                    if (r.kind == GuiKind::Cards) {
                        // The presets as pictures side by side, name and points on the picture, the
                        // picked one lit up in pink
                        decode_pictures();
                        const int pick = picked_card(s, s.page, r);
                        if (sel)
                            selected_card = pick;
                        const int card_count = static_cast<int>(r.cards.size());
                        // The cards as one strip: no rounding, no space between them, the borders between
                        // them a little slanted; the cards not picked show their picture in black and white
                        const int ch = list_h - row_gap - u;
                        const int cw = card_count ? (rw - u) / card_count : 0;
                        const int sx0 = rx + u / 2, y0 = y + u / 2, slant = u * 3;
                        // The cards' text: name, badge, points and (Lite) the warning.
                        HFONT nf2 = p.font(20, FW_SEMIBOLD), bf = p.font(12, FW_NORMAL), pf = p.font(13, FW_NORMAL);
                        HFONT wf = p.font(13, FW_SEMIBOLD);
                        auto card_text_height = [&](int c) {
                            const GuiCard& card = r.cards[c];
                            const int x0 = sx0 + c * cw + (c ? u / 2 : 0);
                            int total = p.measure(nf2, wide(card.title)).cy + u;
                            if (!card.badge.empty())
                                total += p.measure(bf, wide(card.badge)).cy;
                            for (const std::string& b : card.bullets) {
                                RECT mr{x0 + u * 3, 0, x0 + cw - u * 5 / 2, 10000};
                                total += p.wrapped(pf, kText, mr, wide(b), false) + u / 2;
                            }
                            if (!card.warning.empty()) {
                                RECT mr{x0 + u * 3 / 2, 0, x0 + cw - u * 5 / 2, 10000};
                                total += u / 2 + p.wrapped(wf, kText, mr, L"\x26A0 " + wide(card.warning), false);
                            }
                            return total;
                        };
                        // The picture gives way to the text: it is as high as the longest card's text leaves room for, so
                        // no name ever stands on a picture and every card's text starts at the same height.
                        int text_most = 0;
                        for (int c = 0; c < card_count; ++c)
                            text_most = std::max(text_most, card_text_height(c));
                        const int pic_h = std::clamp(ch - u * 3 - text_most, ch * 15 / 100, ch * 42 / 100);
                        // the border left of card k at row yy (the strip's own two ends stay upright)
                        auto border = [&](int k, int yy) {
                            return sx0 + k * cw +
                                   (k == 0 || k == card_count ? 0 : slant / 2 - slant * yy / std::max(1, ch));
                        };
                        GdiFlush();
                        {
                            const int pw = static_cast<int>(kGuiPresetPicWidth),
                                      ph = static_cast<int>(kGuiPresetPicHeight);
                            const int span = cw + slant; // a card's picture reaches under both slanted borders
                            const double scale =
                                std::max(static_cast<double>(span) / pw, static_cast<double>(pic_h) / ph);
                            const double ox = (pw - span / scale) / 2.0,
                                         oy = (ph - pic_h / scale) / 4.0; // nearer the top: faces stay in a low picture
                            for (int yy = 0; yy < ch; ++yy) {
                                const bool in_pic = yy < pic_h;
                                const int sy = std::clamp(static_cast<int>(oy + yy / scale), 0, ph - 1);
                                int c = 0;
                                for (int X = sx0; X < sx0 + card_count * cw; ++X) {
                                    while (c + 1 < card_count && X >= border(c + 1, yy))
                                        ++c;
                                    uint8_t* d = &px[(static_cast<size_t>(y0 + yy) * W + X) * 4];
                                    const std::vector<uint8_t>& pic = g_pics[std::clamp(r.cards[c].picture, 0, 3)];
                                    if (!in_pic || pic.empty()) {
                                        d[0] = GetBValue(kPanel2);
                                        d[1] = GetGValue(kPanel2);
                                        d[2] = GetRValue(kPanel2);
                                        continue;
                                    }
                                    const int sx = std::clamp(
                                        static_cast<int>(ox + (X - (sx0 + c * cw - slant / 2)) / scale), 0, pw - 1);
                                    const uint8_t* q = &pic[(static_cast<size_t>(sy) * pw + sx) * 4];
                                    if (c == pick) {
                                        d[0] = q[0];
                                        d[1] = q[1];
                                        d[2] = q[2];
                                    } else {
                                        const int grey =
                                            (q[2] * 77 + q[1] * 150 + q[0] * 29) * 7 / 2560; // luma, at 70 %
                                        d[0] = d[1] = d[2] = static_cast<uint8_t>(grey);
                                    }
                                }
                            }
                        }
                        // lines: a hairline around the strip and along the slanted borders, the picked card in pink on top
                        {
                            // 0.32.398 (Nico: the pink slanted line looks pixelated): the slanted borders are set
                            // pixel by pixel with soft edges (each pixel takes the colour by the share of it the line
                            // covers); GDI's own lines have hard steps.
                            GdiFlush();
                            auto slanted = [&](int k, double width, COLORREF c) {
                                const bool upright = k == 0 || k == card_count;
                                for (int yy = 0; yy < ch; ++yy) {
                                    const double mid =
                                        sx0 + k * cw + 0.5 +
                                        (upright ? 0.0 : slant / 2.0 - slant * (yy + 0.5) / std::max(1, ch));
                                    const double left = mid - width / 2, right = mid + width / 2;
                                    for (int X = static_cast<int>(std::floor(left));
                                         X <= static_cast<int>(std::floor(right)); ++X) {
                                        if (X < 0 || X >= W)
                                            continue;
                                        const double cover = std::min<double>(X + 1, right) - std::max<double>(X, left);
                                        if (cover <= 0)
                                            continue;
                                        const int a = static_cast<int>(std::min(1.0, cover) * 256);
                                        uint8_t* d = &px[(static_cast<size_t>(y0 + yy) * W + X) * 4];
                                        d[0] = static_cast<uint8_t>((d[0] * (256 - a) + GetBValue(c) * a) >> 8);
                                        d[1] = static_cast<uint8_t>((d[1] * (256 - a) + GetGValue(c) * a) >> 8);
                                        d[2] = static_cast<uint8_t>((d[2] * (256 - a) + GetRValue(c) * a) >> 8);
                                    }
                                }
                            };
                            const int thin = std::max(1, u / 10), bold = std::max(2, u / 5);
                            const int strip_w = card_count * cw;
                            p.fill(sx0, y0, strip_w + 1, thin, kControl);
                            p.fill(sx0, y0 + ch - thin + 1, strip_w + 1, thin, kControl);
                            GdiFlush();
                            for (int k = 0; k <= card_count; ++k)
                                slanted(k, thin, kControl);
                            if (pick >= 0 && pick < card_count) {
                                // the picked card: top and bottom edge reach from one slanted side to the other
                                const int xt0 = border(pick, 0), xt1 = border(pick + 1, 0);
                                const int xb0 = border(pick, ch), xb1 = border(pick + 1, ch);
                                p.fill(xt0, y0, xt1 - xt0 + 1, bold, kAccent);
                                p.fill(xb0, y0 + ch - bold + 1, xb1 - xb0 + 1, bold, kAccent);
                                GdiFlush();
                                slanted(pick, bold, kAccent);
                                slanted(pick + 1, bold, kAccent);
                            }
                        }
                        for (int c = 0; c < card_count; ++c) {
                            const GuiCard& card = r.cards[c];
                            const bool on = c == pick;
                            // the text's left edge: right of the slanted border at the text's height
                            const int x0 = sx0 + c * cw + (c ? u / 2 : 0);
                            // name, badge and the points, on the picture's dark part
                            {
                                const std::wstring name = wide(card.title);
                                int ty = y0 + pic_h + u * 3 / 2;
                                p.text(nf2, on ? kText : kText2, x0 + u * 3 / 2, ty, name);
                                if (card.active) {
                                    // the preset in use: quiet green text beside the name, no chip
                                    HFONT af = p.font(13, FW_NORMAL);
                                    const SIZE ns2 = p.measure(nf2, name), as = p.measure(af, L"\x2713 Active");
                                    p.text(af, kGood, x0 + u * 3 / 2 + ns2.cx + u, ty + ns2.cy - as.cy - u * 2 / 10,
                                           L"\x2713 Active");
                                }
                                ty += p.measure(nf2, name).cy;
                                if (!card.badge.empty()) {
                                    const std::wstring bd = wide(card.badge);
                                    p.text(bf, on ? kAccent : kDim, x0 + u * 3 / 2, ty, bd);
                                    ty += p.measure(bf, bd).cy;
                                }
                                ty += u;
                                for (const std::string& b : card.bullets) {
                                    if (ty > y0 + ch - u * 2)
                                        break; // only when even the moved-up text does not fit
                                    p.ellipse(x0 + u * 3 / 2, ty + u * 7 / 10, u * 4 / 10, on ? kText2 : kDim);
                                    RECT br{x0 + u * 3, ty, x0 + cw - u * 5 / 2, y0 + ch - u};
                                    ty += p.wrapped(pf, on ? kText2 : kDim, br, wide(b)) + u / 2;
                                }
                                if (!card.warning.empty()) {
                                    // Lite warns that many styles look broken without the conversion
                                    ty += u / 2;
                                    RECT wr{x0 + u * 3 / 2, ty, x0 + cw - u * 5 / 2, y0 + ch - u / 2};
                                    p.wrapped(wf, on ? kWarn : RGB(160, 112, 40), wr, L"\x26A0 " + wide(card.warning));
                                }
                            }
                        }
                        y += list_h;
                        break;
                    }
                    if (r.kind == GuiKind::Text && r.headline) {
                        HFONT hf = p.font(28, FW_BOLD);
                        const SIZE hs = p.measure(hf, label);
                        p.text(hf, kAccent, rx + u, y + (row_h - hs.cy) / 2, label);
                        y += row_h + row_gap;
                        continue;
                    }
                    if (r.kind == GuiKind::Text) {
                        HFONT tf2 = p.font(13, FW_NORMAL);
                        RECT tr2{rx + u, y + u / 4, rx + rw - u, y + row_h + row_gap};
                        p.wrapped(tf2, kText2, tr2, label);
                        y += row_h + row_gap;
                        continue;
                    }
                    if (r.kind == GuiKind::Section) {
                        // A quiet heading in sentence case over a hairline
                        const SIZE ss = p.measure(sf, label);
                        p.text(sf, kText2, rx + u, y + row_h - ss.cy - u * 3 / 4, label);
                        p.fill(rx + u, y + row_h - std::max(1, u / 10), rw - u * 2, std::max(1, u / 10), kBorder);
                        y += row_h + row_gap;
                        continue;
                    }
                    if (r.kind == GuiKind::Action) {
                        // like the installer's buttons: selected = pink fill, else a card with a zinc-700 outline
                        p.box(rx, y, rw, row_h, u * 8 / 10, sel ? kAccent : kPanel2, sel ? kAccent : kControl);
                        const SIZE ls = p.measure(lfb, label);
                        p.text(lfb, sel ? kWhite : kText, rx + (rw - ls.cx) / 2, cy - ls.cy / 2, label);
                        y += row_h + row_gap;
                        continue;
                    }
                    if (sel) {
                        // the row under the cursor: a raised surface with a short pink edge
                        p.box(rx, y, rw, row_h, u * 8 / 10, kRaised, CLR_INVALID);
                        p.fill(rx, y + row_h / 4, std::max(2, u / 5), row_h / 2, kAccent);
                    }
                    const SIZE ls = p.measure(lf, label);
                    const int lx = rx + u * 2;
                    p.text(sel ? lfb : lf,
                           r.kind == GuiKind::Info || r.kind == GuiKind::Progress ? kDim : (sel ? kWhite : kText), lx,
                           cy - ls.cy / 2, label);
                    if (r.changed) // a small dot: not the recommended value
                        p.ellipse(lx + p.measure(sel ? lfb : lf, label).cx + u * 2 / 3, cy - u * 3 / 10, u * 6 / 10,
                                  kAccent);
                    const int right = rx + rw - u * 2;
                    if (r.kind == GuiKind::Toggle) {
                        const int th = u * 24 / 10, tw = u * 44 / 10;
                        const int tx = right - tw, ty = cy - th / 2;
                        p.box(tx, ty, tw, th, th / 2, r.on ? kAccent : kTrackOff, CLR_INVALID);
                        const int kd = th - u * 6 / 10;
                        p.ellipse(r.on ? tx + tw - kd - u * 3 / 10 : tx + u * 3 / 10, ty + u * 3 / 10, kd, kWhite);
                        if (!r.value.empty()) {
                            const int label_end = lx + p.measure(sel ? lfb : lf, label).cx + u * 2;
                            const std::wstring v = p.fitted(nf, wide(r.value), tx - u * 3 / 2 - label_end);
                            const SIZE vs = p.measure(nf, v);
                            p.text(nf, kDim, tx - u * 3 / 2 - vs.cx, cy - vs.cy / 2, v);
                        }
                    } else if (r.kind == GuiKind::Choice) {
                        // 0.32.270 (Nico: arrows too small for the mouse): two arrow buttons with the value between them
                        // at a fixed width, so the arrows stay in one column
                        const std::wstring v = wide(r.value);
                        const SIZE vs = p.measure(vf, v);
                        const int ab = row_h * 3 / 4, vw = std::max(u * 15, static_cast<int>(vs.cx) + u * 2);
                        const int rb = right + u, lb = rb - ab - vw - ab;
                        HFONT af = p.font(20, FW_SEMIBOLD);
                        const int abx[2] = {lb, rb - ab};
                        for (int side = 0; side < 2; ++side) {
                            const std::wstring g = side ? L"\x203A" : L"\x2039";
                            const SIZE gs = p.measure(af, g);
                            p.text(af, sel ? kText : kDim, abx[side] + (ab - gs.cx) / 2, cy - gs.cy / 2 - u / 10, g);
                        }
                        p.text(vf, sel ? kText : kText2, lb + ab + (vw - vs.cx) / 2, cy - vs.cy / 2, v);
                    } else {
                        const int label_end = lx + p.measure(sel ? lfb : lf, label).cx + u * 2;
                        const std::wstring v = p.fitted(vf, wide(r.value), right - label_end);
                        const SIZE vs = p.measure(vf, v);
                        p.text(vf, kText, right - vs.cx, cy - vs.cy / 2, v);
                        if (r.kind == GuiKind::Progress && r.progress >= 0) {
                            const int bw = rw - u * 4, bh = std::max(3, u * 4 / 10);
                            p.box(lx, y + row_h - bh - u / 3, bw, bh, bh / 2, kTrackOff, CLR_INVALID);
                            p.box(lx, y + row_h - bh - u / 3, std::max(bh, bw * std::clamp(r.progress, 0, 1000) / 1000),
                                  bh, bh / 2, kAccent, CLR_INVALID);
                        }
                    }
                    y += row_h + row_gap;
                }
                // A scroll bar right of the column whenever it has more rows than fit: a quiet track
                // with a pink thumb for the part in view
                const int span_n = span.hi - span.lo;
                if (span_n > kVisible) {
                    const int bw = std::max(3, u * 4 / 10), bx = rx + rw + u * 6 / 10;
                    const int track_h = list_h - row_gap;
                    const int thumb_h = std::max(u * 3, track_h * kVisible / span_n);
                    const int thumb_y = list_y + (track_h - thumb_h) *
                                                     std::clamp(first - span.lo, 0, span_n - kVisible) /
                                                     (span_n - kVisible);
                    p.box(bx, list_y, bw, track_h, bw / 2, kTrackOff, CLR_INVALID);
                    p.box(bx, thumb_y, bw, thumb_h, bw / 2, kAccent, CLR_INVALID);
                }
                // scroll marks
                HFONT mf = p.font(12, FW_SEMIBOLD);
                if (first > span.lo) {
                    p.text(mf, kDim, rx + rw - u * 6, list_y - u * 2, L"\x25B2 more");
                }
                if (first + kVisible < span.hi) {
                    p.text(mf, kDim, rx + rw - u * 6, list_y + list_h - u / 2, L"\x25BC more");
                }
                // dev.156 (Nico): the column without the cursor fades towards the page colour, so the one in use
                // stands out; X / square or Tab changes it
                if (columns == 2 && column != column_of(*page, std::max(cur, 0))) {
                    GdiFlush();
                    const int x0 = std::max(0, rx - u), x1 = std::min(W, rx + rw + u * 2);
                    const int y0 = std::max(0, list_y - u * 2), y1 = std::min(H, list_y + list_h + u);
                    for (int yy = y0; yy < y1; ++yy)
                        for (int xx = x0; xx < x1; ++xx) {
                            uint8_t* d = &px[(static_cast<size_t>(yy) * W + xx) * 4];
                            d[0] = static_cast<uint8_t>((d[0] * 2 + GetBValue(kPanel) * 3) / 5);
                            d[1] = static_cast<uint8_t>((d[1] * 2 + GetGValue(kPanel) * 3) / 5);
                            d[2] = static_cast<uint8_t>((d[2] * 2 + GetRValue(kPanel) * 3) / 5);
                        }
                    // dev.161 (Nico): over the faded column, which key brings the cursor there
                    const Keys keys = keys_for(s.device, s.pad, s.setup);
                    HFONT hf = p.font(15, FW_SEMIBOLD);
                    const std::wstring what = L"Switch column";
                    const SIZE ws = p.measure(hf, what);
                    const int cap_h = u * 3;
                    const int cap_w = p.keycap(0, 0, cap_h, keys.column, false);
                    const int bw = ws.cx + u + cap_w + u * 4, bh = std::max<int>(ws.cy, cap_h) + u * 2;
                    const int bx = rx + (rw - bw) / 2, by = list_y + (list_h - bh) / 2;
                    p.box(bx, by, bw, bh, u * 8 / 10, kRaised, kControl);
                    p.text(hf, kText, bx + u * 2, by + (bh - ws.cy) / 2, what);
                    p.keycap(bx + u * 2 + ws.cx + u, by + (bh - cap_h) / 2, cap_h, keys.column);
                }
            } // column
        }
        // help box for the selected row, under the list
        {
            y = list_y + list_h + u * 2;
            const int bx = help_x, bw = help_w;
            p.box(bx, y, bw, help_h, u * 8 / 10, kPanel2, kBorder);
            if (selected && selected->kind == GuiKind::Cards && selected_card >= 0 &&
                selected_card < static_cast<int>(selected->cards.size())) {
                const GuiCard& card = selected->cards[selected_card];
                HFONT hf = p.font(15, FW_SEMIBOLD), tf = p.font(14, FW_NORMAL), rf = p.font(13, FW_NORMAL);
                const std::wstring head = wide(card.title + (card.active ? "  (active now)" : ""));
                p.text(hf, kText, bx + u * 2, y + u * 3 / 2, head);
                const int head_h2 = p.measure(hf, head).cy;
                RECT tr{bx + u * 2, y + u * 3 / 2 + head_h2 + u / 2, bx + bw - u * 2, y + help_h - u * 4};
                const int used = p.wrapped(tf, kText2, tr, wide(card.help));
                if (!card.warning.empty()) {
                    RECT wr{tr.left, tr.top + used + u / 2, tr.right, y + help_h - u * 3};
                    p.wrapped(p.font(14, FW_SEMIBOLD), kWarn, wr, L"\x26A0 " + wide(card.warning));
                }
                const Keys k = keys_for(s.device, s.pad, s.setup);
                p.text(rf, kDim, bx + u * 2, y + help_h - u * 3,
                       L"\x2190 \x2192  Pick      " + k.select + L"  Use this preset");
            } else if (selected) {
                HFONT hf = p.font(15, FW_SEMIBOLD), tf = p.font(14, FW_NORMAL), rf = p.font(13, FW_NORMAL);
                const std::wstring head = wide(selected->label);
                p.text(hf, kText, bx + u * 2, y + u * 3 / 2, head);
                const int head_h2 = p.measure(hf, head).cy;
                RECT tr{bx + u * 2, y + u * 3 / 2 + head_h2 + u / 2, bx + bw - u * 2, y + help_h - u * 4};
                p.wrapped(tf, kText2, tr, wide(selected->help));
                if (!selected->recommended.empty()) {
                    const std::wstring rec = L"Recommended: " + wide(selected->recommended);
                    p.text(rf, kDim, bx + u * 2, y + help_h - u * 3, rec);
                    if (selected->changed) {
                        const SIZE rs = p.measure(rf, rec);
                        p.ellipse(bx + u * 2 + rs.cx + u * 3 / 2, y + help_h - u * 3 + rs.cy / 2 - u * 3 / 10,
                                  u * 6 / 10, kAccent);
                        p.text(rf, kText2, bx + u * 2 + rs.cx + u * 3 / 2 + u, y + help_h - u * 3, L"You changed this");
                    }
                }
            }
            y = foot_y;
        }
        // Beside the content, level with the list (only when the screen is wide enough): on the left
        // a card for the Random look with its picture and the combos that open it, on the right the tips with a picture
        // each and a bar that shows how long the tip stays
        {
            const int side_w = pad - u * 3 - edge;
            auto picture = [&](int index, int x0, int y0, int w, int h) {
                const SidePic* sp = side_picture(index, w, h);
                if (!sp)
                    return false;
                GdiFlush();
                for (int yy = 0; yy < h && y0 + yy < H; ++yy)
                    for (int xx = 0; xx < w && x0 + xx < W; ++xx) {
                        const uint8_t* b = &sp->px[(static_cast<size_t>(yy) * w + xx) * 4];
                        uint8_t* d = &px[(static_cast<size_t>(y0 + yy) * W + x0 + xx) * 4];
                        d[0] = b[0];
                        d[1] = b[1];
                        d[2] = b[2];
                    }
                return true;
            };
            if (side_w >= u * 22 && !s.setup) {
                // left: the Random look
                {
                    const int x0 = edge, ph = side_w * kGuiTipPicH[0] / kGuiTipPicW[0];
                    HFONT gf = CreateFontW(-(u * 34 / 10), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                           ANTIALIASED_QUALITY, 0, L"Bahnschrift Condensed");
                    HFONT tf = p.font(14, FW_NORMAL), lf2 = p.font(12, FW_NORMAL), vf2 = p.font(15, FW_SEMIBOLD);
                    const std::wstring note = L"A random look from every style in the game, free. Your own look comes "
                                              L"back when you close it.";
                    RECT mr{x0 + u * 2, 0, x0 + side_w - u * 2, 10000};
                    const int note_h = p.wrapped(tf, kText2, mr, note, false);
                    const int head_h3 = p.measure(gf, L"RANDOM LOOK").cy;
                    const int line_h = p.measure(lf2, L"Keyboard").cy + p.measure(vf2, L"Ctrl").cy + u;
                    const int th = ph + u * 3 / 2 + head_h3 + u / 2 + note_h + u * 3 / 2 + line_h * 2 + u;
                    p.box(x0, list_top, side_w, th, 0, kPanel2, kBorder);
                    picture(0, x0, list_top, side_w, ph);
                    int ty = list_top + ph + u * 3 / 2;
                    p.text(gf, RGB(255, 255, 255), x0 + u * 2, ty, L"RANDOM LOOK");
                    ty += head_h3 + u / 2;
                    RECT tr{x0 + u * 2, ty, x0 + side_w - u * 2, ty + note_h + u};
                    p.wrapped(tf, kText2, tr, note);
                    ty += note_h + u * 3 / 2;
                    const std::pair<const wchar_t*, std::wstring> combos[] = {
                        {L"Open with the keyboard", wide(s.hint_key)}, {L"Open with the controller", wide(s.hint_pad)}};
                    for (const auto& [what, combo] : combos) {
                        p.text(lf2, kDim, x0 + u * 2, ty, what);
                        ty += p.measure(lf2, what).cy;
                        p.text(vf2, kText, x0 + u * 2, ty, combo.empty() ? L"Off" : combo);
                        ty += p.measure(vf2, L"Ctrl").cy + u;
                    }
                    GdiFlush();
                    p.measure(tf, L" "); // another font selected before this one goes
                    DeleteObject(gf);
                }
                // right: the tips
                {
                    const int tx = W - pad + u * 3, tw = side_w;
                    HFONT hf = p.font(13, FW_SEMIBOLD), tf = p.font(14, FW_NORMAL);
                    const int tip = tip_index();
                    const int pic = kTipPicture[tip];
                    const int ph = tw * kGuiTipPicH[pic] / kGuiTipPicW[pic];
                    RECT mr{tx + u * 2, 0, tx + tw - u * 2, 10000};
                    const int text_h = p.wrapped(tf, kText2, mr, kTips[tip], false);
                    const int head_h3 = p.measure(hf, L"Tip").cy;
                    const int bar_h = std::max(3, u * 3 / 10);
                    const int th = ph + u * 3 / 2 + head_h3 + u + text_h + u * 2 + bar_h;
                    p.box(tx, list_top, tw, th, 0, kPanel2, kBorder);
                    picture(pic, tx, list_top, tw, ph);
                    p.text(hf, kAccent, tx + u * 2, list_top + ph + u * 3 / 2, L"Tip");
                    RECT tr{tx + u * 2, list_top + ph + u * 3 / 2 + head_h3 + u, tx + tw - u * 2,
                            list_top + th - bar_h};
                    p.wrapped(tf, kText2, tr, kTips[tip]);
                    // how long this tip stays: a bar along the box's lower edge
                    const int run = static_cast<int>(GetTickCount64() % kTipMs);
                    p.fill(tx, list_top + th - bar_h, tw, bar_h, kTrackOff);
                    p.fill(tx, list_top + th - bar_h,
                           std::min(tw, static_cast<int>(static_cast<int64_t>(tw) * (run + 500) / kTipMs)), bar_h,
                           kAccent);
                }
            }
        }
        const bool notes = s.notes_open;
        if (notes) {
            // the changelog over the whole window: title, the notes as GitHub lays them out, a scroll bar
            p.fill(0, 0, W, H, kPanel);
            const int nw = std::min(W - 2 * edge, u * 100), nx = (W - nw) / 2;
            HFONT tf = p.font(32, FW_SEMIBOLD);
            p.text(tf, kText, nx, top, wide(s.notes_title));
            const int head = top + p.measure(tf, L"X").cy + u * 2;
            p.fill(nx, head, nw, std::max(1, u / 10), kBorder);
            const RECT area{nx, head + u * 3, nx + nw - u * 3, foot_y - u * 2};
            const int area_h = area.bottom - area.top;
            const int total = draw_markdown(mem, u, area, s.notes_scroll, s.notes);
            const int most = std::max(0, total - area_h);
            g_notes_most = most;
            g_notes_page = std::max(u * 4, area_h - u * 4);
            g_notes_step = u * 6;
            if (most > 0) {
                const int sw2 = std::max(3, u * 4 / 10), sx = nx + nw - sw2;
                const int thumb_h = std::max(u * 3, area_h * area_h / total);
                const int thumb_y = area.top + (area_h - thumb_h) * std::min(s.notes_scroll, most) / most;
                p.box(sx, area.top, sw2, area_h, sw2 / 2, kTrackOff, CLR_INVALID);
                p.box(sx, thumb_y, sw2, thumb_h, sw2 / 2, kAccent, CLR_INVALID);
            }
        }
        const bool info = s.info_open && !notes;
        // footer: keys for the device in use
        if (!info) {
            // 0.32.291 (Nico, with a picture of the game's own menu): the hints at the bottom right like the game's:
            // white bold condensed capitals with a black outline, each followed by a white rounded key with dark text
            const Keys k = keys_for(s.device, s.pad, s.setup);
            HFONT f = CreateFontW(-(u * 30 / 10), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY,
                                  0, L"Bahnschrift Condensed");
            HFONT kf = p.font(13, FW_BOLD);
            const int cap_h = u * 34 / 10, o = std::max(2, u / 4);
            const int fy = foot_y + (foot_h - cap_h) / 2;
            std::vector<std::pair<std::wstring, std::wstring>> items;
            if (notes) {
                items = {{k.move, L"SCROLL"},
                         {k.page_l + L" " + k.page_r, L"PAGE"},
                         {k.column, L"GITHUB"},
                         {k.close, L"BACK"}};
            } else {
                items = {{k.move, L"MOVE"}, {k.change, L"CHANGE"}, {k.page_l + L" " + k.page_r, L"TAB"}};
                if (page && right_column_start(*page) >= 0)
                    items.push_back({k.column, L"COLUMN"});
                items.push_back({k.select, L"SELECT"});
                items.push_back({k.close, s.setup ? L"DONE" : L"BACK"});
            }
            auto key_w = [&](const std::wstring& cap) {
                return std::max(cap_h, static_cast<int>(p.measure(kf, cap).cx) + u * 3 / 2);
            };
            const int gap_in = u * 12 / 10, gap_out = u * 3;
            int total = 0;
            for (const auto& [cap, what] : items)
                total += p.measure(f, what).cx + gap_in + key_w(cap) + gap_out;
            int x = W - edge - (total - gap_out);
            for (const auto& [cap, what] : items) {
                const SIZE ws = p.measure(f, what);
                const int ty = fy + (cap_h - ws.cy) / 2;
                for (int dy = -o; dy <= o; ++dy)
                    for (int dx = -o; dx <= o; ++dx)
                        if ((dx || dy) && dx * dx + dy * dy <= o * o + 1)
                            p.text(f, RGB(8, 8, 8), x + dx, ty + dy, what);
                p.text(f, RGB(255, 255, 255), x, ty, what);
                x += ws.cx + gap_in;
                const int kw = key_w(cap);
                p.box(x, fy, kw, cap_h, u * 7 / 10, RGB(255, 255, 255), CLR_INVALID);
                const SIZE ks = p.measure(kf, cap);
                p.text(kf, RGB(24, 24, 27), x + (kw - ks.cx) / 2, fy + (cap_h - ks.cy) / 2, cap);
                x += kw + gap_out;
            }
            GdiFlush();
            p.measure(kf, L" "); // another font selected before this one goes
            DeleteObject(f);
        }
        if (info) {
            // the info window: over the middle of the menu, the text in two columns, a scroll bar, one way out
            const int bw = std::min(W - 2 * edge, u * 96), bh = H - 2 * top - u * 8;
            const int bx = (W - bw) / 2, by = top + u * 4;
            p.fill(bx - u * 2, by - u * 2, bw + u * 4, bh + u * 4, kPanel);
            p.box(bx, by, bw, bh, u * 8 / 10, kPanel2, kBorder);
            HFONT hf = p.font(22, FW_SEMIBOLD), lf = p.font(14, FW_NORMAL), vf = p.font(14, FW_SEMIBOLD),
                  sf = p.font(13, FW_SEMIBOLD);
            p.text(hf, kText, bx + u * 3, by + u * 2, wide(s.info_title));
            const int head = u * 2 + p.measure(hf, L"X").cy + u * 3 / 2;
            p.fill(bx + u * 3, by + head, bw - u * 6, std::max(1, u / 10), kBorder);
            const int foot = u * 6;
            const int line_h = u * 3;
            const int area_y = by + head + u, area_h = bh - head - u - foot;
            const int vis = std::max(3, area_h / line_h);
            g_info_visible = vis;
            const int n = static_cast<int>(s.info_lines.size());
            const int first = std::clamp(s.info_scroll, 0, std::max(0, n - vis));
            for (int i = first; i < n && i < first + vis; ++i) {
                const std::string& line = s.info_lines[i];
                const int ly = area_y + (i - first) * line_h;
                if (!line.empty() && line[0] == '\t') { // plain text (release notes), no columns
                    p.text(lf, kText, bx + u * 3, ly + u / 2, wide(line.substr(1)));
                    continue;
                }
                size_t c = line.find(": "), skip = 2;
                if (c == std::string::npos) {
                    c = line.find(" = ");
                    skip = 3;
                }
                if (c == std::string::npos) {
                    p.text(sf, kAccent, bx + u * 3, ly + u / 2, wide(line));
                    continue;
                }
                p.text(lf, kText2, bx + u * 3, ly + u / 2, wide(line.substr(0, c)));
                RECT vr{bx + bw * 42 / 100, ly + u / 2, bx + bw - u * 5, ly + line_h};
                SelectObject(mem, vf);
                SetTextColor(mem, kText);
                const std::wstring v = wide(line.substr(c + skip));
                DrawTextW(mem, v.c_str(), static_cast<int>(v.size()), &vr,
                          DT_SINGLELINE | DT_NOPREFIX | DT_PATH_ELLIPSIS);
            }
            if (n > vis) {
                const int sw2 = std::max(3, u * 4 / 10), sx = bx + bw - u * 2 - sw2;
                const int thumb_h = std::max(u * 3, area_h * vis / n);
                const int thumb_y = area_y + (area_h - thumb_h) * first / (n - vis);
                p.box(sx, area_y, sw2, area_h, sw2 / 2, kTrackOff, CLR_INVALID);
                p.box(sx, thumb_y, sw2, thumb_h, sw2 / 2, kAccent, CLR_INVALID);
            }
            // close: the one thing to do here
            const Keys k = keys_for(s.device, s.pad, s.setup);
            HFONT kf = p.font(13, FW_BOLD), cf = p.font(14, FW_SEMIBOLD);
            const int cap_h = u * 3;
            const int kw = std::max(cap_h, static_cast<int>(p.measure(kf, k.close).cx) + u * 3 / 2);
            const SIZE cs = p.measure(cf, L"Close");
            int x = bx + bw - u * 3 - cs.cx - u - kw;
            const int fy = by + bh - foot + (foot - cap_h) / 2;
            p.box(x, fy, kw, cap_h, u * 7 / 10, RGB(255, 255, 255), CLR_INVALID);
            const SIZE ks = p.measure(kf, k.close);
            p.text(kf, RGB(24, 24, 27), x + (kw - ks.cx) / 2, fy + (cap_h - ks.cy) / 2, k.close);
            p.text(cf, kText, x + kw + u, fy + (cap_h - cs.cy) / 2, L"Close");
            if (n > vis)
                p.text(lf, kDim, bx + u * 3, fy + (cap_h - p.measure(lf, L"X").cy) / 2,
                       std::to_wstring(first + 1) + L" - " + std::to_wstring(std::min(n, first + vis)) + L" of " +
                           std::to_wstring(n));
        }
        GdiFlush();
    }
    // alpha: the whole screen a little see-through (the world shows faintly behind, like the game's pause menu),
    // the banner solid
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const bool in_banner =
                have_banner && y >= top && y < top + banner_h && x >= banner_x && x < banner_x + banner_w;
            const int a = in_banner ? 255 : kAlpha;
            uint8_t* d = &px[(static_cast<size_t>(y) * W + x) * 4];
            d[0] = static_cast<uint8_t>(d[0] * a / 255);
            d[1] = static_cast<uint8_t>(d[1] * a / 255);
            d[2] = static_cast<uint8_t>(d[2] * a / 255);
            d[3] = static_cast<uint8_t>(a);
        }
    SelectObject(mem, old_bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    if (g_bitmap)
        DeleteObject(g_bitmap);
    g_bitmap = bmp;
    g_size = {W, H};
    g_place = {area.left + (sw - W) / 2, area.top + (sh - H) / 2};
}

void push(bool show)
{
    if (!g_window)
        return;
    if (!show || !g_bitmap) {
        ShowWindow(g_window, SW_HIDE);
        return;
    }
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, g_bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_window, screen, &g_place, &g_size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    // Only the first showing puts the window in front: a redraw must not climb over the mod's messages, which show
    // over the menu since 0.32.403.
    const UINT keep_order = IsWindowVisible(g_window) ? SWP_NOZORDER : 0;
    SetWindowPos(g_window, HWND_TOPMOST, g_place.x, g_place.y, g_size.cx, g_size.cy,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW | keep_order);
}

uint64_t g_drawn_serial = ~0ull;
bool g_shown = false;
void poke();

void ui_update()
{
    State copy;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (!g_state.open) {
            if (g_shown) {
                push(false);
                g_shown = false;
            }
            return;
        }
        if (g_state.serial == g_drawn_serial && g_shown == game_in_front() && tip_now() == g_drawn_tip)
            return;
        copy = g_state;
    }
    if (!game_in_front()) {
        if (g_shown)
            push(false);
        g_shown = false;
        return;
    }
    if (copy.serial != g_drawn_serial || !g_bitmap || tip_now() != g_drawn_tip) {
        g_drawn_tip = tip_now();
        render(copy);
        g_drawn_serial = copy.serial;
    }
    push(true);
    g_shown = true;
}

LRESULT CALLBACK window_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_TIMER:
        if (wp == kTimer)
            ui_update();
        return 0;
    case WM_NCHITTEST:
        return HTTRANSPARENT;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

DWORD WINAPI ui_thread(void*)
{
    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ExtendedShopsMenu";
    RegisterClassW(&wc);
    g_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                               wc.lpszClassName, L"ExtendedShops menu", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                               instance, nullptr);
    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    if (g_window)
        SetTimer(g_window, kTimer, 33, nullptr);
    g_thread_id = GetCurrentThreadId();
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == kRedraw) {
            ui_update();
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_window)
        DestroyWindow(g_window);
    g_window = nullptr;
    if (g_bitmap)
        DeleteObject(g_bitmap);
    g_bitmap = nullptr;
    g_banner.clear();
    g_banner_w = g_banner_h = 0;
    UnregisterClassW(wc.lpszClassName, instance);
    return 0;
}

void poke()
{
    if (const DWORD id = g_thread_id.load())
        PostThreadMessageW(id, kRedraw, 0, 0);
}

// ---- input (plugin thread) ----------------------------------------------------------------------------------------

struct PadState {
    DWORD packet;
    WORD buttons;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
};
using RawStateFn = DWORD(WINAPI*)(DWORD, PadState*);
using SetMaskFn = void(WINAPI*)(uint16_t);
using GetMaskFn = uint32_t(__cdecl*)(void);
RawStateFn g_raw = nullptr;
SetMaskFn g_set_mask = nullptr;
GetMaskFn g_get_mask = nullptr;
uint16_t g_my_mask = 0;

void find_pad()
{
    static bool tried = false;
    if (tried)
        return;
    tried = true;
    if (HMODULE proxy = GetModuleHandleW(L"xinput1_4.dll")) {
        g_raw =
            reinterpret_cast<RawStateFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_get_raw_state")));
        g_set_mask = reinterpret_cast<SetMaskFn>(
            reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_set_suppress_mask")));
        g_get_mask = reinterpret_cast<GetMaskFn>(
            reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_get_suppress_mask")));
        if (!g_raw)
            g_raw = reinterpret_cast<RawStateFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "XInputGetState")));
    }
    log(std::string("controller: raw pad ") + (g_raw ? "yes" : "NO") + ", button mask " + (g_set_mask ? "yes" : "no"));
}

void set_mask(uint16_t want)
{
    if (!g_set_mask || want == g_my_mask)
        return;
    const uint16_t now = g_get_mask ? static_cast<uint16_t>(g_get_mask()) : g_my_mask;
    g_set_mask(static_cast<uint16_t>((now & ~g_my_mask) | want));
    g_my_mask = want;
}

// kColumn (dev.156, Nico): X / square or Tab switches between the two columns of a page
enum : unsigned { kUp = 1, kDown = 2, kLeft = 4, kRight = 8, kA = 16, kB = 32, kLB = 64, kRB = 128, kColumn = 256 };

unsigned read_buttons(bool* any_pad)
{
    unsigned b = 0;
    PadState st{};
    if (g_raw && g_raw(0, &st) == 0) {
        const WORD w = st.buttons;
        if (w & 0x0001)
            b |= kUp;
        if (w & 0x0002)
            b |= kDown;
        if (w & 0x0004)
            b |= kLeft;
        if (w & 0x0008)
            b |= kRight;
        if (w & 0x1000)
            b |= kA;
        if (w & 0x2000)
            b |= kB;
        if (w & 0x0100)
            b |= kLB;
        if (w & 0x0200)
            b |= kRB;
        if (w & 0x4000)
            b |= kColumn;
        constexpr int kStick = 20000;
        if (st.ly > kStick)
            b |= kUp;
        if (st.ly < -kStick)
            b |= kDown;
        if (st.lx < -kStick)
            b |= kLeft;
        if (st.lx > kStick)
            b |= kRight;
        if (any_pad)
            *any_pad = b != 0;
    }
    if (game_in_front()) {
        const auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
        if (down(VK_UP))
            b |= kUp;
        if (down(VK_DOWN))
            b |= kDown;
        if (down(VK_LEFT))
            b |= kLeft;
        if (down(VK_RIGHT))
            b |= kRight;
        if (down(VK_RETURN) || down(VK_SPACE))
            b |= kA;
        if (down(VK_ESCAPE) || down(VK_BACK))
            b |= kB;
        if (down('Q'))
            b |= kLB;
        if (down('E'))
            b |= kRB;
        if (down(VK_TAB))
            b |= kColumn;
    }
    return b;
}

// Gameplay actions switched off on pad 0 each frame while the window is open (VISE 0.4.0 scripts/lib/ui_kit_game.luau,
// traced there for 1.0.2.1); the pad buttons are hidden by the mask anyway, this covers the sticks and the keyboard.
constexpr uint32_t kBlock[] = {
    0x4CF871D0, 0x0F39B3D4, 0x972F8D1E, 0xE8342FF2, 0x580C4473, 0xF1301666, 0xAC4BD4F1, 0xD9D0E1C0,
    0x8FFC75D6, 0xCEFD9220, 0x07CE1E61, 0xF84FA74F, 0xB2F377E8, 0xE30CD707, 0xDE794E3E, 0xDB096B85,
    0x06052D11, 0x7DCA9C75, 0xB73BCA77, 0xF19BE385, 0x9469BE68, 0xCEE12B50, 0xD0842EDF, 0xF78D7337,
    0x7F8D09B8, 0x9959A6F0, 0xF8982F00, 0xF63A17F9, 0x26A18F47, 0x09A92B8B, 0xF6BB7378, 0x424BD2D2,
    0xFEFAB9B4, 0x63A0D258, 0x65D24C98, 0x22E0F7E7, 0x9785CE13, 0x889A626F, 0x4D8FB4C1, 0xFDA83190,
};
constexpr uint32_t kPauseLook = 0xF4089660; // joaat("HUD_PauseMenu"), the game's pause look over the world

uint64_t native(const vise::Host& host, const char* name)
{
    uint64_t h = 0;
    return host.resolve_native_name(name, &h) == VISE_OK ? h : 0;
}

void block_controls(const vise::Host& host)
{
    static uint64_t disable = native(host, "PAD::DISABLE_CONTROL_ACTION");
    if (!disable)
        return;
    for (uint32_t a : kBlock) {
        vise::NativeCall c;
        c.push_i32(0);
        c.push_u32(a);
        c.push_bool(false);
        invoke_marked(host, "ui", disable, c);
    }
}

void pause_look(const vise::Host& host, bool on)
{
    static uint64_t play = native(host, "GRAPHICS::_PLAY_ANIMPOSTFX_STACKHASH");
    static uint64_t stop = native(host, "GRAPHICS::_STOP_ANIMPOSTFX_STACKHASH");
    const uint64_t fn = on ? play : stop;
    if (!fn)
        return;
    vise::NativeCall c;
    c.push_u32(kPauseLook);
    const bool ok = invoke_marked(host, "ui", fn, c) == VISE_OK;
    SetEnvironmentVariableW(L"EXTSHOPS_GUI_LOOK", on && ok ? L"1" : nullptr);
}

// 0.32.158 (Nico: arrow down showed the HUD, the character drew a weapon behind the window): the runners (Vodka,
// LarpCity) turn the keyboard into a pad themselves through GetAsyncKeyState in their own exe, past VISE's pad mask.
// Like vise-menu, the exe's import of GetAsyncKeyState / GetKeyState is pointed at a filter that answers "not held"
// while the window is open (this DLL's own calls go to user32 directly). The filter stays in place, inert, when the
// window is closed; it is taken out at shutdown when nobody hooked over it.
using KeyStateFn = SHORT(WINAPI*)(int);
std::atomic<bool> g_key_filter{false};
std::atomic<KeyStateFn> g_orig_async{nullptr}, g_orig_state{nullptr};
void** g_slot_async = nullptr;
void** g_slot_state = nullptr;

SHORT WINAPI filtered_async(int vk)
{
    if (g_key_filter.load(std::memory_order_acquire))
        return 0;
    const KeyStateFn f = g_orig_async.load(std::memory_order_acquire);
    return f ? f(vk) : 0;
}
SHORT WINAPI filtered_state(int vk)
{
    if (g_key_filter.load(std::memory_order_acquire))
        return 0;
    const KeyStateFn f = g_orig_state.load(std::memory_order_acquire);
    return f ? f(vk) : 0;
}

bool patch_slot(void** slot, void* to)
{
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
        return false;
    *slot = to;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

void install_key_filter()
{
    static bool tried = false;
    if (tried)
        return;
    tried = true;
    auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    if (!base)
        return;
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return;
    for (auto* imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); imp->Name; ++imp) {
        if (_stricmp(reinterpret_cast<const char*>(base + imp->Name), "user32.dll") != 0 || !imp->OriginalFirstThunk)
            continue;
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA*>(base + imp->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA*>(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal))
                continue;
            const char* fn = reinterpret_cast<const char*>(
                reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name);
            void** slot = reinterpret_cast<void**>(&slots->u1.Function);
            if (!g_slot_async && std::strcmp(fn, "GetAsyncKeyState") == 0) {
                g_orig_async = reinterpret_cast<KeyStateFn>(*slot);
                if (patch_slot(slot, reinterpret_cast<void*>(&filtered_async)))
                    g_slot_async = slot;
            } else if (!g_slot_state && std::strcmp(fn, "GetKeyState") == 0) {
                g_orig_state = reinterpret_cast<KeyStateFn>(*slot);
                if (patch_slot(slot, reinterpret_cast<void*>(&filtered_state)))
                    g_slot_state = slot;
            }
        }
    }
    log(std::string("keyboard filter for the game: GetAsyncKeyState ") + (g_slot_async ? "yes" : "no") +
        ", GetKeyState " + (g_slot_state ? "yes" : "no"));
}

void remove_key_filter()
{
    g_key_filter = false;
    if (g_slot_async && *g_slot_async == reinterpret_cast<void*>(&filtered_async))
        patch_slot(g_slot_async, reinterpret_cast<void*>(g_orig_async.load()));
    if (g_slot_state && *g_slot_state == reinterpret_cast<void*>(&filtered_state))
        patch_slot(g_slot_state, reinterpret_cast<void*>(g_orig_state.load()));
    g_slot_async = g_slot_state = nullptr;
}

unsigned g_was = 0;
uint64_t g_held_since = 0, g_last_repeat = 0;
double g_after_close = 0.0; // blocking goes on a moment after closing, until the buttons are let go
bool g_closed_pending = false;
bool g_closed_setup = false;
uint64_t g_insert_up_at = 0, g_vise_since = 0;
int g_insert_sent = 0;

void send_insert(bool down)
{
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = VK_INSERT;
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(VK_INSERT, MAPVK_VK_TO_VSC));
    in.ki.dwFlags = KEYEVENTF_EXTENDEDKEY | (down ? 0 : KEYEVENTF_KEYUP);
    if (down && !game_in_front())
        return; // Never type into another program
    SendInput(1, &in, sizeof in);
}

} // namespace

void gui_start(void (*logf)(const std::string&))
{
    g_log = logf;
    if (g_thread)
        return;
    g_thread = CreateThread(nullptr, 0, ui_thread, nullptr, 0, nullptr);
}

void gui_stop()
{
    set_mask(0);
    remove_key_filter();
    if (g_insert_up_at)
        send_insert(false);
    g_insert_up_at = 0;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_state.open = false;
    }
    g_open_flag = false;
    const DWORD id = g_thread_id.exchange(0);
    if (id)
        PostThreadMessageW(id, WM_QUIT, 0, 0);
    join_thread_within(g_thread, 1000, "mod window");
}

void gui_open(bool setup) { g_open_request = setup ? 2 : 1; }
// Opened from the game's pause menu, which already lays its own pause look over the world. The window
// then neither plays nor stops HUD_PauseMenu (stopping it would take the pause menu's own look away).
std::atomic<bool> g_open_without_look{false};
bool g_look_played = false;
void gui_open_over_pause_menu()
{
    g_open_without_look = true;
    g_open_request = 1;
}
void gui_close() { g_open_request = 3; }
bool gui_is_open() { return g_open_flag.load(std::memory_order_relaxed); }
bool gui_in_setup()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.open && g_state.setup;
}

int gui_page()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.page;
}

void gui_set_page(int page)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (page < 0 || page >= static_cast<int>(g_state.pages.size()) || page == g_state.page)
        return;
    g_state.page = page;
    fix_cursor(g_state, page, 1);
    ++g_state.serial;
    poke();
}

void gui_show_info(const std::string& title, const std::string& text)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.info_open = true;
    g_state.info_title = title;
    g_state.info_lines.clear();
    size_t at = 0;
    while (at < text.size()) {
        size_t nl = text.find('\n', at);
        if (nl == std::string::npos)
            nl = text.size();
        if (nl > at)
            g_state.info_lines.push_back(text.substr(at, nl - at));
        at = nl + 1;
    }
    g_state.info_scroll = 0;
    ++g_state.serial;
}

void gui_show_notes(const std::string& title, const std::string& markdown)
{
    std::vector<MarkdownBlock> doc = parse_markdown(markdown);
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.notes_open = true;
    g_state.notes_title = title;
    g_state.notes = std::move(doc);
    g_state.notes_scroll = 0;
    ++g_state.serial;
}

void gui_set_random_hint(const std::string& keys, const std::string& pad)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_state.hint_key == keys && g_state.hint_pad == pad)
        return;
    g_state.hint_key = keys;
    g_state.hint_pad = pad;
    ++g_state.serial;
}

void gui_set_content(const std::string& title, const std::string& version, std::vector<GuiPage> pages)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    bool same = title == g_state.title && version == g_state.version && pages.size() == g_state.pages.size();
    for (size_t i = 0; same && i < pages.size(); ++i) {
        const GuiPage& a = pages[i];
        const GuiPage& b = g_state.pages[i];
        same = a.name == b.name && a.intro == b.intro && a.right_from == b.right_from && a.rows.size() == b.rows.size();
        for (size_t j = 0; same && j < a.rows.size(); ++j) {
            const GuiRow& x = a.rows[j];
            const GuiRow& y = b.rows[j];
            same = x.kind == y.kind && x.id == y.id && x.label == y.label && x.help == y.help && x.value == y.value &&
                   x.on == y.on && x.progress == y.progress && x.recommended == y.recommended &&
                   x.changed == y.changed && x.cards == y.cards && x.card == y.card && x.focus == y.focus &&
                   x.headline == y.headline;
        }
    }
    if (same)
        return;
    g_state.title = title;
    g_state.version = version;
    g_state.pages = std::move(pages);
    if (g_state.page >= static_cast<int>(g_state.pages.size()))
        g_state.page = 0;
    for (int p = 0; p < static_cast<int>(g_state.pages.size()); ++p)
        fix_cursor(g_state, p, 1);
    ++g_state.serial;
    poke();
}

namespace {
// 1.0.29 (Nico: the game's alert went away on any key): a notice in the middle of the screen (notify_alert) holds
// every key, button and gameplay control until Enter / Space / pad A is pressed. A key already held when it came up
// counts only after it was let go, so the notice cannot close the moment it appears.
std::atomic<bool> g_notice_up{false};
bool g_notice_armed = false; // all buttons were let go once since the notice came up

bool hold_for_notice(const vise::Host& host)
{
    if (!g_notice_up.load())
        return false;
    install_key_filter();
    g_key_filter = true;
    set_mask(0xFFFF);
    block_controls(host);
    const unsigned b = read_buttons(nullptr);
    if (!game_in_front())
        return true;
    if (!g_notice_armed) {
        g_notice_armed = b == 0;
        return true;
    }
    if (b & kA) {
        g_notice_up = false;
        g_after_close = 0.6; // the keys stay held from the game until let go
        log("notice confirmed");
    }
    return true;
}
} // namespace

void gui_notice_hold()
{
    g_notice_armed = false;
    g_notice_up = true;
}
bool gui_notice_waiting() { return g_notice_up.load(); }

std::vector<GuiInput> gui_tick(const vise::Host& host, double dt, bool vise_menu_open)
{
    std::vector<GuiInput> out;
    find_pad();
    {
        // a pause look left on by a copy of the mod that was unloaded while its window was open
        static bool checked = false;
        if (!checked) {
            checked = true;
            if (GetEnvironmentVariableW(L"EXTSHOPS_GUI_LOOK", nullptr, 0) != 0)
                pause_look(host, false);
        }
    }
    const int req = g_open_request.exchange(0);
    const uint64_t now_ms = GetTickCount64();
    if (req == 1 || req == 2) {
        bool was_open;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            was_open = g_state.open;
            g_state.open = true;
            g_state.setup = req == 2 || (was_open && g_state.setup);
            if (!was_open) {
                g_state.page = 0;
                g_state.info_open = false;
                g_state.notes_open = false;
            }
            g_state.waiting_vise = vise_menu_open;
            g_state.device = last_input_device();
            g_state.pad = last_pad_kind();
            fix_cursor(g_state, g_state.page, 1);
            ++g_state.serial;
        }
        if (!was_open) {
            g_was = read_buttons(nullptr); // a key still held from opening is no press
            g_insert_sent = 0;
            g_vise_since = now_ms;
            g_look_played = !g_open_without_look.exchange(false);
            if (g_look_played)
                pause_look(host, true);
            log(std::string("opened") + (req == 2 ? " (first-start setup)" : "") +
                (vise_menu_open ? ", VISE menu open" : ""));
        }
        g_open_flag = true;
        poke();
    } else if (req == 3 && g_open_flag.load()) {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_closed_setup = g_state.setup;
        g_state.open = false;
        g_state.setup = false;
        g_closed_pending = true;
        ++g_state.serial;
    }
    if (g_insert_up_at && now_ms >= g_insert_up_at) {
        send_insert(false);
        g_insert_up_at = 0;
    }

    bool open;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        open = g_state.open;
    }
    if (!open && hold_for_notice(host))
        return out;
    if (!open) {
        if (g_closed_pending) {
            g_closed_pending = false;
            g_open_flag = false;
            g_after_close = 0.6;
            if (g_look_played)
                pause_look(host, false);
            g_look_played = false;
            out.push_back({"__closed", g_closed_setup ? 1 : 0});
            log("closed");
            poke();
        }
        if (g_after_close > 0.0) {
            g_after_close -= dt;
            const unsigned b = read_buttons(nullptr);
            block_controls(host);
            if (g_after_close <= 0.0 || b == 0) {
                if (b == 0)
                    g_after_close = 0.0;
                set_mask(0);
                g_key_filter = false;
            }
        }
        return out;
    }

    // open: the game gets no pad button, no key and no gameplay control
    install_key_filter();
    g_key_filter = true;
    set_mask(0xFFFF);
    block_controls(host);
    bool pad_used = false;
    const unsigned b = read_buttons(&pad_used);
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        const InputDevice dev = last_input_device();
        const PadKind pk = last_pad_kind();
        if (dev != g_state.device || pk != g_state.pad) {
            g_state.device = dev;
            g_state.pad = pk;
            ++g_state.serial;
            poke();
        }
        if (g_state.waiting_vise != vise_menu_open) {
            g_state.waiting_vise = vise_menu_open;
            ++g_state.serial;
            poke();
        }
    }
    if (vise_menu_open) {
        // Opened from the VISE menu: it still has the keys. Its Insert key closes it (any toggle key setting);
        // once more after 2.5 s if it is still open, then it is left to the player.
        if ((g_insert_sent == 0 || (g_insert_sent == 1 && now_ms - g_vise_since > 2500)) && game_in_front()) {
            ++g_insert_sent;
            g_vise_since = now_ms;
            send_insert(true);
            g_insert_up_at = now_ms + 120;
            log("VISE menu still open: Insert sent to close it");
        }
        g_was = b;
        return out;
    }
    if (!game_in_front()) {
        g_was = b;
        return out;
    }
    const unsigned pressed = b & ~g_was;
    unsigned fire = pressed;
    if (pressed & (kUp | kDown | kLeft | kRight)) {
        g_held_since = g_last_repeat = now_ms;
    } else if ((b & (kUp | kDown | kLeft | kRight)) && now_ms - g_held_since >= 350 && now_ms - g_last_repeat >= 90) {
        g_last_repeat = now_ms;
        fire |= b & (kUp | kDown | kLeft | kRight);
    }
    g_was = b;
    if (!fire)
        return out;
    std::lock_guard<std::mutex> lock(g_mutex);
    State& s = g_state;
    if (s.notes_open) {
        // the changelog: scroll, open the release page on GitHub, or close it (back to the menu)
        const int most = g_notes_most.load();
        if (fire & kB)
            s.notes_open = false;
        else if (fire & kColumn)
            out.push_back({"upd_github", 0});
        else if (fire & kUp)
            s.notes_scroll = std::clamp(s.notes_scroll - g_notes_step.load(), 0, most);
        else if (fire & kDown)
            s.notes_scroll = std::clamp(s.notes_scroll + g_notes_step.load(), 0, most);
        else if (fire & kLB)
            s.notes_scroll = std::clamp(s.notes_scroll - g_notes_page.load(), 0, most);
        else if (fire & kRB)
            s.notes_scroll = std::clamp(s.notes_scroll + g_notes_page.load(), 0, most);
        ++s.serial;
        poke();
        return out;
    }
    if (s.info_open) {
        // the info window: scroll, or close it (back to the menu, which stays open)
        const int most = std::max(0, static_cast<int>(s.info_lines.size()) - g_info_visible.load());
        if (fire & (kB | kA))
            s.info_open = false;
        else if (fire & kUp)
            s.info_scroll = std::clamp(s.info_scroll - 1, 0, most);
        else if (fire & kDown)
            s.info_scroll = std::clamp(s.info_scroll + 1, 0, most);
        else if (fire & kLB)
            s.info_scroll = std::clamp(s.info_scroll - g_info_visible.load(), 0, most);
        else if (fire & kRB)
            s.info_scroll = std::clamp(s.info_scroll + g_info_visible.load(), 0, most);
        ++s.serial;
        poke();
        return out;
    }
    if (fire & kB) {
        g_closed_setup = s.setup;
        s.open = false;
        s.setup = false;
        g_closed_pending = true;
        ++s.serial;
        poke();
        return out;
    }
    const int pages = static_cast<int>(s.pages.size());
    if (pages && (fire & (kLB | kRB))) {
        s.page = (s.page + ((fire & kRB) ? 1 : -1) + pages) % pages;
        fix_cursor(s, s.page, 1);
        ++s.serial;
    }
    if (fire & kColumn)
        switch_column(s);
    if (fire & kUp)
        move_cursor(s, -1);
    else if (fire & kDown)
        move_cursor(s, 1);
    if (s.page >= 0 && s.page < pages && s.page < static_cast<int>(s.cursor.size())) {
        const int c = s.cursor[s.page];
        if (c >= 0 && c < static_cast<int>(s.pages[s.page].rows.size())) {
            const GuiRow& r = s.pages[s.page].rows[c];
            if (r.kind == GuiKind::Cards) {
                const int n = static_cast<int>(r.cards.size());
                int pick = picked_card(s, s.page, r);
                if (fire & (kLeft | kRight)) {
                    pick = std::clamp(pick + ((fire & kRight) ? 1 : -1), 0, std::max(0, n - 1));
                    s.card.resize(s.pages.size(), -1);
                    s.card[s.page] = pick;
                    ++s.serial;
                }
                if (fire & kA)
                    out.push_back({r.id, pick});
            } else if ((fire & kA) && r.kind != GuiKind::Info)
                out.push_back({r.id, r.kind == GuiKind::Choice ? 1 : 0});
            else if ((fire & (kLeft | kRight)) && (r.kind == GuiKind::Choice || r.kind == GuiKind::Toggle))
                out.push_back({r.id, (fire & kRight) ? 1 : -1});
        }
    }
    poke();
    return out;
}

} // namespace extshops
