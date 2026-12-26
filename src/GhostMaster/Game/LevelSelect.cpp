// LevelSelect.cpp -- the town, where the player chooses a level: buildings that rise and fall over, group by group, and the bats that circle them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "RenderMgr.h"
#include "MiniFindpath.h"
#include "CheatMgr.h"
#include "Vector.h"
#include "geom3d.h"
#include "entity.h"
#include "BaseCamera.h"
#include "Object.h"
#include "Animator.h"
#include "ItemColour.h"
#include "FrontEndObject.h"
#include "Item.h"
#include "Label.h"
#include "Menu.h"
#include "Model3d.h"
#include "List.h"
#include "LevelSelect.h"
#include "objectmgr.h"
#include "game.h"
#include "AppTimer.h"
#include "bodyanim.h"
#include "SceneGraph.h"
#include "ItemText.h"

// The buildings: model, how it turns, and where its name stands on the screen
static scene_def_s scenes[11] = {
    { "", 0.0f, 0.0f, 0.0f, 0.0f },
    { "LOD0_15O_TRAINING", 70.0f, 0.0f, 392.9f, 343.1f },
    { "LOD0_15O_MASTERCLASS", 60.0f, 0.0f, 154.8f, 316.9f },
    { "LOD0_15O_SORORITY", 70.0f, 0.0f, 266.3f, 277.0f },
    { "LOD0_15O_FRATERNITY", 60.0f, -30.0f, 104.5f, 288.8f },
    { "LOD0_15O_SUMMONERS", 80.0f, 0.0f, 490.5f, 330.8f },
    { "LOD0_15O_MILITARYBASE", 56.0f, 0.0f, 308.2f, 304.7f },
    { "LOD0_15O_POLICESTATION", 56.0f, -30.0f, 122.0f, 337.0f },
    { "LOD0_15O_ASYLUM", 80.0f, 0.0f, 302.6f, 305.5f },
    { "LOD0_15O_YATCH", 56.0f, 30.0f, 408.5f, 398.6f },
    { "LOD0_15O_COUNTRYHOUSE", 70.0f, 0.0f, 429.0f, 272.1f }
};

// The building of each level (level_e), a number of scenes[]. It is the id of the building's label, too
static int levels[16] = { 0, 1, 2, 3, 5, 4, 6, 7, 8, 5, 9, 10, 7, 9, 4, 8 };

// Where the stick leads to from each level, beginning with LEVEL_GHOULROOM. One byte for each direction, a level or 0:
// the lowest for an angle of -90 degrees, then 90, 180 and 0
int LevelSelect::m_g_level_groups_menu_item_links[14] = {
    0x00020003, 0x01000003, 0x01020100, 0x00050000, 0x04000000, 0x09070000, 0x06000000,
    0x00000000, 0x00060000, 0x00000000, 0x00050C00, 0x0B000005, 0x00000200, 0x0B000C00
};

// The levels of each group. LEVEL_MAX ends the list
int LevelSelect::m_g_level_groups[7][5] = {
    { LEVEL_GHOULROOM, LEVEL_MAX },
    { LEVEL_MASTERCLASS, LEVEL_MAX },
    { LEVEL_HAUNTING101, LEVEL_MAX },
    { LEVEL_SUMMONERS_FOLLY, LEVEL_FRAT_BOYZ, LEVEL_MAX },
    { LEVEL_A_BARRACKS_TOO_FAR, LEVEL_CIRCUMSTANTIAL_EVIDENCE, LEVEL_FREE_WILLY_AND_BILLY, LEVEL_MAX },
    { LEVEL_GHOST_BREAKERS, LEVEL_CALAMITYVILLE_HORROR, LEVEL_WEIRD_SCEANCE, LEVEL_MAX },
    { LEVEL_CUCKOOS_NEST, LEVEL_MAX }
};
const int LevelSelect::NUM_LEVEL_GROUPS = sizeof(m_g_level_groups) / sizeof(m_g_level_groups[0]);
int LevelSelect::m_g_current_level_group = LEVEL_GROUP_VOID;
LevelSelect *LevelSelect::m_g_level_select_p = NULL;
bool LevelSelect::m_g_debounce_kludge = false;
bool LevelSelect::m_g_complete_level_cheat_enabled = false;
bool LevelSelect::m_g_complete_level_group_cheat_enabled = false;
Bat *m_bats[6][7];
int LevelSelect::m_g_last_level_group;
bool LevelSelect::m_g_levels_done_in_last_group[4];
int LevelSelect::m_g_last_levdef_done;
float LevelSelect::m_g_collapse_buildings_countdown;
bool LevelSelect::m_g_doing_prev;
bool LevelSelect::m_g_doing_next;
bool LevelSelect::m_g_add_bats_to_all_rising_buildings;
Label *LevelSelect::m_g_special_cased_building_to_rise_1_p;
Label *LevelSelect::m_g_special_cased_building_to_rise_2_p;

