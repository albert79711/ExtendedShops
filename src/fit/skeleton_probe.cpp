#include "fit/skeleton_probe.hpp"

#include "game/game_image.hpp"
#include "game/thread_stop.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace extshops {
namespace {

constexpr uint32_t kPlayerPedRva = 0x0AB56E38; // CPed* of the played character (Modmee plugin.cpp RVA_PLAYER_PED)

bool readable(uintptr_t p, size_t n) { return p >= 0x10000 && extshops::readable(reinterpret_cast<const void*>(p), n); }
// Copies through ReadProcessMemory: a page the game frees between a check and the copy fails the call, it does not
// fault the game.
bool copy(void* dst, uintptr_t src, size_t n)
{
    if (src < 0x10000 || src > 0x00007FFFFFFFFFFFull)
        return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(src), dst, n, &got) && got == n;
}
template <typename T>
bool rd(uintptr_t p, T& out)
{
    return copy(&out, p, sizeof(T));
}

uint32_t joaat(const char* s)
{
    uint32_t h = 0;
    for (; *s; ++s) {
        h += static_cast<uint8_t>(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// Bones worth naming in the log (body, head, face, teeth). Unknown ids are logged as numbers.
const char* const kNames[] = {
    "skel_root",
    "skel_pelvis",
    "skel_spine0",
    "skel_spine1",
    "skel_spine2",
    "skel_spine3",
    "skel_spine4",
    "skel_spine5",
    "skel_neck0",
    "skel_neck1",
    "skel_neck2",
    "skel_head",
    "bm_head",
    "bm_occipitalis",
    "bm_throat2",
    "bm_l_mastoid2",
    "bm_r_mastoid2",
    "fb_teeth_root_top",
    "fb_teeth_root_bot",
    "fb_teeth_top",
    "fb_teeth_bot",
    "fb_jaw",
    "fb_jaw_root",
    "fb_tongue",
    "fb_tongue_root",
    "fb_l_eyeball",
    "fb_r_eyeball",
    "fb_l_iris",
    "fb_r_iris",
    "fb_l_pupil",
    "fb_r_pupil",
    "fb_upperlip",
    "fb_lowerlip",
    "fb_brow",
    "fb_nose",
    "fb_head",
    "fb_root",
    "fb_face_root",
    "fb_facial_root",
    "facial_root",
    "facial_jaw",
    "facial_upperteeth",
    "facial_lowerteeth",
    "facial_teeth",
    "facial_tongue",
    "fa_jaw",
    "fa_teeth_top",
    "fa_teeth_bot",
    "earrig_l_canal",
    "earrig_r_canal",
    "earrig_l_lobe",
    "earrig_r_lobe",
    "earrig_l_top",
    "earrig_r_top",
    "ph_head",
    "ik_head",
    "mh_head",
    "hair_root",
    "hair_hit",
    "skel_hair",
    "teeth_root",
    "teeth_top",
    "teeth_bot",
    "grill",
    "grill_root",
    "grillz",
    "jaw",
    "head",
    "root",
};

const std::unordered_map<uint32_t, const char*>& names()
{
    static const std::unordered_map<uint32_t, const char*> m = [] {
        std::unordered_map<uint32_t, const char*> r;
        for (const char* n : kNames)
            r.emplace(joaat(n), n);
        return r;
    }();
    return m;
}

struct Pose {
    float q[4], t[4], s[4];
};

void qrot(const float* q, const float* v, float* o) // rotates v by unit quaternion q (x, y, z, w)
{
    const float tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]),
                tz = 2 * (q[0] * v[1] - q[1] * v[0]);
    o[0] = v[0] + q[3] * tx + (q[1] * tz - q[2] * ty);
    o[1] = v[1] + q[3] * ty + (q[2] * tx - q[0] * tz);
    o[2] = v[2] + q[3] * tz + (q[0] * ty - q[1] * tx);
}

std::string hex_bytes(uintptr_t p, size_t n)
{
    std::vector<uint8_t> b(n);
    if (!copy(b.data(), p, n))
        return "(unreadable)";
    std::string out;
    char t[4];
    for (size_t i = 0; i < n; ++i) {
        if (i && i % 4 == 0)
            out += ' ';
        std::snprintf(t, sizeof t, "%02x", b[i]);
        out += t;
    }
    return out;
}

// A short text a pointer at p points to, or "".
std::string text_at(uintptr_t p)
{
    uintptr_t s = 0;
    if (!rd(p, s) || !readable(s, 2))
        return "";
    std::string out;
    for (int i = 0; i < 64; ++i) {
        char c = 0;
        if (!rd(s + i, c))
            return "";
        if (!c)
            break;
        if (c < 0x20 || c > 0x7E)
            return "";
        out += c;
    }
    return out.size() >= 3 ? out : "";
}

struct Skel {
    uintptr_t obj = 0, buf = 0;
    int n = 0;
    uint32_t parts = 0, n0 = 0, count = 0;
    std::vector<uintptr_t> sd;
    std::vector<uint16_t> bones;
};

bool open_skel(uintptr_t base, Skel& s)
{
    uintptr_t ped = 0, vt = 0, fn = 0;
    if (!rd(base + kPlayerPedRva, ped) || !rd(ped, vt) || vt < base || vt >= base + kImageSize1021 ||
        !rd(vt + 0xA8, fn) || fn < base || fn >= base + kImageSize1021)
        return false;
    const uintptr_t obj = reinterpret_cast<uintptr_t (*)(uintptr_t)>(fn)(ped);
    if (!rd(obj, s.buf) || !rd(obj + 0x14, s.parts) || !rd(obj + 0x1D0, s.n0) || !rd(obj + 0x1D4, s.count) ||
        !rd(obj + 0x1D8, s.n))
        return false;
    if (s.n <= 0 || s.n > 4096 || s.count == 0 || s.count > 8192 || s.parts == 0 || s.parts > 64 || s.n0 > s.count)
        return false;
    if (!readable(s.buf, size_t(2 * s.n + 1) * 48 + size_t(s.count) * 2))
        return false;
    s.obj = obj;
    for (uint32_t k = 0; k < s.parts; ++k) {
        uintptr_t sd = 0;
        uint16_t nb = 0;
        if (!rd(obj + 0x18 + 8 * k, sd) || !rd(sd + 0x6C, nb))
            return false;
        s.sd.push_back(sd);
        s.bones.push_back(nb);
    }
    return true;
}

int parent_of(const Skel& s, uint32_t i)
{
    int16_t parent = -1;
    if (i < s.n0) {
        uintptr_t par0 = 0;
        if (rd(s.sd[0] + 0x40, par0))
            rd(par0 + size_t(i) * 2, parent);
    } else {
        uintptr_t par1 = 0;
        if (rd(s.obj + 0x198, par1))
            rd(par1 + size_t(i - s.n0) * 2, parent);
    }
    return parent;
}

std::vector<uint32_t> ids_of(uintptr_t sd, uint16_t nb)
{
    std::vector<uint32_t> ids(nb, 0);
    uint32_t size = 0, has = 0;
    uintptr_t tab = 0;
    if (!rd(sd + 0x18, size) || !rd(sd + 0x1C, has) || !has || size == 0 || size > 65536 || !rd(sd + 0x20, tab) ||
        !readable(tab, size_t(size) * 8))
        return ids;
    for (uint32_t e = 0; e < size; ++e) {
        const auto* p = reinterpret_cast<const uint32_t*>(tab + size_t(e) * 8);
        if (p[0] != 0xFFFFFFFFu && p[1] < nb)
            ids[p[1]] = p[0];
    }
    return ids;
}

bool pose_at(const Skel& s, uint32_t bone, bool global, Pose& out)
{
    int16_t slot = -1;
    if (bone >= s.count || !rd(s.buf + size_t(2 * s.n + 1) * 48 + size_t(bone) * 2, slot) || slot < 0 || slot >= s.n)
        return false;
    const uintptr_t at = global ? s.buf + size_t(s.n + 1 + slot) * 48 : s.buf + size_t(slot) * 48;
    return rd(at, out);
}

void dump(const Skel& s, bool whole_body, void (*log)(const std::string&))
{
    char line[512];
    std::snprintf(line, sizeof line,
                  "skeleton probe: player skeleton %p: %u parts, %u body bones, %u bones, %d posed slots",
                  reinterpret_cast<void*>(s.obj), s.parts, s.n0, s.count, s.n);
    log(line);
    // the head's model-space pose: every bone is also given in the head's own frame (H), to compare heads
    Pose head{};
    bool have_head = false;
    const uint32_t head_id = joaat("skel_head");
    std::vector<std::vector<uint32_t>> ids(s.parts);
    for (uint32_t k = 0; k < s.parts; ++k)
        ids[k] = ids_of(s.sd[k], s.bones[k]);
    for (uint32_t j = 0; j < s.bones[0] && !have_head; ++j)
        if (ids[0][j] == head_id)
            have_head = pose_at(s, j, true, head);
    const float qc[4] = {-head.q[0], -head.q[1], -head.q[2], head.q[3]};
    uint32_t first = 0;
    for (uint32_t k = 0; k < s.parts; ++k) {
        std::snprintf(line, sizeof line, "skeleton probe: part %u: data %p, %u bones from bone %u; header %s", k,
                      reinterpret_cast<void*>(s.sd[k]), s.bones[k], first, hex_bytes(s.sd[k], 0x80).c_str());
        log(line);
        if (k > 0) {
            uintptr_t bones = 0;
            if (rd(s.sd[k] + 0x28, bones)) {
                log("skeleton probe:   bone records from " + hex_bytes(bones, 0xC0));
                for (int off = 0; off < 0x80; off += 8)
                    if (const std::string t = text_at(bones + off); !t.empty()) {
                        std::snprintf(line, sizeof line, "skeleton probe:   text at bone record +0x%X: %s", off,
                                      t.c_str());
                        log(line);
                    }
            }
        }
        for (uint32_t j = 0; j < s.bones[k]; ++j) {
            const uint32_t i = first + j, id = ids[k][j];
            const auto nm = names().find(id);
            if (k == 0 && !whole_body && nm == names().end())
                continue;
            std::string own;
            if (k > 0) {
                uintptr_t bones = 0;
                if (rd(s.sd[k] + 0x28, bones))
                    own = text_at(bones + size_t(j) * 0x50 + 0x30);
            }
            Pose l{}, g{};
            const bool hl = pose_at(s, i, false, l), hg = pose_at(s, i, true, g);
            float h[3] = {0, 0, 0};
            if (have_head && hg) {
                const float d[3] = {g.t[0] - head.t[0], g.t[1] - head.t[1], g.t[2] - head.t[2]};
                qrot(qc, d, h);
            }
            std::snprintf(line, sizeof line,
                          "skeleton probe:   b%u id %08X%s%s%s%s parent %d L %s(%.4f %.4f %.4f) q(%.3f %.3f %.3f %.3f) "
                          "s(%.3f %.3f %.3f) "
                          "M %s(%.4f %.4f %.4f) H(%.4f %.4f %.4f)",
                          i, id, nm != names().end() ? " " : "", nm != names().end() ? nm->second : "",
                          own.empty() ? "" : " ", own.c_str(), parent_of(s, i), hl ? "" : "? ", l.t[0], l.t[1], l.t[2],
                          l.q[0], l.q[1], l.q[2], l.q[3], l.s[0], l.s[1], l.s[2], hg ? "" : "? ", g.t[0], g.t[1],
                          g.t[2], h[0], h[1], h[2]);
            log(line);
        }
        first += s.bones[k];
    }
}

// ---- the meshes the player wears (route as Modmee's facemesh.inc fm_ped_head, GPL-3.0) --------------------------
// ped +0x28 draw handler, handler +0x150 appearance, appearance +0x28 count / +0x30 list of pieces (0x50 bytes,
// up to three models 0x18 apart, the model's address first). A model's vertex blob (u32 0x4042, stream table,
// base f32x3 +0x60, step f32x3 +0x70, positions 8 bytes each from +0x80) is one or two pointers away.

struct Blob {
    uintptr_t at = 0;
    uint32_t n = 0;
    float base[3] = {}, step[3] = {}, lo[3] = {}, hi[3] = {};
};
bool parse_blob(uintptr_t at, Blob& o)
{
    uint8_t b[0x80];
    if (!copy(b, at, sizeof b))
        return false;
    uint32_t w0;
    std::memcpy(&w0, b, 4);
    if (w0 != 0x4042)
        return false;
    uint32_t mn = 0xFFFFFFFF;
    for (int k = 1; k < 23; ++k) {
        uint32_t v;
        std::memcpy(&v, b + k * 4, 4);
        const uint32_t off = (v >> 8) * 2;
        if (v && k * 4 < 0x5c && off > 0x80 && off < mn)
            mn = off;
    }
    if (mn == 0xFFFFFFFF)
        return false;
    o.at = at;
    o.n = (mn - 0x80) / 8;
    std::memcpy(o.base, b + 0x60, 12);
    std::memcpy(o.step, b + 0x70, 12);
    std::vector<uint64_t> w(o.n > 400000 ? 0 : o.n);
    if (o.n == 0 || o.n > 400000 || !copy(w.data(), at + 0x80, size_t(o.n) * 8))
        return false;
    for (int k = 0; k < 3; ++k)
        o.lo[k] = 1e9f, o.hi[k] = -1e9f;
    for (uint32_t i = 0; i < o.n; ++i) {
        const uint64_t q = w[i];
        const uint32_t qa = static_cast<uint32_t>((((q >> 16) & 0xffff) << 8) | (q & 0xff));
        const uint32_t qb = static_cast<uint32_t>((((q >> 32) & 0xffff) << 8) | ((q >> 8) & 0xff));
        const uint32_t qc = static_cast<uint32_t>(q >> 48);
        // 0.32.34 log: base/step are x, y, z in model order; x and y 24-bit, z (up) 16-bit; the stored z starts 1 m
        // below the model's own (the NPC grill's blob z 0.619..0.645 for model z 1.619..1.645)
        const float p[3] = {o.base[0] + o.step[0] * qa, o.base[1] + o.step[1] * qb, o.base[2] + o.step[2] * qc};
        for (int k = 0; k < 3; ++k)
            o.lo[k] = std::fmin(o.lo[k], p[k]), o.hi[k] = std::fmax(o.hi[k], p[k]);
    }
    return true;
}

// The resource reservation an address lies in (all regions with its allocation base).
bool reservation_of(uintptr_t at, uintptr_t& lo, uintptr_t& hi)
{
    static uintptr_t slo = 0, shi = 0;
    if (at >= slo && at < shi) {
        lo = slo, hi = shi;
        return true;
    }
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(at), &mbi, sizeof mbi) || !mbi.AllocationBase)
        return false;
    const uintptr_t ab = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
    uintptr_t a = ab;
    MEMORY_BASIC_INFORMATION m2{};
    for (int guard = 0; guard < 400000 && VirtualQuery(reinterpret_cast<const void*>(a), &m2, sizeof m2) == sizeof m2 &&
                        reinterpret_cast<uintptr_t>(m2.AllocationBase) == ab;
         ++guard)
        a = reinterpret_cast<uintptr_t>(m2.BaseAddress) + m2.RegionSize;
    slo = ab, shi = a, lo = ab, hi = a;
    return a > ab;
}

