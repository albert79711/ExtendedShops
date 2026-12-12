#include "convert.hpp"

#include "body_fit.hpp"
#include "notify.hpp"
#include "overlay_toast.hpp"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>

namespace extshops {
namespace {

const wchar_t* kKindKey[kConvKinds] = {L"hair", L"piercings", L"grillz", L"makeup"};
const char* kKindName[kConvKinds] = {"hair", "piercings", "grillz", "makeup"};

std::wstring g_dir, g_ini, g_game;
uintptr_t g_base = 0;
void (*g_log)(const std::string&) = nullptr;
int g_count[kConvKinds] = {};
std::atomic<uint64_t> g_bytes[kConvKinds];
bool g_want[kConvKinds] = {true, true, true, true};
HANDLE g_proc = nullptr;
double g_poll = 0.0, g_since_start = 0.0;
std::atomic<bool> g_measuring{false};
bool g_asked = false;

void log(const std::string& s)
{
    if (g_log)
        g_log("convert: " + s);
}
std::string narrow(const std::wstring& w)
{
    char b[1024] = {};
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, b, sizeof b, nullptr, nullptr);
    return b;
}
int ini_int(const wchar_t* key, int def) { return GetPrivateProfileIntW(L"Convert", key, def, g_ini.c_str()); }
void ini_set(const wchar_t* key, const std::wstring& v) { WritePrivateProfileStringW(L"Convert", key, v.c_str(), g_ini.c_str()); }
bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

// The game folder (holds packs.rpf): [Convert] game_folder, else the folder of the module the game image came
// from, else the usual install places on every drive.
bool has_packs(const std::wstring& g) { return !g.empty() && exists(g + L"packs.rpf"); }
std::wstring with_slash(std::wstring g)
{
    if (!g.empty() && g.back() != L'\\' && g.back() != L'/')
        g += L'\\';
    return g;
}
std::wstring find_game(uintptr_t base)
{
    wchar_t buf[MAX_PATH] = {};
    GetPrivateProfileStringW(L"Convert", L"game_folder", L"", buf, MAX_PATH, g_ini.c_str());
    if (std::wstring g = with_slash(buf); has_packs(g))
        return g;
    if (base) {
        wchar_t m[MAX_PATH] = {};
        if (GetModuleFileNameW(reinterpret_cast<HMODULE>(base), m, MAX_PATH)) {
            std::wstring g = m;
            g = g.substr(0, g.find_last_of(L"\\/") + 1);
            if (has_packs(g))
                return g;
        }
    }
    const wchar_t* places[] = {L"Games\\Grand Theft Auto VI\\game\\", L"Games\\Grand Theft Auto VI\\",
                               L"XboxGames\\Grand Theft Auto VI\\Content\\", L"XboxGames\\Grand Theft Auto VI\\Content\\game\\",
                               L"Program Files\\Rockstar Games\\Grand Theft Auto VI\\",
                               L"Program Files (x86)\\Steam\\steamapps\\common\\Grand Theft Auto VI\\",
                               L"SteamLibrary\\steamapps\\common\\Grand Theft Auto VI\\"};
    const DWORD drives = GetLogicalDrives();
    for (int d = 0; d < 26; ++d) {
        if (!(drives & (1u << d)))
            continue;
        const std::wstring root = std::wstring(1, wchar_t(L'A' + d)) + L":\\";
        if (GetDriveTypeW(root.c_str()) != DRIVE_FIXED)
            continue;
        for (const wchar_t* p : places)
            if (has_packs(root + p))
                return root + p;
    }
    return {};
}

// Runs esconvert; returns the process (nullptr on failure). Output goes to convert_errors.txt.
HANDLE launch(const std::wstring& extra, bool wait, DWORD* exit_code = nullptr)
{
    const std::wstring exe = g_dir + L"esconvert.exe";
    if (!exists(exe)) {
        log("esconvert.exe is missing in " + narrow(g_dir));
        return nullptr;
    }
    std::wstring cmd = L"\"" + exe + L"\" --game \"" + g_game.substr(0, g_game.size() - 1) + L"\" --out \"" +
                       g_dir.substr(0, g_dir.size() - 1) + L"\" --list \"" + g_dir + L"convert_models.txt\" " + extra;
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE err = CreateFileW((g_dir + (wait ? L"convert_measure_errors.txt" : L"convert_errors.txt")).c_str(), GENERIC_WRITE,
                             FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = err;
    si.hStdError = err;
    PROCESS_INFORMATION pi{};
    std::wstring line = cmd;
    const BOOL ok = CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE,
                                   CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, g_dir.c_str(), &si, &pi);
    if (err != INVALID_HANDLE_VALUE)
        CloseHandle(err);
    if (!ok) {
        log("could not start esconvert.exe (error " + std::to_string(GetLastError()) + ")");
        return nullptr;
    }
    // 0.32.204: esconvert ends with the game (it kept running after the game was closed and the game would not
    // start again, Nico 21:28): a job that kills its processes when the game's last handle to it goes
    static HANDLE job = [] {
        HANDLE j = CreateJobObjectW(nullptr, nullptr);
        if (j) {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{};
            li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            SetInformationJobObject(j, JobObjectExtendedLimitInformation, &li, sizeof li);
        }
        return j;
    }();
    if (job && !AssignProcessToJobObject(job, pi.hProcess))
        log("esconvert could not be tied to the game (error " + std::to_string(GetLastError()) + "): it may outlive the game");
    CloseHandle(pi.hThread);
    if (wait) {
        WaitForSingleObject(pi.hProcess, 120000);
        DWORD code = 1;
        GetExitCodeProcess(pi.hProcess, &code);
        if (exit_code)
            *exit_code = code;
        CloseHandle(pi.hProcess);
        return reinterpret_cast<HANDLE>(1);
    }
    return pi.hProcess;
}

// "<done> <total> <bytes> <state> <current>"
bool read_progress(unsigned& done, unsigned& total, unsigned long long& bytes, std::string& state, std::string& cur)
{
    FILE* f = _wfopen((g_dir + L"convert_progress.txt").c_str(), L"r");
    if (!f)
        return false;
    char st[64] = {}, c[256] = {};
    const int n = fscanf(f, "%u %u %llu %63s %255s", &done, &total, &bytes, st, c);
    fclose(f);
    state = st;
    cur = n >= 5 ? c : "";
    return n >= 4;
}

std::string mb(uint64_t b)
{
    char s[32];
    if (b >= 1024ull * 1024 * 1024)
        snprintf(s, sizeof s, "%.1f GB", b / (1024.0 * 1024 * 1024));
    else
        snprintf(s, sizeof s, "%.0f MB", b / (1024.0 * 1024) + 0.5);
    return s;
}

// Sizes of each kind, once (cached in the ini): esconvert --measure reads only the archives' tables.
void measure_all()
{
    if (g_measuring.exchange(true))
        return;
    std::thread([] {
        for (int k = 0; k < kConvKinds; ++k) {
            DWORD code = 1;
            if (!launch(std::wstring(L"--measure --kinds ") + kKindKey[k], true, &code) || code != 0) {
                log(std::string("measuring ") + kKindName[k] + " failed (see convert_measure_errors.txt)");
                continue;
            }
            unsigned done = 0, total = 0;
            unsigned long long bytes = 0;
            std::string st, cur;
            if (read_progress(done, total, bytes, st, cur)) {
                g_bytes[k] = bytes;
                ini_set((std::wstring(L"bytes_") + kKindKey[k]).c_str(), std::to_wstring(bytes));
                log(std::string(kKindName[k]) + ": " + std::to_string(done) + " of " + std::to_string(total) +
                    " models found, " + mb(bytes));
            }
        }
        DeleteFileW((g_dir + L"convert_progress.txt").c_str());
        g_measuring = false;
    }).detach();
}

} // namespace