/*
================
LevelSelect::LevelSelect

Loads the town and shows it from the camera of this screen. level_group is LEVEL_GROUP_VOID when the game goes on with the group that it had
================
*/
LevelSelect::LevelSelect(int level_group, bool game_just_loaded, bool level_just_been_quit) : Layout(NULL)
{
    sound_mgr.stop_all_sound(0);

    m_g_level_select_p = this;
    if (level_group != LEVEL_GROUP_VOID && !g_frontend_p->get_just_loaded_game()) {
        start_new_level_group(level_group);
    }
    m_g_last_level_group = m_g_current_level_group;
    m_level_select_menu_p = NULL;
    m_buildings_rise_override = game_just_loaded;
    m_level_just_been_quit = level_just_been_quit;
    m_g_doing_next = false;
    m_g_doing_prev = false;
    if (g_panel_p) {
        g_panel_p->m_active = 0;
    }

    render_mgr.enable_drawing();
    current_floor = 1;
    game.set_level_number(LEVEL_FRONTEND);
    game.load_level();

    BaseCamera *camera_p = new BaseCamera;
    camera_p->set_name("Default Camera");
    object_mgr.add_object(camera_p);

    Vec3 fe_cam_pos(60.0f, 600.0f, -960.0f);
    camera_p->init(fe_cam_pos);
    camera_p->move_to(fe_cam_pos);
    camera_p->set_dir(0.0f, 0.0f, 1.0f);
    camera_p->set_fov(40.0f);
    camera_p->set_dir(-0.11201042f, -0.39963987f, 0.9098031f);
    camera_mgr.switch_to_camera(camera_p->get_handle());
    fly_camera_handle = camera_p->get_handle();
    camera_mgr.execute();

    for (int i = 0; i < 6; i++) {
        m_bats[i][0] = NULL;
    }
    init();

    sound_mgr.play_music_stream("map", true);
    cheat_mgr.set_fence();
    cheat_mgr.add_cheat("Complete level", "XXXX", &m_g_complete_level_cheat_enabled, NULL);
    cheat_mgr.add_cheat("Complete level group", "YYYY", &m_g_complete_level_group_cheat_enabled, NULL);
}

/*
================
LevelSelect::~LevelSelect
================
*/
LevelSelect::~LevelSelect()
{
    m_g_level_select_p = NULL;
    for (int i = 0; i < 6; i++) {
        free_bats(i);
    }
    cheat_mgr.remove_cheats();
    cheat_mgr.clear_fence();
}

/*
================
LevelSelect::init

Builds the menu of the current group anew: its buildings rise, those of the group before it fall over
================
*/
lbool LevelSelect::init()
{
    static char previous_label_text[32];
    static char next_label_text[32];

    set_area(0.0f, 0.0f, 640.0f, 480.0f);
    deactivate_all();
    if (m_level_select_menu_p) {
        remove(m_level_select_menu_p);
        m_level_select_menu_p = NULL;
    }

    m_level_select_menu_p = new Menu(NULL, false);
    m_level_select_menu_p->set_area(0.0f, 0.0f, 640.0f, 480.0f);
    m_level_select_menu_p->set_flag(MENU_NO_SCROLL | 0x1000000);
    m_level_select_menu_p->set_movement_type(0);
    add(m_level_select_menu_p);
    m_level_select_menu_p->add_action_listener(on_level_select_menu_action, NULL);
    m_level_select_menu_p->add_movement_listener(on_level_select_menu_movement);
    m_level_select_menu_p->set_focus_fx("FrontEnd");

    for (int i = 0; i < 6; i++) {
        free_bats(i);
    }

    m_buildings_to_collapse = 0;
    m_g_collapse_buildings_countdown = m_g_doing_prev || m_g_doing_next ? 0.1f : 5.0f;
    m_buildings_to_rise = 0;
    m_buildings_rise_immediately = false;
    if (!m_level_just_been_quit) {
        if (!m_buildings_rise_override) {
            if (m_g_doing_next || m_g_doing_prev
                    || (m_g_current_level_group == m_g_last_level_group && get_levels_done_in_current_group_count() == 0)) {
                add_collapsing_buildings();
            } else {
                m_buildings_rise_immediately = true;
            }
        }
    } else {
        m_buildings_rise_immediately = true;
    }
    add_rising_buildings();

    m_g_add_bats_to_all_rising_buildings = false;
    if (m_buildings_to_collapse != 0 && m_g_doing_next && m_g_current_level_group != m_g_last_level_group) {
        m_g_add_bats_to_all_rising_buildings = true;
    }

    if (m_level_just_been_quit) {
        set_focus_to_current_level();
        m_level_just_been_quit = false;
    } else if (m_buildings_rise_immediately && m_buildings_to_collapse == 0) {
        set_focus_to_next_level();
    }

    sprintf(previous_label_text, "         %s", game_text.get("TEXT_ID_BUTTON_PREVIOUS"));
    m_prev_label_p = new Label(RawText(previous_label_text), NULL);
    add(m_prev_label_p);
    m_prev_label_p->set_align_left();
    m_prev_label_p->set_pos(0.0f, 398.0f, 0.0f);
    m_prev_label_p->show(m_g_current_level_group > 2);

    sprintf(next_label_text, "%s         ", game_text.get("TEXT_ID_BUTTON_NEXT"));
    m_next_label_p = new Label(RawText(next_label_text), NULL);
    add(m_next_label_p);
    m_next_label_p->set_align_right();
    m_next_label_p->set_pos(0.0f, 398.0f, 0.0f);
    m_next_label_p->show(m_g_current_level_group != m_g_last_level_group);

    m_g_doing_prev = m_g_doing_next = false;
    return 1;
}

