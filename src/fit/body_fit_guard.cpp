#include "fit/body_fit_guard.hpp"
#include "game/mod_files.hpp"

#include "game/text.hpp"
#include "game/log.hpp"
#include "game/title_imports.hpp"

#include <windows.h>

#include <cstdio>
#include <ctime>
#include <mutex>

namespace extshops {
namespace {

using CreateFileWFn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
using CloseHandleFn = BOOL(WINAPI*)(HANDLE);
using CreateFile2Fn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, DWORD, void*);

std::mutex g_mx;
std::wstring g_dir;
void (*g_log)(const std::string&) = nullptr;
CreateFileWFn g_title_create = nullptr;
CloseHandleFn g_title_close = nullptr;
// dev.66: on Vodka every session logged FIT-W02 (no CreateFileW in the title's imports); a title built for the
// Xbox GDK may open files with CreateFile2 instead, so that one is taken when CreateFileW is missing.
CreateFile2Fn g_title_create2 = nullptr;
bool g_marker_written = false;
bool g_test_state_logged = false;
int g_failed_files = 0;

std::wstring marker_path() { return g_dir + L"body_fit_running.txt"; }
std::wstring pause_path() { return g_dir + L"body_fit_paused.txt"; }

void own_log(const std::string& text)
{
    // a log written outside the logger stays beside the ini, where the Logs tab lists it
    FILE* f = _wfopen((mod_folder() + L"body_fit_files.log").c_str(), L"ab");
    if (!f)
        return;
    char stamp[32] = {};
    const std::time_t now = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    std::fprintf(f, "%s %s\r\n", stamp, text.c_str());
    std::fclose(f);
}

std::string read_first_line(const std::wstring& path)
{
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f)
        return {};
    char buf[128] = {};
    if (!std::fgets(buf, sizeof buf, f))
        buf[0] = 0;
    std::fclose(f);
    std::string s(buf);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
        s.pop_back();
    return s;
}

void write_text(const std::wstring& path, const std::string& text)
{
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f)
        return;
    std::fputs(text.c_str(), f);
    std::fclose(f);
}

void find_title_file_calls(uintptr_t image_base)
{
    g_title_create = reinterpret_cast<CreateFileWFn>(title_import(image_base, "CreateFileW"));
    g_title_create2 =
        g_title_create ? nullptr : reinterpret_cast<CreateFile2Fn>(title_import(image_base, "CreateFile2"));
    g_title_close = reinterpret_cast<CloseHandleFn>(title_import(image_base, "CloseHandle"));
}

// Why the host itself can or cannot open the file: tells a missing file from one only the runner cannot reach.
std::string host_view(const std::wstring& path)
{
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES)
        return "Windows cannot see it either (error " + std::to_string(GetLastError()) + ")";
    return "Windows itself sees it";
}

} // namespace

void body_fit_guard_configure(const std::wstring& dir, uintptr_t image_base, void (*log)(const std::string&))
{
    std::lock_guard<std::mutex> l(g_mx);
    g_dir = dir;
    g_log = log;
    find_title_file_calls(image_base);
}

LastBodyFitSession body_fit_guard_start(const std::wstring& dir, const char* version, uintptr_t image_base,
                                        void (*log)(const std::string&))
{
    body_fit_guard_configure(dir, image_base, log);
    std::lock_guard<std::mutex> l(g_mx);
    const std::string paused_for = read_first_line(pause_path());
    if (!paused_for.empty() && paused_for == version)
        return LastBodyFitSession::StillPaused;
    if (!paused_for.empty())
        DeleteFileW(pause_path().c_str()); // a new version of the mod tries the converted files again
    if (GetFileAttributesW(marker_path().c_str()) == INVALID_FILE_ATTRIBUTES)
        return LastBodyFitSession::Fine;
    const std::string since = read_first_line(marker_path());
    DeleteFileW(marker_path().c_str());
    write_text(pause_path(), std::string(version) +
                                 "\r\nThe last game session ended without the mod shutting down "
                                 "while converted styles were switched on (" +
                                 since +
                                 ").\r\nDelete this file or switch body fit on in the mod's window to "
                                 "try again.\r\n");
    own_log("the last session ended without the mod shutting down while converted styles were switched on (" + since +
            "): converted styles are left off until the next version of the mod or until switched on again");
    return LastBodyFitSession::EndedInCrash;
}

void body_fit_guard_note_switch()
{
    std::lock_guard<std::mutex> l(g_mx);
    if (g_marker_written || g_dir.empty())
        return;
    g_marker_written = true;
    char stamp[32] = {};
    const std::time_t now = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "switched on %Y-%m-%d %H:%M:%S", std::localtime(&now));
    write_text(marker_path(), stamp);
}

void body_fit_guard_clean_end()
{
    std::lock_guard<std::mutex> l(g_mx);
    if (g_marker_written)
        DeleteFileW(marker_path().c_str());
    g_marker_written = false;
}

void body_fit_guard_game_closed()
{
    // The process is ending: another thread may hold the lock and never let go of it
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l.owns_lock() || !g_marker_written)
        return;
    DeleteFileW(marker_path().c_str());
    g_marker_written = false;
}

void body_fit_guard_clear_pause()
{
    std::lock_guard<std::mutex> l(g_mx);
    if (!g_dir.empty())
        DeleteFileW(pause_path().c_str());
}

bool body_fit_guard_game_opens(const std::string& utf8_path)
{
    std::lock_guard<std::mutex> l(g_mx);
    if (!g_title_create && !g_title_create2) {
        if (!g_test_state_logged) {
            g_test_state_logged = true;
            own_log(
                "the game's CreateFileW and CreateFile2 were not found in its import table: converted files are not "
                "tested");
            log_warn(LogArea::Fit, "FIT-W02",
                     "the game's CreateFileW and CreateFile2 were not found in its import table: converted files are "
                     "not tested");
        }
        return true;
    }
    const std::wstring path = wide(utf8_path);
    SetLastError(0);
    const HANDLE h =
        g_title_create ? g_title_create(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)
                       : g_title_create2(path.c_str(), GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, nullptr);
    const DWORD error = GetLastError();
    if (h != INVALID_HANDLE_VALUE && h != nullptr) {
        if (g_title_close)
            g_title_close(h);
        else
            CloseHandle(h);
        return true;
    }
    ++g_failed_files;
    own_log("the game cannot open " + utf8_path + " (error " + std::to_string(error) + "); " + host_view(path) +
            ": the slot keeps the game's own model");
    if (g_failed_files <= 10) // every file is in body_fit_files.log; the first ten are enough here
        log_error(LogArea::Fit, "FIT-E01",
                  "the game cannot open a converted file: its slot keeps the game's own model (body_fit_files.log)",
                  {{"file", utf8_path}, {"error", std::to_string(error)}, {"count", std::to_string(g_failed_files)}});
    return false;
}

} // namespace extshops
