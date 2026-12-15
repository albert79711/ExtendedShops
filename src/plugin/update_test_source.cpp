#include "plugin/update_test_source.hpp"

#include "game/safe_lock.hpp"
#include "game/text.hpp"

#include <windows.h>

#include <mutex>
#include <vector>

namespace extshops {

namespace {

SafeMutex g_lock;
std::wstring g_folder; // with a closing backslash; empty = off

// A whole file through `sink` in pieces; a sink that returns false ends it (ok stays false).
WebAnswer read_file(const std::wstring& path, WebAbort* abort, const std::function<bool(const char*, size_t)>& sink)
{
    WebAnswer a;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        a.error = GetLastError();
        a.status = 404;
        a.ok = a.error == ERROR_FILE_NOT_FOUND || a.error == ERROR_PATH_NOT_FOUND;
        return a;
    }
    a.status = 200;
    std::vector<char> buffer(64 * 1024);
    for (;;) {
        if (abort && abort->stopped())
            break;
        DWORD got = 0;
        if (!ReadFile(f, buffer.data(), static_cast<DWORD>(buffer.size()), &got, nullptr)) {
            a.error = GetLastError();
            break;
        }
        if (got == 0) {
            a.ok = true;
            break;
        }
        if (!sink(buffer.data(), got))
            break;
    }
    CloseHandle(f);
    return a;
}

} // namespace

void update_test_source_set(const std::wstring& folder)
{
    std::lock_guard<SafeMutex> g(g_lock);
    g_folder = folder;
    if (!g_folder.empty() && g_folder.back() != L'\\' && g_folder.back() != L'/')
        g_folder += L'\\';
}

bool update_test_source_on()
{
    std::lock_guard<SafeMutex> g(g_lock);
    return !g_folder.empty();
}

std::wstring update_test_source_folder()
{
    std::lock_guard<SafeMutex> g(g_lock);
    return g_folder;
}

WebAnswer read_test_release(std::string& body, size_t max_bytes)
{
    return read_file(update_test_source_folder() + L"release.json", nullptr, [&](const char* data, size_t size) {
        if (body.size() < max_bytes)
            body.append(data, size);
        return true;
    });
}

WebAnswer read_test_setup(const std::string& name, WebAbort& abort,
                          const std::function<bool(const char*, size_t)>& sink)
{
    // A plain file name only: release.json must not point anywhere outside the test folder.
    if (name.empty() || name.find_first_of("\\/:") != std::string::npos || name.find("..") != std::string::npos)
        return {};
    return read_file(update_test_source_folder() + wide(name), &abort, sink);
}

} // namespace extshops