/*
================
LevelSelect::add_collapsing_buildings

The buildings of the group that the player comes from. They stand until the countdown is over
================
*/
void LevelSelect::add_collapsing_buildings()
{
    int collapsing_level_group = m_g_doing_prev ? m_g_current_level_group + 1 : m_g_current_level_group - 1;

    if (collapsing_level_group >= 2) {
        int level_group = collapsing_level_group;

        for (;;) {
            int *level_group_p = m_g_level_groups[level_group];
            int i = 0;                                       // our name

            while (*level_group_p != LEVEL_MAX) {
                int levdef_index = *level_group_p++;
                Model3d *model_p;
                Label *label_p = create_building_model_menu_item(levdef_index, &model_p);

                i++;
                label_p->set_flag(ITEM_NO_FOCUS);
                m_level_select_menu_p->add(label_p);
                model_p->add_action_listener(on_collapsed_building_action, NULL);
                model_p->set_rot(-90.0f, 0.0f, 0.0f);
                m_buildings_to_collapse++;

                if (m_g_doing_prev) {
                    if (level_group != m_g_last_level_group || m_g_levels_done_in_last_group[i - 1]) {
                        create_bats_around_building(model_p, 4, 1, 0);
                    }
                } else if (m_g_doing_next) {
                    create_bats_around_building(model_p, 4, 1, 0);
                } else if (level_group == m_g_last_level_group - 1 && levdef_index == m_g_last_levdef_done) {
                    create_bats_around_building(model_p, 2, 4, 1);
                } else {
                    create_bats_around_building(model_p, 4, 1, 0);
                }
            }
            if (collapsing_level_group == 2 && !m_g_doing_prev) {
                if (level_group > 1) {
                    level_group = 1;
                } else if (level_group != 0) {
                    level_group = 0;
                } else {
                    break;
                }
            } else {
                break;
            }
        }
    }
}

/*
================
LevelSelect::add_rising_buildings

The buildings of the current group. The three groups of one level each at the beginning stand together
================
*/
void LevelSelect::add_rising_buildings()
{
    bool is_special_cased_building = false;
    int level_group;

    m_g_special_cased_building_to_rise_1_p = NULL;
    m_g_special_cased_building_to_rise_2_p = NULL;
    level_group = m_g_current_level_group;
    for (;;) {
        int *level_group_p = m_g_level_groups[level_group];
        int i = 0;                                           // our name

        while (*level_group_p != LEVEL_MAX) {
            int levdef_index = *level_group_p++;
            Model3d *model_p;
            Label *label_p;
            List<Item *>::Element *elem_p;

            i++;
            elem_p = m_level_select_menu_p->get(levels[levdef_index]);
            if (elem_p) {
                m_buildings_to_rise++;
                label_p = (Label *) elem_p->Item;
                label_p->set_text(level_data[levdef_index].name_p);
                label_p->set_area_size(150.0f, 200.0f);
                model_p = (Model3d *) label_p->begin()->Item;
            } else {
                label_p = create_building_model_menu_item(levdef_index, &model_p);
                m_level_select_menu_p->add(label_p);
                if (m_buildings_rise_immediately || (is_special_cased_building && !m_g_doing_prev && !m_buildings_rise_override)) {
                    model_p->set_rot(270.0f, 0.0f, 0.0f);
                    if (m_g_current_level_group == m_g_last_level_group && levdef_index == m_g_last_levdef_done && !m_level_just_been_quit) {
                        create_bats_around_building(model_p, 2, 0, 0);
                    } else if (is_special_cased_building || m_g_current_level_group != m_g_last_level_group || m_g_levels_done_in_last_group[i - 1]) {
                        create_bats_around_building(model_p, 3, 0, 0);
                    }
                    continue;
                } else {
                    model_p->set_rot(360.0f, 0.0f, 0.0f);
                    model_p->set_end_rot(270.0f, 0.0f, 0.0f, 2.0f);
                    model_p->set_rot_wobble(true);
                    m_buildings_to_rise++;
                    if (m_buildings_to_collapse != 0) {
                        model_p->disable(true);
                    }
                }
            }

            if (m_g_doing_prev) {
                int n = (int) model_p->get_user_data();

                n |= 0x80;
                model_p->set_user_data(n);
                if (is_special_cased_building) {
                    if (level_group == 1) {
                        m_g_special_cased_building_to_rise_1_p = label_p;
                    } else {
                        m_g_special_cased_building_to_rise_2_p = label_p;
                    }
                }
            } else if (!m_g_doing_next || m_g_current_level_group == m_g_last_level_group) {
                if (is_special_cased_building || (m_buildings_rise_override
                        && (m_g_current_level_group != m_g_last_level_group || m_g_levels_done_in_last_group[i - 1]))) {
                    create_bats_around_building(model_p, 2, 0, 0);
                }
                if (m_g_current_level_group == m_g_last_level_group && m_g_levels_done_in_last_group[i - 1]) {
                    int n = (int) model_p->get_user_data();

                    n |= 0x80;
                    model_p->set_user_data(n);
                }
            }
        }

        if (level_group < 3) {
            is_special_cased_building = true;
            if (level_group > 1) {
                level_group = 1;
            } else if (level_group != 0) {
                level_group = 0;
            } else {
                break;
            }
        } else {
            break;
        }
    }
    if (!m_buildings_rise_immediately) {
        m_level_select_menu_p->remove_focus();
    }
}

