// ExtendedShops - one HTTPS GET through WinHTTP, for the update check and the auto-update. HTTPS only (an http:// URL
// or a redirect to one is refused), the system's proxy settings, and a WebAbort that another thread can use to cut a
// running request short (plugin shutdown: the DLL may be unloaded right after).
#pragma once

#include <atomic>
#include <cstddef>
#include <functional>
#include "game/safe_lock.hpp"
#include <string>

namespace extshops {

class WebAbort {
public:
    void reset() { stopped_ = false; }
    void abort(); // closes the running request; every later one ends at once until reset()
    bool stopped() const { return stopped_.load(); }
    // web_get's side: false = already stopped, do not start
    bool hold(void* session);
    void let_go();

private:
    SafeMutex lock_;
    void* session_ = nullptr;
    std::atomic<bool> stopped_{false};
};

struct WebAnswer {
    bool ok = false;          // the whole body was read (also for a status other than 200)
    unsigned long status = 0; // HTTP status
    unsigned long error = 0;  // GetLastError of the step that failed
};

// The body goes to `sink` piece by piece; a sink that returns false ends the request (ok stays false).
// `timeout_ms` is per step (resolve, connect, send, each read).
WebAnswer web_get(const std::string& url, const std::string& agent, const wchar_t* headers, int timeout_ms,
                  WebAbort& abort, const std::function<bool(const char*, size_t)>& sink);

} // namespace extshops
