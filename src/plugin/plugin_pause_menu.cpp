// The mod's row in the game's own pause menu (VISE 0.5.0, ABI 1.5 "pause_menu").
#include "plugin/plugin_internal.hpp"

#include "game/game_call_mark.hpp"

namespace es_plugin {

// ---- the game's own pause menu (VISE 0.5.0, ABI 1.5 "pause_menu") -------------------------------------------------
// An "ExtendedShops" row in the game's pause menu that opens the mod's own window. Accept on the row
// opens the window over the paused game; while it is open this row owns the pause menu's commands (Back, Accept, ...),
// so the pause menu does not react under the window. Closing the window gives the pause menu back on this row.
// Callbacks come on the game's UI thread: they only flip flags, the plugin tick does the rest.
vise_handle_t g_pause_entry{};

bool g_pause_return = false; // [Developer] pause_return (0.32.275)

namespace {

std::atomic<uint64_t> g_pause_select_at{0}; // GetTickCount64 of the last Accept on the row, 0 = none waiting

std::atomic<bool> g_pause_owned{false}; // the window was opened from the row and holds the pause commands

std::atomic<uint64_t> g_pause_release_at{0}; // window closed: commands still swallowed until then (the closing press)

// 0.32.239 (Nico 08:49: in the barber's menu "Facial Hair Style" opened the mod's window; log 08:45:57-08:49:53: 13
// "row chosen" while a shop menu was open, none before the pause menu was first used that session): VISE reports an
// Accept in a shop's menu as a selection of this row. With a shop menu open the selection is not this row's: passed
// on to VISE and the game untouched.
std::atomic<int> g_pause_foreign{0};

// dev.171 (Nico 2026-12-15: "Sort styles" opened the side panel but the pause menu stayed): a tool chosen in the
// window opened from the pause row is used in the game, so the pause menu is left as the player would leave it: one
// Esc press once the window is closed and the pause menu has its keys again. The tool starts when the game runs
// (MISC::_GET_PAUSE_STATE_FLAGS 0, as the game's scripts read it), so the Esc never reaches its panel.
constexpr uint64_t kPauseFlags = 0x720E1FEEB8C2F549ull; // MISC::_GET_PAUSE_STATE_FLAGS() -> int, > 0 while paused
constexpr uint64_t kEscAfterCloseMs = 450, kEscAgainMs = 800, kLeaveGiveUpMs = 3000;
void (*g_after_leave)() = nullptr; // the tool waiting for the game to run again; plugin thread
uint64_t g_leave_since = 0;        // window closed for the tool (0: nothing waits)
int g_esc_sent = 0;

// dev.172 (Nico 2026-12-15: closing the tool should land "wieder im Pausenmenue sowie unserem Menue in dem
// Menuepunkt in dem man auch gewesen ist"): where the tool was started from, to go back there when it is closed.
bool g_tool_over_pause = false;        // the window was open over the pause menu
int g_tool_page = -1;                  // the window's page (each page keeps its cursor row while closed)
std::atomic<bool> g_back_asked{false}; // the tool was closed (script thread): back to the window
uint64_t g_back_since = 0;             // plugin thread: when the way back began (0: not begun)
int g_back_esc = 0;
uint64_t g_paused_since = 0;
bool g_page_to_restore = false;
constexpr uint64_t kBackEscAfterMs = 350, kMenuBuiltMs = 350;

void ask_back_to_window() { g_back_asked = true; }

bool game_paused(const vise::Host& host)
{
    vise::NativeCall call;
    return extshops::invoke_marked(host, "plugin", kPauseFlags, call) == VISE_OK && call.return_i32() > 0;
}

void send_escape();

// The window opened over the pause menu exactly as the row's own select opens it (the row holds the pause commands).
void open_window_over_pause_menu()
{
    g_pause_select_at = GetTickCount64();
    g_pause_owned = true;
    extshops::gui_open_over_pause_menu();
}

// Plugin thread, every frame: a tool started from the window was closed. Over the pause menu: Esc opens it again
// (the game must be running first), then the window opens over it; else the window opens at once. Then its page.
void back_to_window_tick(const vise::Host& host)
{
    if (g_page_to_restore && extshops::gui_is_open()) {
        g_page_to_restore = false;
        extshops::gui_set_page(g_tool_page);
        log_line("menu window: back on page " + std::to_string(g_tool_page) + " after the tool");
        return;
    }
    if (!g_back_asked.load())
        return;
    const uint64_t now = GetTickCount64();
    if (!g_back_since) {
        g_back_since = now;
        g_back_esc = 0;
        g_paused_since = 0;
    }
    const uint64_t waited = now - g_back_since;
    const auto done = [&](bool over_pause) {
        g_back_asked = false;
        g_back_since = 0;
        g_page_to_restore = g_tool_page >= 0;
        if (over_pause)
            open_window_over_pause_menu();
        else
            extshops::gui_open(false);
        log_line(std::string("menu window: opened again after the tool") +
                 (over_pause ? " over the pause menu (" + std::to_string(g_back_esc) + " Esc, " +
                                   std::to_string(waited) + " ms)"
                             : (g_tool_over_pause ? " without the pause menu (it did not open in 3 s)" : "")));
    };
    if (!g_tool_over_pause) {
        done(false);
        return;
    }
    if (waited < kBackEscAfterMs)
        return; // random mode goes off first, so its panel does not take the Esc
    if (game_paused(host)) {
        if (!g_paused_since)
            g_paused_since = now;
        if (now - g_paused_since >= kMenuBuiltMs)
            done(true); // the pause menu is up and built: the window over it
        return;
    }
    if (waited > kLeaveGiveUpMs) {
        done(false);
        return;
    }
    if (g_back_esc == 0 || (g_back_esc == 1 && waited > kBackEscAfterMs + kEscAgainMs)) {
        send_escape();
        ++g_back_esc;
    }
}

void send_escape()
{
    if (GetForegroundWindow() == nullptr)
        return;
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId())
        return; // never type into another program
    INPUT in[2] = {};
    for (INPUT& i : in) {
        i.type = INPUT_KEYBOARD;
        i.ki.wVk = VK_ESCAPE;
        i.ki.wScan = static_cast<WORD>(MapVirtualKeyW(VK_ESCAPE, MAPVK_VK_TO_VSC));
    }
    in[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, in, sizeof(INPUT));
}

// Plugin thread, every frame: leaves the pause menu for a waiting tool, then starts it.
void leave_pause_menu_tick(const vise::Host& host)
{
    if (!g_after_leave || extshops::gui_is_open())
        return;
    const uint64_t waited = GetTickCount64() - g_leave_since;
    if (waited < kEscAfterCloseMs)
        return; // the pause menu still ignores the press that closed the window
    const bool paused = game_paused(host);
    if (!paused || waited > kLeaveGiveUpMs) {
        log_line(std::string("pause menu: ") + (paused ? "still paused after 3 s, the tool starts anyway"
                                                       : "left for the tool (" + std::to_string(g_esc_sent) + " Esc, " +
                                                             std::to_string(waited) + " ms)"));
        void (*then)() = g_after_leave;
        g_after_leave = nullptr;
        then();
        return;
    }
    if (g_esc_sent == 0 || (g_esc_sent == 1 && waited > kEscAfterCloseMs + kEscAgainMs)) {
        send_escape();
        ++g_esc_sent;
    }
}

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

} // namespace