/*
================
LevelSelect::create_building_model_menu_item

The label with the level's name, and in it the building's model, which out_model_pp takes
================
*/
Label *LevelSelect::create_building_model_menu_item(int leveldef_idx, Model3d **out_model_pp)
{
    scene_def_s *scene_def_p = &scenes[levels[leveldef_idx]];
    Label *label_p = new Label(levels[leveldef_idx], "", NULL);
    Model3d *model_p;

    label_p->set_flag(ITEM_NO_LAYOUT);
    label_p->set_text(level_data[leveldef_idx].name_p);
    label_p->set_area_size(150.0f, 200.0f);
    label_p->set_colour(0x00FFFFFF);
    label_p->set_focus_colour(0xFFFFFFFF);
    label_p->set_colour_anim(1.5f, 50.0f);

    model_p = create_building_model(leveldef_idx);
    *out_model_pp = model_p;

    Vec3 pos = model_p->get_pos();
    pos.x = scene_def_p->text_pos_x;
    pos.y = scene_def_p->text_pos_y;
    label_p->set_pos(pos);
    label_p->add(model_p);
    return label_p;
}

/*
================
LevelSelect::create_building_model
================
*/
Model3d *LevelSelect::create_building_model(int leveldef_idx)
{
    scene_def_s *scene_def_p = &scenes[levels[leveldef_idx]];
    Model3d *model_p = new Model3d(scene_def_p->geom_obj_name_p, NULL);

    model_p->set_flag(ITEM_NO_LAYOUT);
    model_p->set_rot_pivot_offset_z(scene_def_p->rot_pivot_offset_z);
    model_p->set_rot_axis_side_angle(scene_def_p->rot_axis_side_angle);
    model_p->set_user_data(0);
    return model_p;
}

/*
================
LevelSelect::create_bats_around_building

Seven bats, spread over the circle. The lowest seven bits of the building's user data keep their number in m_bats
================
*/
void LevelSelect::create_bats_around_building(Item *building_p, int fly_mode, int fly_mode2, int fly_mode3)
{
    int i;
    int n;

    preload_character_resources("Bat", 0);
    for (i = 0; i < 6; i++) {
        if (!m_bats[i][0]) {
            break;
        }
    }
    for (int j = 0; j < 7; j++) {
        Bat *bat_p = new Bat;

        bat_p->set_name("Bat");
        object_mgr.add_object(bat_p);
        bat_p->init(building_p->get_pos(), true, fly_mode, fly_mode2, fly_mode3);
        bat_p->set_fly_angle(j * (geom3d::TWICE_PI / 7.0f));
        m_bats[i][j] = bat_p;
    }
    n = (int) building_p->get_user_data() & ~0x7F;
    building_p->set_user_data(n | i);
}

/*
================
LevelSelect::free_bats
================
*/
void LevelSelect::free_bats(int group_num)
{
    if (m_bats[group_num][0]) {
        for (int i = 0; i < 7; i++) {
            object_mgr.remove_object(m_bats[group_num][i], __FILE__, 739, 0);
        }
        m_bats[group_num][0] = NULL;
    }
}

/*
================
LevelSelect::start_new_level_group
================
*/
void LevelSelect::start_new_level_group(int level_group)
{
    m_g_current_level_group = level_group;
    reset_levels_done_in_current_group();
    if (level_group == 0) {
        m_g_last_levdef_done = -1;
    }
    m_g_last_level_group = m_g_current_level_group;
}