struct Box {
    float lo[3] = {}, hi[3] = {}; // x side, y (the face looks to -y), z up
    float w() const { return hi[0] - lo[0]; }
    float d() const { return hi[1] - lo[1]; }
    float h() const { return hi[2] - lo[2]; }
    float cz() const { return (lo[2] + hi[2]) / 2; }
    float cx() const { return (lo[0] + hi[0]) / 2; }
};
bool model_box(uintptr_t model, Box& b)
{
    float f[8];
    if (!copy(f, model + 0x30, sizeof f))
        return false;
    for (int k = 0; k < 3; ++k)
        b.lo[k] = f[k], b.hi[k] = f[4 + k];
    return std::isfinite(b.lo[0] + b.lo[1] + b.lo[2] + b.hi[0] + b.hi[1] + b.hi[2]) && b.w() >= 0 && b.h() >= 0;
}

// Vertex blobs of a model: pointers followed inside the resource memory (as Modmee's fm_walk_thread), a blob counts
// when its decoded bounds are the model's own bounds.
std::vector<Blob> blobs_of(uintptr_t model)
{
    std::vector<Blob> out;
    Box mb;
    uintptr_t lo = 0, hi = 0;
    if (!model_box(model, mb) || !reservation_of(model, lo, hi))
        return out;
    struct Node {
        uintptr_t at;
        int depth;
    };
    std::vector<Node> q{{model, 0}};
    std::unordered_map<uintptr_t, bool> seen{{model, true}};
    uint64_t buf[0x80];
    for (size_t i = 0; i < q.size() && q.size() < 6000 && out.size() < 8; ++i) {
        size_t len = sizeof buf;
        while (len >= 0x40 && !copy(buf, q[i].at, len))
            len /= 2;
        if (len < 0x40)
            continue;
        for (size_t k = 0; k < len / 8; ++k) {
            const uint64_t v = buf[k];
            if (v < lo || v >= hi || (v & 7) || !seen.emplace(v, true).second)
                continue;
            if ((v & 0xF) == 0) {
                uint32_t w0 = 0;
                Blob bl;
                if (rd(v, w0) && w0 == 0x4042 && parse_blob(v, bl)) {
                    // x and y as the model's; z is stored from another origin (1 m lower in the 0.32.24 log), so only
                    // its extent has to match
                    bool same = std::fabs((bl.hi[2] - bl.lo[2]) - mb.h()) < 0.01f;
                    for (int a = 0; a < 2; ++a)
                        same = same && std::fabs(bl.lo[a] - mb.lo[a]) < 0.01f && std::fabs(bl.hi[a] - mb.hi[a]) < 0.01f;
                    if (same)
                        out.push_back(bl);
                    continue;
                }
            }
            if (q[i].depth < 6)
                q.push_back({v, q[i].depth + 1});
        }
    }
    return out;
}

