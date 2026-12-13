#include "mouse_ui.hpp"

#include "input_device.hpp"

#include <tlhelp32.h>

#include <atomic>
#include <cstring>
#include <mutex>
#include <vector>

namespace extshops {

namespace {

void (*g_log)(const std::string&) = nullptr;
void log(const std::string& s)
{
    if (g_log)
        g_log("mouse: " + s);
}

constexpr int kSlots = 2;
struct Client {
    HWND window = nullptr;
    MouseHandler fn = nullptr;
};
std::mutex g_mutex;
Client g_clients[kSlots];

HANDLE g_thread = nullptr;
DWORD g_thread_id = 0;
HWND g_catcher = nullptr;
HHOOK g_hook = nullptr;
std::atomic<bool> g_active{false};   // the mouse is ours (hook swallows clicks)
std::atomic<bool> g_released{false}; // the game's ClipCursor / SetCursorPos do nothing

// ---- the game's ClipCursor / SetCursorPos ---------------------------------------------------------------------------
using ClipFn = BOOL(WINAPI*)(const RECT*);
using SetPosFn = BOOL(WINAPI*)(int, int);
ClipFn g_real_clip = nullptr;
SetPosFn g_real_setpos = nullptr;

BOOL WINAPI my_clip(const RECT* r)
{
    if (g_released.load(std::memory_order_acquire))
        return g_real_clip ? g_real_clip(nullptr) : TRUE;
    return g_real_clip ? g_real_clip(r) : TRUE;
}
BOOL WINAPI my_setpos(int x, int y)
{
    if (g_released.load(std::memory_order_acquire))
        return TRUE;
    return g_real_setpos ? g_real_setpos(x, y) : TRUE;
}

struct Patched {
    void** slot;
    void* before;
    void* mine;
};
std::vector<Patched> g_patched;

bool write_slot(void** slot, void* to)
{
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
        return false;
    *slot = to;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

void patch_module(HMODULE mod)
{
    auto* base = reinterpret_cast<uint8_t*>(mod);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return;
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress || !dir.Size)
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
            void* mine = nullptr;
            if (std::strcmp(fn, "ClipCursor") == 0)
                mine = reinterpret_cast<void*>(&my_clip);
            else if (std::strcmp(fn, "SetCursorPos") == 0)
                mine = reinterpret_cast<void*>(&my_setpos);
            if (!mine)
                continue;
            void** slot = reinterpret_cast<void**>(&slots->u1.Function);
            void* before = *slot;
            if (before != mine && write_slot(slot, mine))
                g_patched.push_back({slot, before, mine});
        }
    }
}

void patch_all()
{
    if (!g_patched.empty())
        return;
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&my_clip), &self);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE)
        return;
    MODULEENTRY32W me{};
    me.dwSize = sizeof me;
    for (BOOL ok = Module32FirstW(snap, &me); ok; ok = Module32NextW(snap, &me))
        if (me.hModule != self)
            patch_module(me.hModule);
    CloseHandle(snap);
}

void unpatch_all()
{
    for (const Patched& p : g_patched)
        if (*p.slot == p.mine)
            write_slot(p.slot, p.before);
    g_patched.clear();
}

// ---- the window over the game -----------------------------------------------------------------------------------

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