/*
================
LevelSelect::reset_levels_done_in_current_group
================
*/
void LevelSelect::reset_levels_done_in_current_group()
{
    for (int i = 0; i < MAX_LEVELS_IN_GROUP; i++) {
        m_g_levels_done_in_last_group[i] = false;
    }
}

/*
================
LevelSelect::set_current_level_done
================
*/
void LevelSelect::set_current_level_done()
{
    set_level_done(game.get_level_number());
    check_levels_done_in_current_group();
}

/*
================
LevelSelect::set_level_done
================
*/
void LevelSelect::set_level_done(level_e level_number)
{
    int *level_group_p = m_g_level_groups[m_g_current_level_group];

    for (int i = 0; *level_group_p != LEVEL_MAX; i++) {      // our name
        if (*level_group_p++ == level_number) {
            m_g_levels_done_in_last_group[i] = true;
            return;
        }
    }
}

/*
================
LevelSelect::check_levels_done_in_current_group

When all of them are done, the next group begins
================
*/
void LevelSelect::check_levels_done_in_current_group()
{
    if (all_group_levels_done()) {
        if (m_g_current_level_group != NUM_LEVEL_GROUPS - 1) {
            m_g_current_level_group++;
            m_g_last_level_group = m_g_current_level_group;
            start_new_level_group(m_g_current_level_group);
        }
    }
}

/*
================
LevelSelect::all_group_levels_done
================
*/
bool LevelSelect::all_group_levels_done()
{
    bool all_group_levels_done = true;
    int *level_group_p = m_g_level_groups[m_g_current_level_group];

    for (int i = 0; all_group_levels_done && *level_group_p != LEVEL_MAX; i++) {    // our name
        all_group_levels_done = m_g_levels_done_in_last_group[i];
        level_group_p++;
    }
    return all_group_levels_done;
}

/*
================
LevelSelect::get_levels_done_in_current_group_count
================
*/
int LevelSelect::get_levels_done_in_current_group_count()
{
    int count = 0;

    for (int i = 0; i < MAX_LEVELS_IN_GROUP; i++) {
        if (m_g_levels_done_in_last_group[i]) {
            count++;
        }
    }
    return count;
}

/*
================
LevelSelect::all_levels_done
================
*/
bool LevelSelect::all_levels_done()
{
    return m_g_current_level_group == NUM_LEVEL_GROUPS - 1 && all_group_levels_done();
}

/*
================
LevelSelect::is_current_level_done
================
*/
bool LevelSelect::is_current_level_done()
{
    if (m_g_current_level_group < m_g_last_level_group) {
        return true;
    }

    int *level_group_p = m_g_level_groups[m_g_current_level_group];
    for (int i = 0; *level_group_p != LEVEL_MAX; i++) {
        if (*level_group_p++ == game.get_level_number()) {
            return m_g_levels_done_in_last_group[i];
        }
    }
    // BUG: no result when the level isn't in the group
}

/*
================
LevelSelect::set_focus_to_next_level

The first level of the group that isn't done, or its first one when all are
================
*/
void LevelSelect::set_focus_to_next_level()
{
    int i = 0;                                               // our name

    for (int *level_group_p = m_g_level_groups[m_g_current_level_group]; *level_group_p != LEVEL_MAX; level_group_p++) {
        if (!m_g_levels_done_in_last_group[i]) {
            List<Item *>::Element *elem_p = m_g_level_select_p->m_level_select_menu_p->get(levels[*level_group_p]);    // our name

            m_g_level_select_p->m_level_select_menu_p->set_focus(elem_p->Item);
            return;
        }
        i++;
    }
    List<Item *>::Element *elem_p =                          // our name
            m_g_level_select_p->m_level_select_menu_p->get(levels[m_g_level_groups[m_g_current_level_group][0]]);
    m_g_level_select_p->m_level_select_menu_p->set_focus(elem_p->Item);
}

/*
================
LevelSelect::set_focus_to_current_level

The level that was played last
================
*/
void LevelSelect::set_focus_to_current_level()
{
    for (int *level_group_p = m_g_level_groups[m_g_current_level_group]; *level_group_p != LEVEL_MAX; level_group_p++) {
        if (*level_group_p == m_g_last_levdef_done) {
            List<Item *>::Element *elem_p = m_g_level_select_p->m_level_select_menu_p->get(levels[*level_group_p]);    // our name

            m_g_level_select_p->m_level_select_menu_p->set_focus(elem_p->Item);
            return;
        }
    }
}

