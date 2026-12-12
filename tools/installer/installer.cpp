// ExtendedShops installer.
//
// One window, four steps: what gets installed, what the mod does, where to install (runner folders found
// on their own from runners.txt, or picked by hand), and the install itself. The mod's files are built into
// this .exe (resource "PAYLOAD", made by pack_payload.py) and copied next to the runner's .exe, so a runner
// folder gets plugins\ExtendedShops.asi and plugins\ExtendedShops\...  Files the mod writes itself
// (ExtendedShops.ini, logs, lists) are never in the payload, so an update keeps the player's settings.
//
// Command line (for scripts and tests):
//   --scan <out.txt>              write the runner folders that were found, one per line, and quit
//   --install <folder> <log.txt> [--with-vise]
//                                 install into <folder> (a runner folder) without a window, and quit
//   --uninstall <folder> <log.txt> [--remove-settings] [--remove-vise]
//                                 remove the mod (to the Recycle Bin) without a window, and quit
//
// Built with MinGW-w64 (build.sh). Drawing is GDI+, no common controls.

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <bcrypt.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "resource.h"

using namespace Gdiplus;

#ifndef ES_VERSION
#define ES_VERSION "dev"
#endif

namespace {

// ---------------------------------------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------------------------------------

const wchar_t* const kVersion = L"" ES_VERSION;
const wchar_t* const kRunnersUrlHost = L"raw.githubusercontent.com";
const wchar_t* const kRunnersUrlPath = L"/iMex6K/ExtendedShops/main/tools/installer/runners.txt";
const wchar_t* const kViseUrl = L"https://github.com/letilav0/VISE/releases/latest";
const wchar_t* const kRepoUrl = L"https://github.com/iMex6K/ExtendedShops";
const char* const kMinVise = "0.4.0";
const wchar_t* const kViseApiPath = L"/repos/letilav0/VISE/releases/latest";

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

std::wstring lower(std::wstring s) {
    CharLowerBuffW(s.data(), (DWORD)s.size());
    return s;
}

std::wstring trim(const std::wstring& s) {
    size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return {};
    size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool file_exists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

bool dir_exists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

std::wstring join(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (a.back() == L'\\' || a.back() == L'/') return a + b;
    return a + L"\\" + b;
}

std::wstring parent_of(const std::wstring& p) {
    size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? std::wstring() : p.substr(0, s);
}

// Full path without a trailing backslash (except for a drive root).
std::wstring normalize(const std::wstring& p) {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetFullPathNameW(p.c_str(), MAX_PATH * 2, buf, nullptr);
    std::wstring r = (n > 0 && n < MAX_PATH * 2) ? std::wstring(buf, n) : p;
    while (r.size() > 3 && (r.back() == L'\\' || r.back() == L'/')) r.pop_back();
    return r;
}

std::string read_file(const std::wstring& p, size_t max_bytes = 1 << 20) {
    std::string out;
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return out;
    char buf[16384];
    DWORD got = 0;
    while (out.size() < max_bytes && ReadFile(h, buf, sizeof buf, &got, nullptr) && got > 0) out.append(buf, got);
    CloseHandle(h);
    return out;
}

std::wstring exe_dir() {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH * 2);
    return parent_of(std::wstring(buf, n));
}

std::vector<int> version_parts(const std::string& v) {
    std::vector<int> parts;
    int cur = -1;
    for (char c : v) {
        if (c >= '0' && c <= '9') {
            cur = (cur < 0 ? 0 : cur * 10) + (c - '0');
        } else if (c == '.') {
            parts.push_back(cur < 0 ? 0 : cur);
            cur = -1;
        } else {
            break;
        }
    }
    if (cur >= 0) parts.push_back(cur);
    return parts;
}

// <0 if a < b, 0 if equal, >0 if a > b
int compare_versions(const std::string& a, const std::string& b) {
    auto pa = version_parts(a), pb = version_parts(b);
    size_t n = std::max(pa.size(), pb.size());
    for (size_t i = 0; i < n; ++i) {
        int x = i < pa.size() ? pa[i] : 0, y = i < pb.size() ? pb[i] : 0;
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}

// The value of "key": "..." in a small JSON file (good enough for vise-bundle.json).
std::string json_string(const std::string& json, const std::string& key) {
    size_t k = json.find("\"" + key + "\"");
    if (k == std::string::npos) return {};
    size_t colon = json.find(':', k);
    if (colon == std::string::npos) return {};
    size_t q1 = json.find('"', colon);
    if (q1 == std::string::npos) return {};
    size_t q2 = json.find('"', q1 + 1);
    if (q2 == std::string::npos) return {};
    return json.substr(q1 + 1, q2 - q1 - 1);
}

std::string load_resource(int id) {
    HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10) /* RT_RCDATA */);
    if (!r) return {};
    HGLOBAL g = LoadResource(nullptr, r);
    if (!g) return {};
    const char* p = static_cast<const char*>(LockResource(g));
    return p ? std::string(p, SizeofResource(nullptr, r)) : std::string();
}

// ---------------------------------------------------------------------------------------------------------
// Payload (the mod's files)
// ---------------------------------------------------------------------------------------------------------

struct PayloadFile {
    std::wstring rel;  // relative to the runner folder, backslashes
    const uint8_t* data = nullptr;
    uint32_t size = 0;
};

std::string g_payload_blob;
std::vector<PayloadFile> g_payload;

bool load_payload() {
    g_payload_blob = load_resource(IDR_PAYLOAD);
    const std::string& b = g_payload_blob;
    if (b.size() < 8 || b.compare(0, 4, "ESPK") != 0) return false;
    size_t pos = 4;
    auto u32 = [&](uint32_t& v) {
        if (pos + 4 > b.size()) return false;
        std::memcpy(&v, b.data() + pos, 4);
        pos += 4;
        return true;
    };
    uint32_t count = 0;
    if (!u32(count)) return false;
    for (uint32_t i = 0; i < count; ++i) {
        if (pos + 2 > b.size()) return false;
        uint16_t len = 0;
        std::memcpy(&len, b.data() + pos, 2);
        pos += 2;
        if (pos + len > b.size()) return false;
        PayloadFile f;
        f.rel = widen(b.substr(pos, len));
        pos += len;
        if (!u32(f.size) || pos + f.size > b.size()) return false;
        f.data = reinterpret_cast<const uint8_t*>(b.data() + pos);
        pos += f.size;
        g_payload.push_back(f);
    }
    return !g_payload.empty();
}

// ---------------------------------------------------------------------------------------------------------
// Runner list (runners.txt) and folder search
// ---------------------------------------------------------------------------------------------------------

struct RunnerList {
    std::vector<std::pair<std::wstring, std::wstring>> exes;  // lower-case exe name, shown name
    std::vector<std::wstring> looks;
    std::vector<std::wstring> subs;
    std::set<std::wstring> tested;  // lower-case exe names the mod is known to work with

    void add_text(const std::string& text) {
        std::wstring all = widen(text);
        size_t start = 0;
        while (start <= all.size()) {
            size_t end = all.find(L'\n', start);
            if (end == std::wstring::npos) end = all.size();
            std::wstring line = all.substr(start, end - start);
            start = end + 1;
            size_t hash = line.find(L'#');
            if (hash != std::wstring::npos) line.resize(hash);
            line = trim(line);
            if (line.empty()) continue;
            size_t sp = line.find_first_of(L" \t");
            if (sp == std::wstring::npos) continue;
            std::wstring kind = lower(line.substr(0, sp));
            std::wstring rest = trim(line.substr(sp));
            if (kind == L"runner") {
                size_t sp2 = rest.find_first_of(L" \t");
                std::wstring exe = lower(sp2 == std::wstring::npos ? rest : rest.substr(0, sp2));
                std::wstring name = sp2 == std::wstring::npos ? exe : trim(rest.substr(sp2));
                bool known = false;
                for (auto& e : exes) known |= e.first == exe;
                if (!known) exes.emplace_back(exe, name);
            } else if (kind == L"look") {
                if (std::find(looks.begin(), looks.end(), rest) == looks.end()) looks.push_back(rest);
            } else if (kind == L"tested") {
                tested.insert(lower(rest));
            } else if (kind == L"sub") {
                if (std::find(subs.begin(), subs.end(), rest) == subs.end()) subs.push_back(rest);
            }
        }
    }

    const std::wstring* name_of(const std::wstring& exe_lower) const {
        for (auto& e : exes)
            if (e.first == exe_lower) return &e.second;
        return nullptr;
    }
};

