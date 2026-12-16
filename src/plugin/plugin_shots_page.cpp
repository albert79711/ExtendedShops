// The mod window's Screenshots page (developer=1 only, docs/screenshot-scenes.md; Nico 2026-12-16: the situations of
// the mod's screenshots made in the game at the press of a button). The scenes themselves are
// styles/kept_styles_shots.cpp; this page starts them, says which one is on and ends it.
#include "plugin/plugin_internal.hpp"

#include "ui/notify.hpp"

namespace es_plugin {

namespace {

using extshops::ShotScene;

struct SceneButton {
    const char* id;
    ShotScene scene;
    const char* label;
    const char* help;
    void (*start)();
};

// Each button closes the window first, so the scene is seen at once
constexpr SceneButton kSceneButtons[] = {
    {"shot_same", ShotScene::SameStyle, "Same style on Jason and Lucia",
     "The other character stands beside you; both get the same afro, beard, brows and lashes. For the picture of "
     "Jason and Lucia side by side.",
     [] { extshops::kept_styles_start_shot_scene(ShotScene::SameStyle); }},
    {"shot_group", ShotScene::SameStyleGroup, "Same style on Jason, Lucia and four NPCs",
     "As above, and four NPCs appear in front of you with the same styles. They stand still until the scene ends.",
     [] { extshops::kept_styles_start_shot_scene(ShotScene::SameStyleGroup); }},
    {"shot_makeup", ShotScene::Makeup, "Combined make-up",
     "An NPC lipstick, eyeshadow, eyeliner and blush at once on your character (play Lucia for the face picture). "
     "Press again for other ones.",
     [] { extshops::kept_styles_start_shot_scene(ShotScene::Makeup); }},
    {"shot_face", ShotScene::FaceTattoo, "Face tattoo and piercings",
     "An NPC tattoo of the Head & neck row and three NPC piercings of different places. Press again for other ones.",
     [] { extshops::kept_styles_start_shot_scene(ShotScene::FaceTattoo); }},
    {"shot_next", ShotScene::NextLook, "Next hairstyle and colour",
     "A random NPC hairstyle and hair colour on your character, another one at each press: for the six scene "
     "pictures. Switch character between them to mix Jason and Lucia.",
     [] { extshops::kept_styles_start_shot_scene(ShotScene::NextLook); }},
    {"shot_green", ShotScene::GreenAfro, "Green afro", "The afro with the NPC hair colour Green on your character.",
     [] { extshops::kept_styles_start_shot_scene(ShotScene::GreenAfro); }},
};

// The pose picked with left / right; played when the row is pressed
int g_pose_pick = 1;

void play_picked_pose() { extshops::kept_styles_set_shot_pose(g_pose_pick); }
void stop_pose() { extshops::kept_styles_set_shot_pose(0); }

extshops::GuiRow pose_row()
{
    extshops::GuiRow r;
    r.kind = extshops::GuiKind::Choice;
    r.id = "shot_pose";
    r.label = "Pose";
    r.value = extshops::kept_styles_shot_pose_name(g_pose_pick);
    r.help = "Left / right picks a pose of the game's own, select plays it on your character and, in the two "
             "\"Same style\" scenes, on the other character too. Moving ends it; \"None\" ends it at once.";
    return r;
}

extshops::GuiRow mouth_row()
{
    extshops::GuiRow r;
    r.kind = extshops::GuiKind::Toggle;
    r.id = "shot_mouth";
    r.label = "Mouth open";
    r.on = extshops::kept_styles_shot_mouth();
    r.help = "Your character keeps the mouth open, as at the barber's grillz tab: for grillz pictures. Off again "
             "here or with \"End the scene\".";
    return r;
}

void show_sample_message()
{
    extshops::notify(extshops::Notice::Action, "shot_sample",
                     std::string("Reloaded: version ") + kVersion + " is ready");
}

} // namespace

extshops::GuiPage shots_page()
{
    extshops::GuiPage page{"Screenshots", "Developer: the scenes of the mod's pictures, at the press of a button.", {}};
    extshops::GuiRow t;
    t.kind = extshops::GuiKind::Text;
    t.label = "A scene stays until the next one or \"End the scene\"; then both characters get their look back. "
              "Nothing is bought or saved, but end the scene before you save the game. A calm background (sky, a "
              "wall, the sea) cuts out best.";
    page.rows.push_back(t);
    page.rows.push_back(section_row("Scenes"));
    for (const SceneButton& b : kSceneButtons)
        page.rows.push_back(action_row(b.id, b.label, b.help));

    page.right_from = static_cast<int>(page.rows.size());
    page.rows.push_back(section_row("Now"));
    {
        const std::string on = extshops::kept_styles_shot_scene_name();
        extshops::GuiRow r = info_row("Scene", on.empty() ? "None" : on);
        r.focus = true;
        r.help = "What each character wears of the scene is written to logs\\shots.log.";
        page.rows.push_back(std::move(r));
    }
    page.rows.push_back(action_row("shot_end", "End the scene",
                                   "Takes the scene's styles off, gives both characters the look they had before and "
                                   "removes the NPCs it spawned."));
    page.rows.push_back(section_row("Pose and face"));
    page.rows.push_back(pose_row());
    page.rows.push_back(mouth_row());
    {
        const int on = extshops::kept_styles_shot_pose();
        extshops::GuiRow r = info_row("Pose now", on > 0 ? extshops::kept_styles_shot_pose_name(on) : "None");
        r.focus = true;
        r.help = "Expressions such as a smile are not in yet: the game's own are being searched for "
                 "([Developer] anim_probe=1, docs/screenshot-scenes.md).";
        page.rows.push_back(std::move(r));
    }
    page.rows.push_back(section_row("Menus"));
    page.rows.push_back(
        action_row("shot_message", "Show a sample message",
                   "The mod's small message window with the text it shows after a hot reload. The update popup is "
                   "on the About page, the random look panel on the Random look page."));
    return page;
}

bool shots_page_do(const extshops::GuiInput& in)
{
    for (const SceneButton& b : kSceneButtons)
        if (in.id == b.id) {
            log_line(std::string("menu window: screenshot scene ") + b.label);
            close_window_into_game(b.start);
            return true;
        }
    if (in.id == "shot_pose") {
        const int count = extshops::kept_styles_shot_pose_count();
        if (in.dir != 0) {
            g_pose_pick = (g_pose_pick + in.dir + count) % count;
            return true;
        }
        log_line(std::string("menu window: pose ") + extshops::kept_styles_shot_pose_name(g_pose_pick));
        close_window_into_game(g_pose_pick == 0 ? &stop_pose : &play_picked_pose);
        return true;
    }
    if (in.id == "shot_mouth") {
        extshops::kept_styles_set_shot_mouth(in.dir == 0 ? !extshops::kept_styles_shot_mouth() : in.dir > 0);
        return true;
    }
    if (in.id == "shot_end")
        close_window_into_game(&extshops::kept_styles_end_shot_scene);
    else if (in.id == "shot_message")
        close_window_into_game(&show_sample_message);
    else
        return false;
    return true;
}

} // namespace es_plugin