void convert_configure(const std::wstring& dir, const std::wstring& ini, uintptr_t image_base,
                       void (*logf)(const std::string&))
{
    g_dir = dir;
    g_ini = ini;
    g_log = logf;
    g_base = image_base;
    g_game = find_game(image_base);
    for (int k = 0; k < kConvKinds; ++k) {
        g_want[k] = ini_int((std::wstring(L"convert_") + kKindKey[k]).c_str(), 1) != 0;
        wchar_t b[32] = {};
        GetPrivateProfileStringW(L"Convert", (std::wstring(L"bytes_") + kKindKey[k]).c_str(), L"0", b, 32, g_ini.c_str());
        g_bytes[k] = _wcstoui64(b, nullptr, 10);
    }
    g_asked = ini_int(L"asked", 0) != 0;
    if (FILE* f = _wfopen((g_dir + L"convert_models.txt").c_str(), L"r")) {
        char line[400];
        while (fgets(line, sizeof line, f)) {
            char name[300], kind[32];
            int body = 0;
            if (line[0] != '#' && sscanf(line, "%299s %d %31s", name, &body, kind) == 3)
                for (int k = 0; k < kConvKinds; ++k)
                    if (!strcmp(kind, kKindName[k]))
                        ++g_count[k];
        }
        fclose(f);
    }
    log("game folder " + narrow(g_game) + ", models listed: hair " + std::to_string(g_count[0]) + ", piercings " +
        std::to_string(g_count[1]) + ", grillz " + std::to_string(g_count[2]) + ", make-up/brows/nails/beards " + std::to_string(g_count[3]));
    if (g_game.empty())
        log("game folder not found: set [Convert] game_folder= in ExtendedShops.ini");
    else if (!g_bytes[0] || !g_bytes[1] || !g_bytes[2] || !g_bytes[3])
        measure_all();
}