void register_pause_entry(const vise_host_api_v1* host)
{
    const vise::Host h(host);
    if (!h.has_pause_menu()) {
        log_line("pause menu: VISE has no pause menu entries (needs VISE 0.5.0 or newer), no row added");
        return;
    }
    const std::string label = g_mod_name.empty() ? std::string("ExtendedShops") : g_mod_name;
    const vise_status_t st =
        h.register_pause_entry(label, &on_pause_select, &on_pause_command, nullptr, &g_pause_entry);
    log_line(st == VISE_OK ? "pause menu: row \"" + label + "\" added"
                           : std::string("pause menu: row not added (") + vise_status_name(st) + ")");
}

void close_window_into_game(void (*then)())
{
    const bool over_pause = g_pause_owned.load() && vise_handle_valid(g_pause_entry);
    g_tool_over_pause = over_pause;
    g_tool_page = extshops::gui_page();
    extshops::kept_styles_on_menu_check_closed(&ask_back_to_window);
    extshops::gui_close();
    if (!over_pause) {
        then();
        return;
    }
    g_after_leave = then;
    g_leave_since = GetTickCount64();
    g_esc_sent = 0;
}

// Plugin thread, every frame (after gui_tick).
void pause_entry_tick()
{
    const vise::Host h(g_host);
    leave_pause_menu_tick(h);
    back_to_window_tick(h); // also without a pause row (VISE before 0.5.0): back to the window opened from VISE
    if (!vise_handle_valid(g_pause_entry))
        return;
    static bool page_active = false, was_open = false;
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

vise_menu_ext_handle_t g_menu_tags_page = 0; // Random look tags

size_t g_tag_items[32];

vise_menu_ext_handle_t g_menu_debug_page = 0; // Debug & developer tools

vise_menu_ext_handle_t g_menu_convert_page = 0; // Fit styles to the body (converter)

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

} // namespace es_plugin