// Downloads the newest runners.txt from GitHub (short timeouts; empty on any failure).
std::string fetch_online_runner_list() {
    std::string out;
    HINTERNET s = WinHttpOpen(L"ExtendedShops-Installer", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                              WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        s = WinHttpOpen(L"ExtendedShops-Installer", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                        WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return out;
    WinHttpSetTimeouts(s, 2500, 2500, 2500, 2500);
    HINTERNET c = WinHttpConnect(s, kRunnersUrlHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", kRunnersUrlPath, nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)
                    : nullptr;
    if (r && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(r, nullptr)) {
        DWORD status = 0, len = sizeof status;
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                            &status, &len, WINHTTP_NO_HEADER_INDEX);
        if (status == 200) {
            char buf[8192];
            DWORD got = 0;
            while (out.size() < 256 * 1024 && WinHttpReadData(r, buf, sizeof buf, &got) && got > 0) out.append(buf, got);
        }
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    // Only take it if it looks like our file (a captive portal page must not end up as runner names).
    if (out.find("runner ") == std::string::npos) out.clear();
    return out;
}

struct Runner {
    std::wstring dir;         // folder with the runner .exe (where plugins\ goes)
    std::wstring exe;         // runner .exe name, may be empty for a hand-picked folder
    std::wstring name;        // shown name
    std::wstring source;      // why it is in the list
    bool vise = false;        // xinput1_4.dll + vise_core.dll there
    bool vise_off = false;    // VISE switched off (xinput1_4.dll.off)
    std::string vise_version; // from vise-bundle.json, may be empty
    bool vise_too_old = false;
    bool es_installed = false;
    std::string es_version;   // from plugins\ExtendedShops\installed.txt or the .asi, may be empty
    bool es_newer = false;    // the installed build is newer than the one in this installer
    bool allstyles = false;   // the old AllStyles.asi is still there
    bool running = false;
    bool checked = false;
    bool tested = false;      // the mod is known to work with this runner (runners.txt "tested")
};

// The mod's version as stored in its .asi: a lone "0.32.158"-style string (nothing else in the file looks like
// that). Empty if none or more than one different candidate was found.
std::string asi_version(const std::wstring& asi) {
    std::string data = read_file(asi, 32u << 20);
    std::string found;
    size_t i = 0;
    while (i < data.size()) {
        if (data[i] < '0' || data[i] > '9' || (i > 0 && data[i - 1] != '\0')) {
            ++i;
            continue;
        }
        size_t j = i;
        int dots = 0;
        while (j < data.size() && ((data[j] >= '0' && data[j] <= '9') || data[j] == '.')) {
            dots += data[j] == '.';
            ++j;
        }
        if (j < data.size() && data[j] == '\0' && dots == 2 && j - i <= 14 && data[j - 1] != '.' && data[i] != '.') {
            std::string v = data.substr(i, j - i);
            if (v.find("..") == std::string::npos) {
                if (!found.empty() && found != v) return {};
                found = v;
            }
        }
        i = j + 1;
    }
    return found;
}

void read_status(Runner& r) {
    r.vise_off = !file_exists(join(r.dir, L"xinput1_4.dll")) && file_exists(join(r.dir, L"xinput1_4.dll.off"));
    r.vise = file_exists(join(r.dir, L"vise_core.dll")) &&
             (file_exists(join(r.dir, L"xinput1_4.dll")) || r.vise_off);
    r.vise_version = r.vise ? json_string(read_file(join(r.dir, L"vise-bundle.json")), "version") : std::string();
    // vise-bundle.json exists since VISE 0.3.x; no file at all means older than what we need.
    r.vise_too_old = r.vise && (r.vise_version.empty() || compare_versions(r.vise_version, kMinVise) < 0);
    r.es_installed = file_exists(join(r.dir, L"plugins\\ExtendedShops.asi"));
    r.es_version.clear();
    if (r.es_installed) {
        std::string t = read_file(join(r.dir, L"plugins\\ExtendedShops\\installed.txt"), 256);
        size_t sp = t.find(' ');
        if (sp != std::string::npos) {
            std::string v = t.substr(sp + 1);
            while (!v.empty() && (v.back() == '\n' || v.back() == '\r' || v.back() == ' ')) v.pop_back();
            r.es_version = v;
        }
    }
    // Builds copied in by hand have no installed.txt: the version is the only "x.y.z" text in the .asi.
    if (r.es_installed && r.es_version.empty()) r.es_version = asi_version(join(r.dir, L"plugins\\ExtendedShops.asi"));
    r.es_newer = !r.es_version.empty() && compare_versions(r.es_version, narrow(kVersion)) > 0;
    r.allstyles = file_exists(join(r.dir, L"plugins\\AllStyles.asi"));
}

class Finder {
public:
    explicit Finder(const RunnerList& list) : list_(list) {}

    std::vector<Runner> run() {
        start_ = GetTickCount64();
        find_running();
        // The installer's own folder and the one above it (people often unpack next to the runner).
        std::wstring here = exe_dir();
        inspect(here, L"next to the installer");
        inspect(parent_of(here), L"next to the installer");
        for (const auto& look : list_.looks) {
            if (GetTickCount64() - start_ > 8000) break;
            for (const auto& dir : expand(look)) {
                if (GetTickCount64() - start_ > 8000) break;
                inspect(dir, L"found in " + look);
            }
        }
        for (auto& r : found_) {
            read_status(r);
            r.checked = (r.vise || r.es_installed) && !r.es_newer;
        }
        return found_;
    }

    // Folder the user picked: the runner folder itself, its parent (bin\, target\release ...) or plugins\.
    static bool resolve_pick(const RunnerList& list, const std::wstring& picked, Runner& out) {
        Finder f(list);
        std::wstring dir = normalize(picked);
        if (lower(dir).size() > 8 && lower(dir).substr(lower(dir).size() - 8) == L"\\plugins") dir = parent_of(dir);
        f.inspect(dir, L"picked by you");
        if (!f.found_.empty()) {
            out = f.found_.front();
            read_status(out);
            out.checked = true;
            return true;
        }
        return false;
    }

private:
    void add(const std::wstring& dir, const std::wstring& exe, const std::wstring& source, bool running) {
        std::wstring n = normalize(dir);
        std::wstring key = lower(n);
        if (!seen_.insert(key).second) {
            if (running)
                for (auto& r : found_)
                    if (lower(r.dir) == key) r.running = true;
            return;
        }
        Runner r;
        r.dir = n;
        r.exe = exe;
        const std::wstring* name = list_.name_of(lower(exe));
        r.name = name ? *name : exe;
        r.source = source;
        r.running = running;
        r.tested = list_.tested.count(lower(exe)) > 0;
        found_.push_back(r);
    }

    // The first runner .exe in `dir`, or empty.
    std::wstring runner_exe_in(const std::wstring& dir) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileExW(join(dir, L"*.exe").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr,
                                    FIND_FIRST_EX_LARGE_FETCH);
        if (h == INVALID_HANDLE_VALUE) return {};
        std::wstring best;
        size_t best_rank = SIZE_MAX;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            std::wstring n = lower(fd.cFileName);
            for (size_t i = 0; i < list_.exes.size(); ++i)
                if (list_.exes[i].first == n && i < best_rank) {
                    best_rank = i;
                    best = fd.cFileName;
                }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
        return best;
    }

public:
    void inspect(const std::wstring& dir, const std::wstring& source) {
        if (dir.empty() || !dir_exists(dir)) return;
        std::wstring exe = runner_exe_in(dir);
        if (!exe.empty()) add(dir, exe, source, false);
        for (const auto& sub : list_.subs) {
            std::wstring s = join(dir, sub);
            if (!dir_exists(s)) continue;
            std::wstring e = runner_exe_in(s);
            if (!e.empty()) add(s, e, source, false);
        }
    }

private:
    void find_running() {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return;
        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof pe;
        for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe)) {
            std::wstring n = lower(pe.szExeFile);
            if (!list_.name_of(n)) continue;
            HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (!p) continue;
            wchar_t path[MAX_PATH * 2];
            DWORD len = MAX_PATH * 2;
            if (QueryFullProcessImageNameW(p, 0, path, &len)) add(parent_of(std::wstring(path, len)), pe.szExeFile, L"running now", true);
            CloseHandle(p);
        }
        CloseHandle(snap);
    }

    // Expands environment variables, "?:\" (every local drive) and "*" in folder names.
    std::vector<std::wstring> expand(const std::wstring& pattern) {
        wchar_t buf[MAX_PATH * 2];
        DWORD n = ExpandEnvironmentStringsW(pattern.c_str(), buf, MAX_PATH * 2);
        std::wstring p = (n > 0 && n <= MAX_PATH * 2) ? std::wstring(buf) : pattern;
        if (p.find(L'%') != std::wstring::npos) return {};  // a variable this PC does not have
        std::vector<std::wstring> roots;
        if (p.size() >= 2 && p[0] == L'?' && p[1] == L':') {
            DWORD drives = GetLogicalDrives();
            for (int i = 0; i < 26; ++i) {
                if (!(drives & (1u << i))) continue;
                std::wstring root = std::wstring(1, wchar_t(L'A' + i)) + L":\\";
                UINT type = GetDriveTypeW(root.c_str());
                if (type != DRIVE_FIXED && type != DRIVE_REMOVABLE) continue;
                if (i < 2 && type == DRIVE_REMOVABLE) continue;  // A:/B: floppies
                roots.push_back(root.substr(0, 2) + p.substr(2));
            }
        } else {
            roots.push_back(p);
        }
        std::vector<std::wstring> out;
        for (const auto& r : roots) walk(r, out);
        return out;
    }

    void walk(const std::wstring& path, std::vector<std::wstring>& out) {
        // Split off the first part that has a wildcard; everything before it is a plain folder.
        size_t wc = path.find_first_of(L"*?", 2);
        if (wc == std::wstring::npos) {
            out.push_back(path);
            return;
        }
        size_t seg_start = path.rfind(L'\\', wc);
        size_t seg_end = path.find(L'\\', wc);
        if (seg_start == std::wstring::npos) return;
        std::wstring base = path.substr(0, seg_start);
        std::wstring mask = path.substr(seg_start + 1, (seg_end == std::wstring::npos ? path.size() : seg_end) - seg_start - 1);
        std::wstring rest = seg_end == std::wstring::npos ? std::wstring() : path.substr(seg_end);
        if (base.size() == 2) base += L"\\";  // "F:" -> "F:\"
        if (!dir_exists(base)) return;
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileExW(join(base, mask).c_str(), FindExInfoBasic, &fd, FindExSearchLimitToDirectories,
                                    nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (h == INVALID_HANDLE_VALUE) return;
        int count = 0;
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
            if (fd.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_SYSTEM)) continue;
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            if (fd.cFileName[0] == L'$') continue;  // $Recycle.Bin and friends
            if (++count > 80) break;
            walk(join(base, fd.cFileName) + rest, out);
        } while (FindNextFileW(h, &fd) && GetTickCount64() - start_ <= 8000);
        FindClose(h);
    }

    const RunnerList& list_;
    std::vector<Runner> found_;
    std::set<std::wstring> seen_;
    ULONGLONG start_ = 0;
};

RunnerList build_runner_list(bool online) {
    RunnerList list;
    list.add_text(load_resource(IDR_RUNNERS));
    std::string local = read_file(join(exe_dir(), L"runners.txt"), 256 * 1024);
    if (!local.empty()) list.add_text(local);
    if (online) list.add_text(fetch_online_runner_list());
    return list;
}

// ---------------------------------------------------------------------------------------------------------
// Install
// ---------------------------------------------------------------------------------------------------------

std::wstring error_text(DWORD e) {
    switch (e) {
    case ERROR_ACCESS_DENIED: return L"access denied (run the installer as administrator, or close the game)";
    case ERROR_SHARING_VIOLATION:
    case ERROR_LOCK_VIOLATION: return L"the file is in use (close the game and try again)";
    case ERROR_DISK_FULL: return L"the disk is full";
    case ERROR_PATH_NOT_FOUND: return L"the folder is gone";
    default: break;
    }
    wchar_t* msg = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, e,
                   MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), (LPWSTR)&msg, 0, nullptr);
    std::wstring s = msg ? trim(msg) : L"error " + std::to_wstring(e);
    if (msg) LocalFree(msg);
    return s;
}