int convert_count(int k) { return k >= 0 && k < kConvKinds ? g_count[k] : 0; }
uint64_t convert_bytes(int k) { return k >= 0 && k < kConvKinds ? g_bytes[k].load() : 0; }
bool convert_kind_wanted(int k) { return k >= 0 && k < kConvKinds && g_want[k]; }
void convert_set_kind(int k, bool on)
{
    if (k < 0 || k >= kConvKinds)
        return;
    g_want[k] = on;
    ini_set((std::wstring(L"convert_") + kKindKey[k]).c_str(), on ? L"1" : L"0");
}
bool convert_running() { return g_proc != nullptr; }

bool esconvert_running_elsewhere();
void convert_start()
{
    if (g_proc || esconvert_running_elsewhere()) {
        notify(Notice::Action, "convert", "Fitting styles to the body is already running");
        return;
    }
    std::wstring kinds;
    for (int k = 0; k < kConvKinds; ++k)
        if (g_want[k])
            kinds += (kinds.empty() ? L"" : L",") + std::wstring(kKindKey[k]);
    if (kinds.empty()) {
        notify(Notice::Action, "convert", "Fitting styles: no kind chosen (hair, piercings, grillz, make-up)");
        return;
    }
    g_asked = true;
    ini_set(L"asked", L"1");
    if (!has_packs(g_game))
        g_game = find_game(g_base);
    if (g_game.empty()) {
        notify(Notice::Problem, "convert", "Fitting styles: the game folder was not found. Set [Convert] game_folder= in ExtendedShops.ini");
        return;
    }
    DeleteFileW((g_dir + L"convert_progress.txt").c_str());
    // 0.32.206: models of every kit the game holds, so that styles missing from convert_models.txt are fitted too
    const size_t km = body_fit_dump_kit_models(g_dir + L"kit_models.txt");
    log("kit models for the converter: " + std::to_string(km));
    g_proc = launch(L"--kinds " + kinds + (km ? L" --kitmodels \"" + g_dir + L"kit_models.txt\"" : L""), false);
    g_since_start = 0.0;
    log("started for " + narrow(kinds));
    if (g_proc)
        notify(Notice::Action, "convert", "Fitting styles to the body started: it runs in the background, you can keep playing");
    else
        notify(Notice::Problem, "convert", "Fitting styles could not start (see the log)");
}

void convert_delete()
{
    convert_shutdown();
    if (FILE* f = _wfopen((g_dir + L"converted.txt").c_str(), L"w")) {
        fputs("# converted models deleted\n", f);
        fclose(f);
    }
    body_fit_reload_converted_later(g_dir + L"converted.txt");
    // the files themselves stay until the next start (a slot may still stream one); they are overwritten by a new run
    notify(Notice::Action, "convert", "Fitted styles switched off: the game's own models are used again");
}