/*
================
LevelSelect::on_level_select_menu_action

Action 0: a level was chosen. Its number goes on as the user data. Action 3: a building has finished rising
================
*/
void LevelSelect::on_level_select_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        level_e level_number;

        if (m_g_debounce_kludge) {
            m_g_debounce_kludge = false;
            return;
        }
        level_number = convert_id_to_level_number(item_p->get_id());
        m_g_level_select_p->set_user_data(level_number);
        m_g_level_select_p->send_action_msg(0, false);
        m_g_last_levdef_done = level_number;
        m_g_level_select_p->m_prev_label_p->hide(true);
        m_g_level_select_p->m_next_label_p->hide(true);
        item_p->set_colour(0);
        item_p->set_focus_colour(0);
        item_p->set_background_colour(0);
    } else if (action == 3) {
        if (--m_g_level_select_p->m_buildings_to_rise == 0) {
            if (m_g_current_level_group != m_g_last_level_group) {
                for (List<Item *>::Element *elem_p = m_g_level_select_p->m_level_select_menu_p->begin(); elem_p->Item; elem_p = elem_p->Next) {
                    if (!elem_p->Item->test_flag(ITEM_NO_FOCUS)) {
                        m_g_level_select_p->m_level_select_menu_p->set_focus(elem_p->Item);
                        break;
                    }
                }
            } else {
                set_focus_to_next_level();
            }
        }
    }
}

/*
================
LevelSelect::on_level_select_menu_movement

The building that lies in this direction, or NULL
================
*/
Item *LevelSelect::on_level_select_menu_movement(Item *item_p, float angle)
{
    level_e level_number = convert_id_to_level_number(item_p->get_id());      // our name
    int link = m_g_level_groups_menu_item_links[level_number - 1];

    if (angle != -geom3d::HALF_PI) {
        if (angle == geom3d::HALF_PI) {
            link >>= 8;
        } else if (angle == geom3d::PI) {
            link >>= 16;
        } else if (angle == 0.0f) {
            link >>= 24;
        } else {
            return NULL;
        }
    }
    link &= 0xFF;
    if (link != 0) {
        List<Item *>::Element *elem_p = m_g_level_select_p->m_level_select_menu_p->get(levels[link]);

        if (elem_p) {
            return elem_p->Item;
        }
    }
    return NULL;
}

/*
================
LevelSelect::on_collapsed_building_action

Action 3: the building lies on the ground. Behind the last one the new buildings rise
================
*/
void LevelSelect::on_collapsed_building_action(Item *item_p, int action)
{
    if (action == 3) {
        item_p->hide(true);
        item_p->disable(true);
        item_p->remove_action_listener();
        m_g_level_select_p->free_bats((int) item_p->get_user_data() & 0x7F);
        if (--m_g_level_select_p->m_buildings_to_collapse == 0) {
            for (int *level_group_p = m_g_level_groups[m_g_current_level_group]; *level_group_p != LEVEL_MAX; level_group_p++) {
                List<Item *>::Element *elem_p = m_g_level_select_p->m_level_select_menu_p->get(levels[*level_group_p]);    // our name

                m_g_level_select_p->make_building_popup((Label *) elem_p->Item);
            }
            if (m_g_special_cased_building_to_rise_1_p) {
                m_g_level_select_p->make_building_popup(m_g_special_cased_building_to_rise_1_p);
            }
            if (m_g_special_cased_building_to_rise_2_p) {
                m_g_level_select_p->make_building_popup(m_g_special_cased_building_to_rise_2_p);
            }
        }
    }
}

/*
================
LevelSelect::make_building_popup

Lets the building rise within two seconds. Bit 0x80 of its user data asks for bats
================
*/
void LevelSelect::make_building_popup(Label *label_item_p)
{
    Item *model_item_p = label_item_p->begin()->Item;

    label_item_p->clear_flag(ITEM_NO_FOCUS);
    model_item_p->enable(true);
    model_item_p->show(true);
    model_item_p->set_rot(360.0f, 0.0f, 0.0f);
    model_item_p->set_end_rot(270.0f, 0.0f, 0.0f, 2.0f);
    model_item_p->set_rot_wobble(true);
    if (m_g_add_bats_to_all_rising_buildings || ((int) model_item_p->get_user_data() & 0x80) != 0) {
        m_g_level_select_p->create_bats_around_building(model_item_p, 2, 0, 0);
    }
}