struct Piece {
    uintptr_t entry = 0, model = 0;
};
bool pieces_of(uintptr_t base, std::vector<Piece>& out)
{
    uintptr_t ped = 0, handler = 0, app = 0, arr = 0;
    uint32_t cnt = 0;
    if (!rd(base + kPlayerPedRva, ped) || !rd(ped + 0x28, handler) || !rd(handler + 0x150, app) ||
        !rd(app + 0x28, cnt) || !rd(app + 0x30, arr) || cnt == 0 || cnt > 64 || !readable(arr, size_t(cnt) * 0x50))
        return false;
    for (uint32_t e = 0; e < cnt; ++e) {
        Piece p;
        p.entry = arr + size_t(e) * 0x50;
        rd(p.entry, p.model);
        out.push_back(p);
    }
    return true;
}

// ---- Modmee-style walk (facemesh.inc fm_walk_thread, GPL-3.0): from the player's draw handler and appearance a few
// steps through ordinary memory, then pointers inside the resource memory only, deep; vertex blobs lie at 64 KiB
// boundaries. Runs on its own thread (reads only, through ReadProcessMemory).
struct WalkState {
    std::atomic<int> state{0}; // 0 idle, 1 running, 2 done
    std::vector<Blob> hits;
    size_t nodes = 0;
    double secs = 0;
    struct Copy {
        uintptr_t at;   // where the bytes were found
        uintptr_t blob; // the blob whose base (kind 0) or step (kind 1) they repeat
        int kind;
        uint8_t around[48];
    };
    std::vector<Copy> copies;
};
WalkState g_walk;
HANDLE g_walk_thread = nullptr;
std::atomic<bool> g_walk_stop{false};         // the unload: the walk ends where it is
uintptr_t g_walk_handler = 0, g_walk_app = 0; // where the walk starts, set before the thread
Box g_walk_box; // the grill's model box: its blobs' base/step are searched for elsewhere (the GPU's copy?)

