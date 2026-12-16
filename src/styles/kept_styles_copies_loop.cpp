// Developer loop test of per-character copies (developer=1): the same styles on both characters and NPCs at once.
#include "styles/kept_styles_internal.hpp"

#include "dev/dev_triggers.hpp"
#include "dev/test_peds.hpp"
#include "game/mod_files.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

// copies_loop.request (Nico 2026-12-16 07:09 local: several styles at once on both characters and the NPCs in the
// shop, round after round): first line "<seconds per round> <rounds>", then one line per kind "<kind> <kit> <kit>
// ...". Round r puts the r-th kit of every line (wrapping) on the player, the other character and up to three NPCs
// nearby, one ped after another through a copy of its look, waits, then writes per ped which kits are worn. At the
// end both characters get the look they had before.

namespace extshops {

namespace {

struct LoopKind {
    std::string name;
    std::vector<uint32_t> kits;
};

struct LoopPed {
    EntityHandle ped;
    std::string who;
    uint32_t saved = 0; // the look before the test (the two characters only)
    bool npc = false;
};

enum class LoopStep { Off, Gather, Dress, Wait, PutBack };

struct LoopTest {
    LoopStep step = LoopStep::Off;
    double seconds = 8.0;
    int rounds = 0, round = 0;
    std::vector<LoopKind> kinds;
    std::vector<LoopPed> peds;
    size_t next = 0;     // the ped dressed now
    uint32_t coll = 0;   // its look, loading
    OutfitRequest req{}; // the game's load of it
    bool have_req = false;
    uint64_t since = 0;    // the step began
    uint64_t retry_at = 0; // the game did not take a look: asked again from then on
    int tries = 0;
    int checked_on = 0, checked_missing = 0;
};
LoopTest g_loop;

std::vector<uint32_t> kits_of_round(const LoopTest& t)
{
    std::vector<uint32_t> out;
    for (const LoopKind& k : t.kinds)
        if (!k.kits.empty())
            out.push_back(k.kits[size_t(t.round) % k.kits.size()]);
    return out;
}

bool read_loop_request(LoopTest& t)
{
    const std::wstring file = mod_folder() + L"copies_loop.request";
    FILE* f = _wfopen(file.c_str(), L"r");
    if (!f)
        return false;
    char line[2048];
    t = LoopTest{};
    if (fgets(line, sizeof line, f) && sscanf(line, "%lf %d", &t.seconds, &t.rounds) != 2)
        t.rounds = 0;
    while (fgets(line, sizeof line, f)) {
        LoopKind k;
        char* save = nullptr;
        for (char* word = strtok_r(line, " \t\r\n", &save); word; word = strtok_r(nullptr, " \t\r\n", &save)) {
            if (k.name.empty())
                k.name = word;
            else if (const uint32_t kit = uint32_t(strtoul(word, nullptr, 16)))
                k.kits.push_back(kit);
        }
        if (!k.kits.empty())
            t.kinds.push_back(std::move(k));
    }
    fclose(f);
    DeleteFileW(file.c_str());
    t.seconds = std::clamp(t.seconds, 2.0, 600.0);
    t.rounds = std::clamp(t.rounds, 0, 200);
    return true;
}

// Up to three human NPCs nearby, chosen anew each round: NPCs walk away (dev.362 test: from round 2 on the
// chosen ones were gone)
void choose_loop_npcs(const vise::Host& host, EntityHandle player, LoopTest& t)
{
    t.peds.erase(std::remove_if(t.peds.begin(), t.peds.end(), [](const LoopPed& p) { return p.npc; }), t.peds.end());
    // the NPCs the test spawned in front of the player first (Nico 2026-12-16 10:40 local: he must see them)
    std::vector<EntityHandle> around = test_peds(host);
    const size_t spawned = around.size();
    if (spawned < 3)
        nearby_peds(player, around);
    int npcs = 0;
    for (const EntityHandle& ped : around) {
        const uint32_t m = entity_model(host, ped);
        if (npcs >= std::max<int>(3, int(spawned)) || !m || ped == player || ped == g_companion || m == 0x1545B75Du ||
            m == 0x3F959856u)
            continue;
        if (const int body = npc_body(host, ped)) {
            char who[40];
            snprintf(who, sizeof who, "NPC %d (%s)", ++npcs, body == 2 ? "male" : "female");
            t.peds.push_back({ped, who, 0, true});
        }
    }
}

void log_line(const std::string& text) { log("%s", text.c_str()); }

// After a hot reload the mod knows the other character only once it was seen again: looked for among the peds
// nearby (dev.363 test: Lucia stood beside Jason, the test did not know her)
void find_other_character(const vise::Host& host, EntityHandle player, uint32_t model)
{
    const uint32_t other = model == 0x1545B75Du ? 0x3F959856u : 0x1545B75Du;
    std::vector<EntityHandle> around;
    nearby_peds(player, around);
    for (const EntityHandle& ped : around)
        if (!(ped == player) && entity_model(host, ped) == other) {
            g_companion = ped;
            log("copies loop: the other character found among the peds nearby");
            return;
        }
}

// The player and the other character, with the look each has now
void choose_loop_characters(EntityHandle player, uint32_t model, LoopTest& t)
{
    auto save_look = [](EntityHandle ped) {
        const uint32_t coll = request_outfit_collection();
        if (coll && !copy_ped_to_collection(ped, coll)) {
            release_outfit_collection(coll);
            return 0u;
        }
        return coll;
    };
    t.peds.push_back({player, model == 0x1545B75Du ? "Jason" : "Lucia", save_look(player)});
    if (g_companion.valid() && !(g_companion == player))
        t.peds.push_back({g_companion, model == 0x1545B75Du ? "Lucia" : "Jason", save_look(g_companion)});
}

// A copy of the ped's look with `kits` in it, handed to the game to load. False: the game did not take it.
bool start_loop_dressing(LoopTest& t, const LoopPed& p, const std::vector<uint32_t>& kits)
{
    const bool was = g_dressing.exchange(true);
    t.coll = request_outfit_collection();
    bool taken = false;
    if (t.coll && p.saved && kits.empty()) {
        taken = load_outfit_collection(p.saved);
        release_outfit_collection(t.coll);
        t.coll = p.saved;
    } else if (t.coll && copy_ped_to_collection(p.ped, t.coll)) {
        taken = true;
        for (uint32_t kit : kits) {
            remove_slot_rivals(t.coll, kit);
            taken = insert_kit(t.coll, kit) && taken;
        }
        taken = load_outfit_collection(t.coll) && taken;
    }
    g_dressing = was;
    t.have_req = false;
    t.since = GetTickCount64();
    if (!taken && t.coll) {
        release_outfit_collection(t.coll);
        t.coll = 0;
    }
    return taken;
}

// One step of dressing every ped in turn; true once all are done
bool dress_loop_peds(LoopTest& t, const std::vector<uint32_t>& kits, bool put_back)
{
    while (t.next < t.peds.size()) {
        LoopPed& p = t.peds[t.next];
        if (put_back && !p.saved) {
            ++t.next;
            continue;
        }
        if (!t.coll) {
            // dev.362 test: right after a round the game refused every look at once; a second later it takes them
            if (GetTickCount64() < t.retry_at)
                return false;
            if (!start_loop_dressing(t, p, put_back ? std::vector<uint32_t>{} : kits)) {
                if (++t.tries < 5) {
                    t.retry_at = GetTickCount64() + 1000;
                    return false;
                }
                log("copies loop: round %d: %s: the game did not take the look (5 tries)", t.round + 1, p.who.c_str());
                t.tries = 0;
                ++t.next;
                continue;
            }
            t.tries = 0;
            return false;
        }
        if (!t.have_req) {
            t.req = outfit_request(t.coll);
            t.have_req = t.req.lo != 0 || t.req.hi != 0;
        }
        const bool loaded = t.have_req && outfit_request_loaded(t.req);
        if (!loaded && GetTickCount64() - t.since < 8000)
            return false;
        const bool was = g_dressing.exchange(true);
        const bool applied = loaded && apply_outfit_request(p.ped, t.req);
        g_dressing = was;
        if (!applied)
            log("copies loop: round %d: %s: the look did not load within 8 s", t.round + 1, p.who.c_str());
        release_outfit_collection(t.coll);
        if (t.coll == p.saved)
            p.saved = 0;
        t.coll = 0;
        ++t.next;
        return false;
    }
    return true;
}

void check_loop_round(const vise::Host& host, LoopTest& t)
{
    const std::vector<uint32_t> kits = kits_of_round(t);
    for (const LoopPed& p : t.peds) {
        std::vector<uint32_t> worn, parts;
        ped_worn_kits(p.ped, worn, parts);
        std::string text;
        for (size_t i = 0; i < kits.size(); ++i) {
            const bool on = std::find(worn.begin(), worn.end(), kits[i]) != worn.end();
            (on ? t.checked_on : t.checked_missing)++;
            char part[64];
            snprintf(part, sizeof part, " %s %08X %s;", t.kinds[i].name.c_str(), kits[i], on ? "on" : "MISSING");
            text += part;
        }
        log("copies loop: round %d of %d: %s (model %08X):%s", t.round + 1, t.rounds, p.who.c_str(),
            entity_model(host, p.ped), text.c_str());
    }
}

} // namespace

void copies_loop_test_tick(const vise::Host& host, EntityHandle player, uint32_t model)
{
    if (!dev_triggers() || !outfit_calls_ready())
        return;
    LoopTest& t = g_loop;
    const uint64_t now = GetTickCount64();
    switch (t.step) {
    case LoopStep::Off:
        if (!read_loop_request(t))
            return;
        if (t.rounds <= 0 || t.kinds.empty()) {
            log("copies loop: request not understood (first line \"<seconds> <rounds>\", then \"<kind> <kits>\")");
            return;
        }
        t.since = now;
        t.step = LoopStep::Gather;
        return;
    case LoopStep::Gather:
        // NPCs appear in front of the player and the other character stands beside them, so the player sees all
        if (!spawn_test_peds_step(host, player, 4, &log_line) && now - t.since < 40000)
            return;
        if (!g_companion.valid() || g_companion == player)
            find_other_character(host, player, model);
        if (g_companion.valid() && !(g_companion == player))
            log("copies loop: the other character %s", bring_ped_beside(host, g_companion, player)
                                                           ? "stands beside the player"
                                                           : "could not be brought beside the player");
        choose_loop_characters(player, model, t);
        choose_loop_npcs(host, player, t);
        log("copies loop: %d rounds of %.0f s, %zu kinds, %zu peds (%zu spawned)", t.rounds, t.seconds, t.kinds.size(),
            t.peds.size(), test_peds(host).size());
        t.step = LoopStep::Dress;
        return;
    case LoopStep::Dress:
        if (g_state != Dress::Idle || !dress_loop_peds(t, kits_of_round(t), false))
            return;
        t.since = now;
        t.step = LoopStep::Wait;
        return;
    case LoopStep::Wait:
        if (now - t.since < uint64_t(t.seconds * 1000.0))
            return;
        check_loop_round(host, t);
        t.next = 0;
        t.step = ++t.round < t.rounds ? LoopStep::Dress : LoopStep::PutBack;
        if (t.step == LoopStep::Dress)
            choose_loop_npcs(host, player, t);
        return;
    case LoopStep::PutBack:
        if (!dress_loop_peds(t, {}, true))
            return;
        remove_test_peds(host);
        log("copies loop: done, %d kits worn as asked, %d missing; both characters have their look from before, the "
            "spawned NPCs are gone",
            t.checked_on, t.checked_missing);
        t = LoopTest{};
        return;
    }
}

} // namespace extshops