/*
================
LevelSelect::process

Square goes back to the group before, circle to the next one. With the cheats L1 or R1, held for a second, finishes a level or the group
================
*/
bool LevelSelect::process()
{
    static float left_trigger_timer = 0.0f;
    static float right_trigger_timer = 0.0f;

    if (!Item::process()) {
        return false;
    }

    if (m_g_level_select_p->m_buildings_to_rise <= 0 && !cheat_mgr.is_entering_cheat()) {
        if (get_button_hit(BUTTON_SQUARE)) {
            if (m_g_current_level_group > 2) {
                m_g_current_level_group--;
                m_buildings_rise_override = false;
                m_g_doing_prev = true;
                init();
            }
        }
        if (get_button_hit(BUTTON_CIRCLE)) {
            if (m_g_current_level_group != m_g_last_level_group) {
                m_g_current_level_group++;
                m_buildings_rise_override = false;
                m_g_doing_next = true;
                init();
            }
        }

        if (m_g_complete_level_cheat_enabled && get_repeatable_button_down_with_analog(BUTTON_L1 | BUTTON_R1) == BUTTON_L1) {
            if (left_trigger_timer < 1.0f) {
                left_trigger_timer += app_timer.get_frametime_passed_in_seconds();
                if (left_trigger_timer > 1.0f) {
                    if (m_g_current_level_group == m_g_last_level_group) {
                        Item *item_p = m_level_select_menu_p->get_focus();    // our name

                        if (item_p && item_p->get_id() != 100) {
                            level_e level_number = convert_id_to_level_number(item_p->get_id());

                            m_g_last_levdef_done = level_number;
                            set_level_done(level_number);
                            check_levels_done_in_current_group();
                            m_buildings_rise_override = false;
                            if (all_levels_done()) {
                                m_g_last_level_group = --m_g_current_level_group;
                                m_level_just_been_quit = true;
                            }
                            init();
                        }
                    }
                }
            }
        } else {
            left_trigger_timer = 0.0f;
        }

        if (m_g_complete_level_group_cheat_enabled && get_repeatable_button_down_with_analog(BUTTON_L1 | BUTTON_R1) == BUTTON_R1) {
            if (right_trigger_timer < 1.0f) {
                right_trigger_timer += app_timer.get_frametime_passed_in_seconds();
                if (right_trigger_timer >= 1.0f) {
                    if (m_g_current_level_group == m_g_last_level_group) {
                        int *level_group_p = m_g_level_groups[m_g_current_level_group];

                        for (int i = 0; *level_group_p != LEVEL_MAX; i++) {    // our name
                            m_g_levels_done_in_last_group[i] = true;
                            level_group_p++;
                        }
                        check_levels_done_in_current_group();
                        m_buildings_rise_override = false;
                        if (all_levels_done()) {
                            m_g_last_level_group = --m_g_current_level_group;
                            m_level_just_been_quit = true;
                        }
                        init();
                    }
                }
            }
        } else {
            right_trigger_timer = 0.0f;
        }
    }

    if (m_buildings_to_collapse > 0 && m_g_collapse_buildings_countdown > 0.0f) {
        m_g_collapse_buildings_countdown -= app_timer.get_frametime_passed_in_seconds();
        if (m_g_collapse_buildings_countdown <= 0.0f) {
            for (ItemIter item_iter = m_level_select_menu_p->begin(); item_iter != m_level_select_menu_p->end(); ++item_iter) {
                ItemIter ii2 = (*item_iter)->begin();
                Item *item_p = *ii2;                         // our name

                if ((item_p->get_flags() & ITEM_DISABLED) == 0) {
                    item_p->set_end_rot(0.0f, 0.0f, 0.0f, 2.0f);
                }
            }
        }
    }
    return post_process();
}

/*
================
LevelSelect::convert_id_to_level_number

The id of a label is the number of its building. Some buildings have a level in two groups, so the current group decides
================
*/
level_e LevelSelect::convert_id_to_level_number(int id)
{
    int scenedef_index = id;
    int *level_group_p;

    if (scenedef_index == 1) {
        return LEVEL_GHOULROOM;
    }
    if (scenedef_index == 2) {
        return LEVEL_MASTERCLASS;
    }
    if (scenedef_index == 3) {
        return LEVEL_HAUNTING101;
    }
    level_group_p = m_g_level_groups[m_g_current_level_group];
    while (levels[*level_group_p] != scenedef_index) {
        level_group_p++;
    }
    return (level_e) *level_group_p;
}

/*
================
Bat::Bat
================
*/
Bat::Bat()
{
}

/*
================
Bat::init

Circles around pos. fly_mode: 1 away and up into the air, 2 comes from far away, 3 and 4 only circle. The other two follow when the bat
has circled for five seconds or the buildings fall over; 0 for none
================
*/
void Bat::init(const Vec4 &pos, bool has_sfx, int fly_mode, int fly_mode2, int fly_mode3)
{
    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);
    Entity::init("Bat", pos);

    float col_radius = 1000.0f;
    set_collision_radius(col_radius);
    load_soft_body("Bat");
    m_anim_blend = 0.05f;
    m_animates = 1;

    AnimData anim_data;
    anim_data.m_name_p = bat_anim_bank[0].filename_p;
    anim_data.m_blend_rate = 0.05f;
    anim_data.m_blend_style = BLEND_INTO;
    anim_data.m_start_frame = 0;
    new_animation(anim_data);
    animate_body();

    m_flags = has_sfx ? 1 : 0;
    m_fly_mode = fly_mode;
    m_fly_mode2 = fly_mode2;
    m_fly_mode3 = fly_mode3;
    m_fly_centre_pos = pos;
    m_fly_angle = 0.0f;
    m_fly_radius = 50.0f;
    m_swerve_angle = 0.0f;
    m_position_instantly_count = 2;
    m_circle_time = 0.0f;
    if (m_fly_mode == 2) {
        Vec3 pos2 = pos;

        pos2.z -= get_random_number(500, 1000);
        pos2.y += get_random_number(300, 700);
        set_pos(pos2);
    }
    set_scale(0.5f);
}