DWORD WINAPI walk_thread(void*)
{
    const uintptr_t handler = g_walk_handler, app = g_walk_app;
    const DWORD t0 = GetTickCount();
    struct Reg {
        uintptr_t lo, hi;
    };
    std::vector<Reg> regs;
    {
        uintptr_t a = 0x10000;
        MEMORY_BASIC_INFORMATION mbi{};
        while (VirtualQuery(reinterpret_cast<const void*>(a), &mbi, sizeof mbi) == sizeof mbi) {
            const uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress), end = base + mbi.RegionSize;
            if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) && (mbi.Protect & 0xFF) != 0 &&
                mbi.Type != MEM_IMAGE) {
                if (!regs.empty() && regs.back().hi == base)
                    regs.back().hi = end;
                else
                    regs.push_back({base, end});
            }
            if (end <= a)
                break;
            a = end;
        }
    }
    const auto room = [&](uintptr_t v) -> size_t {
        size_t lo = 0, hi = regs.size();
        while (lo < hi) {
            const size_t mid = (lo + hi) / 2;
            if (regs[mid].hi <= v)
                lo = mid + 1;
            else
                hi = mid;
        }
        return lo < regs.size() && regs[lo].lo <= v ? regs[lo].hi - v : 0;
    };
    // the resource memory: the reservation the first piece's model lies in
    uintptr_t res_lo = 0, res_hi = 0, seed = 0, arr = 0;
    if (rd(app + 0x30, arr) && rd(arr, seed) && seed) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<const void*>(seed), &mbi, sizeof mbi) == sizeof mbi && mbi.AllocationBase) {
            const uintptr_t ab = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
            uintptr_t a = ab;
            MEMORY_BASIC_INFORMATION m2{};
            while (VirtualQuery(reinterpret_cast<const void*>(a), &m2, sizeof m2) == sizeof m2 &&
                   reinterpret_cast<uintptr_t>(m2.AllocationBase) == ab)
                a = reinterpret_cast<uintptr_t>(m2.BaseAddress) + m2.RegionSize;
            res_lo = ab, res_hi = a;
        }
    }
    const auto in_res = [&](uintptr_t v) { return v >= res_lo && v < res_hi; };
    struct Node {
        uintptr_t at;
        uint16_t depth;
        bool res;
    };
    std::vector<Node> nodes;
    std::unordered_set<uintptr_t> seen;
    nodes.push_back({handler, 0, in_res(handler)});
    seen.insert(handler);
    if (seen.insert(app).second)
        nodes.push_back({app, 0, in_res(app)});
    constexpr size_t NODE = 0x400, MAX_HEAP = 30000, MAX_RES = 400000;
    constexpr int HEAP_DEPTH = 4, RES_DEPTH = 12;
    std::vector<uint64_t> buf(NODE / 8);
    size_t res_nodes = 0;
    std::vector<Blob> hits;
    for (size_t qi = 0; qi < nodes.size() && hits.size() < 20000 && !g_walk_stop.load(); ++qi) {
        const Node nd = nodes[qi];
        const size_t len = std::min<size_t>(NODE, room(nd.at)) & ~size_t(7);
        if (len < 8 || !copy(buf.data(), nd.at, len))
            continue;
        if (nd.res)
            ++res_nodes;
        for (size_t o = 0; o < len; o += 8) {
            const uintptr_t v = buf[o / 8];
            if (v < 0x10000 || (v & 7) || v > 0x00007FFFFFFFFFFFull)
                continue;
            const bool vr = in_res(v);
            if (!vr && nd.res)
                continue;
            if ((v & 0xFFFF) == 0 && room(v) >= 0x80) {
                uint32_t w0 = 0;
                Blob b;
                if (rd(v, w0) && w0 == 0x4042) {
                    if (seen.insert(v).second && parse_blob(v, b))
                        hits.push_back(b);
                    continue;
                }
            }
            if (!room(v))
                continue;
            const int depth = nd.depth + 1;
            if (vr ? (depth > HEAP_DEPTH + RES_DEPTH || res_nodes + nodes.size() > MAX_RES)
                   : (depth > HEAP_DEPTH || nodes.size() > MAX_HEAP))
                continue;
            if (!seen.insert(v).second)
                continue;
            nodes.push_back({v, static_cast<uint16_t>(depth), vr});
        }
    }
    // the header base change of 0.32.42 did not show: the drawing takes base/step from somewhere else. Search every
    // object the walk visited for the same 12 bytes as a grill blob's base or step.
    std::vector<WalkState::Copy> copies;
    for (const Blob& b : hits) {
        bool same = std::fabs((b.hi[2] - b.lo[2]) - g_walk_box.h()) < 0.006f;
        for (int a = 0; a < 2; ++a)
            same = same && std::fabs(b.lo[a] - g_walk_box.lo[a]) < 0.006f &&
                   std::fabs(b.hi[a] - g_walk_box.hi[a]) < 0.006f;
        if (!same)
            continue;
        uint8_t pat[2][12];
        std::memcpy(pat[0], b.base, 12);
        std::memcpy(pat[1], b.step, 12);
        for (const Node& nd : nodes) {
            const size_t len = std::min<size_t>(NODE, room(nd.at)) & ~size_t(3);
            if (len < 12 || !copy(buf.data(), nd.at, len))
                continue;
            const uint8_t* m = reinterpret_cast<const uint8_t*>(buf.data());
            for (size_t o = 0; o + 12 <= len && copies.size() < 200; o += 4)
                for (int k = 0; k < 2; ++k) {
                    const uintptr_t at = nd.at + o;
                    if (std::memcmp(m + o, pat[k], 12) != 0 || at == b.at + 0x60 || at == b.at + 0x70)
                        continue;
                    WalkState::Copy c{at, b.at, k, {}};
                    copy(c.around, at - 16, sizeof c.around);
                    if (std::none_of(copies.begin(), copies.end(),
                                     [&](const WalkState::Copy& x) { return x.at == at; }))
                        copies.push_back(c);
                }
        }
    }
    g_walk.copies = std::move(copies);
    g_walk.hits = std::move(hits);
    g_walk.nodes = nodes.size();
    g_walk.secs = (GetTickCount() - t0) / 1000.0;
    g_walk.state.store(2);
    return 0;
}