void convert_shutdown()
{
    if (g_proc) {
        TerminateProcess(g_proc, 1);
        CloseHandle(g_proc);
        g_proc = nullptr;
    }
}

namespace {
// 0.32.171: after a conversion, a note in the middle of the screen until Enter / A (controller) closes it.
bool g_restart_note = false, g_note_shown = false;
struct PadRaw { DWORD packet; uint16_t buttons; uint8_t lt, rt; int16_t lx, ly, rx, ry; };
bool confirm_pressed()
{
    using Fn = DWORD(WINAPI*)(DWORD, PadRaw*);
    static Fn get = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        if (HMODULE m = GetModuleHandleW(L"xinput1_4.dll")) {
            get = reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(m, "vise_xinput_get_raw_state")));
            if (!get)
                get = reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(m, "XInputGetState")));
        }
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId())
        return false;
    bool down = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
    PadRaw st{};
    if (get && get(0, &st) == 0 && (st.buttons & 0x1000))
        down = true;
    static bool was = true; // a press that is held when the note comes up does not count
    const bool press = down && !was;
    was = down;
    return press;
}
void restart_note_tick()
{
    if (!g_restart_note)
        return;
    if (!g_note_shown) {
        g_note_shown = overlay_center("Restart the game now",
                                      "The fitted styles are ready. Parts the game has loaded right now keep their old "
                                      "shape until the next start, so restart the game before you use them."
                                      "\x01Press Enter or A to close this note");
        confirm_pressed(); // arms the edge
        return;
    }
    if (confirm_pressed()) {
        overlay_center_hide();
        g_restart_note = false;
        log("restart note confirmed");
    }
}
} // namespace

bool esconvert_running_elsewhere()
{
    if (HANDLE m = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\ExtendedShopsEsconvert")) {
        CloseHandle(m);
        return true;
    }
    return false;
}
// 0.32.200: files converted by an older esconvert (head move only, before the face-surface fit) are converted
// again once, in the background, 90 s after the game start. 0.32.204: so is a conversion that was cut off
// (convert_running.txt left behind); a run of an earlier mod instance (hot reload) is waited for.
static void refresh_old_conversion()
{
    static bool checked = false, redone = false, reloaded = false;
    static double last = 0.0;
    if (g_since_start < 90.0 || g_proc || g_game.empty() || g_since_start - last < 5.0)
        return;
    last = g_since_start;
    const bool marker = exists(g_dir + L"convert_running.txt");
    if (marker) {
        if (redone || esconvert_running_elsewhere())
            return;
        redone = checked = true;
        log("the last conversion did not finish: converting again");
        notify(Notice::Action, "convert", "Fitting styles again: the last run was cut off (in the background)");
        convert_start();
        return;
    }
    if (body_fit_list_skipped() && !reloaded && !esconvert_running_elsewhere()) {
        reloaded = true; // a run of the earlier instance finished: use its list
        body_fit_reload_converted_later(g_dir + L"converted.txt");
    }
    if (checked)
        return;
    checked = true;
    FILE* f = _wfopen((g_dir + L"converted.txt").c_str(), L"r");
    if (!f)
        return;
    char line[512];
    bool fit2 = false, any = false;
    if (fgets(line, sizeof line, f))
        fit2 = strstr(line, "esconvert fit 3") != nullptr;
    while (!fit2 && !any && fgets(line, sizeof line, f))
        any = !strncmp(line, "replace", 7);
    fclose(f);
    if (fit2 || !any || esconvert_running_elsewhere())
        return;
    log("converted styles are from an older converter: converting them again (face fit, all strand parts, all kit models)");
    notify(Notice::Action, "convert", "Fitting styles again: improved fit, more parts (one time, in the background)");
    convert_start();
}