/*
================
Bat::~Bat
================
*/
Bat::~Bat()
{
}

/*
================
Bat::calc_fly_to_pos

The place on the circle that the bat makes for. One that comes from far away begins where it is
================
*/
Vec3 Bat::calc_fly_to_pos()
{
    if (m_position_instantly_count > 0 && m_fly_mode == 2) {
        return get_pos();
    }

    Vec3 pos = m_fly_centre_pos;
    float x = cosf(m_fly_angle) * m_fly_radius;
    float z = sinf(m_fly_angle) * m_fly_radius;
    float y = sinf(m_fly_angle * 4.0f) * 10.0f + 70.0f;
    pos.x += x;
    pos.z += z;
    pos.y += y;
    return pos;
}

/*
================
Bat::execute
================
*/
void Bat::execute()
{
    Body::execute();
    get_tracker().set_clip_code(0xFFFF);

    Vec3 pos = calc_fly_to_pos();
    if (m_position_instantly_count > 0) {
        m_position_instantly_count--;
        move_to(pos);
        return;
    }

    float time = app_timer.get_frametime_passed_in_seconds();
    if (m_fly_mode == 1) {
        m_fly_centre_pos.y += time * 600.0f;
        m_fly_centre_pos.z -= time * 800.0f;
        m_fly_radius += time * 75.0f;
        m_fly_angle += time * 6.0f;
    }

    if (!pos.nearlyEquals(get_pos(), 0.0001f)) {
        Vec3 dir = pos - get_pos();
        float vel;
        float dist = dir.normalize();                        // our name

        set_dir(dir);
        if (m_fly_mode == 2) {
            float mag = dist * 0.05f;

            dir.rotate(sinf(m_swerve_angle) * mag, Vec3(0.0f, 1.0f, 0.0f));
            m_swerve_angle += 0.0625f;
        }
        vel = 500.0f;
        if (m_fly_mode == 1) {
            vel = 1250.0f;
        }
        vel *= time;
        if (dist < vel) {
            vel = dist;
        }
        dir *= vel;

        Vec3 pos2 = get_pos();
        pos2 += dir;
        move_to(pos2);
    }

    if (m_fly_mode2 != 0) {
        m_circle_time += app_timer.get_frametime_passed_in_seconds();
        if ((m_fly_mode == 2 && m_circle_time > 5.0f) || LevelSelect::get_collapse_buildings_countdown() <= 0.0f) {
            m_fly_mode = m_fly_mode2;
            m_fly_mode2 = m_fly_mode3;
            m_fly_mode3 = 0;
        }
    }
    m_fly_angle += time;

    if (m_flags & 1) {
        if (m_fly_mode == 2) {
            if (!(m_flags & 2)) {
                sound_mgr.play_sfx(SFX_UI_BATS_IN);
                m_flags |= 2;
            }
        } else if (m_fly_mode == 1) {
            if (!(m_flags & 2)) {
                sound_mgr.play_sfx(SFX_UI_BATS_OUT);
                m_flags |= 2;
            }
        } else {
            m_flags &= ~2;
        }
    }
}

/*
================
LevelSelect::restore_data_from_memcard
================
*/
void LevelSelect::restore_data_from_memcard()
{
    memcpy(m_g_level_groups, g_user_data.m_g_level_groups, sizeof(m_g_level_groups));
    memcpy(m_g_levels_done_in_last_group, g_user_data.m_g_levels_done_in_last_group, sizeof(m_g_levels_done_in_last_group));
    m_g_current_level_group = g_user_data.m_g_current_level_group;
    m_g_last_levdef_done = g_user_data.m_g_last_levdef_done;
}

/*
================
LevelSelect::updata_memcard_data
================
*/
void LevelSelect::updata_memcard_data()
{
    g_user_data.group_data_size_in_bytes = sizeof(m_g_level_groups);
    g_user_data.groups_done_data_size_in_bytes = sizeof(m_g_levels_done_in_last_group);
    memcpy(g_user_data.m_g_level_groups, m_g_level_groups, sizeof(m_g_level_groups));
    memcpy(g_user_data.m_g_levels_done_in_last_group, m_g_levels_done_in_last_group, sizeof(m_g_levels_done_in_last_group));
    g_user_data.m_g_current_level_group = m_g_current_level_group;
    g_user_data.m_g_last_levdef_done = m_g_last_levdef_done;
}