void dump_meshes(const std::vector<Piece>& pieces, void (*log)(const std::string&))
{
    char line[600];
    std::snprintf(line, sizeof line, "mesh probe: the player shows %zu pieces", pieces.size());
    log(line);
    for (size_t e = 0; e < pieces.size(); ++e) {
        const Piece& p = pieces[e];
        log("mesh probe: piece " + std::to_string(e) + " entry " + hex_bytes(p.entry, 0x50));
        if (!p.model)
            continue;
        Box mb;
        if (model_box(p.model, mb)) {
            std::snprintf(line, sizeof line, "mesh probe:   model %p: x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f",
                          reinterpret_cast<void*>(p.model), mb.lo[0], mb.hi[0], mb.lo[1], mb.hi[1], mb.lo[2], mb.hi[2]);
            log(line);
        }
        if (mb.hi[2] < 1.3f)
            continue; // only the head's pieces are searched for their vertices
        for (const Blob& b : blobs_of(p.model)) {
            std::snprintf(line, sizeof line,
                          "mesh probe:   blob %p: %u vertices, base %.5f %.5f %.5f step %.6g %.6g %.6g; x %.4f..%.4f y "
                          "%.4f..%.4f "
                          "z %.4f..%.4f",
                          reinterpret_cast<void*>(b.at), b.n, b.base[0], b.base[1], b.base[2], b.step[0], b.step[1],
                          b.step[2], b.lo[0], b.hi[0], b.lo[1], b.hi[1], b.lo[2], b.hi[2]);
            log(line);
        }
    }
}

// ---- fit test (developer menu): an NPC grill moved onto the player's own teeth --------------------------------------
// The NPC pieces are drawn at the height of the NPC they were made for (their positions are in that NPC's model
// space). The test takes the grill-sized piece above the player's own mouth piece and moves its vertex blob's base
// (header +0x60, base of the decoded positions) so it lines up with the mouth piece. Undo puts the base back.
struct Moved {
    uintptr_t at = 0;
    std::vector<uint8_t> old, mine; // the game's bytes and ours (put back only while ours are still there)
};
std::vector<Moved> g_moved;
std::vector<Blob> g_grill_blobs; // the grill's blobs found by the last search (for the flatten test)
uintptr_t g_image_base_for_walk = 0;
Box g_pending_box;
float g_pending_dz = 0, g_pending_dy = 0;
std::atomic<int> g_fit_request{0};

bool write_mem(uintptr_t at, const void* src, size_t n)
{
    SIZE_T done = 0;
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), src, n, &done) && done == n;
}

void fit_undo(void (*log)(const std::string&))
{
    int back = 0;
    for (auto it = g_moved.rbegin(); it != g_moved.rend(); ++it) {
        std::vector<uint8_t> now(it->mine.size());
        if (copy(now.data(), it->at, now.size()) && now == it->mine &&
            write_mem(it->at, it->old.data(), it->old.size()))
            ++back;
    }
    log("fit test: " + std::to_string(back) + " of " + std::to_string(g_moved.size()) + " changes put back");
    g_moved.clear();
}

bool patch(uintptr_t at, const void* src, size_t n)
{
    Moved m;
    m.at = at;
    m.old.resize(n);
    if (!copy(m.old.data(), at, n) || !write_mem(at, src, n))
        return false;
    m.mine.assign(static_cast<const uint8_t*>(src), static_cast<const uint8_t*>(src) + n);
    g_moved.push_back(std::move(m));
    return true;
}

bool blob_matches(const Blob& bl, const Box& mb)
{
    // x and y as the model's; z only by its extent (the blob's z can start from another origin)
    bool same = std::fabs((bl.hi[2] - bl.lo[2]) - mb.h()) < 0.006f;
    for (int a = 0; a < 2; ++a)
        same = same && std::fabs(bl.lo[a] - mb.lo[a]) < 0.006f && std::fabs(bl.hi[a] - mb.hi[a]) < 0.006f;
    return same;
}

