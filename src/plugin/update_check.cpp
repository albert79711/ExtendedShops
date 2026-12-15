#include "plugin/update_check.hpp"
#include "game/log.hpp"
#include "plugin/release_info.hpp"

#include "ui/notify.hpp"
#include "ui/overlay_toast.hpp"

#include <windows.h>
#include <winhttp.h>

#include <atomic>
#include <mutex>

namespace extshops {

namespace {

constexpr const wchar_t* kHost = L"api.github.com";
constexpr const wchar_t* kPath = L"/repos/iMex6K/ExtendedShops/releases/latest";
constexpr const wchar_t* kDoneEnv = L"EXTENDEDSHOPS_UPDATE_CHECKED"; // process-wide: hot reloads skip the check
constexpr int kTimeoutMs = 5000;
constexpr size_t kMaxBody = 256 * 1024;

std::string g_version;
void (*g_log)(const std::string&) = nullptr;
HANDLE g_thread = nullptr;
std::atomic<bool> g_stop{false};
std::atomic<bool> g_manual{false}; // "Check for updates now" in the menu: every outcome gets a message

void tell(const std::string& line)
{
    if (g_manual.load())
        overlay_show("ExtendedShops", line, 5.0f, "update-now");
}
std::mutex g_handle_lock;
HINTERNET g_session = nullptr; // closed by stop() to abort a pending request

void log(const std::string& s)
{
    if (g_log)
        g_log("update check: " + s);
}

bool fetch(std::string& body, DWORD& status)
{
    const std::wstring agent = L"ExtendedShops/" + std::wstring(g_version.begin(), g_version.end());
    HINTERNET s = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                              WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) // Windows 7/8 have no automatic proxy type
        s = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                        WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        return false;
    {
        std::lock_guard<std::mutex> g(g_handle_lock);
        if (g_stop) {
            WinHttpCloseHandle(s);
            return false;
        }
        g_session = s;
    }
    WinHttpSetTimeouts(s, kTimeoutMs, kTimeoutMs, kTimeoutMs, kTimeoutMs);
    bool ok = false;
    HINTERNET c = WinHttpConnect(s, kHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", kPath, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         WINHTTP_FLAG_SECURE)
                    : nullptr;
    if (r &&
        WinHttpSendRequest(r, L"Accept: application/vnd.github+json\r\n", static_cast<DWORD>(-1L),
                           WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(r, nullptr)) {
        DWORD size = sizeof(status);
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                            &status, &size, WINHTTP_NO_HEADER_INDEX);
        char buf[8192];
        DWORD got = 0;
        ok = true;
        while (!g_stop && body.size() < kMaxBody) {
            if (!WinHttpReadData(r, buf, sizeof(buf), &got)) {
                ok = false;
                break;
            }
            if (got == 0)
                break;
            body.append(buf, got);
        }
    }
    if (r)
        WinHttpCloseHandle(r);
    if (c)
        WinHttpCloseHandle(c);
    {
        std::lock_guard<std::mutex> g(g_handle_lock);
        if (g_session) {
            WinHttpCloseHandle(g_session);
            g_session = nullptr;
        }
    }
    return ok && !g_stop;
}

DWORD WINAPI worker(void*)
{
    std::string body;
    DWORD status = 0;
    const DWORD t0 = GetTickCount();
    if (!fetch(body, status)) {
        if (!g_stop)
            log_warn(LogArea::Update, "UPD-W01", "update check: GitHub not reachable (offline or timeout), skipped",
                     {{"error", std::to_string(GetLastError())}});
        if (!g_stop)
            tell("Update check: GitHub could not be reached");
        return 0;
    }
    SetEnvironmentVariableW(kDoneEnv, L"1");
    if (status == 404) {
        log("no release on GitHub yet");
        tell("Update check: no release on GitHub yet");
        return 0;
    }
    if (status != 200) {
        log("GitHub answered " + std::to_string(status) + " (rate limit or outage), skipped");
        tell("Update check: GitHub did not answer, try again later");
        return 0;
    }
    const std::string tag = json_string(body, "tag_name");
    if (tag.empty() || !has_version_number(tag)) {
        log_warn(LogArea::Update, "UPD-W02", "update check: could not read the release tag, skipped");
        tell("Update check: the answer could not be read");
        return 0;
    }
    const int cmp = compare_versions(tag, g_version);
    log("latest release " + tag + ", this build " + g_version + " (" + std::to_string(GetTickCount() - t0) + " ms)");
    if (cmp > 0) {
        std::string shown = tag;
        if (!shown.empty() && (shown[0] == 'v' || shown[0] == 'V'))
            shown.erase(0, 1);
        notify(Notice::Problem, "update", "Version " + shown + " is available on GitHub (you have " + g_version + ")");
        tell("Version " + shown + " is available on GitHub (you have " + g_version + ")");
    } else {
        tell("ExtendedShops is up to date (" + g_version + ", latest release " + tag + ")");
    }
    return 0;
}

} // namespace

void update_check_start(const std::string& version, void (*log_fn)(const std::string&))
{
    g_version = version;
    g_log = log_fn;
    wchar_t done[4];
    if (GetEnvironmentVariableW(kDoneEnv, done, 4) > 0) {
        log("already checked in this game session");
        return;
    }
    g_stop = false;
    g_thread = CreateThread(nullptr, 0, &worker, nullptr, 0, nullptr);
    if (!g_thread)
        log_warn(LogArea::Update, "UPD-W03", "update check: could not start the thread");
}

void update_check_now(const std::string& version, void (*log_fn)(const std::string&))
{
    g_version = version;
    g_log = log_fn;
    if (g_thread) {
        if (WaitForSingleObject(g_thread, 0) != WAIT_OBJECT_0)
            return; // one is running
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    g_manual = true;
    g_stop = false;
    log("asked from the menu");
    g_thread = CreateThread(nullptr, 0, &worker, nullptr, 0, nullptr);
    if (!g_thread)
        tell("Update check could not start");
}

void update_check_stop()
{
    if (!g_thread)
        return;
    g_stop = true;
    {
        std::lock_guard<std::mutex> g(g_handle_lock);
        if (g_session) {
            WinHttpCloseHandle(g_session); // aborts a pending connect/send/receive
            g_session = nullptr;
        }
    }
    WaitForSingleObject(g_thread, kTimeoutMs * 2);
    CloseHandle(g_thread);
    g_thread = nullptr;
}

} // namespace extshops
