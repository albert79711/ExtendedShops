#include "ui/notify.hpp"

#include "ui/overlay_toast.hpp"
#include "plugin/start_message.hpp"

#include <windows.h>

#include <deque>
#include <map>
#include <mutex>

namespace extshops {

namespace {

constexpr uint64_t kRepeatMs = 60000;        // the same message at most this often
constexpr uint64_t kActionMaxWaitMs = 90000; // an action message older than this is dropped (no stale news)
constexpr float kShownSeconds = 5.0f;
constexpr size_t kMostWaiting = 6;

struct Pending {
    Notice kind;
    std::string key, text;
    uint64_t at;
    int tries = 0;
};

std::mutex g_mutex;
std::deque<Pending> g_queue;
std::map<std::string, uint64_t> g_last_shown;
int g_level = 2;
std::string g_title = "ExtendedShops";
void (*g_log)(const std::string&) = nullptr;

void log(const std::string& s)
{
    if (g_log)
        g_log(s);
}

} // namespace

void notify_configure(int level, const std::string& title, void (*log_fn)(const std::string&))
{
    std::lock_guard<std::mutex> g(g_mutex);
    g_level = level;
    if (!title.empty())
        g_title = title;
    g_log = log_fn;
}

void notify(Notice kind, const char* key, const std::string& text)
{
    std::lock_guard<std::mutex> g(g_mutex);
    if (static_cast<int>(kind) > g_level || text.empty())
        return;
    const uint64_t now = GetTickCount64();
    const auto last = g_last_shown.find(key);
    if (last != g_last_shown.end() && now - last->second < kRepeatMs)
        return;
    for (Pending& p : g_queue)
        if (p.key == key) {
            p.text = text; // newer wording of the same message replaces the waiting one
            return;
        }
    if (g_queue.size() >= kMostWaiting)
        g_queue.pop_front();
    g_queue.push_back({kind, key, text, now, 0});
}

void notify_tick(const vise::Host& host, double dt, bool in_shop)
{
    static double next_in = 0.0, since_check = 0.0;
    next_in -= dt;
    since_check += dt;
    if (next_in > 0.0 || since_check < 0.5)
        return;
    since_check = 0.0;
    Pending p;
    {
        std::lock_guard<std::mutex> g(g_mutex);
        const uint64_t now = GetTickCount64();
        while (!g_queue.empty() && g_queue.front().kind == Notice::Action &&
               now - g_queue.front().at > kActionMaxWaitMs)
            g_queue.pop_front();
        auto it = g_queue.begin();
        if (in_shop && !overlay_ready()) // no small way to show it in a shop: wait for the menu to close
            return;
        if (it == g_queue.end())
            return;
        p = *it;
    }
    if (!player_in_game(host))
        return;
    const char* how = "";
    const bool shown = show_small(host, g_title, p.text, kShownSeconds, in_shop, &how);
    std::lock_guard<std::mutex> g(g_mutex);
    for (auto it = g_queue.begin(); it != g_queue.end(); ++it)
        if (it->key == p.key) {
            if (shown || ++it->tries >= 10)
                g_queue.erase(it);
            break;
        }
    if (shown) {
        g_last_shown[p.key] = GetTickCount64();
        next_in = kShownSeconds + 1.0;
        log(std::string("notice shown as ") + how + ": " + p.text);
    } else {
        next_in = 2.0; // another message is up: try again a little later
    }
}

} // namespace extshops