// Words for positions in a box: the decode of parse_blob turned round (x, y 24-bit, z 16-bit).
uint64_t encode_word(const float* base, const float* step, const double* p)
{
    const double top[3] = {16777215.0, 16777215.0, 65535.0};
    uint32_t q[3];
    for (int k = 0; k < 3; ++k) {
        double t = step[k] > 0 ? std::round((p[k] - base[k]) / step[k]) : 0;
        q[k] = static_cast<uint32_t>(std::min(std::max(t, 0.0), top[k]));
    }
    return uint64_t(q[0] & 0xFF) | (uint64_t(q[1] & 0xFF) << 8) | (uint64_t(q[0] >> 8) << 16) |
           (uint64_t(q[1] >> 8) << 32) | (uint64_t(q[2]) << 48);
}

// Moves a blob's points by dy/dz the way Modmee's clothing shapes write (clothmesh.inc cm_words/cm_put, GPL-3.0): a box
// that holds the old and the new points, the points' words for that box, the words first, then the box.
bool move_blob(const Blob& bl, float dy, float dz, void (*log)(const std::string&))
{
    uint8_t hdr[0x80];
    if (!copy(hdr, bl.at, sizeof hdr))
        return false;
    uint32_t w0;
    std::memcpy(&w0, hdr, 4);
    if (w0 != 0x4042)
        return false;
    float base[3], step[3];
    std::memcpy(base, hdr + 0x60, 12);
    std::memcpy(step, hdr + 0x70, 12);
    std::vector<uint64_t> w(bl.n);
    if (!copy(w.data(), bl.at + 0x80, w.size() * 8))
        return false;
    std::vector<double> q(size_t(bl.n) * 3);
    double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9};
    for (uint32_t i = 0; i < bl.n; ++i) {
        const uint64_t v = w[i];
        const uint32_t qa = static_cast<uint32_t>((((v >> 16) & 0xffff) << 8) | (v & 0xff));
        const uint32_t qb = static_cast<uint32_t>((((v >> 32) & 0xffff) << 8) | ((v >> 8) & 0xff));
        const uint32_t qc = static_cast<uint32_t>(v >> 48);
        const double p[3] = {double(base[0]) + double(step[0]) * qa, double(base[1]) + double(step[1]) * qb + dy,
                             double(base[2]) + double(step[2]) * qc + dz};
        for (int k = 0; k < 3; ++k) {
            q[3 * i + k] = p[k];
            lo[k] = std::min(lo[k], p[k]);
            hi[k] = std::max(hi[k], p[k]);
        }
    }
    const double top[3] = {16777215.0, 16777215.0, 65535.0};
    float nb[3], ns[3];
    for (int k = 0; k < 3; ++k) {
        // the old box and the new points together
        const double l = std::min<double>(lo[k], base[k]),
                     h = std::max<double>(hi[k], base[k] + double(step[k]) * top[k]);
        nb[k] = static_cast<float>(l);
        ns[k] = static_cast<float>((h - l) / top[k]);
    }
    std::vector<uint64_t> nw(bl.n);
    for (uint32_t i = 0; i < bl.n; ++i)
        nw[i] = encode_word(nb, ns, &q[3 * i]);
    uint8_t box[0x1C];
    std::memcpy(box, nb, 12);
    std::memcpy(box + 12, hdr + 0x6C, 4);
    std::memcpy(box + 16, ns, 12);
    if (!patch(bl.at + 0x80, nw.data(), nw.size() * 8) || !patch(bl.at + 0x60, box, sizeof box))
        return false;
    char line[300];
    std::snprintf(line, sizeof line,
                  "fit test: blob %p (%u vertices) points moved y %.4f z %.4f; box z %.4f step %.3g -> %.4f step %.3g",
                  reinterpret_cast<void*>(bl.at), bl.n, dy, dz, base[2], step[2], nb[2], ns[2]);
    log(line);
    return true;
}

// The grill's blobs near its own models (each level of detail, two steps inside the resource memory).
std::vector<Blob> blobs_near(uintptr_t entry, const Box& box)
{
    std::vector<Blob> out;
    uintptr_t lo = 0, hi = 0, m0 = 0;
    if (!rd(entry, m0) || !reservation_of(m0, lo, hi))
        return out;
    std::unordered_set<uintptr_t> seen;
    std::vector<uint64_t> a(0x80), b(0x80);
    const auto node = [&](uintptr_t at, std::vector<uint64_t>& o) -> size_t {
        for (size_t len = 0x400; len >= 0x40; len /= 2)
            if (copy(o.data(), at, len))
                return len / 8;
        return 0;
    };
    const auto try_blob = [&](uint64_t v) {
        if ((v & 0xFFFF) || !seen.insert(v).second)
            return;
        uint32_t w0 = 0;
        Blob bl;
        if (rd(v, w0) && w0 == 0x4042 && parse_blob(v, bl) && blob_matches(bl, box))
            out.push_back(bl);
    };
    for (int l = 0; l < 3; ++l) {
        uintptr_t m = 0;
        if (!rd(entry + size_t(l) * 0x18, m) || m < lo || m >= hi)
            continue;
        const size_t na = node(m, a);
        for (size_t i = 0; i < na; ++i) {
            const uint64_t v = a[i];
            if (v < lo || v >= hi || (v & 7))
                continue;
            try_blob(v);
            if (!seen.insert(v ^ 1).second)
                continue;
            const size_t nb = node(v, b);
            for (size_t k = 0; k < nb; ++k)
                if (b[k] >= lo && b[k] < hi && !(b[k] & 7))
                    try_blob(b[k]);
        }
    }
    return out;
}

// ---- model swap test: kits whose part names a male-body grill model get the female grill model (Lucia) ----------
// Kit store (item_tables.cpp): stores at RVA 0xAB566C0, 0x30 bytes each: +0x10 records (0x58 bytes: +0 kit, +4 base
// kit, +8 part count, +0x10 parts), +0x18 group count, +0x20 groups (0xD0: 16 control bytes, 16 slots {hash, index, u32}).
// Parts 184 bytes: +0 slot, +8 model, material, two more (as in character_kits_streamed.zmt).
constexpr uint64_t kMaleGrills[] = {0x2767914AD41EAA07ull, 0x530EEF16B829CEFFull,
                                    0xA7303526CB270B70ull}; // teethaccsgrills_mr1_001/002/004
