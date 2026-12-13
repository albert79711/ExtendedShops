#include "mod_gui.hpp"

#include "gui_banner.hpp"
#include "gui_presets.hpp"
#include "input_device.hpp"

#include <windows.h>
#include <objidl.h>
#include <wincodec.h>

#include <algorithm>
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

constexpr int kVisible = 9; // rows in the list at once (the rest scrolls)

struct State {
    bool open = false, setup = false;
    bool waiting_vise = false; // opened from the VISE menu, which is still open
    int page = 0;
    std::vector<int> cursor;   // per page: the selected row
    std::vector<int> scroll;   // per page: the first row shown
    std::vector<int> card;     // per page: the picked card of a Cards row (-1 = the row's own pick)
    std::string title, version;
    std::vector<GuiPage> pages;
    InputDevice device = InputDevice::Keyboard;
    PadKind pad = PadKind::Xbox;
    uint64_t serial = 0; // + 1 on every change the window must draw
};
std::mutex g_mutex;
State g_state;

std::atomic<bool> g_open_flag{false};
std::atomic<int> g_open_request{0}; // 1 open, 2 open as setup, 3 close

bool selectable(const GuiRow& r)
{
    return r.kind == GuiKind::Toggle || r.kind == GuiKind::Choice || r.kind == GuiKind::Action || r.kind == GuiKind::Cards;
}

int picked_card(const State& s, int page, const GuiRow& r)
{
    const int n = static_cast<int>(r.cards.size());
    int c = page < static_cast<int>(s.card.size()) ? s.card[page] : -1;
    if (c < 0)
        c = r.card;
    return n ? std::clamp(c, 0, n - 1) : 0;
}

// Mutex held. Keeps the page's cursor on a selectable row and in view.
void fix_cursor(State& s, int page, int dir)
{
    if (page < 0 || page >= static_cast<int>(s.pages.size()))
        return;
    s.cursor.resize(s.pages.size(), -1);
    s.scroll.resize(s.pages.size(), 0);
    s.card.resize(s.pages.size(), -1);
    const auto& rows = s.pages[page].rows;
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
    int& sc = s.scroll[page];
    if (c >= 0) {
        // a section right above the cursor stays in view with it
        const int top = (c > 0 && rows[c - 1].kind == GuiKind::Section) ? c - 1 : c;
        if (top < sc)
            sc = top;
        if (c >= sc + kVisible)
            sc = c - kVisible + 1;
    }
    sc = std::clamp(sc, 0, std::max(0, n - kVisible));
}

void move_cursor(State& s, int dir)
{
    if (s.page < 0 || s.page >= static_cast<int>(s.pages.size()))
        return;
    const auto& rows = s.pages[s.page].rows;
    const int n = static_cast<int>(rows.size());
    if (n == 0)
        return;
    s.cursor.resize(s.pages.size(), -1);
    int i = s.cursor[s.page] < 0 ? 0 : s.cursor[s.page];
    for (int k = 0; k < n; ++k) {
        i = (i + dir + n) % n;
        if (selectable(rows[i]))
            break;
    }
    s.cursor[s.page] = i;
    fix_cursor(s, s.page, dir);
    ++s.serial;
}

// ---- drawing (UI thread) ------------------------------------------------------------------------------------------