void convert_tick(double dt)
{
    g_since_start += dt;
    if ((g_poll += dt) < 1.0)
        return;
    g_poll = 0.0;
    refresh_old_conversion();
    // developer / test triggers
    if (exists(g_dir + L"convert.request")) {
        // optional content: the kinds to convert ("grillz,piercings"), else the chosen ones
        char kinds[128] = {};
        if (FILE* f = _wfopen((g_dir + L"convert.request").c_str(), L"r")) {
            fgets(kinds, sizeof kinds, f);
            fclose(f);
        }
        DeleteFileW((g_dir + L"convert.request").c_str());
        bool saved[kConvKinds];
        const bool given = strlen(kinds) > 2;
        for (int k = 0; k < kConvKinds; ++k) {
            saved[k] = g_want[k];
            if (given)
                g_want[k] = strstr(kinds, kKindName[k]) != nullptr;
        }
        convert_start();
        if (given)
            for (int k = 0; k < kConvKinds; ++k)
                g_want[k] = saved[k];
    }
    // developer (0.32.199): esconvert.request holds extra arguments for a research run (e.g. --findkits findkits.txt)
    if (exists(g_dir + L"esconvert.request")) {
        wchar_t extra[512] = {};
        if (FILE* f = _wfopen((g_dir + L"esconvert.request").c_str(), L"r")) {
            fgetws(extra, 511, f);
            fclose(f);
        }
        DeleteFileW((g_dir + L"esconvert.request").c_str());
        std::wstring e = extra;
        while (!e.empty() && (e.back() == L'\n' || e.back() == L'\r'))
            e.pop_back();
        if (g_game.empty())
            g_game = find_game(g_base);
        if (HANDLE h = launch(e, false)) {
            CloseHandle(h);
            log("research run of esconvert started: " + narrow(e));
        }
    }
    if (exists(g_dir + L"convert_measure.request")) {
        DeleteFileW((g_dir + L"convert_measure.request").c_str());
        g_game = find_game(g_base);
        log("game folder " + narrow(g_game));
        for (int k = 0; k < kConvKinds; ++k)
            g_bytes[k] = 0;
        measure_all();
    }
    // first start: say once that this exists and where to switch it on
    static double played = 0.0;
    if (!g_asked && (played += 1.0) >= 90.0) {
        g_asked = true;
        ini_set(L"asked", L"1");
        notify(Notice::Action, "convert_offer",
               "NPC hair, piercings, grillz and make-up made for the other body can be fitted to your character from your own "
               "game files. ExtendedShops menu (VISE menu > ExtendedShops) > NPC style conversion: choose what, then Start");
    }
    restart_note_tick();
    if (!g_proc)
        return;
    unsigned done = 0, total = 0;
    unsigned long long bytes = 0;
    std::string state, cur;
    const bool have = read_progress(done, total, bytes, state, cur);
    const bool ended = WaitForSingleObject(g_proc, 0) == WAIT_OBJECT_0;
    static double shown = 0.0;
    // 0.32.160 (Nico): the progress stays up the whole time, with the warning to stay out of shops
    if (!ended && (shown += 1.0) >= 1.0) {
        shown = 0.0;
        const std::string line = (have && state == "converting"
                                      ? std::to_string(done) + " of " + std::to_string(total) + " models, " + mb(bytes)
                                      : std::string("reading the game files")) +
                                 "\x01You can keep playing and use shops meanwhile";
        overlay_show("Fitting styles to the body", line, 5.0f, "convert_progress");
    }
    if (!ended)
        return;
    DWORD code = 1;
    GetExitCodeProcess(g_proc, &code);
    CloseHandle(g_proc);
    g_proc = nullptr;
    log("esconvert ended with " + std::to_string(code) + ": " + std::to_string(done) + " of " + std::to_string(total) +
        " models, " + mb(bytes) + ", " + state);
    if (code == 0) {
        body_fit_reload_converted_later(g_dir + L"converted.txt");
        // the progress line goes; 0.32.171 (Nico): the restart hint stays in the middle until it is confirmed
        overlay_show("Styles fitted to the body",
                     std::to_string(total) + " models (" + mb(bytes) + ")" +
                         (state == "done" ? "" : ", a few could not be converted (convert_errors.txt)"),
                     8.0f, "convert_progress");
        // 0.32.203 (Nico): no restart: files are replaced whole (esconvert writes a copy and swaps it in), and worn
        // styles whose models the game still holds go off and on again once those slots are free (body_fit fresh)
        notify(Notice::Action, "convert", "Worn styles take the fitted shape in a moment, no restart needed");
    } else {
        notify(Notice::Problem, "convert", "Fitting styles stopped with an error (convert_errors.txt)");
    }
}

} // namespace extshops