constexpr uint64_t kFemaleGrill = 0x9B29D574E588E437ull;    // teethaccsgrills_fr1_001

void fit_swap(void (*log)(const std::string&))
{
    uintptr_t stores = 0;
    if (!rd(g_image_base_for_walk + 0xAB566C0, stores) || !stores) {
        log("swap test: no kit stores");
        return;
    }
    int swapped = 0, seen = 0;
    char line[300];
    for (int st = 0; st < 4; ++st) {
        const uintptr_t store = stores + uintptr_t(st) * 0x30;
        uintptr_t records = 0, ctrl = 0;
        uint32_t groups = 0;
        uint8_t ready = 0;
        if (!rd(store + 0x28, ready) || ready != 1 || !rd(store + 0x10, records) || !rd(store + 0x18, groups) ||
            !rd(store + 0x20, ctrl) || !groups || groups > (1u << 20))
            break;
        std::vector<uint8_t> g(size_t(groups) * 0xD0);
        if (!copy(g.data(), ctrl, g.size()))
            break;
        for (uint32_t gi = 0; gi < groups; ++gi) {
            const uint8_t* grp = g.data() + size_t(gi) * 0xD0;
            for (int i = 0; i < 16; ++i) {
                if (grp[i] & 0x80)
                    continue;
                uint32_t hash, idx;
                std::memcpy(&hash, grp + 0x10 + i * 12, 4);
                std::memcpy(&idx, grp + 0x10 + i * 12 + 4, 4);
                const uintptr_t rec = records + size_t(idx) * 0x58;
                uint32_t cnt = 0;
                uintptr_t parts = 0;
                if (!rd(rec + 8, cnt) || !cnt || cnt > 16 || !rd(rec + 0x10, parts) || parts < 0x10000)
                    continue;
                for (uint32_t k = 0; k < cnt; ++k) {
                    uint64_t model = 0;
                    if (!rd(parts + size_t(k) * 184 + 8, model))
                        break;
                    if (std::find(std::begin(kMaleGrills), std::end(kMaleGrills), model) == std::end(kMaleGrills))
                        continue;
                    ++seen;
                    if (patch(parts + size_t(k) * 184 + 8, &kFemaleGrill, 8)) {
                        ++swapped;
                        if (swapped <= 40) {
                            std::snprintf(line, sizeof line,
                                          "swap test: store %d kit %08X part %u model %016llX -> female grill", st,
                                          hash, k, static_cast<unsigned long long>(model));
                            log(line);
                        }
                    }
                }
            }
        }
    }
    log("swap test: " + std::to_string(swapped) + " of " + std::to_string(seen) +
        " male grill parts got the female grill model; "
        "take the grill off and put it on again");
}

// Flatten test: every z word of the grill's blobs set to 0, so the grill is drawn flat at its lowest point. Shows
// whether the drawing reads the position words from this memory (Modmee's face shapes write the words, too).
void fit_flatten(void (*log)(const std::string&))
{
    if (g_grill_blobs.empty()) {
        log("fit test: flatten needs the grill test first (no grill blobs known)");
        return;
    }
    int done = 0;
    for (const Blob& b : g_grill_blobs) {
        uint32_t w0 = 0;
        if (!rd(b.at, w0) || w0 != 0x4042)
            continue;
        std::vector<uint64_t> w(b.n);
        if (!copy(w.data(), b.at + 0x80, w.size() * 8))
            continue;
        for (uint64_t& q : w)
            q &= 0x0000FFFFFFFFFFFFull;
        if (patch(b.at + 0x80, w.data(), w.size() * 8))
            ++done;
    }
    log("fit test: flattened " + std::to_string(done) + " grill blobs (z words 0)");
}

void fit_apply(const std::vector<Piece>& pieces, void (*log)(const std::string&))
{
    if (!g_moved.empty())
        fit_undo(log);
    struct Cand {
        uintptr_t model;
        Box b;
    };
    std::vector<Cand> c;
    for (const Piece& p : pieces) {
        Box b;
        if (p.model && model_box(p.model, b) && b.w() > 0.045f && b.w() < 0.09f && b.d() > 0.02f && b.d() < 0.09f &&
            b.h() > 0.012f && b.h() < 0.06f && std::fabs(b.cx()) < 0.01f && b.lo[2] > 1.2f)
            c.push_back({p.model, b});
    }
    char line[400];
    for (const Cand& k : c) {
        std::snprintf(line, sizeof line, "fit test: mouth-sized piece %p x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f",
                      reinterpret_cast<void*>(k.model), k.b.lo[0], k.b.hi[0], k.b.lo[1], k.b.hi[1], k.b.lo[2],
                      k.b.hi[2]);
        log(line);
    }
    if (c.size() < 2) {
        log("fit test: needs the player's own mouth piece and a grill above it - found " + std::to_string(c.size()));
        return;
    }
    const Cand* mouth = &c[0];
    const Cand* grill = &c[0];
    for (const Cand& k : c) {
        if (k.b.cz() < mouth->b.cz())
            mouth = &k;
        if (k.b.cz() > grill->b.cz())
            grill = &k;
    }
    const float dz = mouth->b.cz() - grill->b.cz(), dy = mouth->b.lo[1] - grill->b.lo[1];
    std::snprintf(line, sizeof line, "fit test: grill %p moves by y %.4f z %.4f onto the mouth piece %p",
                  reinterpret_cast<void*>(grill->model), dy, dz, reinterpret_cast<void*>(mouth->model));
    log(line);
    if (dz > -0.01f) {
        log("fit test: the grill is not above the mouth - nothing moved");
        return;
    }
    if (g_walk.state.load() == 1) {
        log("fit test: the vertex search is still running");
        return;
    }
    uintptr_t ped = 0, handler = 0, app = 0;
    if (!rd(g_image_base_for_walk + kPlayerPedRva, ped) || !rd(ped + 0x28, handler) || !rd(handler + 0x150, app)) {
        log("fit test: player appearance not readable");
        return;
    }
    // first the blobs right next to the grill's own models (fast, on this thread)
    for (const Piece& p : pieces) {
        if (p.model != grill->model)
            continue;
        const std::vector<Blob> close_by = blobs_near(p.entry, grill->b);
        std::snprintf(line, sizeof line, "fit test: %zu grill blobs next to its models", close_by.size());
        log(line);
        if (!close_by.empty()) {
            g_grill_blobs = close_by;
            for (const Blob& bl : close_by)
                move_blob(bl, dy, dz, log);
            return;
        }
    }
    g_pending_box = grill->b;
    g_pending_dz = dz;
    g_pending_dy = dy;
    g_walk_box = grill->b;
    g_walk.state.store(1);
    join_thread_within(g_walk_thread, 1000, "fit test vertex search"); // the one before has ended (state was not 1)
    g_walk_handler = handler;
    g_walk_app = app;
    g_walk_stop = false;
    g_walk_thread = CreateThread(nullptr, 0, &walk_thread, nullptr, 0, nullptr);
    if (!g_walk_thread)
        g_walk.state.store(0);
    log("fit test: vertex search started (Modmee-style walk)");
}