constexpr COLORREF kPanel = RGB(17, 17, 22);
constexpr COLORREF kPanel2 = RGB(26, 26, 33);   // boxes
constexpr COLORREF kBorder = RGB(48, 48, 58);
constexpr COLORREF kWhite = RGB(255, 255, 255);
constexpr COLORREF kText = RGB(214, 214, 222);
constexpr COLORREF kDim = RGB(138, 138, 152);
constexpr COLORREF kAccent = RGB(232, 74, 160); // the pink of the game's menus
constexpr COLORREF kAccentSoft = RGB(70, 31, 56);
constexpr COLORREF kAccentLine = RGB(122, 48, 94);
constexpr COLORREF kGreen = RGB(90, 210, 120);
constexpr COLORREF kTrackOff = RGB(64, 64, 76);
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
        SUCCEEDED(scaler->Initialize(conv, static_cast<UINT>(w), static_cast<UINT>(h), WICBitmapInterpolationModeFant)) &&
        SUCCEEDED(scaler->CopyPixels(nullptr, static_cast<UINT>(w) * 4, static_cast<UINT>(px.size()), px.data()));
    for (IUnknown* p : {static_cast<IUnknown*>(scaler), static_cast<IUnknown*>(conv), static_cast<IUnknown*>(frame),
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
            log("the banner could not be decoded (window without it)");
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

std::wstring wide(const std::string& s)
{
    if (s.empty())
        return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

bool game_in_front()
{
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    return w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId();
}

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

struct Keys {
    std::wstring move, change, select, page_l, page_r, close;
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
    } else if (p == PadKind::PlayStation) {
        k.select = L"\x2715";
        k.page_l = L"L1";
        k.page_r = L"R1";
        k.close = L"\x25CB";
    } else {
        k.select = L"A";
        k.page_l = L"LB";
        k.page_r = L"RB";
        k.close = L"B";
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
        HFONT f = CreateFontW(-(u_ * tenths / 10), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY,
                              0, L"Segoe UI");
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
        HPEN p = line == CLR_INVALID ? static_cast<HPEN>(GetStockObject(NULL_PEN)) : CreatePen(PS_SOLID, std::max(1, u_ / 8), line);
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
        HFONT f = font(12, FW_BOLD);
        const SIZE s = measure(f, t);
        const int w = std::max(h, static_cast<int>(s.cx) + u_ * 3 / 2);
        if (draw) {
            box(x, y, w, h, u_ / 2, RGB(44, 44, 54), RGB(78, 78, 92));
            text(f, kWhite, x + (w - s.cx) / 2, y + (h - s.cy) / 2, t);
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

void render(const State& s)
{
    std::pair<HWND, long> game{nullptr, 0};
    EnumWindows(find_game_window, reinterpret_cast<LPARAM>(&game));
    RECT area{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (game.first) {
        GetClientRect(game.first, &area);
        MapWindowPoints(game.first, nullptr, reinterpret_cast<POINT*>(&area), 2);
    }
    const int sw = std::max(640L, area.right - area.left), sh = std::max(360L, area.bottom - area.top);
    const int u = std::max(5, std::min(sh / 108, sw / 160)); // 10 at 1080p
    const int W = std::min(u * 88, sw * 92 / 100);
    const int pad = u * 3;
    const int banner_h = W * static_cast<int>(kGuiBannerHeight) / static_cast<int>(kGuiBannerWidth);
    const int row_h = u * 44 / 10, row_gap = u * 4 / 10;
    const int list_h = kVisible * (row_h + row_gap);
    const int help_h = u * 15; // 0.32.168: title + 3 lines + key line without overlap
    const int tabs_h = u * 4;
    const int head_h = u * 7;
    const int foot_h = u * 5;
    const int H = banner_h + head_h + tabs_h + u * 2 + list_h + u + help_h + foot_h + pad / 2;

    const bool have_banner = decode_banner(W, banner_h);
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
        // banner, fading into the panel at its bottom
        if (have_banner) {
            const int fade_from = banner_h * 55 / 100;
            for (int y = 0; y < banner_h; ++y) {
                const int t = y < fade_from ? 0 : (y - fade_from) * 255 / std::max(1, banner_h - fade_from);
                for (int x = 0; x < W; ++x) {
                    const uint8_t* b = &g_banner[(static_cast<size_t>(y) * W + x) * 4];
                    uint8_t* d = &px[(static_cast<size_t>(y) * W + x) * 4];
                    d[0] = static_cast<uint8_t>((b[0] * (255 - t) + GetBValue(kPanel) * t) / 255);
                    d[1] = static_cast<uint8_t>((b[1] * (255 - t) + GetGValue(kPanel) * t) / 255);
                    d[2] = static_cast<uint8_t>((b[2] * (255 - t) + GetRValue(kPanel) * t) / 255);
                }
            }
        }
        // version chip on the banner, top right
        if (!s.version.empty()) {
            HFONT f = p.font(12, FW_SEMIBOLD);
            const std::wstring v = wide("v" + s.version);
            const SIZE vs = p.measure(f, v);
            const int cw = vs.cx + u * 2, ch = vs.cy + u * 2 / 3;
            p.box(W - pad - cw, pad * 2 / 3, cw, ch, ch / 2, RGB(30, 22, 34), kAccentLine);
            p.text(f, kWhite, W - pad - cw + u, pad * 2 / 3 + u / 3, v);
        }
        int y = banner_h - u;
        // title + the page's intro
        const GuiPage* page = s.page >= 0 && s.page < static_cast<int>(s.pages.size()) ? &s.pages[s.page] : nullptr;
        {
            HFONT tf = p.font(26, FW_BOLD);
            const std::wstring title = wide(s.setup ? "Welcome to " + s.title : s.title);
            p.text(tf, kWhite, pad, y, title);
            const SIZE ts = p.measure(tf, title);
            if (s.setup) {
                // step chip beside the title
                HFONT cf = p.font(12, FW_BOLD);
                const std::wstring step = L"SETUP  " + std::to_wstring(s.page + 1) + L" / " + std::to_wstring(s.pages.size());
                const SIZE cs = p.measure(cf, step);
                const int cw = cs.cx + u * 2, ch = cs.cy + u * 2 / 3;
                p.box(pad + ts.cx + u * 3 / 2, y + (ts.cy - ch) / 2, cw, ch, ch / 2, kAccent, CLR_INVALID);
                p.text(cf, kWhite, pad + ts.cx + u * 3 / 2 + u, y + (ts.cy - ch) / 2 + u / 3, step);
            }
            std::wstring intro = page ? wide(page->intro) : std::wstring();
            if (s.waiting_vise)
                intro = L"Close the VISE menu to use this window";
            HFONT inf = p.font(15, FW_NORMAL);
            p.text(inf, s.waiting_vise ? kAccent : kDim, pad, y + ts.cy + u / 4, intro);
            y += head_h;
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
                const int pw = ns.cx + u * 3;
                const bool on = static_cast<int>(i) == s.page;
                if (x + pw > W - pad - right_w - u)
                    break;
                p.box(x, y, pw, tabs_h, tabs_h / 2, on ? kAccent : kPanel2, on ? kAccent : kBorder);
                p.text(f, on ? kWhite : kText, x + (pw - ns.cx) / 2, y + (tabs_h - ns.cy) / 2, name);
                x += pw + u * 2 / 3;
            }
            p.keycap(W - pad - right_w, y + (tabs_h - cap_h) / 2, cap_h, k.page_r);
            y += tabs_h + u * 2;
        }
        // rows
        const int list_y = y;
        const GuiRow* selected = nullptr;
        int selected_card = -1;
        if (page) {
            const int cur = s.page < static_cast<int>(s.cursor.size()) ? s.cursor[s.page] : -1;
            const int first = s.page < static_cast<int>(s.scroll.size()) ? s.scroll[s.page] : 0;
            const int n = static_cast<int>(page->rows.size());
            HFONT lf = p.font(16, FW_NORMAL), lfb = p.font(16, FW_SEMIBOLD), vf = p.font(15, FW_SEMIBOLD),
                  sf = p.font(12, FW_BOLD), nf = p.font(13, FW_NORMAL);
            const int rx = pad - u, rw = W - 2 * rx;
            for (int i = first; i < n && i < first + kVisible; ++i) {
                const GuiRow& r = page->rows[i];
                const bool sel = i == cur;
                if (sel)
                    selected = &r;
                const int cy = y + row_h / 2;
                const std::wstring label = wide(r.label);
                if (r.kind == GuiKind::Cards) {
                    // 0.32.152 (Nico): the presets as pictures side by side, name and points on the picture, the
                    // picked one lit up in pink
                    decode_pictures();
                    const int pick = picked_card(s, s.page, r);
                    if (sel)
                        selected_card = pick;
                    const int n = static_cast<int>(r.cards.size());
                    const int gap = u * 3 / 2, ch = list_h - row_gap - u;
                    const int cw = n ? (rw - u - gap * (n - 1)) / n : 0;
                    const int rad = u;
                    for (int c = 0; c < n; ++c) {
                        const GuiCard& card = r.cards[c];
                        const bool on = c == pick;
                        const int x0 = rx + u / 2 + c * (cw + gap), y0 = y + u / 2;
                        GdiFlush();
                        const std::vector<uint8_t>& pic = g_pics[std::clamp(card.picture, 0, 3)];
                        const int pw = static_cast<int>(kGuiPresetPicWidth), ph = static_cast<int>(kGuiPresetPicHeight);
                        // cover: the picture fills the card's upper part at full width, the lower part fades to dark
                        const double scale = std::max(static_cast<double>(cw) / pw, static_cast<double>(ch) * 0.62 / ph);
                        const double ox = (pw - cw / scale) / 2.0;
                        for (int yy = 0; yy < ch; ++yy) {
                            const double tt = std::clamp((yy - ch * 0.30) / (ch * 0.26), 0.0, 1.0);
                            const double shade = (1.0 - 0.9 * tt) * (on ? 1.0 : 0.5);
                            const int sy = std::min(ph - 1, static_cast<int>(yy / scale));
                            for (int xx = 0; xx < cw; ++xx) {
                                const int cx = xx < rad ? rad - xx : (xx >= cw - rad ? xx - (cw - rad - 1) : 0);
                                const int cy = yy < rad ? rad - yy : (yy >= ch - rad ? yy - (ch - rad - 1) : 0);
                                if (cx && cy && cx * cx + cy * cy > rad * rad)
                                    continue;
                                uint8_t* d = &px[(static_cast<size_t>(y0 + yy) * W + x0 + xx) * 4];
                                uint8_t b = 20, g = 18, rr = 26;
                                if (!pic.empty()) {
                                    const int sx = std::clamp(static_cast<int>(ox + xx / scale), 0, pw - 1);
                                    const uint8_t* q = &pic[(static_cast<size_t>(sy) * pw + sx) * 4];
                                    b = q[0];
                                    g = q[1];
                                    rr = q[2];
                                }
                                // fade toward a deep purple-black, like the banner's ground
                                d[0] = static_cast<uint8_t>(b * shade + 24 * (1.0 - shade));
                                d[1] = static_cast<uint8_t>(g * shade + 14 * (1.0 - shade));
                                d[2] = static_cast<uint8_t>(rr * shade + 22 * (1.0 - shade));
                            }
                        }
                        // frame: the picked card in pink with a soft glow, the others a thin line
                        {
                            HGDIOBJ ob = SelectObject(mem, GetStockObject(NULL_BRUSH));
                            if (on) {
                                const int gl[3] = {u * 3 / 4, u / 2, u / 4};
                                const COLORREF gc[3] = {RGB(60, 24, 48), RGB(110, 38, 84), RGB(170, 56, 124)};
                                for (int k = 0; k < 3; ++k) {
                                    HPEN pen = CreatePen(PS_SOLID, std::max(1, u / 4), gc[k]);
                                    HGDIOBJ op = SelectObject(mem, pen);
                                    RoundRect(mem, x0 - gl[k], y0 - gl[k], x0 + cw + gl[k], y0 + ch + gl[k], (rad + gl[k]) * 2, (rad + gl[k]) * 2);
                                    SelectObject(mem, op);
                                    DeleteObject(pen);
                                }
                            }
                            HPEN pen = CreatePen(PS_SOLID, on ? std::max(2, u * 3 / 10) : std::max(1, u / 8), on ? kAccent : kBorder);
                            HGDIOBJ op = SelectObject(mem, pen);
                            RoundRect(mem, x0, y0, x0 + cw, y0 + ch, rad * 2, rad * 2);
                            SelectObject(mem, op);
                            DeleteObject(pen);
                            SelectObject(mem, ob);
                        }
                        // number and "active" chips
                        {
                            HFONT cf = p.font(12, FW_BOLD);
                            const std::wstring num = std::to_wstring(c + 1);
                            const SIZE ns = p.measure(cf, num);
                            const int d = ns.cy + u * 2 / 3;
                            p.box(x0 + u, y0 + u, d, d, d / 2, on ? kAccent : RGB(30, 26, 36), on ? kAccent : kBorder);
                            p.text(cf, kWhite, x0 + u + (d - ns.cx) / 2, y0 + u + (d - ns.cy) / 2, num);
                            if (card.active) {
                                const std::wstring act = L"\x2713 ACTIVE";
                                const SIZE as = p.measure(cf, act);
                                const int aw = as.cx + u * 3 / 2, ah = as.cy + u / 2;
                                p.box(x0 + cw - u - aw, y0 + u, aw, ah, ah / 2, RGB(22, 70, 40), kGreen);
                                p.text(cf, kGreen, x0 + cw - u - aw + u * 3 / 4, y0 + u + u / 4, act);
                            }
                        }
                        // name, badge and the points, on the picture's dark part
                        {
                            HFONT nf2 = p.font(22, FW_BOLD), bf = p.font(11, FW_BOLD), pf = p.font(13, FW_NORMAL);
                            HFONT wf = p.font(13, FW_SEMIBOLD);
                            const std::wstring name = wide(card.title);
                            // 0.32.168 (Nico: "man kann hier nicht alles lesen"): measure the whole text first and
                            // move it up so the last line (Lite's warning) always ends inside the card
                            int total = p.measure(nf2, name).cy + u;
                            if (!card.badge.empty())
                                total += p.measure(bf, wide(card.badge)).cy;
                            for (const std::string& b : card.bullets) {
                                RECT mr{x0 + u * 3, 0, x0 + cw - u, 10000};
                                total += p.wrapped(pf, kText, mr, wide(b), false) + u / 2;
                            }
                            if (!card.warning.empty()) {
                                RECT mr{x0 + u * 3 / 2, 0, x0 + cw - u, 10000};
                                total += u / 2 + p.wrapped(wf, kText, mr, L"\x26A0 " + wide(card.warning), false);
                            }
                            int ty = std::max(y0 + u * 5, std::min(y0 + ch * 47 / 100, y0 + ch - u * 3 / 2 - total));
                            p.text(nf2, kWhite, x0 + u * 3 / 2, ty, name);
                            ty += p.measure(nf2, name).cy;
                            if (!card.badge.empty()) {
                                std::wstring bd = wide(card.badge);
                                CharUpperBuffW(bd.data(), static_cast<DWORD>(bd.size()));
                                p.text(bf, kAccent, x0 + u * 3 / 2, ty, bd);
                                ty += p.measure(bf, bd).cy;
                            }
                            ty += u;
                            for (const std::string& b : card.bullets) {
                                if (ty > y0 + ch - u * 2)
                                    break; // only when even the moved-up text does not fit
                                p.ellipse(x0 + u * 3 / 2, ty + u * 7 / 10, u * 6 / 10, on ? kAccent : kDim);
                                RECT br{x0 + u * 3, ty, x0 + cw - u, y0 + ch - u};
                                ty += p.wrapped(pf, on ? kText : kDim, br, wide(b)) + u / 2;
                            }
                            if (!card.warning.empty()) {
                                // 0.32.158 (Nico): Lite warns that many styles look broken without the conversion
                                constexpr COLORREF kAmber = RGB(255, 184, 77);
                                ty += u / 2;
                                RECT wr{x0 + u * 3 / 2, ty, x0 + cw - u, y0 + ch - u / 2};
                                p.wrapped(wf, on ? kAmber : RGB(170, 130, 70), wr, L"\x26A0 " + wide(card.warning));
                            }
                        }
                    }
                    y += list_h;
                    break;
                }
                if (r.kind == GuiKind::Text) {
                    HFONT tf2 = p.font(13, FW_NORMAL);
                    RECT tr2{rx + u, y + u / 4, rx + rw - u, y + row_h + row_gap};
                    p.wrapped(tf2, kText, tr2, label);
                    y += row_h + row_gap;
                    continue;
                }
                if (r.kind == GuiKind::Section) {
                    std::wstring up = label;
                    CharUpperBuffW(up.data(), static_cast<DWORD>(up.size()));
                    const SIZE ss = p.measure(sf, up);
                    p.text(sf, kAccent, rx + u, y + row_h - ss.cy - u / 2, up);
                    p.fill(rx + u + ss.cx + u, y + row_h - ss.cy / 2 - u / 2, rw - ss.cx - u * 3, std::max(1, u / 8), kBorder);
                    y += row_h + row_gap;
                    continue;
                }
                if (r.kind == GuiKind::Action) {
                    p.box(rx, y, rw, row_h, u * 3 / 4, sel ? kAccent : kPanel2, sel ? RGB(255, 128, 196) : kBorder);
                    const SIZE ls = p.measure(lfb, label);
                    p.text(lfb, kWhite, rx + (rw - ls.cx) / 2, cy - ls.cy / 2, label);
                    y += row_h + row_gap;
                    continue;
                }
                if (sel) {
                    p.box(rx, y, rw, row_h, u * 3 / 4, kAccentSoft, kAccentLine);
                    p.fill(rx + u / 4, y + row_h / 5, std::max(2, u * 3 / 10), row_h - row_h * 2 / 5, kAccent);
                }
                const SIZE ls = p.measure(lf, label);
                const int lx = rx + u * 2;
                p.text(sel ? lfb : lf, r.kind == GuiKind::Info || r.kind == GuiKind::Progress ? kDim : (sel ? kWhite : kText),
                       lx, cy - ls.cy / 2, label);
                if (r.changed) // a small dot: not the recommended value
                    p.ellipse(lx + p.measure(sel ? lfb : lf, label).cx + u * 2 / 3, cy - u * 3 / 10, u * 6 / 10, kAccent);
                const int right = rx + rw - u * 2;
                if (r.kind == GuiKind::Toggle) {
                    const int th = u * 24 / 10, tw = u * 44 / 10;
                    const int tx = right - tw, ty = cy - th / 2;
                    p.box(tx, ty, tw, th, th / 2, r.on ? kAccent : kTrackOff, CLR_INVALID);
                    const int kd = th - u * 6 / 10;
                    p.ellipse(r.on ? tx + tw - kd - u * 3 / 10 : tx + u * 3 / 10, ty + u * 3 / 10, kd, kWhite);
                    if (!r.value.empty()) {
                        const std::wstring v = wide(r.value);
                        const SIZE vs = p.measure(nf, v);
                        p.text(nf, kDim, tx - u * 3 / 2 - vs.cx, cy - vs.cy / 2, v);
                    }
                } else if (r.kind == GuiKind::Choice) {
                    const std::wstring v = L"\x2039   " + wide(r.value) + L"   \x203A";
                    const SIZE vs = p.measure(vf, v);
                    p.text(vf, sel ? kWhite : kAccent, right - vs.cx, cy - vs.cy / 2, v);
                } else {
                    const std::wstring v = wide(r.value);
                    const SIZE vs = p.measure(vf, v);
                    p.text(vf, kText, right - vs.cx, cy - vs.cy / 2, v);
                    if (r.kind == GuiKind::Progress && r.progress >= 0) {
                        const int bw = rw - u * 4, bh = std::max(3, u * 4 / 10);
                        p.box(lx, y + row_h - bh - u / 3, bw, bh, bh / 2, kTrackOff, CLR_INVALID);
                        p.box(lx, y + row_h - bh - u / 3, std::max(bh, bw * std::clamp(r.progress, 0, 1000) / 1000), bh, bh / 2, kGreen,
                              CLR_INVALID);
                    }
                }
                y += row_h + row_gap;
            }
            // scroll marks
            HFONT mf = p.font(12, FW_SEMIBOLD);
            if (first > 0)
                p.text(mf, kDim, W - pad - u * 6, list_y - u * 2, L"\x25B2 more");
            if (first + kVisible < n)
                p.text(mf, kDim, W - pad - u * 6, list_y + list_h - u / 2, L"\x25BC more");
        }
        y = list_y + list_h + u;
        // help box for the selected row
        {
            const int bx = pad - u, bw = W - 2 * bx;
            p.box(bx, y, bw, help_h, u, kPanel2, kBorder);
            if (selected && selected->kind == GuiKind::Cards && selected_card >= 0 &&
                selected_card < static_cast<int>(selected->cards.size())) {
                const GuiCard& card = selected->cards[selected_card];
                HFONT hf = p.font(15, FW_SEMIBOLD), tf = p.font(14, FW_NORMAL), rf = p.font(12, FW_BOLD);
                const std::wstring head = wide(card.title + (card.active ? "  (active now)" : ""));
                p.text(hf, kWhite, bx + u * 2, y + u * 3 / 2, head);
                const int head_h2 = p.measure(hf, head).cy;
                RECT tr{bx + u * 2, y + u * 3 / 2 + head_h2 + u / 2, bx + bw - u * 2, y + help_h - u * 4};
                const int used = p.wrapped(tf, kText, tr, wide(card.help));
                if (!card.warning.empty()) {
                    RECT wr{tr.left, tr.top + used + u / 2, tr.right, y + help_h - u * 3};
                    p.wrapped(p.font(14, FW_SEMIBOLD), RGB(255, 184, 77), wr, L"\x26A0 " + wide(card.warning));
                }
                const Keys k = keys_for(s.device, s.pad, s.setup);
                p.text(rf, kAccent, bx + u * 2, y + help_h - u * 3,
                       L"\x2190 \x2192 PICK    " + k.select + L" USE THIS PRESET");
            } else if (selected) {
                HFONT hf = p.font(15, FW_SEMIBOLD), tf = p.font(14, FW_NORMAL), rf = p.font(12, FW_BOLD);
                const std::wstring head = wide(selected->label);
                p.text(hf, kWhite, bx + u * 2, y + u * 3 / 2, head);
                const int head_h2 = p.measure(hf, head).cy;
                RECT tr{bx + u * 2, y + u * 3 / 2 + head_h2 + u / 2, bx + bw - u * 2, y + help_h - u * 4};
                p.wrapped(tf, kText, tr, wide(selected->help));
                if (!selected->recommended.empty()) {
                    std::wstring rec = L"RECOMMENDED: " + wide(selected->recommended);
                    CharUpperBuffW(rec.data(), static_cast<DWORD>(rec.size()));
                    p.text(rf, kAccent, bx + u * 2, y + help_h - u * 3, rec);
                    if (selected->changed) {
                        const SIZE rs = p.measure(rf, rec);
                        p.text(rf, kDim, bx + u * 2 + rs.cx + u * 3 / 2, y + help_h - u * 3, L"YOU CHANGED THIS");
                    }
                }
            }
            y += help_h;
        }
        // footer: keys for the device in use
        {
            const Keys k = keys_for(s.device, s.pad, s.setup);
            HFONT f = p.font(13, FW_NORMAL);
            const int cap_h = u * 3;
            const int fy = y + (foot_h - cap_h) / 2;
            int x = pad;
            const std::pair<std::wstring, std::wstring> items[] = {{k.move, L"Move"},
                                                                   {k.change, L"Change"},
                                                                   {k.select, L"Select"},
                                                                   {k.page_l + L" " + k.page_r, L"Pages"},
                                                                   {k.close, s.setup ? L"Done" : L"Close"}};
            for (const auto& [cap, what] : items) {
                x += p.keycap(x, fy, cap_h, cap) + u * 2 / 3;
                const SIZE ws = p.measure(f, what);
                p.text(f, kDim, x, fy + (cap_h - ws.cy) / 2, what);
                x += ws.cx + u * 2;
            }
        }
        GdiFlush();
    }
    // alpha: rounded corners, the panel a little see-through, the banner solid
    const int r = u * 3 / 2;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            int a = y < banner_h * 55 / 100 ? 255 : kAlpha;
            const int cx = x < r ? r - x : (x >= W - r ? x - (W - r - 1) : 0);
            const int cy = y < r ? r - y : (y >= H - r ? y - (H - r - 1) : 0);
            if (cx && cy) {
                const int d2 = cx * cx + cy * cy;
                if (d2 > r * r)
                    a = 0;
                else if (d2 > (r - 1) * (r - 1))
                    a = a / 2;
            }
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
    SetWindowPos(g_window, HWND_TOPMOST, g_place.x, g_place.y, g_size.cx, g_size.cy, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

uint64_t g_drawn_serial = ~0ull;
bool g_shown = false;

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
        if (g_state.serial == g_drawn_serial && g_shown == game_in_front())
            return;
        copy = g_state;
    }
    if (!game_in_front()) {
        if (g_shown)
            push(false);
        g_shown = false;
        return;
    }
    if (copy.serial != g_drawn_serial || !g_bitmap) {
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
                               wc.lpszClassName, L"ExtendedShops menu", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, instance,
                               nullptr);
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
        g_raw = reinterpret_cast<RawStateFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_get_raw_state")));
        g_set_mask = reinterpret_cast<SetMaskFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_set_suppress_mask")));
        g_get_mask = reinterpret_cast<GetMaskFn>(reinterpret_cast<void*>(GetProcAddress(proxy, "vise_xinput_get_suppress_mask")));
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

enum : unsigned { kUp = 1, kDown = 2, kLeft = 4, kRight = 8, kA = 16, kB = 32, kLB = 64, kRB = 128 };

unsigned read_buttons(bool* any_pad)
{
    unsigned b = 0;
    PadState st{};
    if (g_raw && g_raw(0, &st) == 0) {
        const WORD w = st.buttons;
        if (w & 0x0001) b |= kUp;
        if (w & 0x0002) b |= kDown;
        if (w & 0x0004) b |= kLeft;
        if (w & 0x0008) b |= kRight;
        if (w & 0x1000) b |= kA;
        if (w & 0x2000) b |= kB;
        if (w & 0x0100) b |= kLB;
        if (w & 0x0200) b |= kRB;
        constexpr int kStick = 20000;
        if (st.ly > kStick) b |= kUp;
        if (st.ly < -kStick) b |= kDown;
        if (st.lx < -kStick) b |= kLeft;
        if (st.lx > kStick) b |= kRight;
        if (any_pad)
            *any_pad = b != 0;
    }
    if (game_in_front()) {
        const auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
        if (down(VK_UP)) b |= kUp;
        if (down(VK_DOWN)) b |= kDown;
        if (down(VK_LEFT)) b |= kLeft;
        if (down(VK_RIGHT)) b |= kRight;
        if (down(VK_RETURN) || down(VK_SPACE)) b |= kA;
        if (down(VK_ESCAPE) || down(VK_BACK)) b |= kB;
        if (down('Q')) b |= kLB;
        if (down('E')) b |= kRB;
        if (down(VK_TAB)) b |= down(VK_SHIFT) ? kLB : kRB;
    }
    return b;
}

// Gameplay actions switched off on pad 0 each frame while the window is open (VISE 0.4.0 scripts/lib/ui_kit_game.luau,
// traced there for 1.0.2.1); the pad buttons are hidden by the mask anyway, this covers the sticks and the keyboard.
constexpr uint32_t kBlock[] = {
    0x4CF871D0, 0x0F39B3D4, 0x972F8D1E, 0xE8342FF2, 0x580C4473, 0xF1301666, 0xAC4BD4F1, 0xD9D0E1C0, 0x8FFC75D6,
    0xCEFD9220, 0x07CE1E61, 0xF84FA74F, 0xB2F377E8, 0xE30CD707, 0xDE794E3E, 0xDB096B85, 0x06052D11, 0x7DCA9C75,
    0xB73BCA77, 0xF19BE385, 0x9469BE68, 0xCEE12B50, 0xD0842EDF, 0xF78D7337, 0x7F8D09B8, 0x9959A6F0, 0xF8982F00,
    0xF63A17F9, 0x26A18F47, 0x09A92B8B, 0xF6BB7378, 0x424BD2D2, 0xFEFAB9B4, 0x63A0D258, 0x65D24C98, 0x22E0F7E7,
    0x9785CE13, 0x889A626F, 0x4D8FB4C1, 0xFDA83190,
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
        host.invoke_native(disable, c);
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
    const bool ok = host.invoke_native(fn, c) == VISE_OK;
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
        return; // 0.32.177: never type into another program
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
    if (g_thread) {
        WaitForSingleObject(g_thread, 1000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
}

void gui_open(bool setup) { g_open_request = setup ? 2 : 1; }
// 0.32.228: opened from the game's pause menu, which already lays its own pause look over the world. The window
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

void gui_set_content(const std::string& title, const std::string& version, std::vector<GuiPage> pages)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    bool same = title == g_state.title && version == g_state.version && pages.size() == g_state.pages.size();
    for (size_t i = 0; same && i < pages.size(); ++i) {
        const GuiPage& a = pages[i];
        const GuiPage& b = g_state.pages[i];
        same = a.name == b.name && a.intro == b.intro && a.rows.size() == b.rows.size();
        for (size_t j = 0; same && j < a.rows.size(); ++j) {
            const GuiRow& x = a.rows[j];
            const GuiRow& y = b.rows[j];
            same = x.kind == y.kind && x.id == y.id && x.label == y.label && x.help == y.help && x.value == y.value &&
                   x.on == y.on && x.progress == y.progress && x.recommended == y.recommended && x.changed == y.changed &&
                   x.cards == y.cards && x.card == y.card;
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
            if (!was_open)
                g_state.page = 0;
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
            log(std::string("opened") + (req == 2 ? " (first-start setup)" : "") + (vise_menu_open ? ", VISE menu open" : ""));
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
            } else if (fire & kA)
                out.push_back({r.id, r.kind == GuiKind::Choice ? 1 : 0});
            else if ((fire & (kLeft | kRight)) && (r.kind == GuiKind::Choice || r.kind == GuiKind::Toggle))
                out.push_back({r.id, (fire & kRight) ? 1 : -1});
        }
    }
    poke();
    return out;
}

} // namespace extshops