RECT game_area()
{
    std::pair<HWND, long> game{nullptr, 0};
    EnumWindows(find_game_window, reinterpret_cast<LPARAM>(&game));
    RECT area{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (game.first) {
        GetClientRect(game.first, &area);
        MapWindowPoints(game.first, nullptr, reinterpret_cast<POINT*>(&area), 2);
    }
    return area;
}

bool want_mouse(HWND* top)
{
    if (!game_is_foreground())
        return false;
    std::lock_guard<std::mutex> lock(g_mutex);
    bool any = false;
    for (int i = kSlots - 1; i >= 0; --i)
        if (g_clients[i].fn && g_clients[i].window && IsWindowVisible(g_clients[i].window)) {
            any = true;
            if (top)
                *top = g_clients[i].window;
        }
    return any;
}

RECT g_last_area{};

void update()
{
    HWND top = nullptr;
    const bool want = want_mouse(&top);
    if (want) {
        const RECT a = game_area();
        if (!g_active.load() || std::memcmp(&a, &g_last_area, sizeof a) != 0) {
            g_last_area = a;
            SetWindowPos(g_catcher, HWND_TOPMOST, a.left, a.top, a.right - a.left, a.bottom - a.top,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
            // the mod's windows stay above the catcher
            std::lock_guard<std::mutex> lock(g_mutex);
            for (const Client& c : g_clients)
                if (c.window && IsWindowVisible(c.window))
                    SetWindowPos(c.window, HWND_TOPMOST, 0, 0, 0, 0,
                                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
        }
        if (!g_active.load()) {
            patch_all();
            g_released = true;
            if (g_real_clip)
                g_real_clip(nullptr);
            g_active = true;
            log("taken (cursor free, clicks go to the mod's window), " + std::to_string(g_patched.size()) +
                " cursor calls of the game held");
        }
    } else if (g_active.load()) {
        g_active = false;
        g_released = false;
        ShowWindow(g_catcher, SW_HIDE);
        unpatch_all();
        log("given back to the game");
    }
}

bool dispatch(MouseEv ev, POINT pt, int wheel)
{
    Client copy[kSlots];
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        for (int i = 0; i < kSlots; ++i)
            copy[i] = g_clients[i];
    }
    for (const Client& c : copy)
        if (c.fn && c.window && IsWindowVisible(c.window) && c.fn(ev, pt, wheel))
            return true;
    return false;
}

LRESULT CALLBACK ll_mouse(int code, WPARAM w, LPARAM l)
{
    if (code != HC_ACTION || !g_active.load(std::memory_order_acquire) || !game_is_foreground())
        return CallNextHookEx(nullptr, code, w, l);
    const auto* m = reinterpret_cast<const MSLLHOOKSTRUCT*>(l);
    if (m->flags & LLMHF_INJECTED)
        return CallNextHookEx(nullptr, code, w, l);
    switch (w) {
    case WM_MOUSEMOVE:
        dispatch(MouseEv::Move, m->pt, 0);
        return CallNextHookEx(nullptr, code, w, l); // the cursor must move
    case WM_LBUTTONDOWN:
        dispatch(MouseEv::Left, m->pt, 0);
        return 1;
    case WM_RBUTTONDOWN:
        dispatch(MouseEv::Right, m->pt, 0);
        return 1;
    case WM_MOUSEWHEEL: {
        const int notches = static_cast<short>(HIWORD(m->mouseData)) / WHEEL_DELTA;
        dispatch(MouseEv::Wheel, m->pt, notches ? notches : (static_cast<short>(HIWORD(m->mouseData)) > 0 ? 1 : -1));
        return 1;
    }
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP:
    case WM_MOUSEHWHEEL:
        return 1; // nothing of the mouse reaches the game while it is ours
    }
    return CallNextHookEx(nullptr, code, w, l);
}

LRESULT CALLBACK catcher_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
        return TRUE;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_TIMER:
        update();
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

DWORD WINAPI thread_main(void*)
{
    HINSTANCE instance = GetModuleHandleW(nullptr);
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&ll_mouse), &self);
    WNDCLASSW wc{};
    wc.lpfnWndProc = catcher_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = L"ExtendedShopsMouse";
    RegisterClassW(&wc);
    g_catcher = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName,
                                L"ExtendedShops mouse", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, instance, nullptr);
    if (g_catcher) {
        SetLayeredWindowAttributes(g_catcher, 0, 1, LWA_ALPHA); // 1 of 255: not to be seen, but takes the cursor
        SetTimer(g_catcher, 1, 50, nullptr);
    }
    g_hook = SetWindowsHookExW(WH_MOUSE_LL, ll_mouse, self, 0);
    log(std::string("ready (hook ") + (g_hook ? "on" : "FAILED") + ", window " + (g_catcher ? "yes" : "no") + ")");
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    g_active = false;
    g_released = false;
    unpatch_all();
    if (g_hook)
        UnhookWindowsHookEx(g_hook);
    g_hook = nullptr;
    if (g_catcher)
        DestroyWindow(g_catcher);
    g_catcher = nullptr;
    UnregisterClassW(wc.lpszClassName, instance);
    return 0;
}

} // namespace

void mouse_ui_start(void (*logf)(const std::string&))
{
    g_log = logf;
    if (g_thread)
        return;
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    g_real_clip = reinterpret_cast<ClipFn>(reinterpret_cast<void*>(GetProcAddress(u32, "ClipCursor")));
    g_real_setpos = reinterpret_cast<SetPosFn>(reinterpret_cast<void*>(GetProcAddress(u32, "SetCursorPos")));
    g_thread = CreateThread(nullptr, 0, thread_main, nullptr, 0, &g_thread_id);
}

void mouse_ui_stop()
{
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        for (Client& c : g_clients)
            c = {};
    }
    if (!g_thread)
        return;
    PostThreadMessageW(g_thread_id, WM_QUIT, 0, 0);
    WaitForSingleObject(g_thread, 2000);
    CloseHandle(g_thread);
    g_thread = nullptr;
}

void mouse_ui_client(int slot, HWND window, MouseHandler fn)
{
    if (slot < 0 || slot >= kSlots)
        return;
    std::lock_guard<std::mutex> lock(g_mutex);
    g_clients[slot] = fn && window ? Client{window, fn} : Client{};
}

} // namespace extshops