void walk_done(const std::vector<Piece>& pieces, void (*log)(const std::string&))
{
    char line[400];
    std::snprintf(line, sizeof line, "fit test: vertex search done in %.1f s, %zu nodes, %zu vertex blobs", g_walk.secs,
                  g_walk.nodes, g_walk.hits.size());
    log(line);
    for (const Blob& bl : g_walk.hits) {
        int piece = -1;
        for (size_t e = 0; e < pieces.size() && piece < 0; ++e) {
            Box mb;
            if (pieces[e].model && model_box(pieces[e].model, mb) && blob_matches(bl, mb))
                piece = static_cast<int>(e);
        }
        if (piece < 0)
            continue;
        std::snprintf(
            line, sizeof line,
            "fit test:   blob %p %u vertices piece %d base %.5f %.5f %.5f x %.4f..%.4f y %.4f..%.4f z %.4f..%.4f",
            reinterpret_cast<void*>(bl.at), bl.n, piece, bl.base[0], bl.base[1], bl.base[2], bl.lo[0], bl.hi[0],
            bl.lo[1], bl.hi[1], bl.lo[2], bl.hi[2]);
        log(line);
    }
    g_grill_blobs.clear();
    for (const Blob& bl : g_walk.hits) {
        if (!blob_matches(bl, g_pending_box))
            continue;
        g_grill_blobs.push_back(bl);
        move_blob(bl, g_pending_dy, g_pending_dz, log);
    }
    std::snprintf(line, sizeof line, "fit test: %zu copies of a grill blob's base/step elsewhere",
                  g_walk.copies.size());
    log(line);
    for (const WalkState::Copy& c : g_walk.copies) {
        std::string hx;
        char h[4];
        for (int i = 0; i < 48; ++i) {
            std::snprintf(h, sizeof h, "%02x", c.around[i]);
            hx += h;
            if (i % 4 == 3)
                hx += ' ';
        }
        std::snprintf(line, sizeof line, "fit test:   %s copy at %p (blob %p): %s", c.kind ? "step" : "base",
                      reinterpret_cast<void*>(c.at), reinterpret_cast<void*>(c.blob), hx.c_str());
        log(line);
        if (c.kind == 0) {
            float f[3];
            std::memcpy(f, c.around + 16, 12);
            float nb[3] = {f[0], f[1] + g_pending_dy, f[2] + g_pending_dz};
            if (patch(c.at, nb, sizeof nb))
                log("fit test:   moved this copy too");
        }
    }
    if (g_moved.empty())
        log("fit test: no vertex blob of the grill found - nothing moved");
}

std::string g_mesh_seen, g_mesh_logged;
double g_mesh_stable = 0.0;

double g_since = 0.0, g_stable = 0.0;
std::string g_seen, g_logged;
bool g_body_done = false;

} // namespace

void fit_test_request(int what) { g_fit_request.store(what); }

void skeleton_probe_tick(uintptr_t image_base, double dt, void (*log)(const std::string&))
{
    g_since += dt;
    if (!image_base || g_since < 1.0)
        return;
    const double step = g_since;
    g_since = 0.0;
    std::vector<Piece> pieces;
    const bool have_pieces = pieces_of(image_base, pieces);
    g_image_base_for_walk = image_base;
    if (g_walk.state.load() == 2) {
        if (have_pieces)
            walk_done(pieces, log);
        g_walk.state.store(0);
    }
    if (const int req = g_fit_request.exchange(0)) {
        if (req == 1 && have_pieces)
            fit_apply(pieces, log);
        else if (req == 2)
            fit_undo(log);
        else if (req == 3)
            fit_flatten(log);
        else if (req == 4)
            fit_swap(log);
    }
    if (have_pieces) {
        std::string msig;
        for (const Piece& p : pieces)
            msig += std::to_string(p.model) + ",";
        if (msig != g_mesh_seen) {
            g_mesh_seen = msig;
            g_mesh_stable = 0.0;
        } else if ((g_mesh_stable += step) >= 2.0 && msig != g_mesh_logged) {
            g_mesh_logged = msig;
            dump_meshes(pieces, log);
        }
    }
    Skel s;
    if (!open_skel(image_base, s))
        return;
    std::string sig = std::to_string(s.obj) + ":" + std::to_string(s.count);
    for (uint32_t k = 0; k < s.parts; ++k)
        sig += "," + std::to_string(s.sd[k]) + "/" + std::to_string(s.bones[k]);
    if (sig != g_seen) {
        g_seen = sig;
        g_stable = 0.0;
        return;
    }
    g_stable += step;
    if (g_stable < 2.0 || sig == g_logged) // the same parts for 2 s: dressing is done
        return;
    g_logged = sig;
    dump(s, !g_body_done, log);
    g_body_done = true;
}

void skeleton_probe_stop()
{
    g_walk_stop = true;
    join_thread_within(g_walk_thread, 2000, "fit test vertex search");
}

} // namespace extshops
