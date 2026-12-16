// The nail salon's Toenails tab: a camera on the feet while an NPC toenail tile has the focus.
//
// The game sells only fingernails (all 111 of its nails are kit category B7F3ECA1), so the salon has no camera of
// its own for the feet: its view comes from the focused tile, which the menu writes into the player's blackboard
// (PED::_SET_PED_BLACKBOARD_HASH(player, CC31EF4A, item), shared.cs func_78577E), and every nail shows the hands.
// While that key holds an NPC toenail, the mod renders a script camera that looks at the feet of the ped wearing
// the preview; on any other tile, or once the menu is gone (the key is removed then), the salon's own view is back.
#include "styles/kept_styles_internal.hpp"
#include "game/game_call_mark.hpp"
#include "shop/virtual_items.hpp"

namespace extshops {

namespace {

constexpr uint32_t kTileKey = 0xCC31EF4Au;                     // the focused tile's item (blackboard)
constexpr uint64_t kGetBlackboardHash = 0x6816C417B7191100ull; // PED::_GET_PED_BLACKBOARD_SCRIPT_HASH(ped, key)
constexpr uint64_t kShopPedFreshMs = 15000;                    // the salon's own ped counts while seen this lately

int32_t g_toenail_cam = 0;
EntityHandle g_cam_ped{}; // the ped the camera looks at

bool is_npc_toenail(uint32_t key)
{
    const size_t i = virtual_style_index(key);
    return i != SIZE_MAX && kVirtualStyleKits[i].group == StyleGroup::Nails && kVirtualStyleKits[i].sub_page == 19;
}

uint32_t focused_tile(const vise::Host& host, EntityHandle player)
{
    vise::NativeCall c;
    c.push_handle({player.lo, player.hi});
    c.push_u32(kTileKey);
    return invoke_marked(host, "styles", kGetBlackboardHash, c) == VISE_OK ? c.return_u32() : 0;
}

bool bone_position(const vise::Host& host, EntityHandle ped, int32_t index, vise::Vec3& out)
{
    static const uint64_t world = native_of(host, "ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE");
    if (!world || index <= 0)
        return false;
    vise::NativeCall c;
    c.push_handle({ped.lo, ped.hi});
    c.push_i32(index);
    if (invoke_marked(host, "styles", world, c) != VISE_OK)
        return false;
    out = c.return_vec3();
    return out.x != 0.0f || out.y != 0.0f || out.z != 0.0f;
}

// Bones by name (joaat, as the models name them: SKEL_Head = 34C53E77), else by the classic bone tags.
int32_t foot_bone(const vise::Host& host, EntityHandle ped, bool left)
{
    static const uint64_t by_name = native_of(host, "ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME"),
                          by_tag = native_of(host, "PED::GET_PED_BONE_INDEX");
    if (by_name) {
        vise::NativeCall c;
        c.push_handle({ped.lo, ped.hi});
        c.push_u32(left ? 0x3EC3BB37u : 0xAFCE3373u); // SKEL_L_Foot / SKEL_R_Foot
        if (invoke_marked(host, "styles", by_name, c) == VISE_OK && c.return_i32() > 0)
            return c.return_i32();
    }
    if (by_tag) {
        vise::NativeCall c;
        c.push_handle({ped.lo, ped.hi});
        c.push_i32(left ? 14201 : 52301);
        if (invoke_marked(host, "styles", by_tag, c) == VISE_OK && c.return_i32() > 0)
            return c.return_i32();
    }
    return -1;
}

// Between the feet; without foot bones a little above the ground under the ped.
bool feet_of(const vise::Host& host, EntityHandle ped, vise::Vec3& out, const char*& how)
{
    vise::Vec3 l{}, r{};
    if (bone_position(host, ped, foot_bone(host, ped, true), l) &&
        bone_position(host, ped, foot_bone(host, ped, false), r)) {
        out = {(l.x + r.x) * 0.5f, (l.y + r.y) * 0.5f, (l.z + r.z) * 0.5f};
        how = "foot bones";
        return true;
    }
    how = "no foot bones, below the ped's middle";
    return offset_from_ped(host, ped, {0.0f, 0.0f, -0.9f}, out);
}

// In front of the feet and above them, looking down at the toes.
bool feet_view(const vise::Host& host, EntityHandle ped, vise::Vec3& eye, vise::Vec3& target, const char*& how)
{
    vise::Vec3 middle{}, ahead{};
    if (!feet_of(host, ped, target, how) || !offset_from_ped(host, ped, {0.0f, 0.0f, 0.0f}, middle) ||
        !offset_from_ped(host, ped, {0.0f, 1.0f, 0.0f}, ahead))
        return false;
    const float fx = ahead.x - middle.x, fy = ahead.y - middle.y;
    eye = {target.x + fx * 0.8f, target.y + fy * 0.8f, target.z + 0.55f};
    target.z += 0.03f;
    return true;
}

EntityHandle ped_of_preview(EntityHandle player)
{
    const EntityHandle own = shop_ped();
    const uint64_t alive = g_shop_ped_alive_ms.load(std::memory_order_relaxed);
    return own.valid() && alive && GetTickCount64() - alive < kShopPedFreshMs ? own : player;
}

// The shops that show their menu through a script camera put the camera into scripted scene mode first and stop
// the cinematic camera (shared.cs func_77DA8F); the salon's own view is a custom camera request (func_6FE56A).
void prepare_scripted_scene(const vise::Host& host)
{
    static const uint64_t scene = native_of(host, "CAMERA::_CAM_SET_SCRIPTED_SCENE_MODE"),
                          cinematic = native_of(host, "CAMERA::_FORCE_CINEMATIC_CAM_RENDERING");
    if (scene) {
        vise::NativeCall c;
        c.push_bool(true);
        invoke_marked(host, "styles", scene, c);
    }
    if (cinematic) {
        vise::NativeCall c;
        c.push_bool(false);
        c.push_i32(0);
        invoke_marked(host, "styles", cinematic, c);
    }
}

bool ask_bool(const vise::Host& host, uint64_t native, int32_t cam)
{
    if (!native)
        return false;
    vise::NativeCall c;
    if (cam)
        c.push_i32(cam);
    return invoke_marked(host, "styles", native, c) == VISE_OK && c.return_u32() != 0;
}

// Once, a moment after the camera went on: whether the game shows it, or which camera it shows instead.
void log_what_is_shown(const vise::Host& host, const vise::Vec3& eye)
{
    static const uint64_t rendering = native_of(host, "CAMERA::IS_CAM_RENDERING"),
                          active = native_of(host, "CAMERA::IS_CAM_ACTIVE"),
                          gameplay = native_of(host, "CAMERA::IS_GAMEPLAY_CAM_RENDERING"),
                          final_coord = native_of(host, "CAMERA::GET_FINAL_RENDERED_CAM_COORD");
    vise::Vec3 shown{};
    if (final_coord) {
        vise::NativeCall c;
        if (invoke_marked(host, "styles", final_coord, c) == VISE_OK)
            shown = c.return_vec3();
    }
    log("toenail camera: rendering %s, active %s, gameplay camera %s; shown from %.2f %.2f %.2f, ours at %.2f %.2f "
        "%.2f",
        ask_bool(host, rendering, g_toenail_cam) ? "yes" : "no", ask_bool(host, active, g_toenail_cam) ? "yes" : "no",
        ask_bool(host, gameplay, 0) ? "yes" : "no", shown.x, shown.y, shown.z, eye.x, eye.y, eye.z);
}

void toenail_cam_off(const vise::Host& host)
{
    drop_script_cam(host, g_toenail_cam, kToenailCamMark);
    g_toenail_cam = 0;
    g_cam_ped = {};
}

} // namespace

void toenail_cam_tick(const vise::Host& host, EntityHandle player, bool in_game)
{
    static bool checked = false;
    if (!checked) {
        checked = true;
        if (GetEnvironmentVariableW(kToenailCamMark, nullptr, 0)) {
            toenail_cam_off(host);
            log("toenail camera: the camera of the instance before the reload switched off");
        }
    }
    const uint32_t tile = in_game && player.valid() ? focused_tile(host, player) : 0;
    const bool want = is_npc_toenail(tile) && ms_since_last_preview() < 15 * 60 * 1000;
    if (!want) {
        if (g_toenail_cam) {
            toenail_cam_off(host);
            log("toenail camera: off (tile %08X), the salon's own view is back", tile);
        }
        return;
    }
    if (!g_toenail_cam)
        g_cam_ped = ped_of_preview(player);
    vise::Vec3 eye{}, target{};
    const char* how = "";
    if (!feet_view(host, g_cam_ped, eye, target, how))
        return;
    static uint64_t check_at = 0;
    if (g_toenail_cam) {
        aim_script_cam(host, g_toenail_cam, eye, target);
        if (check_at && GetTickCount64() >= check_at) {
            check_at = 0;
            log_what_is_shown(host, eye);
        }
        return;
    }
    prepare_scripted_scene(host);
    check_at = GetTickCount64() + 700;
    g_toenail_cam = make_script_cam(host, eye, target, 40.0f, 300, kToenailCamMark);
    if (!g_toenail_cam) {
        static bool told = false;
        if (!told)
            warn(LogArea::Styles, "STYL-W13", "toenail camera: the camera on the feet could not be made");
        told = true;
        return;
    }
    log("toenail camera: on for NPC toenail %08X, %s ped, %s (feet at %.2f %.2f %.2f)", tile,
        g_cam_ped.lo == player.lo && g_cam_ped.hi == player.hi ? "the player's" : "the salon's own", how, target.x,
        target.y, target.z);
}

} // namespace extshops