bool make_dirs(const std::wstring& dir) {
    if (dir.empty() || dir_exists(dir)) return true;
    if (!make_dirs(parent_of(dir))) return false;
    return CreateDirectoryW(dir.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
}

bool write_file_atomic(const std::wstring& target, const void* data, size_t size, std::wstring& err) {
    if (!make_dirs(parent_of(target))) {
        err = L"could not make the folder: " + error_text(GetLastError());
        return false;
    }
    std::wstring tmp = target + L".es-new";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        err = error_text(GetLastError());
        return false;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(h, data, (DWORD)size, &written, nullptr) && written == size;
    DWORD e = GetLastError();
    CloseHandle(h);
    if (!ok) {
        DeleteFileW(tmp.c_str());
        err = error_text(e);
        return false;
    }
    if (MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    // A plugin the running game has loaded can't be overwritten, but it can be renamed out of the way.
    // With VISE's plugin watch on, the game then picks up the new file by itself.
    std::wstring old = target + L".old";
    if (MoveFileExW(target.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING) &&
        MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(old.c_str());  // fails while the game still holds it; harmless (VISE loads *.asi only)
        return true;
    }
    e = GetLastError();
    DeleteFileW(tmp.c_str());
    err = error_text(e);
    return false;
}


// ---------------------------------------------------------------------------------------------------------
// VISE (MIT, github.com/letilav0/VISE): the official Windows release bundle is downloaded when a runner needs
// it, its SHA256SUMS.txt is checked, and VISE's own Install-VISE.cmd installs it (it keeps vise.ini, user
// scripts and plugins, backs up a foreign xinput1_4.dll and writes its own install manifest).
// ---------------------------------------------------------------------------------------------------------

// GET over HTTPS. Into `body` when `save_to` is empty, else into that file. Follows redirects.
bool http_get(const std::wstring& url, const wchar_t* extra_headers, std::string* body, const std::wstring& save_to,
              std::wstring& err) {
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof uc;
    wchar_t host[256], path[2048];
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) {
        err = L"bad address " + url;
        return false;
    }
    HINTERNET s = WinHttpOpen(L"ExtendedShops-Installer", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                              WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        s = WinHttpOpen(L"ExtendedShops-Installer", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                        WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) {
        err = L"no internet access (" + std::to_wstring(GetLastError()) + L")";
        return false;
    }
    WinHttpSetTimeouts(s, 10000, 10000, 15000, 30000);
    HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)
                    : nullptr;
    bool ok = false;
    if (r && WinHttpSendRequest(r, extra_headers ? extra_headers : WINHTTP_NO_ADDITIONAL_HEADERS, extra_headers ? (DWORD)-1L : 0,
                                WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(r, nullptr)) {
        DWORD status = 0, len = sizeof status;
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                            &status, &len, WINHTTP_NO_HEADER_INDEX);
        if (status != 200) {
            err = L"the server answered " + std::to_wstring(status);
        } else {
            HANDLE f = INVALID_HANDLE_VALUE;
            if (!save_to.empty()) f = CreateFileW(save_to.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
            if (!save_to.empty() && f == INVALID_HANDLE_VALUE) {
                err = L"can't write " + save_to;
            } else {
                ok = true;
                std::vector<char> buf(1 << 16);
                DWORD got = 0;
                uint64_t total = 0;
                while (WinHttpReadData(r, buf.data(), (DWORD)buf.size(), &got) && got > 0) {
                    total += got;
                    if (total > (300ull << 20)) {
                        ok = false;
                        err = L"download too large";
                        break;
                    }
                    if (f != INVALID_HANDLE_VALUE) {
                        DWORD w = 0;
                        if (!WriteFile(f, buf.data(), got, &w, nullptr) || w != got) {
                            ok = false;
                            err = L"can't write " + save_to;
                            break;
                        }
                    } else if (body) {
                        body->append(buf.data(), got);
                    }
                }
                if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
            }
        }
    } else {
        err = L"download failed (network error " + std::to_wstring(GetLastError()) + L")";
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return ok;
}

std::string sha256_file(const std::wstring& path) {
    std::string out;
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return out;
    if (BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) == 0) {
        HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            std::vector<unsigned char> buf(1 << 16);
            DWORD got = 0;
            bool ok = true;
            while (ReadFile(f, buf.data(), (DWORD)buf.size(), &got, nullptr) && got > 0) ok &= BCryptHashData(h, buf.data(), got, 0) == 0;
            CloseHandle(f);
            unsigned char digest[32];
            if (ok && BCryptFinishHash(h, digest, 32, 0) == 0) {
                static const char hex[] = "0123456789abcdef";
                for (unsigned char b : digest) {
                    out += hex[b >> 4];
                    out += hex[b & 15];
                }
            }
        }
        BCryptDestroyHash(h);
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return out;
}

// Runs a command line without a window and returns its exit code (-1 if it could not start or timed out).
int run_hidden(std::wstring cmdline, DWORD timeout_ms) {
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmdline.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
        return -1;
    DWORD wait = WaitForSingleObject(pi.hProcess, timeout_ms);
    DWORD code = (DWORD)-1;
    if (wait == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
    else TerminateProcess(pi.hProcess, 1);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return wait == WAIT_OBJECT_0 ? (int)code : -1;
}

std::wstring system_dir() {
    wchar_t buf[MAX_PATH];
    UINT n = GetSystemDirectoryW(buf, MAX_PATH);
    return std::wstring(buf, n);
}

std::wstring last_lines(const std::string& text, int count) {
    std::vector<std::string> lines;
    std::string cur;
    for (char ch : text) {
        if (ch == '\n') {
            while (!cur.empty() && (cur.back() == '\r' || cur.back() == ' ')) cur.pop_back();
            if (!cur.empty()) lines.push_back(cur);
            cur.clear();
        } else {
            cur += ch;
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    std::string out;
    for (size_t i = lines.size() > (size_t)count ? lines.size() - count : 0; i < lines.size(); ++i) out += (out.empty() ? "" : " / ") + lines[i];
    return widen(out);
}

struct ViseBundle {
    bool tried = false;
    bool ok = false;
    std::wstring root;     // extracted bundle folder with Install-VISE.cmd
    std::string version;
    std::wstring error;
};

// Downloads, unpacks and checks the newest VISE release once per installer run.
ViseBundle& vise_bundle() {
    static ViseBundle b;
    if (b.tried) return b;
    b.tried = true;
    std::string json;
    std::wstring err;
    if (!http_get(std::wstring(L"https://api.github.com") + kViseApiPath, L"Accept: application/vnd.github+json\r\n", &json,
                  L"", err)) {
        b.error = L"could not ask GitHub for the newest VISE: " + err;
        return b;
    }
    b.version = json_string(json, "tag_name");
    if (!b.version.empty() && (b.version[0] == 'v' || b.version[0] == 'V')) b.version.erase(0, 1);
    std::string url;
    for (size_t pos = json.find("\"browser_download_url\""); pos != std::string::npos;
         pos = json.find("\"browser_download_url\"", pos + 1)) {
        std::string u = json_string(json.substr(pos), "browser_download_url");
        std::string name = u.substr(u.find_last_of('/') + 1);
        const std::string prefix = "VISE-Runner-Bundle-", suffix = "-windows-x64.zip";
        if (name.size() > prefix.size() + suffix.size() && name.rfind(prefix, 0) == 0 &&
            name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0) {
            url = u;
            break;
        }
    }
    if (url.empty()) {
        b.error = L"the newest VISE release has no Windows bundle";
        return b;
    }
    if (compare_versions(b.version, kMinVise) < 0) {
        b.error = L"the newest VISE release (" + widen(b.version) + L") is older than " + widen(kMinVise);
        return b;
    }
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring work = join(tmp, L"ExtendedShops-Setup\\vise-" + std::to_wstring(GetTickCount64()));
    make_dirs(work);
    std::wstring zip = join(work, L"vise.zip"), out = join(work, L"x");
    make_dirs(out);
    if (!http_get(widen(url), nullptr, nullptr, zip, err)) {
        b.error = L"VISE download failed: " + err;
        return b;
    }
    // Windows 10/11 ship bsdtar, which unpacks zip files; PowerShell as a fallback.
    int rc = run_hidden(L"\"" + join(system_dir(), L"tar.exe") + L"\" -xf \"" + zip + L"\" -C \"" + out + L"\"", 120000);
    std::string stem = url.substr(url.find_last_of('/') + 1);
    stem.resize(stem.size() - 4);
    std::wstring root = join(out, widen(stem));
    if (!file_exists(join(root, L"Install-VISE.cmd"))) root = out;
    if (rc != 0 || !file_exists(join(root, L"Install-VISE.cmd"))) {
        run_hidden(L"\"" + join(system_dir(), L"WindowsPowerShell\\v1.0\\powershell.exe") +
                       L"\" -NoProfile -NonInteractive -Command \"Expand-Archive -LiteralPath '" + zip +
                       L"' -DestinationPath '" + out + L"' -Force\"",
                   180000);
        root = join(out, widen(stem));
        if (!file_exists(join(root, L"Install-VISE.cmd"))) root = out;
    }
    if (!file_exists(join(root, L"Install-VISE.cmd")) || !file_exists(join(root, L"vise_core.dll")) ||
        !file_exists(join(root, L"xinput1_4.dll"))) {
        b.error = L"the VISE download could not be unpacked";
        return b;
    }
    // Every file listed in SHA256SUMS.txt must match, and the three that matter must be listed.
    std::string sums = read_file(join(root, L"SHA256SUMS.txt"));
    int checked = 0, must = 0;
    size_t start = 0;
    while (start < sums.size()) {
        size_t end = sums.find('\n', start);
        if (end == std::string::npos) end = sums.size();
        std::string line = sums.substr(start, end - start);
        start = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.size() < 67) continue;
        std::string hash = line.substr(0, 64), rel = line.substr(64);
        while (!rel.empty() && (rel[0] == ' ' || rel[0] == '*')) rel.erase(0, 1);
        if (rel.find("..") != std::string::npos || rel.find(':') != std::string::npos) {
            b.error = L"the VISE download has a bad file list";
            return b;
        }
        std::wstring wrel = widen(rel);
        std::replace(wrel.begin(), wrel.end(), L'/', L'\\');
        std::string got = sha256_file(join(root, wrel));
        for (auto& ch : hash) ch = (char)tolower((unsigned char)ch);
        if (got != hash) {
            b.error = L"the VISE download is damaged (" + wrel + L" does not match its checksum)";
            return b;
        }
        ++checked;
        must += rel == "Install-VISE.cmd" || rel == "vise_core.dll" || rel == "xinput1_4.dll";
    }
    if (checked == 0 || must < 3) {
        b.error = L"the VISE download has no usable SHA256SUMS.txt";
        return b;
    }
    b.root = root;
    b.ok = true;
    return b;
}

// Installs or updates VISE in `dir` with VISE's own installer. Returns an empty string on success.
std::wstring install_vise(const std::wstring& dir) {
    ViseBundle& b = vise_bundle();
    if (!b.ok) return b.error;
    std::wstring log = join(b.root, L"install-" + std::to_wstring(GetTickCount64()) + L".log");
    wchar_t comspec[MAX_PATH];
    if (!GetEnvironmentVariableW(L"ComSpec", comspec, MAX_PATH)) wcscpy(comspec, (system_dir() + L"\\cmd.exe").c_str());
    std::wstring cmd = L"\"" + std::wstring(comspec) + L"\" /d /s /c \"\"" + join(b.root, L"Install-VISE.cmd") +
                       L"\" /install \"" + dir + L"\" > \"" + log + L"\" 2>&1\"";
    int rc = run_hidden(cmd, 300000);
    if (rc == 0) return {};
    std::wstring tail = last_lines(read_file(log), 2);
    switch (rc) {
    case 3: return L"the game is running from this folder. Close it and run the installer again";
    case 2: return L"the VISE download is incomplete";
    case -1: return L"VISE's installer did not finish";
    default: return L"VISE's installer failed (code " + std::to_wstring(rc) + L")" + (tail.empty() ? L"" : L": " + tail);
    }
}

struct InstallStep {
    bool ok;
    std::wstring text;
};

// Copies the mod into one runner folder. `report` gets one line per step.
template <class Report>
bool install_into(Runner r, bool want_vise, Report report) {
    bool all_ok = true;
    if (!dir_exists(r.dir)) {
        report(InstallStep{false, L"Folder not found: " + r.dir});
        return false;
    }
    if (want_vise && (!r.vise || r.vise_too_old || r.vise_off)) {
        if (r.vise_off) {
            report(InstallStep{false, L"VISE is switched off here (xinput1_4.dll.off), so it was left alone"});
        } else {
            report(InstallStep{true, L"Getting the newest VISE from GitHub..."});
            std::wstring err = install_vise(r.dir);
            read_status(r);
            if (err.empty()) report(InstallStep{true, L"VISE " + widen(r.vise_version) + L" installed (by VISE's own installer)"});
            else {
                report(InstallStep{false, L"VISE: " + err});
                all_ok = false;
            }
        }
    }
    bool files_ok = true;
    for (const auto& f : g_payload) {
        std::wstring err;
        if (write_file_atomic(join(r.dir, f.rel), f.data, f.size, err)) {
            report(InstallStep{true, f.rel});
        } else {
            report(InstallStep{false, f.rel + L": " + err});
            all_ok = files_ok = false;
        }
    }
    if (files_ok) {
        std::string stamp = "ExtendedShops " + narrow(kVersion) + "\n";
        std::wstring err;
        write_file_atomic(join(r.dir, L"plugins\\ExtendedShops\\installed.txt"), stamp.data(), stamp.size(), err);
    }
    // The mod's old name: its loader would fight ExtendedShops, so it goes to plugins\.disabled (VISE skips it).
    std::wstring old_asi = join(r.dir, L"plugins\\AllStyles.asi");
    if (file_exists(old_asi)) {
        std::wstring dis = join(r.dir, L"plugins\\.disabled");
        make_dirs(dis);
        if (MoveFileExW(old_asi.c_str(), join(dis, L"AllStyles.asi").c_str(), MOVEFILE_REPLACE_EXISTING))
            report(InstallStep{true, L"Old AllStyles.asi moved to plugins\\.disabled"});
        else
            report(InstallStep{false, L"Old plugins\\AllStyles.asi is still there: please delete it"});
    }
    if (!r.vise)
        report(InstallStep{false, L"VISE is missing here: ExtendedShops only runs with VISE " + widen(kMinVise) + L" or newer"});
    else if (r.vise_off)
        report(InstallStep{false, L"VISE is switched off here (xinput1_4.dll.off). Rename it back to xinput1_4.dll to use the mod"});
    else if (r.vise_too_old)
        report(InstallStep{false, L"VISE " + (r.vise_version.empty() ? std::wstring(L"here") : widen(r.vise_version)) +
                                      L" is too old. The mod needs " + widen(kMinVise) + L" or newer"});
    return all_ok;
}


// ---------------------------------------------------------------------------------------------------------
// Uninstall. Everything goes to the Recycle Bin, so a mistake can be undone.
// ---------------------------------------------------------------------------------------------------------

// Sends a file or folder to the Recycle Bin. True if it is gone (or was never there).
bool recycle(const std::wstring& path, std::wstring& err) {
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return true;
    std::wstring from = path;
    from.push_back(L'\0');  // SHFileOperation wants a double-null-terminated list
    SHFILEOPSTRUCTW op{};
    op.wFunc = FO_DELETE;
    op.pFrom = from.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
    int rc = SHFileOperationW(&op);
    if (rc == 0 && !op.fAnyOperationsAborted && GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return true;
    err = L"could not remove it (close the game and try again)";
    return false;
}

// Runs VISE's own uninstaller for `dir`. Empty string on success.
std::wstring uninstall_vise(const std::wstring& dir) {
    ViseBundle& b = vise_bundle();
    if (!b.ok) return b.error;
    std::wstring log = join(b.root, L"uninstall-" + std::to_wstring(GetTickCount64()) + L".log");
    wchar_t comspec[MAX_PATH];
    if (!GetEnvironmentVariableW(L"ComSpec", comspec, MAX_PATH)) wcscpy(comspec, (system_dir() + L"\\cmd.exe").c_str());
    std::wstring cmd = L"\"" + std::wstring(comspec) + L"\" /d /s /c \"\"" + join(b.root, L"Install-VISE.cmd") +
                       L"\" /uninstall \"" + dir + L"\" > \"" + log + L"\" 2>&1\"";
    int rc = run_hidden(cmd, 300000);
    if (rc == 0 || rc == 4) return {};
    std::wstring tail = last_lines(read_file(log), 2);
    switch (rc) {
    case 3: return L"the game is running from this folder. Close it and try again";
    case -1: return L"VISE's uninstaller did not finish";
    default: return L"VISE's uninstaller failed (code " + std::to_wstring(rc) + L")" + (tail.empty() ? L"" : L": " + tail);
    }
}

// Removes ExtendedShops from a runner folder. With `keep_settings` the ini, the kept-styles lists and the
// converted styles stay, so a later install picks up where the player left off.
template <class Report>
bool uninstall_from(const Runner& r, bool keep_settings, bool remove_vise, Report report) {
    bool all_ok = true;
    auto remove = [&](const std::wstring& rel, const std::wstring& shown) {
        std::wstring full = join(r.dir, rel), err;
        if (GetFileAttributesW(full.c_str()) == INVALID_FILE_ATTRIBUTES) return;
        if (recycle(full, err)) report(InstallStep{true, shown + L" removed"});
        else {
            report(InstallStep{false, shown + L": " + err});
            all_ok = false;
        }
    };
    remove(L"plugins\\ExtendedShops.asi", L"plugins\\ExtendedShops.asi");
    remove(L"plugins\\ExtendedShops.asi.old", L"plugins\\ExtendedShops.asi.old");
    remove(L"plugins\\.disabled\\ExtendedShops.asi", L"plugins\\.disabled\\ExtendedShops.asi");
    if (keep_settings) {
        // Only the mod's own program files and logs; the player's files stay.
        for (const auto& f : g_payload)
            if (lower(f.rel) != L"plugins\\extendedshops.asi") remove(f.rel, f.rel);
        remove(L"plugins\\ExtendedShops\\installed.txt", L"plugins\\ExtendedShops\\installed.txt");
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(join(r.dir, L"plugins\\ExtendedShops\\*.log").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                std::wstring rel = std::wstring(L"plugins\\ExtendedShops\\") + fd.cFileName;
                remove(rel, rel);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        if (dir_exists(join(r.dir, L"plugins\\ExtendedShops")))
            report(InstallStep{true, L"Kept your settings and lists in plugins\\ExtendedShops"});
    } else {
        remove(L"plugins\\ExtendedShops", L"plugins\\ExtendedShops\\ (settings, lists, logs)");
        remove(L"mods\\stream\\ExtendedShops", L"mods\\stream\\ExtendedShops\\ (styles fitted to your body)");
    }
    if (remove_vise) {
        if (!r.vise && !r.vise_off) {
            report(InstallStep{true, L"No VISE here to remove"});
        } else {
            report(InstallStep{true, L"Removing VISE with VISE's own uninstaller..."});
            std::wstring err = uninstall_vise(r.dir);
            if (err.empty()) report(InstallStep{true, L"VISE removed (vise.ini and your own scripts and plugins stay)"});
            else {
                report(InstallStep{false, L"VISE: " + err});
                all_ok = false;
            }
        }
    }
    if (all_ok) report(InstallStep{true, L"Everything removed went to the Recycle Bin"});
    return all_ok;
}

// ---------------------------------------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------------------------------------

enum : UINT { WM_APP_SCANNED = WM_APP + 1, WM_APP_STEP, WM_APP_INSTALLED };

enum HotId {
    HOT_NONE = 0,
    HOT_BACK,
    HOT_NEXT,
    HOT_CANCEL,
    HOT_ADD,
    HOT_RESCAN,
    HOT_OPEN,
    HOT_VISE,
    HOT_REPO,
    HOT_VISE_TOGGLE,
    HOT_UNINSTALL_MODE,
    HOT_KEEP_TOGGLE,
    HOT_REMOVE_VISE_TOGGLE,
    HOT_ROW = 1000,
};

enum Page { PAGE_WELCOME, PAGE_FEATURES, PAGE_FOLDER, PAGE_INSTALL, PAGE_COUNT };

// Colours: the banner's dark purple and the mod's pink (the game's menu pink, same as the mod's own window).
const Color kBg(255, 22, 16, 30);
const Color kPanel(255, 32, 24, 42);
const Color kPanel2(255, 42, 32, 54);
const Color kBorder(255, 66, 52, 82);
const Color kText(255, 226, 222, 232);
const Color kDim(255, 150, 140, 165);
const Color kWhite(255, 255, 255, 255);
const Color kAccent(255, 232, 74, 160);
const Color kAccentHover(255, 255, 110, 186);
const Color kAccentSoft(255, 74, 32, 62);
const Color kCyan(255, 64, 224, 208);
const Color kGreen(255, 90, 210, 120);
const Color kAmber(255, 255, 184, 77);
const Color kRed(255, 255, 96, 96);

struct Hot {
    RectF r;
    int id;
};

struct InstallLine {
    int runner;
    bool ok;
    std::wstring text;
};

struct App {
    HWND hwnd = nullptr;
    float dpi = 1.0f;
    Page page = PAGE_WELCOME;
    std::unique_ptr<Image> banner, logo;
    std::vector<Hot> hots;
    int hover = HOT_NONE;
    int pressed = HOT_NONE;

    RunnerList list;
    std::vector<Runner> runners;
    bool scanning = false;
    bool scanned_once = false;
    float scroll = 0, scroll_max = 0;
    RectF list_rect;

    bool install_vise = true;  // get VISE from GitHub where it is missing or too old
    bool uninstall = false;    // the window removes the mod instead of installing it
    bool keep_settings = true; // uninstall: leave the ini, lists and converted styles
    bool remove_vise = false;  // uninstall: also run VISE's uninstaller
    bool installing = false, installed = false;
    std::vector<int> install_targets;
    std::vector<InstallLine> lines;
    int failed_runners = 0;
    float log_scroll = 0, log_scroll_max = 0;
    RectF log_rect;

    float s(float v) const { return v * dpi; }
};

App g;

std::unique_ptr<Image> image_from_resource(int id) {
    std::string data = load_resource(id);
    if (data.empty()) return nullptr;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, data.size());
    if (!mem) return nullptr;
    std::memcpy(GlobalLock(mem), data.data(), data.size());
    GlobalUnlock(mem);
    IStream* stream = nullptr;
    if (CreateStreamOnHGlobal(mem, TRUE, &stream) != S_OK) {
        GlobalFree(mem);
        return nullptr;
    }
    // Copy into a bitmap so the stream can go (GDI+ images keep reading their stream otherwise).
    std::unique_ptr<Bitmap> src(Bitmap::FromStream(stream));
    std::unique_ptr<Image> out;
    if (src && src->GetLastStatus() == Ok) {
        auto copy = std::make_unique<Bitmap>(src->GetWidth(), src->GetHeight(), PixelFormat32bppPARGB);
        Graphics gc(copy.get());
        gc.DrawImage(src.get(), 0, 0, src->GetWidth(), src->GetHeight());
        out = std::move(copy);
    }
    src.reset();
    stream->Release();
    return out;
}

// ---- drawing helpers ----

const wchar_t* font_family_name(bool heavy) {
    static std::wstring regular, black;
    if (regular.empty()) {
        auto pick = [](std::initializer_list<const wchar_t*> names) {
            for (const wchar_t* n : names) {
                FontFamily f(n);
                if (f.IsAvailable()) return std::wstring(n);
            }
            return std::wstring(L"Arial");
        };
        regular = pick({L"Segoe UI", L"Tahoma", L"Arial", L"DejaVu Sans"});
        black = pick({L"Segoe UI Black", L"Arial Black", L"Segoe UI", L"Tahoma"});
    }
    return heavy ? black.c_str() : regular.c_str();
}

struct Fonts {
    std::unique_ptr<Font> body, body_bold, small, small_bold, h1, h2, button, title;
    void make(float dpi) {
        auto f = [&](float px, int style, bool heavy = false) {
            return std::make_unique<Font>(font_family_name(heavy), px * dpi, style, UnitPixel);
        };
        body = f(15, FontStyleRegular);
        body_bold = f(15, FontStyleBold);
        small = f(13, FontStyleRegular);
        small_bold = f(13, FontStyleBold);
        h1 = f(30, FontStyleRegular, true);
        h2 = f(18, FontStyleBold);
        button = f(15, FontStyleBold);
        title = f(22, FontStyleRegular, true);
    }
} g_fonts;

void round_rect_path(GraphicsPath& p, const RectF& r, float rad) {
    float d = std::min(rad * 2, std::min(r.Width, r.Height));
    if (d <= 0) {
        p.AddRectangle(r);
        return;
    }
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    p.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    p.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    p.CloseFigure();
}

void box(Graphics& gc, const RectF& r, float rad, const Color& fill, const Color* line = nullptr, float lw = 1) {
    GraphicsPath p;
    round_rect_path(p, r, rad);
    SolidBrush b(fill);
    gc.FillPath(&b, &p);
    if (line) {
        Pen pen(*line, lw);
        gc.DrawPath(&pen, &p);
    }
}

// Draws wrapped text in the rect; returns the height used.
float text(Graphics& gc, const std::wstring& t, const Font* f, const Color& c, const RectF& r,
           StringAlignment h = StringAlignmentNear, StringAlignment v = StringAlignmentNear, bool measure_only = false) {
    StringFormat fmt;
    fmt.SetAlignment(h);
    fmt.SetLineAlignment(v);
    fmt.SetTrimming(StringTrimmingEllipsisCharacter);
    RectF bounds;
    gc.MeasureString(t.c_str(), (INT)t.size(), f, RectF(r.X, r.Y, r.Width, 10000), &fmt, &bounds);
    if (!measure_only) {
        SolidBrush b(c);
        gc.DrawString(t.c_str(), (INT)t.size(), f, r, &fmt, &b);
    }
    return bounds.Height;
}

float text_width(Graphics& gc, const std::wstring& t, const Font* f) {
    RectF bounds;
    StringFormat fmt(StringFormat::GenericTypographic());
    fmt.SetFormatFlags(fmt.GetFormatFlags() | StringFormatFlagsMeasureTrailingSpaces);
    gc.MeasureString(t.c_str(), (INT)t.size(), f, PointF(0, 0), &fmt, &bounds);
    return bounds.Width;
}

void hot(const RectF& r, int id) { g.hots.push_back({r, id}); }

// A pill button. `primary` = pink fill, otherwise outlined.
void button(Graphics& gc, const RectF& r, const std::wstring& label, int id, bool primary, bool enabled = true) {
    bool over = enabled && g.hover == id;
    Color fill = !enabled ? kPanel : primary ? (over ? kAccentHover : kAccent) : (over ? kPanel2 : kPanel);
    Color line = !enabled ? kBorder : primary ? fill : (over ? kAccent : kBorder);
    box(gc, r, r.Height / 2, fill, &line, g.s(1.2f));
    text(gc, label, g_fonts.button.get(), enabled ? (primary ? kWhite : kText) : kDim, r, StringAlignmentCenter,
         StringAlignmentCenter);
    if (enabled) hot(r, id);
}

// A small rounded label like "VISE 0.4.0".
float chip(Graphics& gc, float x, float y, const std::wstring& label, const Color& c) {
    float w = text_width(gc, label, g_fonts.small_bold.get()) + g.s(18);
    float h = g.s(22);
    RectF r(x, y, w, h);
    Color fill(48, c.GetR(), c.GetG(), c.GetB());
    box(gc, r, h / 2, fill, &c, g.s(1));
    text(gc, label, g_fonts.small_bold.get(), c, r, StringAlignmentCenter, StringAlignmentCenter);
    return w;
}

void check_mark(Graphics& gc, const RectF& r, bool on, bool over) {
    Color line = on ? kAccent : (over ? kAccent : kBorder);
    box(gc, r, g.s(5), on ? kAccent : kPanel, &line, g.s(1.5f));
    if (on) {
        Pen pen(kWhite, g.s(2.4f));
        pen.SetLineJoin(LineJoinRound);
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        PointF pts[3] = {PointF(r.X + r.Width * 0.24f, r.Y + r.Height * 0.52f),
                         PointF(r.X + r.Width * 0.43f, r.Y + r.Height * 0.70f),
                         PointF(r.X + r.Width * 0.77f, r.Y + r.Height * 0.32f)};
        gc.DrawLines(&pen, pts, 3);
    }
}

void bullet_list(Graphics& gc, float x, float& y, float w, const std::vector<std::pair<std::wstring, std::wstring>>& items) {
    for (const auto& [head, body] : items) {
        SolidBrush dot(kAccent);
        gc.FillEllipse(&dot, x, y + g.s(7), g.s(7), g.s(7));
        float hx = x + g.s(18);
        float used = text(gc, head, g_fonts.body_bold.get(), kWhite, RectF(hx, y, w - g.s(18), g.s(24)));
        float bw = text_width(gc, head + L"  ", g_fonts.body_bold.get());
        (void)used;
        float h = text(gc, body, g_fonts.body.get(), kText, RectF(hx + bw, y, w - g.s(18) - bw, g.s(400)));
        y += std::max(h, g.s(22)) + g.s(8);
    }
}

// ---- pages ----

void draw_header(Graphics& gc, float W, const std::wstring& title, const std::wstring& sub) {
    RectF band(0, 0, W, g.s(96));
    SolidBrush flat(Color(255, 30, 20, 38));
    gc.FillRectangle(&flat, band);
    if (g.logo) gc.DrawImage(g.logo.get(), RectF(g.s(20), g.s(8), g.s(80), g.s(80)));
    text(gc, title, g_fonts.title.get(), kWhite, RectF(g.s(116), g.s(18), W - g.s(140), g.s(34)));
    text(gc, sub, g_fonts.body.get(), kDim, RectF(g.s(117), g.s(54), W - g.s(140), g.s(24)));
    SolidBrush line(kAccent);
    gc.FillRectangle(&line, RectF(0, g.s(96), W, g.s(2)));
}

void draw_welcome(Graphics& gc, float W, float H) {
    float bh = W * 560.0f / 1600.0f;
    if (g.banner) gc.DrawImage(g.banner.get(), RectF(0, 0, W, bh));
    {
        // Fade the banner's lower edge into the window.
        LinearGradientBrush fade(PointF(0, bh - g.s(40)), PointF(0, bh + 1), Color(0, 22, 16, 30), kBg);
        gc.FillRectangle(&fade, RectF(0, bh - g.s(40), W, g.s(41)));
    }
    float x = g.s(36), y = bh + g.s(6), w = W - g.s(72);
    std::wstring head = std::wstring(L"Welcome to ExtendedShops ") + kVersion;
    text(gc, head, g_fonts.h2.get(), kWhite, RectF(x, y, w, g.s(28)));
    y += g.s(30);
    y += text(gc,
              L"This puts the ExtendedShops mod into your GTA VI runner. It only adds its own files next to the runner: "
              L"the game itself is not changed, and on an update your settings stay as they are.",
              g_fonts.body.get(), kText, RectF(x, y, w, g.s(80))) + g.s(12);

    RectF card(x, y, w, H - g.s(76) - y - g.s(14));
    box(gc, card, g.s(12), kPanel, &kBorder);
    float cx = card.X + g.s(18), cy = card.Y + g.s(12), cw = card.Width - g.s(36);
    text(gc, L"WHAT GETS INSTALLED", g_fonts.small_bold.get(), kCyan, RectF(cx, cy, cw, g.s(20)));
    cy += g.s(24);
    size_t extra = g_payload.size() > 0 ? g_payload.size() - 1 : 0;
    bullet_list(gc, cx, cy, cw,
                {{L"plugins\\ExtendedShops.asi", L"the mod, loaded by VISE"},
                 {L"plugins\\ExtendedShops\\", L"its pictures and tools (" + std::to_wstring(extra) +
                                                    L" files); settings and logs land here too"},
                 {L"Needs", L"a runner on game build 1.0.2.1 and VISE " + widen(kMinVise) +
                                L" or newer (the installer can get VISE for you)"},
                 {L"Runners", L"tested with LarpCity and Vodka; it should work on every other larp fork too"}});

}

void draw_features(Graphics& gc, float W, float H) {
    draw_header(gc, W, L"What ExtendedShops does", L"Every style in every shop, inside the game's own menus");
    struct F {
        const wchar_t* title;
        const wchar_t* body;
    };
    static const F items[] = {
        {L"Every style in every shop",
         L"Hair, beards, colours, make-up, tattoos, piercings, nails and grillz that the game hides behind magazines, "
         L"story chapters, editions or other branches are for sale."},
        {L"Styles of both characters",
         L"Jason can wear Lucia's half of the styles and the other way round, if you want that."},
        {L"1,630 NPC looks",
         L"Face tattoos, hairstyles, beards and more that only NPCs had, as normal shop items with their own tabs."},
        {L"Made to fit your body",
         L"NPC styles are fitted to Jason and Lucia from your own game files, so they sit where they should."},
        {L"Random look",
         L"One press gives you a fresh random look from the shops, with your own picks of what may change."},
        {L"Feels like the original",
         L"Everything happens in the game's own shops, without an overlay or a cheat menu. When another mod dresses "
         L"your character, ExtendedShops leaves it alone."},
    };
    // A plain two-column list: title, then its text. No boxes.
    float top = g.s(124), pad = g.s(40), gap = g.s(40);
    float cw = (W - pad * 2 - gap) / 2;
    float rh = (H - g.s(76) - top - g.s(10)) / 3;
    for (int i = 0; i < 6; ++i) {
        float x = pad + (i % 2) * (cw + gap), y = top + (i / 2) * rh;
        text(gc, items[i].title, g_fonts.h2.get(), kWhite, RectF(x, y, cw, g.s(26)));
        text(gc, items[i].body, g_fonts.body.get(), kText, RectF(x, y + g.s(30), cw, rh - g.s(40)));
        if (i / 2 < 2) {
            Pen sep(kBorder, 1);
            gc.DrawLine(&sep, PointF(x, y + rh - g.s(14)), PointF(x + cw, y + rh - g.s(14)));
        }
    }
}

int checked_count() {
    int n = 0;
    for (auto& r : g.runners) n += r.checked && (!g.uninstall || r.es_installed);
    return n;
}

void draw_folder(Graphics& gc, float W, float H) {
    if (g.uninstall)
        draw_header(gc, W, L"Remove ExtendedShops", L"Tick the runner folders to remove the mod from. Removed files go to the Recycle Bin.");
    else
        draw_header(gc, W, L"Where should it go?", L"Tick the runner folders to install into. You can pick more than one.");
    float pad = g.s(28);
    float top = g.s(116);
    float bottom = H - g.s(76) - g.s(58);
    g.list_rect = RectF(pad, top, W - pad * 2, bottom - top);
    box(gc, g.list_rect, g.s(12), kPanel, &kBorder);

    if (g.scanning) {
        text(gc, L"Looking for runners on this PC...", g_fonts.body.get(), kDim, g.list_rect, StringAlignmentCenter,
             StringAlignmentCenter);
    } else if (g.runners.empty()) {
        text(gc,
             L"No runner found in the usual places.\nPick its folder with \"Add a folder\": the one with the runner's "
             L".exe (for CNF-Larp that is the bin folder).",
             g_fonts.body.get(), kDim, RectF(g.list_rect.X + pad, g.list_rect.Y, g.list_rect.Width - pad * 2, g.list_rect.Height),
             StringAlignmentCenter, StringAlignmentCenter);
    } else {
        float row_h = g.s(70);
        float content = row_h * g.runners.size();
        g.scroll_max = std::max(0.0f, content - (g.list_rect.Height - g.s(12)));
        g.scroll = std::clamp(g.scroll, 0.0f, g.scroll_max);
        Region clip(RectF(g.list_rect.X + 1, g.list_rect.Y + g.s(6), g.list_rect.Width - 2, g.list_rect.Height - g.s(12)));
        gc.SetClip(&clip);
        float y = g.list_rect.Y + g.s(6) - g.scroll;
        for (size_t i = 0; i < g.runners.size(); ++i, y += row_h) {
            const Runner& r = g.runners[i];
            bool usable = !g.uninstall || r.es_installed;
            RectF row(g.list_rect.X + g.s(6), y, g.list_rect.Width - g.s(12) - (g.scroll_max > 0 ? g.s(8) : 0), row_h - g.s(4));
            if (row.Y + row.Height < g.list_rect.Y || row.Y > g.list_rect.Y + g.list_rect.Height) continue;
            int id = HOT_ROW + (int)i;
            bool over = usable && g.hover == id;
            if (r.checked || over) box(gc, row, g.s(9), r.checked ? kAccentSoft : kPanel2);
            check_mark(gc, RectF(row.X + g.s(14), row.Y + (row.Height - g.s(22)) / 2, g.s(22), g.s(22)), r.checked, over);
            float tx = row.X + g.s(50);
            float nw = text_width(gc, r.name, g_fonts.body_bold.get());
            text(gc, r.name, g_fonts.body_bold.get(), kWhite, RectF(tx, row.Y + g.s(10), nw + g.s(10), g.s(22)));
            float cx = tx + nw + g.s(12), cy = row.Y + g.s(9);
            if (!r.vise) cx += chip(gc, cx, cy, L"VISE missing", kAmber) + g.s(6);
            else if (r.vise_off) cx += chip(gc, cx, cy, L"VISE switched off", kAmber) + g.s(6);
            else if (r.vise_too_old)
                cx += chip(gc, cx, cy, L"VISE " + (r.vise_version.empty() ? std::wstring(L"too old") : widen(r.vise_version) + L" too old"), kAmber) + g.s(6);
            else cx += chip(gc, cx, cy, L"VISE " + widen(r.vise_version), kGreen) + g.s(6);
            if (r.es_newer)
                cx += chip(gc, cx, cy, L"newer " + widen(r.es_version) + L" installed", kAmber) + g.s(6);
            else if (r.es_installed)
                cx += chip(gc, cx, cy, r.es_version.empty() ? L"ExtendedShops installed" : L"ExtendedShops " + widen(r.es_version) + L" installed", kAccent) + g.s(6);
            if (r.running) cx += chip(gc, cx, cy, L"running", kCyan) + g.s(6);
            cx += chip(gc, cx, cy, r.tested ? L"tested" : L"should work, untested", r.tested ? kGreen : kDim) + g.s(6);
            text(gc, r.dir, g_fonts.small.get(), kDim, RectF(tx, row.Y + g.s(38), row.Width - g.s(60), g.s(20)));
            if (!usable)
                text(gc, L"ExtendedShops is not installed here", g_fonts.small.get(), kDim,
                     RectF(row.X + row.Width - g.s(260), row.Y + g.s(38), g.s(250), g.s(20)), StringAlignmentFar);
            RectF hit = row;
            hit.Intersect(g.list_rect);
            if (usable) hot(hit, id);
        }
        gc.ResetClip();
        if (g.scroll_max > 0) {
            float track_h = g.list_rect.Height - g.s(16);
            float thumb_h = std::max(g.s(30), track_h * (g.list_rect.Height / content));
            float thumb_y = g.list_rect.Y + g.s(8) + (track_h - thumb_h) * (g.scroll / g.scroll_max);
            box(gc, RectF(g.list_rect.X + g.list_rect.Width - g.s(10), thumb_y, g.s(4), thumb_h), g.s(2), kBorder);
        }
    }
    float by = bottom + g.s(14);
    button(gc, RectF(pad, by, g.s(150), g.s(36)), L"Add a folder...", HOT_ADD, false, !g.scanning);
    button(gc, RectF(pad + g.s(162), by, g.s(130), g.s(36)), L"Search again", HOT_RESCAN, false, !g.scanning);
    if (g.uninstall) {
        float ox = pad + g.s(306), ow = (W - pad * 2 - g.s(306)) / 2;
        RectF k(ox, by - g.s(4), ow - g.s(10), g.s(44)), v(ox + ow, by - g.s(4), ow, g.s(44));
        check_mark(gc, RectF(k.X, k.Y + (k.Height - g.s(20)) / 2, g.s(20), g.s(20)), g.keep_settings, g.hover == HOT_KEEP_TOGGLE);
        text(gc, L"Keep my settings, kept styles and fitted styles", g_fonts.small.get(), kText,
             RectF(k.X + g.s(30), k.Y, k.Width - g.s(30), k.Height), StringAlignmentNear, StringAlignmentCenter);
        hot(k, HOT_KEEP_TOGGLE);
        check_mark(gc, RectF(v.X, v.Y + (v.Height - g.s(20)) / 2, g.s(20), g.s(20)), g.remove_vise, g.hover == HOT_REMOVE_VISE_TOGGLE);
        text(gc, g.remove_vise ? L"Also remove VISE (other mods that need it stop working)" : L"Also remove VISE",
             g_fonts.small.get(), g.remove_vise ? kAmber : kText, RectF(v.X + g.s(30), v.Y, v.Width - g.s(30), v.Height),
             StringAlignmentNear, StringAlignmentCenter);
        hot(v, HOT_REMOVE_VISE_TOGGLE);
        return;
    }
    bool need_vise = false;
    for (auto& r : g.runners) need_vise |= r.checked && (!r.vise || r.vise_too_old);
    if (need_vise) {
        RectF row(pad + g.s(306), by - g.s(4), W - pad * 2 - g.s(306), g.s(44));
        bool over = g.hover == HOT_VISE_TOGGLE;
        check_mark(gc, RectF(row.X, row.Y + (row.Height - g.s(20)) / 2, g.s(20), g.s(20)), g.install_vise, over);
        text(gc, g.install_vise
                     ? L"Also install VISE where it is missing or too old (newest official release from GitHub, checked "
                       L"and installed by VISE's own installer)"
                     : L"VISE will not be installed. The mod runs there only after you install VISE 0.4.0 or newer yourself.",
             g_fonts.small.get(), g.install_vise ? kText : kAmber, RectF(row.X + g.s(30), row.Y, row.Width - g.s(30), row.Height),
             StringAlignmentNear, StringAlignmentCenter);
        hot(row, HOT_VISE_TOGGLE);
    }
}

void draw_install(Graphics& gc, float W, float H) {
    std::wstring sub, title;
    if (g.uninstall) {
        sub = g.installing ? L"Removing files..."
            : g.failed_runners ? L"Some steps failed. The orange lines below say which and why."
                               : L"Done. You can get removed files back from the Recycle Bin.";
        title = g.installing ? L"Removing..." : g.failed_runners ? L"Removal finished with errors" : L"ExtendedShops removed";
    } else {
        sub = g.installing ? L"Copying files..."
            : g.failed_runners ? L"Some steps failed. The orange lines below say which and why."
                               : L"Done. Start the game: ExtendedShops opens its setup window on the first start.";
        title = g.installing ? L"Installing..." : g.failed_runners ? L"Install finished with errors" : L"Installed";
    }
    draw_header(gc, W, title, sub);
    float pad = g.s(28), top = g.s(116), bottom = H - g.s(76) - g.s(58);
    g.log_rect = RectF(pad, top, W - pad * 2, bottom - top);
    box(gc, g.log_rect, g.s(12), kPanel, &kBorder);
    Region clip(RectF(g.log_rect.X + 1, g.log_rect.Y + g.s(8), g.log_rect.Width - 2, g.log_rect.Height - g.s(16)));
    gc.SetClip(&clip);
    float lh = g.s(22);
    // Height of everything first, to scroll to the end while it runs.
    float total = 0;
    int last_runner = -1;
    for (auto& l : g.lines) {
        if (l.runner != last_runner) total += g.s(34), last_runner = l.runner;
        total += lh;
    }
    g.log_scroll_max = std::max(0.0f, total - (g.log_rect.Height - g.s(20)));
    if (g.installing) g.log_scroll = g.log_scroll_max;
    g.log_scroll = std::clamp(g.log_scroll, 0.0f, g.log_scroll_max);
    float y = g.log_rect.Y + g.s(10) - g.log_scroll, x = g.log_rect.X + g.s(18), w = g.log_rect.Width - g.s(36);
    last_runner = -1;
    for (auto& l : g.lines) {
        if (l.runner != last_runner) {
            last_runner = l.runner;
            const Runner& r = g.runners[l.runner];
            y += g.s(6);
            float nw = text_width(gc, r.name, g_fonts.body_bold.get());
            text(gc, r.name, g_fonts.body_bold.get(), kWhite, RectF(x, y, nw + g.s(8), g.s(22)));
            text(gc, r.dir, g_fonts.small.get(), kDim, RectF(x + nw + g.s(12), y + g.s(2), w - nw - g.s(12), g.s(20)));
            y += g.s(28);
        }
        text(gc, l.ok ? L"\u2713" : L"\u2717", g_fonts.body_bold.get(), l.ok ? kGreen : kAmber, RectF(x + g.s(4), y, g.s(20), lh));
        text(gc, l.text, g_fonts.small.get(), l.ok ? kText : kAmber, RectF(x + g.s(26), y + g.s(2), w - g.s(26), lh));
        y += lh;
    }
    gc.ResetClip();
    if (!g.installing) {
        float by = bottom + g.s(14);
        button(gc, RectF(pad, by, g.s(170), g.s(36)), L"Open plugins folder", HOT_OPEN, false);
        bool need_vise = false;
        for (int i : g.install_targets) need_vise |= !g.uninstall && (!g.runners[i].vise || g.runners[i].vise_too_old);
        if (need_vise) button(gc, RectF(pad + g.s(182), by, g.s(118), g.s(36)), L"Get VISE", HOT_VISE, false);
        button(gc, RectF(W - pad - g.s(190), by, g.s(190), g.s(36)), L"ExtendedShops on GitHub", HOT_REPO, false);
    }
}

void draw_footer(Graphics& gc, float W, float H) {
    float fy = H - g.s(76);
    SolidBrush bar(Color(255, 17, 12, 24));
    gc.FillRectangle(&bar, RectF(0, fy, W, g.s(76)));
    Pen line(kBorder, 1);
    gc.DrawLine(&line, PointF(0, fy), PointF(W, fy));
    // Step dots.
    static const wchar_t* install_names[PAGE_COUNT] = {L"Welcome", L"Features", L"Folder", L"Install"};
    static const wchar_t* remove_names[PAGE_COUNT] = {L"Welcome", L"", L"Folder", L"Remove"};
    const wchar_t* const* names = g.uninstall ? remove_names : install_names;
    float x = g.s(28), cy = fy + g.s(38);
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (!names[i][0]) continue;
        bool cur = i == g.page, done = i < g.page;
        SolidBrush dot(cur ? kAccent : done ? Color(255, 140, 60, 110) : kBorder);
        float d = g.s(cur ? 10 : 8);
        gc.FillEllipse(&dot, x, cy - d / 2, d, d);
        x += d + g.s(6);
        float tw = text_width(gc, names[i], g_fonts.small_bold.get());
        text(gc, names[i], cur ? g_fonts.small_bold.get() : g_fonts.small.get(), cur ? kWhite : kDim,
             RectF(x, cy - g.s(10), tw + g.s(6), g.s(20)));
        x += tw + g.s(18);
    }
    float bw = g.s(130), bh = g.s(40), by = fy + (g.s(76) - bh) / 2;
    float rx = W - g.s(28) - bw;
    if (g.page == PAGE_INSTALL) {
        button(gc, RectF(rx, by, bw, bh), L"Finish", HOT_CANCEL, true, !g.installing);
        return;
    }
    bool next_ok = g.page != PAGE_FOLDER || (!g.scanning && checked_count() > 0);
    button(gc, RectF(rx, by, bw, bh), g.page == PAGE_FOLDER ? (g.uninstall ? L"Remove" : L"Install") : L"Next", HOT_NEXT, true, next_ok);
    if (g.page > PAGE_WELCOME) button(gc, RectF(rx - bw - g.s(12), by, bw, bh), L"Back", HOT_BACK, false);
    else {
        button(gc, RectF(rx - bw - g.s(12), by, bw, bh), L"Cancel", HOT_CANCEL, false);
        float uw = g.s(150);
        button(gc, RectF(rx - bw - g.s(24) - uw, by, uw, bh), L"Uninstall...", HOT_UNINSTALL_MODE, false);
    }
}

void paint(HDC hdc, const RECT& rc) {
    int W = rc.right - rc.left, H = rc.bottom - rc.top;
    if (W <= 0 || H <= 0) return;
    Bitmap back(W, H, PixelFormat32bppPARGB);
    Graphics gc(&back);
    gc.SetSmoothingMode(SmoothingModeAntiAlias);
    gc.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    gc.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    gc.SetPixelOffsetMode(PixelOffsetModeHalf);
    gc.Clear(kBg);
    g.hots.clear();
    switch (g.page) {
    case PAGE_WELCOME: draw_welcome(gc, (float)W, (float)H); break;
    case PAGE_FEATURES: draw_features(gc, (float)W, (float)H); break;
    case PAGE_FOLDER: draw_folder(gc, (float)W, (float)H); break;
    case PAGE_INSTALL: draw_install(gc, (float)W, (float)H); break;
    default: break;
    }
    draw_footer(gc, (float)W, (float)H);
    Graphics screen(hdc);
    screen.DrawImage(&back, 0, 0);
}

int hit_test(int x, int y) {
    for (auto it = g.hots.rbegin(); it != g.hots.rend(); ++it)
        if (it->r.Contains((REAL)x, (REAL)y)) return it->id;
    return HOT_NONE;
}

void redraw() { InvalidateRect(g.hwnd, nullptr, FALSE); }

// ---- actions ----

void start_scan() {
    if (g.scanning) return;
    g.scanning = true;
    redraw();
    bool online = !g.scanned_once;
    // Keep what the user added by hand.
    std::thread([online, hwnd = g.hwnd]() {
        RunnerList list = build_runner_list(online);
        Finder f(list);
        auto* result = new std::pair<RunnerList, std::vector<Runner>>(list, f.run());
        PostMessageW(hwnd, WM_APP_SCANNED, 0, reinterpret_cast<LPARAM>(result));
    }).detach();
}

void on_scanned(std::pair<RunnerList, std::vector<Runner>>* result) {
    std::unique_ptr<std::pair<RunnerList, std::vector<Runner>>> res(result);
    g.list = res->first;
    std::vector<Runner> merged = res->second;
    // Keep folders that were added by hand and the user's ticks.
    for (const auto& old : g.runners) {
        bool there = false;
        for (auto& m : merged)
            if (lower(m.dir) == lower(old.dir)) {
                there = true;
                if (g.scanned_once) m.checked = old.checked;
            }
        if (!there && old.source == L"picked by you") merged.push_back(old);
    }
    g.runners = std::move(merged);
    if (g.uninstall)
        for (auto& r : g.runners) r.checked = r.es_installed;
    g.scanning = false;
    g.scanned_once = true;
    redraw();
}

void add_folder() {
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return;
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(L"Pick your runner folder (the one with the runner's .exe)");
    std::wstring picked;
    if (SUCCEEDED(dlg->Show(g.hwnd))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                picked = path;
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dlg->Release();
    if (picked.empty()) return;

    Runner r;
    if (!Finder::resolve_pick(g.list, picked, r)) {
        std::wstring dir = normalize(picked);
        if (lower(dir).size() > 8 && lower(dir).substr(lower(dir).size() - 8) == L"\\plugins") dir = parent_of(dir);
        bool has_vise = file_exists(join(dir, L"vise_core.dll"));
        if (!has_vise) {
            int a = MessageBoxW(g.hwnd,
                                (L"No runner program was found in\n" + dir +
                                 L"\n\nThe mod has to go into the folder that holds the runner's .exe (and VISE). "
                                 L"Install into this folder anyway?")
                                    .c_str(),
                                L"ExtendedShops", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
            if (a != IDYES) return;
        }
        r.dir = dir;
        r.name = L"Your folder";
        r.source = L"picked by you";
        read_status(r);
        r.checked = true;
    }
    r.source = L"picked by you";
    for (auto& e : g.runners)
        if (lower(e.dir) == lower(r.dir)) {
            e.checked = true;
            redraw();
            return;
        }
    g.runners.insert(g.runners.begin(), r);
    g.scroll = 0;
    redraw();
}

void start_uninstall() {
    std::vector<std::pair<int, Runner>> jobs;
    std::wstring list;
    for (size_t i = 0; i < g.runners.size(); ++i)
        if (g.runners[i].checked && g.runners[i].es_installed) {
            jobs.emplace_back((int)i, g.runners[i]);
            list += L"\n" + g.runners[i].dir;
        }
    if (jobs.empty()) return;
    std::wstring msg = L"Remove ExtendedShops from:" + list + L"\n\n" +
                       (g.keep_settings ? L"Your settings and lists stay." : L"Your settings, lists and fitted styles are removed too.") +
                       (g.remove_vise ? L"\nVISE is removed as well." : L"") + L"\nRemoved files go to the Recycle Bin.";
    if (MessageBoxW(g.hwnd, msg.c_str(), L"ExtendedShops", MB_OKCANCEL | MB_ICONQUESTION | MB_DEFBUTTON2) != IDOK) return;
    g.install_targets.clear();
    for (auto& j : jobs) g.install_targets.push_back(j.first);
    g.page = PAGE_INSTALL;
    g.installing = true;
    g.lines.clear();
    g.failed_runners = 0;
    redraw();
    std::thread([jobs, keep = g.keep_settings, vise = g.remove_vise, hwnd = g.hwnd]() {
        int failed = 0;
        for (const auto& [idx, r] : jobs) {
            bool ok = uninstall_from(r, keep, vise, [&, idx = idx](const InstallStep& s) {
                auto* line = new InstallLine{idx, s.ok, s.text};
                PostMessageW(hwnd, WM_APP_STEP, 0, reinterpret_cast<LPARAM>(line));
            });
            failed += !ok;
        }
        PostMessageW(hwnd, WM_APP_INSTALLED, failed, 0);
    }).detach();
}

void set_uninstall_mode(bool on) {
    g.uninstall = on;
    // Remove mode ticks the folders that have the mod; install mode goes back to the usual ticks.
    for (auto& r : g.runners) r.checked = on ? r.es_installed : (r.vise || r.es_installed) && !r.es_newer;
}

void start_install() {
    std::wstring newer;
    for (auto& r : g.runners)
        if (r.checked && r.es_newer) newer += L"\n" + r.dir + L"  (" + widen(r.es_version) + L")";
    if (!newer.empty()) {
        std::wstring msg = L"These folders already have a NEWER ExtendedShops than this installer (" + std::wstring(kVersion) +
                           L"):" + newer + L"\n\nReplace it with the older version anyway?";
        if (MessageBoxW(g.hwnd, msg.c_str(), L"ExtendedShops", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    g.install_targets.clear();
    for (size_t i = 0; i < g.runners.size(); ++i)
        if (g.runners[i].checked) g.install_targets.push_back((int)i);
    if (g.install_targets.empty()) return;
    g.page = PAGE_INSTALL;
    g.installing = true;
    g.installed = false;
    g.lines.clear();
    g.failed_runners = 0;
    redraw();
    std::vector<std::pair<int, Runner>> jobs;
    for (int i : g.install_targets) jobs.emplace_back(i, g.runners[i]);
    std::thread([jobs, want_vise = g.install_vise, hwnd = g.hwnd]() {
        int failed = 0;
        for (const auto& [idx, r] : jobs) {
            bool ok = install_into(r, want_vise, [&, idx = idx](const InstallStep& s) {
                auto* line = new InstallLine{idx, s.ok, s.text};
                PostMessageW(hwnd, WM_APP_STEP, 0, reinterpret_cast<LPARAM>(line));
            });
            failed += !ok;
        }
        PostMessageW(hwnd, WM_APP_INSTALLED, failed, 0);
    }).detach();
}

void open_url(const wchar_t* url) { ShellExecuteW(g.hwnd, L"open", url, nullptr, nullptr, SW_SHOWNORMAL); }

void on_click(int id) {
    if (id >= HOT_ROW) {
        size_t i = id - HOT_ROW;
        if (i < g.runners.size()) g.runners[i].checked = !g.runners[i].checked;
        redraw();
        return;
    }
    switch (id) {
    case HOT_NEXT:
        if (g.page == PAGE_FOLDER) {
            if (g.uninstall) start_uninstall();
            else start_install();
        } else {
            g.page = Page(g.page + 1);
            if (g.page == PAGE_FOLDER && !g.scanned_once) start_scan();
        }
        break;
    case HOT_BACK:
        if (g.uninstall && g.page == PAGE_FOLDER) {
            set_uninstall_mode(false);
            g.page = PAGE_WELCOME;
        } else if (g.page > PAGE_WELCOME) {
            g.page = Page(g.page - 1);
        }
        break;
    case HOT_UNINSTALL_MODE:
        set_uninstall_mode(true);
        g.page = PAGE_FOLDER;
        if (!g.scanned_once) start_scan();
        break;
    case HOT_KEEP_TOGGLE: g.keep_settings = !g.keep_settings; break;
    case HOT_REMOVE_VISE_TOGGLE: g.remove_vise = !g.remove_vise; break;
    case HOT_CANCEL: PostMessageW(g.hwnd, WM_CLOSE, 0, 0); break;
    case HOT_ADD: add_folder(); break;
    case HOT_RESCAN: start_scan(); break;
    case HOT_VISE_TOGGLE: g.install_vise = !g.install_vise; break;
    case HOT_VISE: open_url(kViseUrl); break;
    case HOT_REPO: open_url(kRepoUrl); break;
    case HOT_OPEN:
        if (!g.install_targets.empty()) {
            std::wstring dir = join(g.runners[g.install_targets.front()].dir, L"plugins");
            ShellExecuteW(g.hwnd, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }
        break;
    default: break;
    }
    redraw();
}

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        paint(hdc, rc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEMOVE: {
        int h = hit_test(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (h != g.hover) {
            g.hover = h;
            redraw();
        }
        TRACKMOUSEEVENT t{};
        t.cbSize = sizeof t;
        t.dwFlags = TME_LEAVE;
        t.hwndTrack = hwnd;
        TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE:
        g.hover = HOT_NONE;
        redraw();
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            SetCursor(LoadCursorW(nullptr, g.hover != HOT_NONE ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
        g.pressed = hit_test(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        SetCapture(hwnd);
        return 0;
    case WM_LBUTTONUP: {
        ReleaseCapture();
        int h = hit_test(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (h != HOT_NONE && h == g.pressed) on_click(h);
        g.pressed = HOT_NONE;
        return 0;
    }
    case WM_MOUSEWHEEL: {
        float d = -GET_WHEEL_DELTA_WPARAM(wp) / 120.0f * g.s(60);
        if (g.page == PAGE_FOLDER) g.scroll = std::clamp(g.scroll + d, 0.0f, g.scroll_max);
        if (g.page == PAGE_INSTALL && !g.installing) g.log_scroll = std::clamp(g.log_scroll + d, 0.0f, g.log_scroll_max);
        redraw();
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_RETURN) {
            if (g.page == PAGE_INSTALL) {
                if (!g.installing) on_click(HOT_CANCEL);
            } else if (g.page != PAGE_FOLDER || (!g.scanning && checked_count() > 0)) {
                on_click(HOT_NEXT);
            }
        } else if (wp == VK_ESCAPE && !g.installing) {
            on_click(HOT_CANCEL);
        } else if (wp == VK_BACK && g.page > PAGE_WELCOME && g.page < PAGE_INSTALL) {
            on_click(HOT_BACK);
        }
        return 0;
    case WM_APP_SCANNED: on_scanned(reinterpret_cast<std::pair<RunnerList, std::vector<Runner>>*>(lp)); return 0;
    case WM_APP_STEP: {
        std::unique_ptr<InstallLine> line(reinterpret_cast<InstallLine*>(lp));
        g.lines.push_back(*line);
        redraw();
        return 0;
    }
    case WM_APP_INSTALLED:
        g.installing = false;
        g.installed = true;
        g.failed_runners = (int)wp;
        for (int i : g.install_targets) read_status(g.runners[i]);
        redraw();
        return 0;
    case WM_CLOSE:
        if (g.installing) return 0;
        DestroyWindow(hwnd);
        return 0;
    case WM_DPICHANGED: {
        g.dpi = HIWORD(wp) / 96.0f;
        g_fonts.make(g.dpi);
        const RECT* r = reinterpret_cast<const RECT*>(lp);
        SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        redraw();
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    default: break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------------------------------------
// Command line mode
// ---------------------------------------------------------------------------------------------------------

void append_line(FILE* f, const std::wstring& s) {
    std::string u = narrow(s) + "\n";
    fwrite(u.data(), 1, u.size(), f);
}

int run_cli(int argc, wchar_t** argv) {
    std::wstring cmd = argv[1];
    if (cmd == L"--scan" && argc >= 3) {
        FILE* out = _wfopen(argv[2], L"wb");
        if (!out) return 2;
        RunnerList list = build_runner_list(argc < 4 || std::wstring(argv[3]) != L"--offline");
        append_line(out, L"# runner exes " + std::to_wstring(list.exes.size()) + L", looks " +
                             std::to_wstring(list.looks.size()) + L", subs " + std::to_wstring(list.subs.size()));
        Finder f(list);
        for (const auto& r : f.run()) {
            append_line(out, r.dir + L" | " + r.name + L" | " + r.source + L" | vise=" + (r.vise ? widen(r.vise_version.empty() ? "?" : r.vise_version) : L"no") +
                                 (r.vise_too_old ? L" (too old)" : L"") + L" | es=" +
                                 (r.es_installed ? widen(r.es_version.empty() ? "yes" : r.es_version) : L"no") +
                                 (r.running ? L" | running" : L""));
        }
        fclose(out);
        return 0;
    }
    if (cmd == L"--install" && argc >= 4) {
        FILE* out = _wfopen(argv[3], L"wb");
        if (!out) return 2;
        RunnerList list = build_runner_list(false);
        Runner r;
        if (!Finder::resolve_pick(list, argv[2], r)) {
            r.dir = normalize(argv[2]);
            r.name = L"folder";
            read_status(r);
        }
        append_line(out, L"ExtendedShops " + std::wstring(kVersion) + L" -> " + r.dir);
        bool with_vise = argc >= 5 && std::wstring(argv[4]) == L"--with-vise";
        bool ok = install_into(r, with_vise, [&](const InstallStep& s) { append_line(out, (s.ok ? L"ok   " : L"FAIL ") + s.text); });
        append_line(out, ok ? L"done" : L"failed");
        fclose(out);
        return ok ? 0 : 1;
    }
    if (cmd == L"--uninstall" && argc >= 4) {
        FILE* out = _wfopen(argv[3], L"wb");
        if (!out) return 2;
        bool keep = true, vise = false;
        for (int i = 4; i < argc; ++i) {
            keep &= std::wstring(argv[i]) != L"--remove-settings";
            vise |= std::wstring(argv[i]) == L"--remove-vise";
        }
        RunnerList list = build_runner_list(false);
        Runner r;
        if (!Finder::resolve_pick(list, argv[2], r)) {
            r.dir = normalize(argv[2]);
            r.name = L"folder";
            read_status(r);
        }
        append_line(out, L"Removing ExtendedShops from " + r.dir);
        bool ok = uninstall_from(r, keep, vise, [&](const InstallStep& s) { append_line(out, (s.ok ? L"ok   " : L"FAIL ") + s.text); });
        append_line(out, ok ? L"done" : L"failed");
        fclose(out);
        return ok ? 0 : 1;
    }
    return 2;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!load_payload()) {
        MessageBoxW(nullptr, L"The mod's files are missing from this installer. Please download it again.",
                    L"ExtendedShops", MB_ICONERROR);
        return 1;
    }
    if (argc >= 2 && argv[1][0] == L'-' && argv[1][1] == L'-') return run_cli(argc, argv);

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    GdiplusStartupInput gsi;
    ULONG_PTR token = 0;
    GdiplusStartup(&token, &gsi, nullptr);
    {
        g.banner = image_from_resource(IDR_BANNER);
        g.logo = image_from_resource(IDR_LOGO);

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof wc;
        wc.lpfnWndProc = wnd_proc;
        wc.hInstance = inst;
        wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
        wc.hIconSm = wc.hIcon;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"ExtendedShopsInstaller";
        RegisterClassExW(&wc);

        HDC screen = GetDC(nullptr);
        g.dpi = GetDeviceCaps(screen, LOGPIXELSX) / 96.0f;
        ReleaseDC(nullptr, screen);
        g_fonts.make(g.dpi);

        DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        RECT r{0, 0, (LONG)g.s(1000), (LONG)g.s(700)};
        AdjustWindowRect(&r, style, FALSE);
        int w = r.right - r.left, h = r.bottom - r.top;
        RECT work;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        std::wstring title = std::wstring(L"ExtendedShops ") + kVersion + L" Setup";
        g.hwnd = CreateWindowExW(0, wc.lpszClassName, title.c_str(), style, work.left + (work.right - work.left - w) / 2,
                                 work.top + (work.bottom - work.top - h) / 2, w, h, nullptr, nullptr, inst, nullptr);
        // Dark title bar on Windows 10 20H1+ / 11 (attribute 20); ignored elsewhere.
        using DwmSet = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
        if (HMODULE dwm = LoadLibraryW(L"dwmapi.dll")) {
            if (auto set = reinterpret_cast<DwmSet>(reinterpret_cast<void*>(GetProcAddress(dwm, "DwmSetWindowAttribute")))) {
                BOOL dark = TRUE;
                set(g.hwnd, 20, &dark, sizeof dark);
            }
        }
        ShowWindow(g.hwnd, show);
        UpdateWindow(g.hwnd);

        MSG m;
        while (GetMessageW(&m, nullptr, 0, 0) > 0) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        g.banner.reset();
        g.logo.reset();
        g_fonts = Fonts();
    }
    GdiplusShutdown(token);
    CoUninitialize();
    LocalFree(argv);
    return 0;
}
