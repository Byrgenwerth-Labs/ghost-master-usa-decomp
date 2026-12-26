// Panel.cpp -- the panel: the ghosts and people of the level with their bars and powers, the clock, the help texts and the text box

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "RenderMgr.h"
#include "List.h"
#include "Item.h"
#include "Font.h"
#include "Panel.h"
#include "BaseTextureMgr.h"
#include "FileMgr.h"
#include "Object.h"
#include "entity.h"
#include "game.h"
#include "BaseInputMgr.h"
#include "AppTimer.h"
#include "Vector.h"
#include "geom3d.h"
#include "BaseBody.h"
#include "Actor.h"
#include "LevelData.h"
#include "CameraMgr.h"

float power_angle = 28.0f;
float human_power_angle = 32.0f;
float life_recharge_rate = 0.02f;
float hand_angle = -1440.0f;
float wait_for_bong = 200.0f;
int global_scared = 0;
int global_do_a_power = 0;
int global_who_scared = 0;
int global_ghost_scared = 0;
lbool draw_panel_side = 0;
lbool last_draw_panel_side = 0;
float rclock_x = 76.0f;
float lclock_x = 564.0f;
float clock_x = 60.0f;
float clock_y = 82.0f;
float clock_scale = 0.75f;
float clock_fade = 0.0f;
float clock_fade_dir = 0.0f;
float clock_fade_rate = 24.0f;
lbool clock_back_up = 0;
float tutorial_timer = 0.1f;
int tutorial_texture_id = 0;
float hour_adjust = -1080.0f;
float offscreen_ghost_fade = 0.0f;
float offscreen_ghost_fade_dir = 0.0f;
float offscreen_human_fade = 0.0f;
float offscreen_human_fade_dir = 0.0f;
float overide_texel_x = 1.0f;
lbool deactivate_panel_control = 0;
lbool roll_on = 1;
int g_panel_deglitchifier = 0;
Panel *g_panel_p = NULL;
char *fear_names[5] = { "No Fear", "Noise", "The Dark", "Electricity", "Water" };
char *terror_names[10] = {
    "Oblivious", "Curious", "Spooked", "Scared", "Very Scared", "Traumatisied", "Horrified", "Terrories",
    "Petrified", "Insane"
};
char *belief_names[10] = {
    "Non Believer", "Devout Sceptic", "Sceptic", "Doubter", "Unsure", "Curious", "Impressionable", "Believer",
    "Convinced", "Advocate"
};
int global_max_plasm = 15;
float power_start_angle = 202.5f;
float angle_of_ghosts = 15.0f;
float angle_of_humans = 15.0f;
float power_icon_size = 0.8f;
float power_icon_start_size = 0.8f;
float power_icon_start_size2 = 0.65f;
float piss_off = 0.1f;
float power_turn_radius_rate = 0.075f;
float ELLIPSE_WIDTH_GHOST = 150.0f;
float ELLIPSE_HEIGHT_GHOST = 300.0f;
float ELLIPSE_WIDTH_HUMAN = 150.0f;
float ELLIPSE_HEIGHT_HUMAN = 300.0f;
float sprite_width = 64.0f;
float sprite_height = 64.0f;
float electric_anim = 0.0f;
float elec_anim_scale = 1.0f;
float human_x = 48.0f;
float ghost_x = -48.0f;
float human_big_x = 20.0f;
float ghost_big_x = -20.0f;
float bar_move_rate = 0.2f;
float bar_move_gap = 12.0f;
float power_bar_move_gap = 12.0f;
float circ_rad = 140.0f;
float icon_bigger_size_max2 = 0.2f;
float icon_bigger_size_min = -0.15f;
float bigger_size_max2 = 0.2f;
float bigger_size_max = 0.8f;
float bigger_size_min = -0.0f;
float bigger_size_rate = 0.15f;
float human_panel_wheel_angle = 0.0f;
float ghost_panel_wheel_angle = 0.0f;
int visual_ghost_panel_slot = 1;
int ghost_panel_slot = 1;
int human_panel_slot = 1;
int panel_on = 0;
int last_panel_on = 0;
int panel_mode = 0;
int last_panel_on_alt = 0;
panel_state_e last_ghost_mode = PS_SELECT_GHOST;
panel_state_e last_human_mode = PS_SELECT_HUMAN;
panel_state_e select_panel_mode = PS_OFF;
float ghost_ellip_width = 0.0f;
float ghost_ellip_height = 0.0f;
float human_ellip_width = 0.0f;
float human_ellip_height = 0.0f;
float off_on_speed = 0.15f;
float x_move_rate = 0.1f;
int panel_side = 0;
int blank_bk_id = 0;
int busted_id = 0;
int ring_grey_id = 0;
int cross_id = 0;
int hilight_id = 0;
int hilight_small_id = 0;
int health_bar_id = 0;
int health_empty_bar_id = 0;
int sleep_bar_id = 0;
int sleep_empty_bar_id = 0;
int resist_bar_id = 0;
int resist_empty_bar_id = 0;
int ghealth_bar_id = 0;
int ghealth_empty_bar_id = 0;
int staykold_tag_id = 0;
int darkling_tag_id = 0;
int bubble_axe_id = 0;
int bubble_book_id = 0;
int bubble_spraycan_id = 0;
int bubble_key_id = 0;
int bubble_bulb_id = 0;
int bubble_spanner_id = 0;
int bubble_toilet_roll_id = 0;
int bubble_knife_fork_id = 0;
int bubble_photo_id = 0;
int bubble_red_paper_id = 0;
int bubble_green_paper_id = 0;
int bubble_blue_paper_id = 0;
int bubble_phone_id = 0;
int bubble_blank_id = 0;
int bubble_map_id = 0;
int bubble_pizza_id = 0;
int bubble_door_id = 0;
int bubble_sleep_id = 0;
int bubble_flower_id = 0;
int bubble_leak_id = 0;
int bubble_stench_id = 0;
int bubble_enemy_detect_id = 0;
int bubble_enemy_attack_id = 0;
int bubble_enemy_shield_id = 0;
int bubble_enemy_target_id = 0;
int icon_holder_id = 0;
int hand_id = 0;
float select_down_count = 0.0f;
float select_down_max = 30.0f;
lbool goto_ghost = 0;
lbool arrows_on = 1;
float arrow_col = 0.0f;
float arrows_fade_speed = 4.0f;
lbool ghost_info_on = 1;
float ghost_info_col = 0.0f;
float ghost_info_fade_speed = 4.0f;
char panel_text[256] = "";
char panel_text_display[256] = "";
lbool panel_text_on = 0;
float panel_text_col = 0.0f;
float panel_text_fade_speed = 2.0f;
float panel_text_fade_delay = 50.0f;
float rotate_shake_rate = 2000.0f;
float rotate_shake_min = -10.0f;
float rotate_shake_max = 10.0f;
float scale_shake_rate = 1000.0f;
float scale_shake_min = 0.0f;
float scale_shake_max = 0.05f;
float x_shake_rate = 2000.0f;
float x_shake_min = -8.0f;
float x_shake_max = 8.0f;
float y_shake_rate = 1000.0f;
float y_shake_min = -15.0f;
float y_shake_max = 0.0f;
float clock_rotate_shake_rate = 2000.0f;
float clock_rotate_shake_min = -10.0f;
float clock_rotate_shake_max = 10.0f;
float clock_scale_shake_rate = 1000.0f;
float clock_scale_shake_min = 0.0f;
float clock_scale_shake_max = 0.05f;
float clock_x_shake_rate = 2000.0f;
float clock_x_shake_min = -8.0f;
float clock_x_shake_max = 8.0f;
float clock_y_shake_rate = 1000.0f;
float clock_y_shake_min = -15.0f;
float clock_y_shake_max = 0.0f;
float clock_calm = 0.0f;
float clock_calm_down_rate = 1.8f;
float calm_up_rate = 0.2f;
float calm_down_rate = 0.02f;
float calm_count_max = 70.0f;
float calm_count_reset = 400.0f;
float calm_alert_onscreen = 250.0f;
int busted_mask = 16;
int busted_x = 580;
int busted_x_width = 64;
int busted_y = 440;
float alert_x = 78.0f;
float belief_table[10] = { 3.0f, 3.5f, 4.0f, 4.5f, 5.0f, 5.5f, 6.0f, 6.5f, 7.0f };
ghost_slot_t ghosts_slot[5] = { { 0.0f } };
float health_regen_count = 0.0f;
float health_regen_limit = 20.0f;
float plasm_regen_count = 0.0f;
float plasm_regen_limit = 5.0f;
int plasm_level_regen = 3;
float move_delay = 0.0f;
float move_delay_reset = 1.0f;
float panel_text_y = 440.0f;
float gname_x = 48.0f;
float gname_y = 428.0f;
float hname_x = 300.0f;
float hname_y = 64.0f;
int plasm = 3;
int display_plasm = 3;
int max_plasm = 8;
int hours_before_midnight = 1;
float plasm_recharge = 0.0f;
float plasm_recharge_time = 20.0f;
float plasm_x = 160.0f;
float plasm_y = 440.0f;
float plasm_x1 = 160.0f;
float plasm_y1 = 440.0f;
float plasm_x2 = 320.0f;
float plasm_y2 = 64.0f;
float pscale = 1.5f;
float lan_x = -16.0f;
float lan_y = 1.0f;
int plasm_adj = 5;
float power_place_rate = 0.2f;
float a1 = 15.0f;
float a2 = 55.0f;
float a3 = 95.0f;
lbool walls_on_off = 1;
unsigned int light_plasm = 0x80608060;
unsigned int dark_plasm = 0x80205020;
unsigned int col_pulse = 16;
float col_pulse_c = 16.0f;
lbool col_pulse_dir = 0;
float col_pulse_max = 110.0f;
float col_pulse_min = 16.0f;
float col_pulse_rate = 500.0f;
float right_arrow_x = 600.0f;
float left_arrow_x = 40.0f;
float arrow_y = 436.0f;
float plasm_ax = 0.0f;
float plasm_ay = 0.0f;
float ghost_hp_x = 0.0f;
float ghost_hp_y = 0.0f;
lbool push_hard_right_done = 0;
float push_hard_right = 0.0f;
lbool push_hard_left_done = 0;
float push_hard_left = 0.0f;
float push_hard_amount = 6.0f;
Runtimeinfo Panel::m_classPanel = { "Panel", &Object::m_classObject };
ghost_t ghosts[7];
int num_humans;
int num_ghosts;
int max_ghosts;
obj_handle summoners_light_handle;
obj_handle summoners_wasp_nest;
Trap_Doors summoners_trap_doors;
lbool summoners_book_moved;
obj_handle summoners_book_handle;
int summoners_call_summoning;
int clock_id;
int big_hand_id;
int small_hand_id;
lbool g_text_box_when_paused;
int lantern_bar_tex_id[6];
int numbers_id[10];
int power_tex_ids[128];
int plasm_tex_id;
int fear_icon_ids[16];
int tutorial_anologue_id[5];
Font *panel_font_p;
int movement_type_ids[3];
arrow_t arrows[16];
panel_state_e last_select_panel_mode;
int last_panel_side;

human_t humans[24];
StaticLight staticlight;

/*
================
Panel::get_runtime_info
================
*/
Runtimeinfo *Panel::get_runtime_info() const
{
    return &m_classPanel;
}

/*
================
Panel::Panel
================
*/
Panel::Panel()
{
    m_active = 0;
    m_display_help = 0;
    g_text_box_when_paused = 0;
    hand_offset = 0.0f;
    hand_adder = 0.5f;
    m_box_text_p = m_last_box_text_p = NULL;
    set_box_text(NULL);
    set_error_text(NULL);

    for (int i = 0; i < 16; i++) {                           // our name
        arrows[i].used = 0;
        arrows[i].handle = 0;
        arrows[i].picture_id = 0;
        arrows[i].arrow_image_handle = 0;
    }
}

/*
================
Panel::~Panel
================
*/
Panel::~Panel()
{
}

/*
================
Panel::load_ghost_panel_level_resources

The faces of the ghosts that this level has
================
*/
void Panel::load_ghost_panel_level_resources()
{
    char filename[128];

    for (int i = 0; i < max_ghosts; i++) {
        sprintf(filename, "StandAloneTex\\%s.tex", ghosts[i].name);
        ghosts[i].tex_id = texture_mgr.load_texture(filename, TEXTURE_PRELOADED, false, NULL);
    }
}

/*
================
Panel::load_human_panel_level_resources

The faces of the people. One without a face of their own gets the picture that icon_name names
================
*/
void Panel::load_human_panel_level_resources()
{
    char filename[128];

    for (int i = 0; i < num_humans; i++) {
        sprintf(filename, "StandAloneTex\\%s.tex", humans[i].name);
        file_mgr.disable_read_error_check();
        humans[i].tex_id = texture_mgr.load_texture(filename, TEXTURE_PRELOADED, false, NULL);
        file_mgr.enable_read_error_check();
        if (humans[i].tex_id == texture_mgr.get_error_texture()) {
            sprintf(filename, "StandAloneTex\\%s.tex", humans[i].icon_name);
            humans[i].tex_id = texture_mgr.load_texture(filename, TEXTURE_PRELOADED, false, NULL);
        }
    }
}

/*
================
Panel::load_ghost_human_panel_level_resources
================
*/
void Panel::load_ghost_human_panel_level_resources()
{
    load_ghost_panel_level_resources();
    load_human_panel_level_resources();
}

/*
================
Panel::free_ghost_human_panel_level_resources
================
*/
void Panel::free_ghost_human_panel_level_resources()
{
    for (int i = 0; i < num_ghosts; i++) {
        texture_mgr.free_texture(ghosts[i].tex_id);
    }
    for (int i = 0; i < num_humans; i++) {
        texture_mgr.free_texture(humans[i].tex_id);
    }
}

/*
================
Panel::free_resources

All but cross_id, which load_resources loads as well
================
*/
void Panel::free_resources()
{
    texture_mgr.free_texture(lantern_bar_tex_id[0]);
    texture_mgr.free_texture(lantern_bar_tex_id[1]);
    texture_mgr.free_texture(lantern_bar_tex_id[2]);
    texture_mgr.free_texture(lantern_bar_tex_id[3]);
    texture_mgr.free_texture(lantern_bar_tex_id[4]);
    texture_mgr.free_texture(lantern_bar_tex_id[5]);
    texture_mgr.free_texture(fear_icon_ids[1]);
    texture_mgr.free_texture(fear_icon_ids[2]);
    texture_mgr.free_texture(fear_icon_ids[3]);
    texture_mgr.free_texture(fear_icon_ids[4]);
    texture_mgr.free_texture(fear_icon_ids[5]);
    texture_mgr.free_texture(plasm_tex_id);
    texture_mgr.free_texture(power_tex_ids[POWER_NONE]);
    texture_mgr.free_texture(power_tex_ids[POWER_CUT_LIGHTS]);
    texture_mgr.free_texture(power_tex_ids[POWER_SPARKS]);
    texture_mgr.free_texture(power_tex_ids[POWER_HOWL]);
    texture_mgr.free_texture(power_tex_ids[POWER_THUNDERCLAP]);
    texture_mgr.free_texture(power_tex_ids[POWER_SWARM]);
    texture_mgr.free_texture(power_tex_ids[POWER_FLOWER]);
    texture_mgr.free_texture(power_tex_ids[POWER_STRANGE]);
    texture_mgr.free_texture(power_tex_ids[POWER_BANZAI_STRANGE]);
    texture_mgr.free_texture(power_tex_ids[POWER_VINES]);
    texture_mgr.free_texture(power_tex_ids[POWER_TREMOR]);
    texture_mgr.free_texture(power_tex_ids[POWER_BLOW_FUSE]);
    texture_mgr.free_texture(power_tex_ids[POWER_LAUGHTER]);
    texture_mgr.free_texture(power_tex_ids[POWER_SWAP_PLACES]);
    texture_mgr.free_texture(power_tex_ids[POWER_MAGIC_ATTRACT]);
    texture_mgr.free_texture(power_tex_ids[POWER_STENCH]);
    texture_mgr.free_texture(power_tex_ids[POWER_LEAK]);
    texture_mgr.free_texture(power_tex_ids[POWER_FOOTSTEPS]);
    texture_mgr.free_texture(power_tex_ids[POWER_FIREBALL]);
    texture_mgr.free_texture(power_tex_ids[POWER_FROZEN_STIFF]);
    texture_mgr.free_texture(power_tex_ids[POWER_NORTH_WIND]);
    texture_mgr.free_texture(power_tex_ids[POWER_CHASE]);
    texture_mgr.free_texture(power_tex_ids[POWER_BRAINWAVE]);
    texture_mgr.free_texture(power_tex_ids[POWER_SHAPE_SHIFTER]);
    texture_mgr.free_texture(power_tex_ids[POWER_DANCE_MACABRE]);
    texture_mgr.free_texture(power_tex_ids[POWER_KINESIS]);
    texture_mgr.free_texture(power_tex_ids[POWER_CHILLOUT]);
    texture_mgr.free_texture(power_tex_ids[POWER_CHARM]);
    texture_mgr.free_texture(power_tex_ids[POWER_SWALLOWED_UP]);
    texture_mgr.free_texture(power_tex_ids[POWER_SECRET_DOOR]);
    texture_mgr.free_texture(power_tex_ids[POWER_A_DOOR_AJAR]);
    texture_mgr.free_texture(power_tex_ids[POWER_APPARITION]);
    texture_mgr.free_texture(power_tex_ids[POWER_BLACKOUT]);
    texture_mgr.free_texture(power_tex_ids[POWER_FAINT]);
    texture_mgr.free_texture(power_tex_ids[POWER_REVEAL]);
    texture_mgr.free_texture(power_tex_ids[POWER_TERROR]);
    texture_mgr.free_texture(power_tex_ids[POWER_BELIEF]);
    texture_mgr.free_texture(power_tex_ids[POWER_MOVE]);
    texture_mgr.free_texture(power_tex_ids[POWER_BENCH]);
    texture_mgr.free_texture(power_tex_ids[POWER_PLACE]);
    texture_mgr.free_texture(power_tex_ids[POWER_GOTO]);
    texture_mgr.free_texture(power_tex_ids[POWER_SLEEP]);
    texture_mgr.free_texture(hilight_id);
    texture_mgr.free_texture(hilight_small_id);
    texture_mgr.free_texture(blank_bk_id);
    texture_mgr.free_texture(busted_id);
    texture_mgr.free_texture(ring_grey_id);
    texture_mgr.free_texture(clock_id);
    texture_mgr.free_texture(big_hand_id);
    texture_mgr.free_texture(hand_id);
    texture_mgr.free_texture(small_hand_id);
    texture_mgr.free_texture(health_bar_id);
    texture_mgr.free_texture(health_empty_bar_id);
    texture_mgr.free_texture(ghealth_bar_id);
    texture_mgr.free_texture(ghealth_empty_bar_id);
    texture_mgr.free_texture(resist_bar_id);
    texture_mgr.free_texture(resist_empty_bar_id);
    texture_mgr.free_texture(sleep_bar_id);
    texture_mgr.free_texture(sleep_empty_bar_id);
    texture_mgr.free_texture(bubble_axe_id);
    texture_mgr.free_texture(bubble_bulb_id);
    texture_mgr.free_texture(bubble_book_id);
    texture_mgr.free_texture(bubble_spraycan_id);
    texture_mgr.free_texture(bubble_map_id);
    texture_mgr.free_texture(bubble_pizza_id);
    texture_mgr.free_texture(bubble_door_id);
    texture_mgr.free_texture(bubble_key_id);
    texture_mgr.free_texture(bubble_spanner_id);
    texture_mgr.free_texture(bubble_toilet_roll_id);
    texture_mgr.free_texture(bubble_knife_fork_id);
    texture_mgr.free_texture(bubble_photo_id);
    texture_mgr.free_texture(bubble_red_paper_id);
    texture_mgr.free_texture(bubble_green_paper_id);
    texture_mgr.free_texture(bubble_blue_paper_id);
    texture_mgr.free_texture(bubble_phone_id);
    texture_mgr.free_texture(bubble_flower_id);
    texture_mgr.free_texture(bubble_leak_id);
    texture_mgr.free_texture(bubble_stench_id);
    texture_mgr.free_texture(bubble_enemy_detect_id);
    texture_mgr.free_texture(bubble_enemy_target_id);
    texture_mgr.free_texture(bubble_enemy_shield_id);
    texture_mgr.free_texture(bubble_enemy_attack_id);
    texture_mgr.free_texture(bubble_blank_id);
    texture_mgr.free_texture(bubble_sleep_id);
    texture_mgr.free_texture(numbers_id[0]);
    texture_mgr.free_texture(numbers_id[1]);
    texture_mgr.free_texture(numbers_id[2]);
    texture_mgr.free_texture(numbers_id[3]);
    texture_mgr.free_texture(numbers_id[4]);
    texture_mgr.free_texture(numbers_id[5]);
    texture_mgr.free_texture(numbers_id[6]);
    texture_mgr.free_texture(numbers_id[7]);
    texture_mgr.free_texture(numbers_id[8]);
    texture_mgr.free_texture(numbers_id[9]);
    texture_mgr.free_texture(tutorial_anologue_id[0]);
    texture_mgr.free_texture(tutorial_anologue_id[1]);
    texture_mgr.free_texture(tutorial_anologue_id[2]);
    texture_mgr.free_texture(tutorial_anologue_id[3]);
    texture_mgr.free_texture(tutorial_anologue_id[4]);
    texture_mgr.free_texture(movement_type_ids[0]);
    texture_mgr.free_texture(movement_type_ids[1]);
    texture_mgr.free_texture(movement_type_ids[2]);
    texture_mgr.free_texture(icon_holder_id);
    texture_mgr.free_texture(staykold_tag_id);
    texture_mgr.free_texture(darkling_tag_id);
}

/*
================
Panel::load_resources
================
*/
void Panel::load_resources()
{
    char filename[128];
    bool stat = false;

    disable_multistream();

    sprintf(filename, "StandAloneTex\\plasma_pumpkin.tex");
    lantern_bar_tex_id[0] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\plasma_dark.tex");
    lantern_bar_tex_id[1] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\plasma_light.tex");
    lantern_bar_tex_id[2] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\plasma_dark_start.tex");
    lantern_bar_tex_id[3] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\plasma_light_start.tex");
    lantern_bar_tex_id[4] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\plasma_end.tex");
    lantern_bar_tex_id[5] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\chase.tex");
    fear_icon_ids[1] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\gremlin.tex");
    fear_icon_ids[2] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\attract.tex");
    fear_icon_ids[3] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\mind.tex");
    fear_icon_ids[4] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\resist.tex");
    fear_icon_ids[5] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\blank_grey.tex");
    plasm_tex_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\power_blank.tex");
    power_tex_ids[POWER_NONE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\cutlights_power.tex");
    power_tex_ids[POWER_CUT_LIGHTS] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\sparks_power.tex");
    power_tex_ids[POWER_SPARKS] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\howl_power.tex");
    power_tex_ids[POWER_HOWL] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\thunder_power.tex");
    power_tex_ids[POWER_THUNDERCLAP] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\swarm_power.tex");
    power_tex_ids[POWER_SWARM] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\flowerpower_power.tex");
    power_tex_ids[POWER_FLOWER] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\strange_power.tex");
    power_tex_ids[POWER_STRANGE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\strange_power.tex");
    power_tex_ids[POWER_BANZAI_STRANGE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Twistedvines_power.tex");
    power_tex_ids[POWER_VINES] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\tremor_power.tex");
    power_tex_ids[POWER_TREMOR] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Blowfuse_power.tex");
    power_tex_ids[POWER_BLOW_FUSE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Laughter_power.tex");
    power_tex_ids[POWER_LAUGHTER] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Swapplaces_power.tex");
    power_tex_ids[POWER_SWAP_PLACES] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Magicattract_power.tex");
    power_tex_ids[POWER_MAGIC_ATTRACT] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Stench_power.tex");
    power_tex_ids[POWER_STENCH] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Leak_power.tex");
    power_tex_ids[POWER_LEAK] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\footsteps_power.tex");
    power_tex_ids[POWER_FOOTSTEPS] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Fireball_power.tex");
    power_tex_ids[POWER_FIREBALL] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Frozenstiff_power.tex");
    power_tex_ids[POWER_FROZEN_STIFF] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Northwind_power.tex");
    power_tex_ids[POWER_NORTH_WIND] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Chase_power.tex");
    power_tex_ids[POWER_CHASE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\brainwave_power.tex");
    power_tex_ids[POWER_BRAINWAVE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\shapeshifter_power.tex");
    power_tex_ids[POWER_SHAPE_SHIFTER] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\dancemacabre_power.tex");
    power_tex_ids[POWER_DANCE_MACABRE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\kinesis_power.tex");
    power_tex_ids[POWER_KINESIS] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Chillout_power.tex");
    power_tex_ids[POWER_CHILLOUT] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Charm_Power.tex");
    power_tex_ids[POWER_CHARM] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Swallowedup_power.tex");
    power_tex_ids[POWER_SWALLOWED_UP] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Secret_Door_power.tex");
    power_tex_ids[POWER_SECRET_DOOR] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Adoor_ajar_power.tex");
    power_tex_ids[POWER_A_DOOR_AJAR] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Apparition_power.tex");
    power_tex_ids[POWER_APPARITION] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Blackout_power.tex");
    power_tex_ids[POWER_BLACKOUT] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\faint_power.tex");
    power_tex_ids[POWER_FAINT] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Reveal_power.tex");
    power_tex_ids[POWER_REVEAL] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\terror.tex");
    power_tex_ids[POWER_TERROR] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\belief.tex");
    power_tex_ids[POWER_BELIEF] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\move.tex");
    power_tex_ids[POWER_MOVE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bench.tex");
    power_tex_ids[POWER_BENCH] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\place.tex");
    power_tex_ids[POWER_PLACE] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\goto.tex");
    power_tex_ids[POWER_GOTO] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\sleep_power.tex");
    power_tex_ids[POWER_SLEEP] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Highlight_Ring.tex");
    hilight_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Small_Ring.tex");
    hilight_small_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Ghost_benched_disc.tex");
    blank_bk_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\cross.tex");
    busted_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\cross2.tex");
    cross_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\ghost_benched_grey.tex");
    ring_grey_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\clock.tex");
    clock_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bighand.tex");
    big_hand_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Point_Hand.tex");
    hand_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\smallhand.tex");
    small_hand_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\health_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    health_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\health_empty_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    health_empty_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\ghealth_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    ghealth_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\ghealth_empty_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    ghealth_empty_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\resist_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    resist_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\resist_empty_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    resist_empty_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\sleep_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    sleep_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\sleep_empty_bar.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    sleep_empty_bar_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_axe.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_axe_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Screwdriver_icon.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_bulb_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Book_icon.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_book_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Spraycan_icon.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_spraycan_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_zeds.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_sleep_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_map.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_map_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Bubble_Pizza.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_pizza_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Bubble_Door.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_door_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Key_icon.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_key_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_spanner.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_spanner_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_Toiletroll.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_toilet_roll_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_knifeandfork.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_knife_fork_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_photograph.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_photo_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_Pieceofpaper_red.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_red_paper_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_Pieceofpaper_green.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_green_paper_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_Pieceofpaper_blue.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_blue_paper_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_telephone.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_phone_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_flower.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_flower_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_leak.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_leak_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\bubble_stench.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_stench_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\enemy_detect.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_enemy_detect_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\enemy_target.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_enemy_target_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\enemy_shield.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_enemy_shield_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\enemy_attack.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_enemy_attack_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Bubble_blank.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    bubble_blank_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\icon_holder.tex");
    texture_mgr.add_mipmap_levels(filename, 4);
    icon_holder_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\zero.tex");
    numbers_id[0] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\one.tex");
    numbers_id[1] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\two.tex");
    numbers_id[2] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\three.tex");
    numbers_id[3] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\four.tex");
    numbers_id[4] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\five.tex");
    numbers_id[5] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\six.tex");
    numbers_id[6] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\seven.tex");
    numbers_id[7] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\eight.tex");
    numbers_id[8] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\nine.tex");
    numbers_id[9] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\left.tex");
    tutorial_anologue_id[0] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\right.tex");
    tutorial_anologue_id[1] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\up.tex");
    tutorial_anologue_id[2] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\down.tex");
    tutorial_anologue_id[3] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\top_butt.tex");
    tutorial_anologue_id[4] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\humanesque.tex");
    movement_type_ids[0] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\osmosis.tex");
    movement_type_ids[1] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\teleport.tex");
    movement_type_ids[2] = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Staykold_name.tex");
    staykold_tag_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    sprintf(filename, "StandAloneTex\\Darkling_name.tex");
    darkling_tag_id = texture_mgr.load_texture(filename, 0, stat, NULL);

    enable_multistream();
}

/*
================
Panel::destroy
================
*/
void Panel::destroy(lbool free_all_resources)
{
    free_ghost_human_panel_level_resources();
    if (free_all_resources) {
        free_resources();
    }
    m_active = 0;
    input_mgr.remove_client(m_input_handle);
    set_box_text(NULL);
    set_error_text(NULL);
}

/*
================
Panel::init

Nothing is chosen, and the clock's hand stands so many hours before midnight
================
*/
void Panel::init()
{
    set_obj_flag(OBJ_FLAG_PERMINENT);
    input_mgr.add_client(m_input_handle, ISTR_JOYPAD);
    m_active = 1;
    panel_font_p = big_font_p;
    draw_panel_side = 0;
    last_draw_panel_side = 0;
    human_panel_wheel_angle = 0.0f;
    ghost_panel_wheel_angle = 0.0f;
    visual_ghost_panel_slot = 1;
    ghost_panel_slot = 1;
    human_panel_slot = 1;
    panel_on = 0;
    last_panel_on = 0;
    last_panel_on_alt = 0;
    panel_mode = 0;
    roll_on = 1;
    clock_fade = 0.0f;
    clock_fade_dir = 0.0f;
    last_ghost_mode = PS_SELECT_GHOST;
    last_human_mode = PS_SELECT_HUMAN;
    select_panel_mode = PS_OFF;
    hand_angle = -1080.0f - hours_before_midnight * 360.0f;
    m_init_display_help = 1;
    g_panel_deglitchifier = 10;
}

/*
================
init_light_for_glowing_objects
================
*/
void init_light_for_glowing_objects()
{
    StaticLight *light_p = &staticlight;

    strcpy(light_p->m_name, "Light");
    light_p->m_flags = 2;
    light_p->m_colour.r = 255.0f;
    light_p->m_colour.g = 255.0f;
    light_p->m_colour.b = 255.0f;
    light_p->m_colour.a = 0.0f;
}

/*
================
Panel::roll_in

Takes the wheels off the screen. roll_out brings them back as they were
================
*/
void Panel::roll_in()
{
    if (panel_on) {
        undangle_ghost();
        last_select_panel_mode = select_panel_mode;
        last_panel_side = panel_side;
        select_panel_mode = PS_OFF;
        panel_on = 0;
        roll_on = 0;
    }
}

/*
================
Panel::roll_in_store_states

The same for roll_out_restore_states, which also knows whether they were there at all
================
*/
void Panel::roll_in_store_states()
{
    last_select_panel_mode = select_panel_mode;
    last_panel_side = panel_side;
    last_panel_on_alt = panel_on;
    if (panel_on) {
        if (select_panel_mode == PS_DANGLE_GHOST) {
            undangle_ghost();
            select_panel_mode = PS_SELECT_GHOST;
            last_select_panel_mode = PS_SELECT_GHOST;
        }
        select_panel_mode = PS_OFF;
        panel_on = 0;
        roll_on = 0;
    }
}

/*
================
Panel::roll_out_restore_states
================
*/
void Panel::roll_out_restore_states()
{
    select_panel_mode = last_select_panel_mode;
    panel_side = last_panel_side;
    if (!panel_on && last_panel_on_alt) {
        panel_on = 1;
        roll_on = 1;
    }
}

/*
================
trigger_appear_effect
================
*/
void trigger_appear_effect(Vec3 &pos)
{
    sound_mgr.play_sfx(SFX_HAUNTER_BIND_REJECT, 1.0f, false, pos);
    run_effect("GenAppear", pos, NULL);
}

/*
================
trigger_disappear_effect
================
*/
void trigger_disappear_effect(Vec3 &pos)
{
    sound_mgr.play_sfx(SFX_HAUNTER_BIND_REJECT, 1.0f, false, pos);
    run_effect("GenDisappear", pos, NULL);
}

/*
================
Panel::roll_out
================
*/
void Panel::roll_out()
{
    if (!panel_on) {
        undangle_ghost();
        select_panel_mode = last_select_panel_mode;
        panel_side = last_panel_side;
        panel_on = 1;
        roll_on = 1;
    }
}

float calm_regen_rate = 2.5f;
int master_class_error = -1;
lbool try_masterclass_whirlwierd_power = 0;
float witch_freak_regen_rate = 3.0f;
lbool follow_mortal = 0;

/*
================
ghost_available_check

Checks whether the ghost in this slot stands in a room that the level allows.
When it does not, puts a notice into panel_text and plays the illegal sound.
================
*/
lbool ghost_available_check(int ghost_panel_slot)
{
    Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].npc_handle);    // our name

    if (ghost_p) {
        Vec4 pos = ghost_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 10.0f;
        pos2.y -= 10.0f;
        FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name

        if (findpath_p) {
            FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);

            if (fpface) {
                zone_polygon_s *zone_poly_p = fpface->zone_poly_p;
                int room = zone_poly_p->room;
                int floor = zone_poly_p->floor;

                if (!game.objective()->room_available(floor, room)) {
                    sprintf(panel_text, "%s IS NOT AVAILABLE", ghosts[ghost_panel_slot].name);
                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                    return 0;
                }
            }
        }
    }
    return 1;
}

/*
================
deduct_life_off_ghost

Takes amount off the ghost's life. When it runs out, sends the ghost to limbo,
starts its recovery timer and leaves its power or move wheel if it is selected.
================
*/
lbool deduct_life_off_ghost(int panel_index, float amount)
{
    ghosts[panel_index].life -= amount;
    if (ghosts[panel_index].life <= 0.0f) {
        if (g_user_data.m_config.m_rumble_on_off) {
            input_mgr.set_rumble(65535.0f, 2000.0f);
        }
        ghosts[panel_index].life = 0.0f;
        ghosts[panel_index].calm = 1.0f;
        ghosts[panel_index].limbo_count = 90.0f;
        ghosts[panel_index].power_place = ghosts[panel_index].num_powers;
        limbo_ghost(panel_index);
        if (panel_index == ghost_panel_slot) {
            if (select_panel_mode == PS_DANGLE_GHOST || select_panel_mode == PS_SELECT_GHOST_POWER
                    || select_panel_mode == PS_MOVE_GHOST) {
                select_panel_mode = PS_SELECT_GHOST;
            }
        }
    }
    return 0;
}

float freaked_out_max = 65.0f;

/*
================
Panel::execute

One frame of the panel: the ghosts and people recover, the buttons choose and move ghosts and powers, the icons and wheels come to rest where
they belong. In the tutorial and the master class only what the stage allows works
================
*/
void Panel::execute()
{
    float frames;
    float seconds_passed;
    int num_display_ghosts;
    float mid;

    if (!m_active || game_paused) {
        return;
    }
    frames = app_timer.get_frames_passed();
    seconds_passed = app_timer.get_frametime_passed_in_seconds();

    plasm_regen_count += seconds_passed;
    if (plasm_regen_count > plasm_regen_limit) {
        plasm_regen_count = 0.0f;
        if (plasm < plasm_level_regen) {
            plasm++;
        }
    }

    health_regen_count += seconds_passed;
    if (game.get_level_number() != LEVEL_GHOULROOM) {
        for (int i = 0; i < num_humans; i++) {
            if (humans[i].busted) {
                if (humans[i].busted_count > 0.0f) {
                    humans[i].busted_count -= frames;
                    if (humans[i].busted_count < 0.00001f) {
                        humans[i].busted_count = 0.0f;
                    }
                }
            } else {
                float freaked_out_check = freaked_out_max < humans[i].health ? humans[i].health : freaked_out_max;

                if (humans[i].freaked_out < freaked_out_check) {
                    float calm_regen;

                    if (humans[i].witch) {
                        calm_regen = witch_freak_regen_rate;
                    } else {
                        calm_regen = (humans[i].resistance + 51.0f) / 151.0f * 2.0f;
                    }
                    humans[i].freaked_out += seconds_passed * (calm_regen * calm_regen_rate);
                    if (humans[i].freaked_out > freaked_out_check) {
                        humans[i].freaked_out = freaked_out_check;
                    }
                } else {
                    if (health_regen_count > health_regen_limit) {
                        humans[i].health += 1.0f;
                        if (humans[i].health > 100.0f) {
                            humans[i].health = 100.0f;
                        }
                    }
                }

                for (int i2 = 0; i2 < 10; i2++) {
                    if (humans[i].talk_count[i2] > 0.0f) {
                        humans[i].talk_count[i2] -= seconds_passed;
                        if (humans[i].talk_count[i2] < 0.0f) {
                            humans[i].talk_count[i2] = 0.0f;
                            humans[i].npc_talked_to_handle[i2] = 0;
                            humans[i].talking_to = -1;
                        }
                    }
                }

                if (humans[i].display_thought_bubble) {
                    Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

                    if (actor_p) {
                        if (!actor_p->is_bubble_enabled()) {
                            actor_p->bubble_enable(humans[i].thought_bubble_id, BUBBLE_BRAINWAVE, -1.0f);
                        }
                    }
                }

                // The things that the person thinks of glow, and an arrow stands over each
                if (humans[i].display_highlight) {
                    lbool change_adder = 0;

                    init_light_for_glowing_objects();
                    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
                        Sector *sector_p = g_scene_graph.m_sectors_p[s];

                        for (int si = 0; si < sector_p->m_num_objects; si++) {
                            GeometryObject &object = sector_p->m_objects_p[si];

                            if (stristr(object.m_name, humans[i].thought_bubble_glow_item) && !(object.m_flags & GEOM_HIDDEN)) {
                                if (!humans[i].display_thought_bubble_old_state) {
                                    StaticLight *light_p;

                                    if (object.m_int1 == 0) {
                                        Vec3 pos = object.m_centre;

                                        pos.y = floor_y[sector_p->m_floor] + 25.0f;
                                        for (int arrow = 0; arrow < 16; arrow++) {
                                            if (!arrows[arrow].used && arrow < num_arrows) {
                                                arrows[arrow].floor_num = sector_p->m_floor;
                                                arrows[arrow].used = 1;
                                                arrows[arrow].handle = create_arrow_object(pos, arrow);
                                                object.m_int1 = arrow;
                                                arrows[arrow].picture_id = humans[i].thought_bubble_id;
                                                setup_arrow_image(&arrows[arrow]);
                                                break;
                                            }
                                        }
                                    } else {
                                        GeomObj *arrow_p = get_arrow_object_p(arrows[object.m_int1].handle);

                                        if (arrow_p) {
                                            arrow_p->Entity::clear_flag(ENT_FLAG_ENT_HIDDEN);
                                            setup_arrow_image(&arrows[object.m_int1]);
                                        }
                                    }
                                    light_p = &staticlight;
                                    object.m_data_segment[2] = (int) light_p;
                                    object.m_centre.w = 0.0f;
                                } else {
                                    object.m_centre.w += humans[i].thought_bubble_adder;
                                    if (object.m_centre.w >= 1.0f) {
                                        change_adder = 1;
                                        object.m_centre.w = 1.0f;
                                    } else if (object.m_centre.w <= 0.0f) {
                                        change_adder = 1;
                                        object.m_centre.w = 0.0f;
                                    }
                                    if (object.has_matrix()) {
                                        update_arrow_pos(&arrows[object.m_int1],
                                                *(Vec3 *) object.m_lod_p[0]->m_meshes_p->m_matrix_p->m_elements.m_4x4[3]);
                                    }
                                    animate_arrow(&arrows[object.m_int1]);
                                }
                            }
                        }
                    }
                    if (change_adder) {
                        if (humans[i].thought_bubble_adder == 0.1f) {
                            humans[i].thought_bubble_adder = -0.1f;
                        } else {
                            humans[i].thought_bubble_adder = 0.1f;
                        }
                    }
                    if (!humans[i].display_thought_bubble_old_state) {
                        humans[i].display_thought_bubble_old_state = 1;
                    }
                } else {
                    if (humans[i].display_thought_bubble_old_state) {
                        for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
                            Sector *sector_p = g_scene_graph.m_sectors_p[s];

                            for (int si = 0; si < sector_p->m_num_objects; si++) {
                                GeometryObject &object = sector_p->m_objects_p[si];

                                if (stristr(object.m_name, humans[i].thought_bubble_glow_item)) {
                                    GeomObj *arrow_p = get_arrow_object_p(arrows[object.m_int1].handle);

                                    if (arrow_p) {
                                        arrow_p->Entity::set_flag(ENT_FLAG_ENT_HIDDEN);
                                    }
                                    arrow_image_disable(arrows[object.m_int1].arrow_image_handle);
                                    object.m_centre.w = 1.0f;
                                    object.m_data_segment[2] = 0;
                                }
                            }
                        }
                        humans[i].display_thought_bubble_old_state = 0;
                        humans[i].thought_bubble_adder = 0.1f;
                    }
                }
            }
        }
    }
    if (health_regen_count > health_regen_limit) {
        health_regen_count = 0.0f;
    }

    if (strcasecmp(panel_text, panel_text_display) != 0) {
        strcpy(panel_text_display, panel_text);
        panel_text_col = 128.0f;
        panel_text_fade_delay = 100.0f;
    }

    if (input_mgr.button_hit(m_input_handle, BUTTON_SELECT)) {
        walls_on_off ^= 1;
    }
    pscale = 1.0f;
    master_class_error = -1;
    try_masterclass_whirlwierd_power = 0;

    if (game.get_level_number() != LEVEL_GHOULROOM || (game.get_level_number() == LEVEL_GHOULROOM
            && tutorial_stage < TUTORIAL_STAGE_CONTINUE_1 && tutorial_start_time == 0.0f)) {
        if (!deactivate_panel_control) {
            // Which ghost the master class wants now: its slot when another one is chosen, -2 when the player has to wait, else -1
            if (game.get_level_number() == LEVEL_MASTERCLASS) {
                master_class_error = -1;
                if (tutorial_stage < MASTERCLASS_STAGE_3) {
                    master_class_error = -2;
                } else if (tutorial_stage < MASTERCLASS_STAGE_7) {
                    if (ghost_panel_slot != 0) {
                        master_class_error = 0;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_10) {
                    if (ghost_panel_slot != 2) {
                        master_class_error = 2;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_14) {
                    if (ghost_panel_slot != 1) {
                        master_class_error = 1;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_15) {
                    if (ghost_panel_slot != 4) {
                        master_class_error = 4;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_17) {
                    if (ghost_panel_slot != 3) {
                        master_class_error = 3;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_19) {
                    if (ghost_panel_slot != 4) {
                        master_class_error = 4;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_22) {
                    master_class_error = -2;
                } else if (tutorial_stage < MASTERCLASS_STAGE_23) {
                    if (ghost_panel_slot != 0) {
                        master_class_error = 0;
                    }
                } else if (tutorial_stage == MASTERCLASS_STAGE_23) {
                    if (sound_mgr.has_speech_finished()) {
                        if (ghost_panel_slot != 0) {
                            master_class_error = 0;
                        }
                    } else {
                        master_class_error = -2;
                    }
                } else if (tutorial_stage == MASTERCLASS_STAGE_24) {
                    if (sound_mgr.has_speech_finished()) {
                        if (ghost_panel_slot != 0) {
                            master_class_error = 0;
                        }
                    } else {
                        master_class_error = -2;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_29) {
                    if (ghost_panel_slot != 0) {
                        master_class_error = 0;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_32) {
                    master_class_error = -2;
                } else if (tutorial_stage < MASTERCLASS_STAGE_34) {
                    if (ghost_panel_slot != 0) {
                        master_class_error = 0;
                    }
                } else if (tutorial_stage < MASTERCLASS_STAGE_35) {
                    if (ghost_panel_slot != 2) {
                        master_class_error = 2;
                    }
                }

                try_masterclass_whirlwierd_power = 0;
                if (ghost_panel_slot == 4) {
                    try_masterclass_whirlwierd_power = 1;
                }
                if (tutorial_stage == MASTERCLASS_STAGE_22) {
                    try_masterclass_whirlwierd_power = 1;
                }
                if (tutorial_stage == MASTERCLASS_STAGE_25) {
                    try_masterclass_whirlwierd_power = 1;
                }
                if (tutorial_stage == MASTERCLASS_STAGE_33) {
                    try_masterclass_whirlwierd_power = 1;
                }
            }

            switch (select_panel_mode) {
                int extra_powers;

            case PS_OFF:
                if (game.get_level_number() == LEVEL_GHOULROOM) {
                    if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS) || input_mgr.button_hit(m_input_handle, BUTTON_TRIANGLE)
                            || input_mgr.button_hit(m_input_handle, BUTTON_SQUARE) || input_mgr.button_hit(m_input_handle, BUTTON_CIRCLE)) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_L1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        if (tutorial_stage == TUTORIAL_STAGE_4) {
                            tutorial_stage = TUTORIAL_STAGE_5;
                        } else {
                            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            break;
                        }
                    }
                    if (num_ghosts == 1) {
                        ghost_panel_slot = 0;
                    }
                    select_panel_mode = PS_SELECT_GHOST;
                    panel_on = 1;
                    panel_side = 0;
                    draw_panel_side = 0;
                    roll_on = 1;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_19) {
                            break;
                        }
                    }
                    select_panel_mode = PS_SELECT_HUMAN;
                    panel_on = 1;
                    panel_side = 2;
                    draw_panel_side = 1;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                break;

            case PS_SELECT_GHOST:
                if (input_mgr.button_hit(m_input_handle, BUTTON_L1) || input_mgr.button_hit(m_input_handle, BUTTON_TRIANGLE)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_21) {
                            break;
                        }
                    }
                    undangle_ghost();
                    select_panel_mode = PS_OFF;
                    panel_on = 0;
                    for (int i = 0; i < num_ghosts; i++) {
                        if (ghosts[i].calm_count < calm_count_max) {
                            ghosts[i].calm_count = 0.0f;
                        } else {
                            ghosts[i].calm_count = calm_alert_onscreen;
                        }
                    }
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_DOWN)) {
                    ghost_panel_slot++;
                    if (ghost_panel_slot > num_ghosts - 1) {
                        ghost_panel_slot = num_ghosts - 1;
                    }
                    sound_mgr.play_sfx(SFX_UI_SELECT);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_UP)) {
                    ghost_panel_slot--;
                    if (ghost_panel_slot < 0) {
                        ghost_panel_slot = 0;
                    }
                    sound_mgr.play_sfx(SFX_UI_SELECT);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_19) {
                            break;
                        }
                    }
                    last_ghost_mode = PS_SELECT_GHOST;
                    select_panel_mode = last_human_mode;
                    panel_on = 1;
                    panel_side = 2;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                    for (int i = 0; i < num_ghosts; i++) {
                        if (ghosts[i].calm_count < calm_count_max) {
                            ghosts[i].calm_count = 0.0f;
                        } else {
                            ghosts[i].calm_count = calm_alert_onscreen;
                        }
                    }
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
                    if (ghosts[ghost_panel_slot].limbo_count < 0.000001f) {
                        if (game.get_level_number() == LEVEL_GHOULROOM) {
                            if (tutorial_stage == TUTORIAL_STAGE_5) {
                                tutorial_start_time = app_timer.get_total_time();
                            }
                        }
                        if (game.get_level_number() == LEVEL_MASTERCLASS) {
                            if (master_class_error != -1) {
                                if (master_class_error == -2 || master_class_error != ghost_panel_slot) {
                                    sprintf(panel_text, "%s", game_text.get("TEXT_ID_MASTERCLASS_ERROR"));
                                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                    break;
                                }
                            }
                        }
                        select_panel_mode = PS_SELECT_GHOST_POWER;
                        if (ghosts[ghost_panel_slot].move_particle_handle) {
                            Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].npc_handle);    // our name

                            ghost_p->get_ai_p()->actor_stop_findpath();
                        }
                        sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                    } else {
                        sprintf(panel_text, "%s", game_text.get("TEXT_ID_PANEL_TEXT1"));
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                    }
                }
                draw_panel_side = 0;
                if (input_mgr.button_down(m_input_handle, BUTTON_SQUARE)) {
                    goto_ghost = 1;
                }
                break;

                case PS_SELECT_GHOST_POWER:            if (input_mgr.button_hit(m_input_handle, BUTTON_L1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS && tutorial_stage < MASTERCLASS_STAGE_21) {
                        break;
                    }
                    select_panel_mode = PS_OFF;
                    panel_on = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_TRIANGLE)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    select_panel_mode = PS_SELECT_GHOST;
                    panel_on = 1;
                    panel_side = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_19) {
                            break;
                        }
                    }
                    select_panel_mode = PS_SELECT_HUMAN;
                    panel_on = 1;
                    panel_side = 2;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }

                // Behind the powers come "move", "go to" and "limbo", or only "place"
                extra_powers = ghosts[ghost_panel_slot].npc_handle ? 3 : 1;
                if (input_mgr.button_hit(m_input_handle, BUTTON_DOWN)) {
                    ghosts[ghost_panel_slot].power_place++;
                    sound_mgr.play_sfx(SFX_UI_SELECT);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_UP)) {
                    ghosts[ghost_panel_slot].power_place--;
                    sound_mgr.play_sfx(SFX_UI_SELECT);
                }
                if (ghosts[ghost_panel_slot].power_place > ghosts[ghost_panel_slot].num_powers + extra_powers - 1) {
                    ghosts[ghost_panel_slot].power_place = ghosts[ghost_panel_slot].num_powers + extra_powers - 1;
                }
                if (ghosts[ghost_panel_slot].power_place < 0) {
                    ghosts[ghost_panel_slot].power_place = 0;
                }

                if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
                    if (ghosts[ghost_panel_slot].power_place < ghosts[ghost_panel_slot].num_powers) {
                        if (ghosts[ghost_panel_slot].npc_handle) {
                            ghost_s *ghost_p;

                            if (!ghost_available_check(ghost_panel_slot)) {
                                break;
                            }
                            if (try_masterclass_whirlwierd_power || master_class_error == -2) {
                                sprintf(panel_text, "%s", game_text.get("TEXT_ID_MASTERCLASS_ERROR"));
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                break;
                            }
                            ghost_p = &ghosts[ghost_panel_slot];
                            if (plasm < get_ghost_power(ghost_panel_slot)) {
                                sprintf(panel_text, "%s", game_text.get("TEXT_ID_PANEL_TEXT2"));
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            } else if (!ghost_p->moving) {
                                if (!ghost_p->power_p[ghost_p->power_place].can_use) {
                                    if (ghost_p->power_p[ghost_p->power_place].power_type != POWER_NONE) {
                                        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].npc_handle);

                                        if (actor_p && !actor_p->m_dangle) {
                                            if (game.get_level_number() == LEVEL_GHOULROOM) {
                                                if (tutorial_stage != TUTORIAL_STAGE_8) {
                                                    if (tutorial_stage == TUTORIAL_STAGE_9) {
                                                        humans[0].health = 40.0f;
                                                    } else if (tutorial_stage == TUTORIAL_STAGE_10) {
                                                        humans[0].health = 40.0f;
                                                    } else if (tutorial_stage == TUTORIAL_STAGE_13) {
                                                        humans[0].health = 0.0f;
                                                    } else {
                                                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                                        break;
                                                    }
                                                }
                                            }
                                            ghost_p->power_p[ghost_p->power_place].can_use = 1;
                                            ghost_p->power_p[ghost_p->power_place].timer = get_ghost_power_recharge(ghost_panel_slot);
                                            ghost_p->doing_power_time = 200.0f;
                                            actor_p->set_ai_cando_anim(
                                                    ghosts[ghost_panel_slot].power_p[ghosts[ghost_panel_slot].power_place].cando_p);
                                            if (object_mgr.get_object_ptr(ghosts[ghost_panel_slot].power_particle_handle)) {
                                                ParticleSystem *psys_p = (ParticleSystem *)        // our name
                                                        object_mgr.get_object_ptr(ghosts[ghost_panel_slot].power_particle_handle);

                                                if (psys_p) {
                                                    psys_p->delete_particles();
                                                    object_mgr.remove_object(ghosts[ghost_panel_slot].power_particle_handle, __FILE__, 2593, 0);
                                                }
                                            }
                                        } else {
                                            sprintf(panel_text, "%s", game_text.get("TEXT_ID_PANEL_TEXT3"));
                                            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                        }
                                    } else {
                                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                    }
                                } else {
                                    sprintf(panel_text, "%s", game_text.get("TEXT_ID_PANEL_TEXT3"));
                                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                }
                            } else {
                                sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT4"));
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            }
                        } else {
                            sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT5"));
                            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        }
                    } else {
                        if (ghosts[ghost_panel_slot].npc_handle == 0) {
                            if (move_delay > 0.0f) {
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                break;
                            }
                            if (game.get_level_number() == LEVEL_GHOULROOM) {
                                if (tutorial_stage == TUTORIAL_STAGE_6) {
                                    tutorial_start_time = app_timer.get_total_time();
                                } else {
                                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                    break;
                                }
                            }
                            move_delay = move_delay_reset;
                            materialise_ghost(1);
                            select_panel_mode = PS_DANGLE_GHOST;
                        } else {
                            if (ghosts[ghost_panel_slot].power_place == ghosts[ghost_panel_slot].num_powers) {
                                if (!ghost_available_check(ghost_panel_slot)) {
                                    break;
                                }
                                if (move_delay > 0.0f) {
                                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                    break;
                                }
                                if (game.get_level_number() == LEVEL_GHOULROOM) {
                                    if (tutorial_stage == TUTORIAL_STAGE_11 || tutorial_stage == TUTORIAL_WRONG_ROOM) {
                                        tutorial_stage = TUTORIAL_STAGE_12;
                                    } else {
                                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                        break;
                                    }
                                }
                                select_panel_mode = PS_MOVE_GHOST;
                                sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                            } else {
                                if (game.get_level_number() == LEVEL_GHOULROOM) {
                                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                    break;
                                }
                                if (ghosts[ghost_panel_slot].power_place == ghosts[ghost_panel_slot].num_powers + 1) {
                                    follow_mortal = 1;
                                } else {
                                    if (!ghosts[ghost_panel_slot].moving) {
                                        select_panel_mode = PS_DANGLE_GHOST;
                                        undangle_ghost();
                                        ghosts[ghost_panel_slot].limbo_count = 30.0f;
                                        ghosts[ghost_panel_slot].power_place = ghosts[ghost_panel_slot].num_powers;
                                        select_panel_mode = PS_SELECT_GHOST;
                                    } else {
                                        sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT4"));
                                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                    }
                                }
                            }
                        }
                    }
                }
                if (follow_mortal) {
                    if (input_mgr.button_down(m_input_handle, BUTTON_CROSS)) {
                        goto_ghost = 1;
                    } else {
                        follow_mortal = 0;
                    }
                }
                if (input_mgr.button_down(m_input_handle, BUTTON_SQUARE)) {
                    goto_ghost = 1;
                }
                draw_panel_side = 0;
                break;

            case PS_SELECT_HUMAN_INFO:
                if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
                    select_panel_mode = PS_OFF;
                    panel_on = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_L1)) {
                    panel_on = 1;
                    select_panel_mode = PS_SELECT_GHOST;
                    panel_side = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_TRIANGLE)) {
                    select_panel_mode = PS_SELECT_HUMAN;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_21) {
                            sprintf(panel_text, "%s", game_text.get("TEXT_ID_MASTERCLASS_ERROR"));
                            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            break;
                        }
                    }
                    follow_mortal = 1;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (follow_mortal) {
                    if (input_mgr.button_down(m_input_handle, BUTTON_CROSS)) {
                        goto_ghost = 1;
                    } else {
                        follow_mortal = 0;
                    }
                }
                draw_panel_side = 1;
                if (input_mgr.button_down(m_input_handle, BUTTON_SQUARE)) {
                    goto_ghost = 1;
                }
                break;

            case PS_SELECT_HUMAN:
                if (input_mgr.button_hit(m_input_handle, BUTTON_R1) || input_mgr.button_hit(m_input_handle, BUTTON_TRIANGLE)) {
                    select_panel_mode = PS_OFF;
                    panel_on = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_L1)) {
                    panel_on = 1;
                    select_panel_mode = PS_SELECT_GHOST;
                    panel_side = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_DOWN)) {
                    human_panel_slot++;
                    if (human_panel_slot > num_humans - 1) {
                        human_panel_slot = num_humans - 1;
                    }
                    sound_mgr.play_sfx(SFX_UI_SELECT);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_UP)) {
                    human_panel_slot--;
                    if (human_panel_slot < 0) {
                        human_panel_slot = 0;
                    }
                    sound_mgr.play_sfx(SFX_UI_SELECT);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_25) {
                            if (human_panel_slot == 1) {
                                sprintf(panel_text, "%s", game_text.get("TEXT_ID_MASTERCLASS_ERROR"));
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                break;
                            }
                        }
                        if (tutorial_stage >= MASTERCLASS_STAGE_34) {
                            if (human_panel_slot == 0 || human_panel_slot == 2) {
                                sprintf(panel_text, "%s", game_text.get("TEXT_ID_MASTERCLASS_ERROR"));
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                break;
                            }
                        }
                    }
                    if (!humans[human_panel_slot].busted) {
                        follow_mortal = 0;
                        select_panel_mode = PS_SELECT_HUMAN_INFO;
                        sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                    } else {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                    }
                }
                draw_panel_side = 1;
                if (input_mgr.button_down(m_input_handle, BUTTON_SQUARE)) {
                    goto_ghost = 1;
                }
                break;

            case PS_MOVE_GHOST:
                if (input_mgr.button_hit(m_input_handle, BUTTON_L1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS && tutorial_stage < MASTERCLASS_STAGE_21) {
                        break;
                    }
                    select_panel_mode = PS_SELECT_GHOST;
                    panel_on = 1;
                    panel_side = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                    remove_ghost_cursor(-1);
                    break;
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_19) {
                            break;
                        }
                    }
                    select_panel_mode = PS_SELECT_HUMAN;
                    panel_side = 2;
                    panel_on = 1;
                    draw_panel_side = 1;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                    remove_ghost_cursor(-1);
                    break;
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_TRIANGLE)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    select_panel_mode = PS_SELECT_GHOST_POWER;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                    remove_ghost_cursor(-1);
                    break;
                }

                {
                    if (!ghost_available_check(ghost_panel_slot)) {
                        select_panel_mode = PS_SELECT_GHOST_POWER;
                        remove_ghost_cursor(-1);
                        break;
                    }

                    Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].npc_handle);
                    Vec4 pos = cursor_pos;
                    Vec4 pos2 = pos;
                    Vec4 intersection;
                    int local_room;
                    int local_floor = -1;
                    lbool red_override = 0;

                    pos.y += 10.0f;
                    pos2.y -= floor_y[1] - floor_y[0];
                    FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name

                    if (findpath_p) {
                        FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);

                        if (fpface) {
                            zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

                            if (zone_poly_p) {
                                local_room = zone_poly_p->room;
                                local_floor = zone_poly_p->floor;
                                if (game.get_level_number() == LEVEL_GHOULROOM) {
                                    char sector_name[16];

                                    strcpy(sector_name, get_sector_from_floor_and_room(local_floor, local_room)->get_name());
                                    if (stristr(sector_name, "SEC_1_03")) {
                                        red_override = 1;
                                    }
                                }
                            }
                        }
                    }
                    if (local_floor != current_floor) {
                        red_override = 1;
                    }
                    if (fetter_focus_p && !red_override) {
                        ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection);
                        intersection.y += 1.0f;
                        trigger_ghost_cursor((Vec3 &) cursor_pos, (Vec3 &) intersection, 1);
                    } else {
                        ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection);
                        Vec3 ghost_pos = ghost_p->get_pos();
                        trigger_ghost_cursor((Vec3 &) cursor_pos, (Vec3 &) cursor_pos, 0);
                    }

                    if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
                        move_delay = move_delay_reset;
                        if (!fetter_focus_p) {
                            sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT6"));
                            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            break;
                        }
                        if (ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)) {
                            zone_polygon_s *zone_poly_p =
                                    ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
                            int room;
                            int floor;

                            room = zone_poly_p->room;
                            floor = zone_poly_p->floor;
                            if (game.get_level_number() == LEVEL_GHOULROOM) {
                                char sector_name[16];
                                strcpy(sector_name, get_sector_from_floor_and_room(floor, room)->get_name());
                                if (stristr(sector_name, "SEC_1_03")) {
                                    sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT6"));
                                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                    break;
                                }
                            }
                            if (!game.objective()->room_available(floor, room) || floor != current_floor) {
                                sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT6"));
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                break;
                            }
                            if (ghosts[ghost_panel_slot].cursor_moveto_handle) {
                                object_mgr.remove_object(ghosts[ghost_panel_slot].cursor_moveto_handle, __FILE__, 3145, 0);
                            }
                            remove_ghost_cursor(ghost_panel_slot);
                            ghost_p->set_render_body(false);
                            ghosts[ghost_panel_slot].dest_room =
                                    ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p->room;

                            // The ghost goes there as a ray of light with a trail
                            if (ghosts[ghost_panel_slot].move_particle_handle == 0) {
                                LightRay *lr_p = new LightRay;
                                DynamicLight *light_p;
                                Entity *trail_p;                 // our name

                                lr_p->set_name("LightRay");
                                object_mgr.add_object(lr_p);
                                lr_p->init((Vec3 &) pos, 64, LIGHTRAY_B_GHOST_MOVE);
                                ghosts[ghost_panel_slot].move_particle_handle = lr_p->get_handle();
                                trigger_appear_effect((Vec3 &) ghost_p->get_rendered_centre());
                                trail_p = (Entity *) object_mgr.get_object_ptr(run_effect("LightTrail", ghost_p->get_pos(), NULL));
                                if (trail_p) {
                                    lr_p->add_child_entity(*trail_p);
                                }

                                Vec4 colour3(32.0f, 32.0f, 128.0f, 1.0f);
                                light_p = new DynamicLight;
                                light_p->set_name("Light");
                                object_mgr.add_object(light_p);
                                light_p->init(0, (Vec4 &) ghost_p->get_pos(), 180.0f, colour3, 0);
                                lr_p->add_child_entity(*light_p);
                                ghost_p->set_bar_drawing(0);
                            }
                            ghost_p->get_ai_p()->actor_set_waypoint_target(intersection, 1.0f);
                            ghost_p->get_ai_p()->m_start_ai_findpath = 1;
                            if (game.get_level_number() == LEVEL_GHOULROOM && tutorial_stage == TUTORIAL_STAGE_12) {
                                tutorial_stage = TUTORIAL_CHECK_ROOM;
                            }
                            select_panel_mode = PS_SELECT_GHOST_POWER;
                            ghosts[ghost_panel_slot].moving = 1;
                        } else {
                            sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT6"));
                            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        }
                    }
                    if (input_mgr.button_down(m_input_handle, BUTTON_SQUARE)) {
                        goto_ghost = 1;
                    }
                }
                break;

            case PS_DANGLE_GHOST:
                if (input_mgr.button_hit(m_input_handle, BUTTON_L1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS && tutorial_stage < MASTERCLASS_STAGE_21) {
                        break;
                    }
                    undangle_ghost();
                    select_panel_mode = PS_OFF;
                    panel_on = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_19) {
                            break;
                        }
                    }
                    undangle_ghost();
                    select_panel_mode = PS_SELECT_HUMAN;
                    panel_on = 1;
                    panel_side = 2;
                    draw_panel_side = 1;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_TRIANGLE)) {
                    if (game.get_level_number() == LEVEL_GHOULROOM) {
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                        break;
                    }
                    undangle_ghost();
                    select_panel_mode = PS_SELECT_GHOST_POWER;
                    panel_on = 1;
                    panel_side = 0;
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
                if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
                    Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].npc_handle);
                    Vec4 pos = ghost_p->get_pos();
                    Vec4 pos2 = pos;
                    Vec4 intersection;

                    pos.y += 10.0f;
                    pos2.y -= ghost_place_distance;
                    if (fetter_focus_p) {
                        zone_polygon_s *zone_poly_p =
                                ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
                        int room;
                        int floor;
                        room = zone_poly_p->room;
                        floor = zone_poly_p->floor;
                        if (game.get_level_number() == LEVEL_GHOULROOM) {
                            char sector_name[16];

                            strcpy(sector_name, get_sector_from_floor_and_room(floor, room)->get_name());
                            if (stristr(sector_name, "SEC_1_03")) {
                                sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT7"));
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                                break;
                            }
                            if (tutorial_stage == TUTORIAL_STAGE_7) {
                                tutorial_start_time = app_timer.get_total_time();
                            }
                        }
                        if (!game.objective()->room_available(floor, room)) {
                            sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT7"));
                            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            break;
                        }
                        ghost_p->m_dangle = 2;
                        select_panel_mode = PS_SELECT_GHOST_POWER;
                        panel_on = 1;
                        panel_side = 0;
                        sound_mgr.play_sfx(SFX_UI_SCOREUP_2);

                        Vec3 ps_pos = pos;
                        ps_pos.y += ghosts[ghost_panel_slot].dangle_y_offset;
                        run_effect("HandDisAppear", ps_pos, NULL);
                        sound_mgr.play_sfx(SFX_HAUNTER_BIND_REJECT, 1.0f, false, ps_pos);
                        if (g_user_data.m_config.m_rumble_on_off) {
                            input_mgr.set_rumble(10.0f, 1.0f);
                        }
                        ghosts[ghost_panel_slot].power_place = 0;
                    } else {
                        sprintf(panel_text, "%s %s", ghosts[ghost_panel_slot].name, game_text.get("TEXT_ID_PANEL_TEXT7"));
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                    }
                }
                if (input_mgr.button_down(m_input_handle, BUTTON_SQUARE)) {
                    goto_ghost = 1;
                }
                break;
            }
        }
    }

    if (strcasecmp(panel_text, panel_text_display) != 0) {
        strcpy(panel_text_display, panel_text);
        panel_text_col = 128.0f;
        panel_text_fade_delay = 100.0f;
    }

    // The wheel of the faces
    num_display_ghosts = 5;
    if (game.get_level_number() == LEVEL_GHOULROOM) {
        num_display_ghosts = 1;
    }
    for (int i = 0; i < num_display_ghosts; i++) {
        if (i == ghost_panel_slot) {
            ghosts_slot[i].bar_pos = -ghost_panel_wheel_angle + i * angle_of_ghosts;
            ghosts_slot[i].face_size += (bigger_size_max - ghosts_slot[i].face_size) * (bigger_size_rate * frames);
            if (ghosts_slot[i].face_size > bigger_size_max) {
                ghosts_slot[i].face_size = bigger_size_max;
            }
        } else {
            if (i < ghost_panel_slot) {
                ghosts_slot[i].bar_pos = -ghost_panel_wheel_angle + i * angle_of_ghosts - bar_move_gap;
            } else {
                ghosts_slot[i].bar_pos = -ghost_panel_wheel_angle + i * angle_of_ghosts + bar_move_gap;
            }
            ghosts_slot[i].face_size += (bigger_size_min - ghosts_slot[i].face_size) * (bigger_size_rate * frames);
            if (ghosts_slot[i].face_size < bigger_size_min) {
                ghosts_slot[i].face_size = bigger_size_min;
            }
        }
        ghosts_slot[i].old_bar_pos += (ghosts_slot[i].bar_pos - ghosts_slot[i].old_bar_pos) * (bar_move_rate * frames);
    }

    for (int i = 0; i < num_ghosts; i++) {
        lbool calm;

        if (ghosts[i].move_particle_handle) {
            Npc *npc_p = (Npc *) object_mgr.get_object_ptr(ghosts[i].npc_handle);    // our name
            Vec3 pos = npc_p->get_pos();
            LightRay *lr_p;

            pos.y += 30.0f;
            lr_p = (LightRay *) object_mgr.get_object_ptr(ghosts[i].move_particle_handle);
            if (lr_p) {
                Npc *npc_p = (Npc *) object_mgr.get_object_ptr(ghosts[i].npc_handle);    // our name

                if (npc_p) {
                    npc_p->m_moving = 1;
                }
                lr_p->teleport(pos);
            }
            if (ghosts[i].particle_handle) {
                Object *object_p = object_mgr.get_object_ptr(ghosts[i].particle_handle);    // our name

                if (object_p) {
                    object_mgr.remove_object(ghosts[i].particle_handle, __FILE__, 3434, 0);
                }
                ghosts[i].particle_handle = 0;
            }
        } else {
            Npc *npc_p = (Npc *) object_mgr.get_object_ptr(ghosts[i].npc_handle);    // our name

            if (npc_p) {
                npc_p->m_moving = 0;
            }
            if (ghosts[i].particle_handle) {
                Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[i].npc_handle);
                Entity *entity_p = (Entity *) object_mgr.get_object_ptr(ghosts[i].particle_handle);

                if (ghost_p) {
                    if (entity_p) {
                        Vec3 limb_pos;

                        if (strcmp(ghosts[i].attached_particle_effect_limb, "") != 0) {
                            limb_pos = *(Vec3 *) ghost_p->m_skeleton_matrix_p[ghost_p->find_limb(
                                    ghosts[i].attached_particle_effect_limb)].m_elements.m_4x4[3];
                        } else {
                            limb_pos = ghost_p->get_pos();
                        }
                        entity_p->teleport(limb_pos);
                    }
                } else {
                    if (entity_p) {
                        object_mgr.remove_object(ghosts[i].particle_handle, __FILE__, 3472, 0);
                    }
                    ghosts[i].particle_handle = 0;
                }
            }
        }

        if (ghosts[i].npc_handle == 0) {
            ghosts[i].life += frames * life_recharge_rate;
            if (ghosts[i].life > 100.0f) {
                ghosts[i].life = 100.0f;
            }
        }

        for (int i2 = 0; i2 < ghosts[i].num_powers; i2++) {
            if (i2 == ghosts[i].power_place) {
                ghosts[i].power_p[i2].icon_size += (icon_bigger_size_max2 - ghosts[i].power_p[i2].icon_size) * (bigger_size_rate * frames);
                if (ghosts[i].power_p[i2].icon_size > icon_bigger_size_max2) {
                    ghosts[i].power_p[i2].icon_size = icon_bigger_size_max2;
                }
            } else {
                ghosts[i].power_p[i2].icon_size += (icon_bigger_size_min - ghosts[i].power_p[i2].icon_size) * (bigger_size_rate * frames);
                if (ghosts[i].power_p[i2].icon_size < icon_bigger_size_min) {
                    ghosts[i].power_p[i2].icon_size = icon_bigger_size_min;
                }
            }
            if (ghosts[i].power_p[i2].timer > 0.0f) {
                ghosts[i].power_p[i2].timer -= app_timer.get_frametime_passed_in_seconds();
                if (ghosts[i].power_p[i2].timer < 0.0f) {
                    ghosts[i].power_p[i2].timer = 0.0f;
                    ghosts[i].power_p[i2].can_use = 0;
                }
            }
            ghosts[i].old_power_turn_radius +=
                    (ghosts[i].power_turn_radius - ghosts[i].old_power_turn_radius) * (power_turn_radius_rate * frames);
        }

        if (ghosts[i].num_powers == ghosts[i].power_place) {
            ghosts[i].move_icon_size += (icon_bigger_size_max2 - ghosts[i].move_icon_size) * (bigger_size_rate * frames);
            if (ghosts[i].move_icon_size > icon_bigger_size_max2) {
                ghosts[i].move_icon_size = icon_bigger_size_max2;
            }
        } else {
            ghosts[i].move_icon_size += (icon_bigger_size_min - ghosts[i].move_icon_size) * (bigger_size_rate * frames);
            if (ghosts[i].move_icon_size < icon_bigger_size_min) {
                ghosts[i].move_icon_size = icon_bigger_size_min;
            }
        }
        if (ghosts[i].num_powers + 1 == ghosts[i].power_place) {
            ghosts[i].goto_icon_size += (icon_bigger_size_max2 - ghosts[i].goto_icon_size) * (bigger_size_rate * frames);
            if (ghosts[i].goto_icon_size > icon_bigger_size_max2) {
                ghosts[i].goto_icon_size = icon_bigger_size_max2;
            }
        } else {
            ghosts[i].goto_icon_size += (icon_bigger_size_min - ghosts[i].goto_icon_size) * (bigger_size_rate * frames);
            if (ghosts[i].goto_icon_size < icon_bigger_size_min) {
                ghosts[i].goto_icon_size = icon_bigger_size_min;
            }
        }
        if (ghosts[i].num_powers + 2 == ghosts[i].power_place) {
            ghosts[i].bench_icon_size += (icon_bigger_size_max2 - ghosts[i].bench_icon_size) * (bigger_size_rate * frames);
            if (ghosts[i].bench_icon_size > icon_bigger_size_max2) {
                ghosts[i].bench_icon_size = icon_bigger_size_max2;
            }
        } else {
            ghosts[i].bench_icon_size += (icon_bigger_size_min - ghosts[i].bench_icon_size) * (bigger_size_rate * frames);
            if (ghosts[i].bench_icon_size < icon_bigger_size_min) {
                ghosts[i].bench_icon_size = icon_bigger_size_min;
            }
        }

        // The "calm" alert is switched off: calm is 0 on every way through here, but the code that shows the alert is still there
        if (game.get_level_number() == LEVEL_GHOULROOM && ghosts[i].npc_handle) {    // guess: everything behind "get_level_number()"
            calm = 0;
        } else {
            calm = 0;
        }
        ghosts[i].calm_count += frames;
        if (ghosts[i].calm_count < calm_count_max) {
            if (ghosts[i].near_human) {
                if (select_panel_mode == PS_OFF || select_panel_mode == PS_SELECT_GHOST || select_panel_mode == PS_SELECT_HUMAN_INFO
                        || select_panel_mode == PS_SELECT_HUMAN) {
                    if (ghosts[i].npc_handle) {    // guess: the whole condition
                        calm = 0;
                    } else {
                        calm = 0;
                    }
                    ghosts[i].calm_count = 0.0f;
                } else {
                    if (ghost_panel_slot == i) {
                        calm = 0;
                        ghosts[i].calm_count = 0.0f;
                    } else {
                        calm = 0;
                        ghosts[i].calm_count = 0.0f;
                    }
                }
            } else {
                calm = 0;
                ghosts[i].calm_count = 0.0f;
            }
        } else {
            calm = 0;
            if (ghosts[i].calm_count > calm_count_reset) {
                ghosts[i].calm_count = 0.0f;
            }
        }
        if (calm) {
            if (ghosts[i].offscreen_x_pos == 0.0f) {
                float wx = alert_x;

                wx -= busted_x_width;
                for (int i2 = 0; i2 < num_ghosts; i2++) {
                    if (ghosts[i2].calm_count > 0.0f && ghosts[i2].calm_count < calm_alert_onscreen) {
                        wx += busted_x_width;
                    }
                }
                ghosts[i].offscreen_x_pos = wx;
            }
            ghosts[i].calm += frames * calm_up_rate;
            if (ghosts[i].calm > 1.0f) {
                ghosts[i].calm = 1.0f;
            }
        } else {
            ghosts[i].calm -= frames * calm_down_rate;
            if (ghosts[i].calm < 0.0f) {
                ghosts[i].calm = 0.0f;
            }
        }
    }

    switch (select_panel_mode) {
    case PS_OFF:
        offscreen_ghost_fade_dir = clock_fade_rate;
        offscreen_human_fade_dir = clock_fade_rate;
        break;
    case PS_SELECT_HUMAN_INFO:
    case PS_SELECT_HUMAN:
        offscreen_ghost_fade_dir = clock_fade_rate;
        offscreen_human_fade_dir = -clock_fade_rate;
        break;

    case PS_SELECT_GHOST:
    case PS_SELECT_GHOST_POWER:
    case PS_MOVE_GHOST:
    case PS_DANGLE_GHOST:
        offscreen_ghost_fade_dir = -clock_fade_rate;
        offscreen_human_fade_dir = clock_fade_rate;
        break;
    }
    offscreen_ghost_fade += offscreen_ghost_fade_dir;
    if (offscreen_ghost_fade > 128.0f) {
        offscreen_ghost_fade = 128.0f;
    } else if (offscreen_ghost_fade < 0.0f) {
        offscreen_ghost_fade = 0.0f;
    }
    offscreen_human_fade += offscreen_human_fade_dir;
    if (offscreen_human_fade > 128.0f) {
        offscreen_human_fade = 128.0f;
    } else if (offscreen_human_fade < 0.0f) {
        offscreen_human_fade = 0.0f;
    }

    if (global_scared > 0) {
        global_scared--;
    }
    if (global_do_a_power > 0) {
        global_do_a_power--;
    }

    mid = col_pulse_max - col_pulse_min;
    mid += sinf(app_timer.get_total_time() * col_pulse_rate * geom3d::PI / 180.0f) * (mid * 0.5f);
    col_pulse_c = mid;
    col_pulse = (unsigned int) mid;

    m_display_help = 0;
    if (input_mgr.button_down(m_input_handle, BUTTON_CIRCLE)) {
        if (game.get_level_number() != LEVEL_GHOULROOM && panel_on) {
            if (game.get_level_number() == LEVEL_MASTERCLASS) {
                if (tutorial_stage >= MASTERCLASS_STAGE_2c) {
                    m_display_help = 1;
                }
            } else {
                m_display_help = 1;
            }
        }
    }

    if (input_mgr.button_hit(m_input_handle, BUTTON_START) && input_mgr.button_hit(m_input_handle, BUTTON_SELECT)) {
        if (!dbg_skip_level) {
            dbg_skip_level = 1;
        }
    }
    if (move_delay > 0.0f) {
        move_delay -= seconds_passed;
        if (move_delay < 0.0f) {
            move_delay = 0.0f;
        }
    }
    if (strcasecmp(g_cheat_name, "LFC") == 0) {
        plasm = max_plasm;
    }
}

float where_here = 0.0f;
float arc_draw = 93.5f;
float timer_rad = 20.0f;
unsigned int test_colour = 0x80808080;
float max_sizer = 0.1f;
float fonty_height = 14.0f;
float fonty_width = 11.0f;
float x_button_x_offset = -10.0f;
float x_button_y_offset = 6.0f;
float x_button_width = 2.0f;
float test_amount = 0.0f;
float power_text_rad = 0.0f;
float power_text_x_add = 20.0f;
float power_text_y_add = -6.0f;
float power_text_x_add_h = 24.0f;
float power_text_y_add_h = -5.0f;
float where_x = 0.0f;
float where_x2 = 0.0f;
float bottom_face_y = 0.0f;
float human_name_offset = 24.0f;
float new_number_width = 8.0f;
float humans_start_rad = 65.0f;
float ghost_type_offset_x = 50.0f;
float ghost_type_offset_y = -22.0f;
float ghost_type_scale = 0.6f;
float ghost_move_type_offset_x = -50.0f;
float ghost_move_type_offset_y = -22.0f;
float health_bar_offset = 76.0f;
float resist_bar_offset = 92.0f;
float health_bar_scale = 0.85f;
float movement_type_pos = -90.0f;
unsigned int faded_power_col = 0x40404040;
unsigned int power_faded_power_selected = 0x40808080;
unsigned int power_faded_ghost_not_selected = 0x40808080;
float human_panel_bub_off_x = 30.0f;
float human_panel_bub_off_y = -40.0f;
float human_panel_bub_scale = 1.0f;

/*
================
Panel::display_panel_face

Draws one face of the ghosts' or the humans' wheel at the given angle: the ring, the picture, the bars and the
countdown of a ghost in limbo. Around the chosen ghost stand its powers, around the chosen human the fears.
================
*/
void Panel::display_panel_face(int tex_id, float angle, float center_x, float ellipse_width, float ellipse_height, float off_scale, bool ghost,
        int index)
{
    float frames = app_timer.get_frames_passed();
    float center_y = 240.0f;
    float pos_x;
    float pos_y;
    float rads = angle * geom3d::PI / 180.0f;
    float new_size;
    float new_ellipse_width;
    float new_ellipse_height;
    float new_x;
    float new_y;
    unsigned int colour;
    unsigned int ring_colour;
    float rotate;
    float real_scale;
    float bar_scale;

    // A bigger face moves further to the middle of the screen
    if (ghost) {
        new_size = ghosts_slot[index].face_size;
        new_ellipse_width = ellipse_width + -ghost_big_x * new_size;
        new_ellipse_height = ellipse_height + -ghost_big_x * new_size;
    } else {
        new_size = humans[index].face_size;
        new_ellipse_width = ellipse_width + human_big_x * new_size;
        new_ellipse_height = ellipse_height + human_big_x * new_size;
    }
    pos_x = center_x + cosf(rads) * new_ellipse_width;
    pos_y = center_y + sinf(rads) * new_ellipse_height;

    if (ghost) {
        if (index == ghost_panel_slot && panel_side < 2) {
            // guess: how far the powers still have to turn
            float turn = ghosts[index].power_turn_radius - ghosts[index].power_place * power_angle;    // our name, never read

            switch (select_panel_mode) {
            case PS_SELECT_GHOST:
            case PS_SELECT_GHOST_POWER:
                ghosts[index].power_turn_radius = 180.0f - ghosts[index].power_place * power_angle;
                break;
            }
        }
    } else {
        if (index == human_panel_slot && panel_side >= 2) {
            char fear_msg[64];                                // never used
            // guess: how far the fears still have to turn
            float turn = humans[index].power_turn_radius - humans[index].fear_place * human_power_angle;    // our name, never read

            switch (select_panel_mode) {
            case PS_SELECT_HUMAN_INFO:
            case PS_SELECT_HUMAN:
                humans[index].power_turn_radius = humans[index].num_fears * human_power_angle;
                break;
            }
        }
    }

    // The colours of the face and of its ring; the chosen one shows its powers
    if (ghost) {
        if (ghosts[index].limbo_count > 0.0f) {
            colour = 0x40808080;
        } else {
            if (ghost_panel_slot == index && !draw_panel_side) {
                int extra_powers;

                // The hand that points at a power moves to and fro
                hand_offset += hand_adder;
                if (hand_offset > 20.0f) {
                    hand_offset = 20.0f;
                    hand_adder = -0.5f;
                } else if (hand_offset < 0.0f) {
                    hand_offset = 0.0f;
                    hand_adder = 0.5f;
                }

                // A ghost in the house can also be moved, sent and put on the bench, the others only placed
                if (ghosts[index].npc_handle && select_panel_mode != PS_DANGLE_GHOST) {
                    extra_powers = 3;
                } else {
                    extra_powers = 1;
                }

                for (int i2 = 0; i2 < ghosts[index].num_powers + extra_powers; i2++) {
                    unsigned int col;
                    float *bar_pos_p;
                    float *old_bar_pos_p;

                    if (i2 < ghosts[index].num_powers) {
                        bar_pos_p = &ghosts[index].power_p[i2].bar_pos;
                        old_bar_pos_p = &ghosts[index].power_p[i2].old_bar_pos;
                    } else {
                        bar_pos_p = &ghosts[index].extra_bar_pos[i2 - ghosts[index].num_powers];
                        old_bar_pos_p = &ghosts[index].extra_old_bar_pos[i2 - ghosts[index].num_powers];
                    }

                    // The chosen power has more room around it
                    if (i2 == ghosts[index].power_place) {
                        *bar_pos_p = ghosts[index].old_power_turn_radius + i2 * power_angle;
                    } else {
                        if (i2 < ghosts[index].power_place) {
                            *bar_pos_p = ghosts[index].old_power_turn_radius + i2 * power_angle - power_bar_move_gap;
                        } else {
                            *bar_pos_p = ghosts[index].old_power_turn_radius + i2 * power_angle + power_bar_move_gap;
                        }
                    }
                    *old_bar_pos_p += (*bar_pos_p - *old_bar_pos_p) * (bar_move_rate * frames);

                    if (i2 < ghosts[index].num_powers) {
                        lbool hand_displayed = false;
                        float new_power_icon_size;

                        if (i2 == ghosts[index].power_place && select_panel_mode >= PS_SELECT_GHOST_POWER) {
                            float new_power_icon_size;
                            int hi_colour;

                            power_icon_size = power_icon_start_size + ghosts[index].power_p[i2].icon_size;
                            new_power_icon_size = power_icon_start_size2 + ghosts[index].power_p[i2].icon_size * piss_off;
                            new_x = pos_x + cosf(ghosts[index].power_p[i2].old_bar_pos * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                            new_y = pos_y + sinf(ghosts[index].power_p[i2].old_bar_pos * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);

                            if (plasm < get_ghost_power_index(index, i2) || ghosts[index].power_p[i2].can_use || !ghosts[index].npc_handle
                                    || try_masterclass_whirlwierd_power || master_class_error == -2) {
                                hi_colour = col_pulse << 24 | 0x0000C0;
                            } else {
                                hi_colour = col_pulse << 24 | 0x00C000;
                            }
                            draw_panel_sprite(hilight_small_id, new_x, new_y, power_icon_size, hi_colour, 0.1f, 0, 0.0f);

                            // the tutorial's hand points at it
                            if ((i2 == 0 && roll_on && (ghosts[index].hand_flags & HAND_POWER_1))
                                    || (i2 == 1 && roll_on && (ghosts[index].hand_flags & HAND_POWER_2))
                                    || (i2 == 2 && roll_on && (ghosts[index].hand_flags & HAND_POWER_3))
                                    || (i2 == 3 && roll_on && (ghosts[index].hand_flags & HAND_POWER_4))) {
                                draw_panel_sprite(hand_id, new_x + 70.0f + hand_offset, new_y, 1.0f, 0x80808080, 0.1f, 0, 0.0f);
                                hand_displayed = true;
                            }
                        }

                        power_icon_size = power_icon_start_size + ghosts[index].power_p[i2].icon_size;
                        new_power_icon_size = power_icon_start_size2 + ghosts[index].power_p[i2].icon_size * piss_off;
                        new_x = pos_x + cosf(ghosts[index].power_p[i2].old_bar_pos * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                        new_y = pos_y + sinf(ghosts[index].power_p[i2].old_bar_pos * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);

                        if (select_panel_mode == PS_SELECT_GHOST_POWER || select_panel_mode == PS_DANGLE_GHOST
                                || select_panel_mode == PS_MOVE_GHOST) {
                            if (plasm < get_ghost_power_index(index, i2)) {
                                col = faded_power_col;
                            } else {
                                if (ghosts[index].power_p[i2].can_use || !ghosts[index].npc_handle) {
                                    col = power_faded_power_selected;
                                } else {
                                    if (ghosts[index].power_place == i2) {
                                        col = 0x80808080;
                                    } else {
                                        col = power_faded_power_selected;
                                    }
                                }
                            }
                        } else {
                            col = power_faded_ghost_not_selected;
                        }
                        if (ghosts[index].moving) {
                            col = power_faded_power_selected;
                        }

                        if (ghosts[index].power_p[i2].power_type == POWER_NONE) {
                            draw_panel_sprite(plasm_tex_id, new_x, new_y, power_icon_size, 0x30808080, 0.1f, 0, 0.0f);
                        } else {
                            draw_panel_sprite(power_tex_ids[ghosts[index].power_p[i2].power_type], new_x, new_y, power_icon_size, col, 0.1f, 0, 0.0f);

                            if ((i2 == 0 && roll_on && (ghosts[index].hand_flags & HAND_POWER_1))
                                    || (i2 == 1 && roll_on && (ghosts[index].hand_flags & HAND_POWER_2))
                                    || (i2 == 2 && roll_on && (ghosts[index].hand_flags & HAND_POWER_3))
                                    || (i2 == 3 && roll_on && (ghosts[index].hand_flags & HAND_POWER_4))) {
                                if (!hand_displayed) {
                                    draw_panel_sprite(hand_id, new_x + 50.0f + hand_offset, new_y, 1.0f, 0x80808080, 0.1f, 0, 0.0f);
                                }
                            }
                        }

                        // The time until the power can be used again
                        if (ghosts[index].power_p[i2].timer > 0.0001f) {
                            char text[16];

                            sprintf(text, "%d", (int) ghosts[index].power_p[i2].timer + 1);
                            panel_font_p->set_colour(0xFFFFFFFF);
                            panel_font_p->set_window(new_x - 100.0f, 0.0f, 200.0f, 480.0f);
                            panel_font_p->set_mode(FONT_FORMAT_CENTRE);
                            panel_font_p->set_pos(0.0f, new_y - panel_font_p->get_line_offset() * 0.5f);
                            panel_font_p->print(text);
                        }
                    } else {
                        if (select_panel_mode == PS_SELECT_GHOST_POWER || select_panel_mode == PS_DANGLE_GHOST
                                || select_panel_mode == PS_MOVE_GHOST) {
                            if (ghosts[index].power_place == i2) {
                                col = 0x80808080;
                            } else {
                                col = power_faded_power_selected;
                            }
                        } else {
                            col = power_faded_ghost_not_selected;
                        }

                        if (extra_powers == 3) {
                            if (i2 == ghosts[index].num_powers) {
                                float new_power_icon_size;

                                if (i2 == ghosts[index].power_place && select_panel_mode >= PS_SELECT_GHOST_POWER) {
                                    float new_power_icon_size;
                                    int hi_colour;

                                    power_icon_size = power_icon_start_size + ghosts[index].move_icon_size;
                                    new_power_icon_size = power_icon_start_size2 + ghosts[index].move_icon_size * piss_off;
                                    new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                    new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                    if (ghosts[index].power_p[i2].can_use) {
                                        hi_colour = col_pulse << 24 | 0x0000C0;
                                    } else {
                                        hi_colour = col_pulse << 24 | 0x00C000;
                                    }
                                    if (move_delay > 0.0f) {
                                        hi_colour = col_pulse << 24 | 0x0000C0;
                                    }
                                    draw_panel_sprite(hilight_small_id, new_x, new_y, power_icon_size, hi_colour, 0.1f, 0, 0.0f);
                                }

                                power_icon_size = power_icon_start_size + ghosts[index].move_icon_size;
                                new_power_icon_size = power_icon_start_size2 + ghosts[index].move_icon_size * piss_off;
                                new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                draw_panel_sprite(power_tex_ids[POWER_MOVE], new_x, new_y, power_icon_size, col, 0.1f, 0, 0.0f);
                                if (roll_on && (ghosts[index].hand_flags & HAND_MOVE)) {
                                    draw_panel_sprite(hand_id, new_x + 70.0f + hand_offset, new_y, 1.0f, 0x80808080, 0.1f, 0, 0.0f);
                                }
                            } else {
                                if (i2 == ghosts[index].num_powers + 1) {
                                    float new_power_icon_size;

                                    if (i2 == ghosts[index].power_place && select_panel_mode >= PS_SELECT_GHOST_POWER) {
                                        float new_power_icon_size;
                                        int hi_colour;

                                        power_icon_size = power_icon_start_size + ghosts[index].goto_icon_size;
                                        new_power_icon_size = power_icon_start_size2 + ghosts[index].goto_icon_size * piss_off;
                                        new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                        new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                        if (ghosts[index].power_p[i2].can_use) {
                                            hi_colour = col_pulse << 24 | 0x0000C0;
                                        } else {
                                            hi_colour = col_pulse << 24 | 0x00C000;
                                        }
                                        draw_panel_sprite(hilight_small_id, new_x, new_y, power_icon_size, hi_colour, 0.1f, 0, 0.0f);
                                    }

                                    power_icon_size = power_icon_start_size + ghosts[index].goto_icon_size;
                                    new_power_icon_size = power_icon_start_size2 + ghosts[index].goto_icon_size * piss_off;
                                    new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                    new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                    draw_panel_sprite(power_tex_ids[POWER_GOTO], new_x, new_y, power_icon_size, col, 0.1f, 0, 0.0f);
                                    if (roll_on && (ghosts[index].hand_flags & HAND_GO_TO)) {
                                        draw_panel_sprite(hand_id, new_x + 70.0f + hand_offset, new_y, 1.0f, 0x80808080, 0.1f, 0, 0.0f);
                                    }
                                } else {
                                    float new_power_icon_size;

                                    if (i2 == ghosts[index].power_place && select_panel_mode >= PS_SELECT_GHOST_POWER) {
                                        float new_power_icon_size;
                                        int hi_colour;

                                        power_icon_size = power_icon_start_size + ghosts[index].bench_icon_size;
                                        new_power_icon_size = power_icon_start_size2 + ghosts[index].bench_icon_size * piss_off;
                                        new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                        new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                        if (ghosts[index].power_p[i2].can_use) {
                                            hi_colour = col_pulse << 24 | 0x0000C0;
                                        } else {
                                            hi_colour = col_pulse << 24 | 0x00C000;
                                        }
                                        draw_panel_sprite(hilight_small_id, new_x, new_y, power_icon_size, hi_colour, 0.1f, 0, 0.0f);
                                    }

                                    power_icon_size = power_icon_start_size + ghosts[index].bench_icon_size;
                                    new_power_icon_size = power_icon_start_size2 + ghosts[index].bench_icon_size * piss_off;
                                    new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                    new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                    if (ghosts[index].moving) {
                                        col = power_faded_power_selected;
                                    }
                                    draw_panel_sprite(power_tex_ids[POWER_BENCH], new_x, new_y, power_icon_size, col, 0.1f, 0, 0.0f);
                                    if (roll_on && (ghosts[index].hand_flags & HAND_BENCH)) {
                                        draw_panel_sprite(hand_id, new_x + 70.0f + hand_offset, new_y, 1.0f, 0x80808080, 0.1f, 0, 0.0f);
                                    }
                                }
                            }
                        } else {
                            float new_power_icon_size;

                            if (i2 == ghosts[index].power_place && select_panel_mode >= PS_SELECT_GHOST_POWER) {
                                float new_power_icon_size;
                                int hi_colour;

                                power_icon_size = power_icon_start_size + ghosts[index].move_icon_size;
                                new_power_icon_size = power_icon_start_size2 + ghosts[index].move_icon_size * piss_off;
                                new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                                if (ghosts[index].power_p[i2].can_use) {
                                    hi_colour = col_pulse << 24 | 0x0000C0;
                                } else {
                                    hi_colour = col_pulse << 24 | 0x00C000;
                                }
                                if (move_delay > 0.0f) {
                                    hi_colour = col_pulse << 24 | 0x0000C0;
                                }
                                draw_panel_sprite(hilight_small_id, new_x, new_y, power_icon_size, hi_colour, 0.1f, 0, 0.0f);
                            }

                            power_icon_size = power_icon_start_size + ghosts[index].move_icon_size;
                            new_power_icon_size = power_icon_start_size2 + ghosts[index].move_icon_size * piss_off;
                            new_x = pos_x + cosf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                            new_y = pos_y + sinf(*old_bar_pos_p * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                            draw_panel_sprite(power_tex_ids[POWER_PLACE], new_x, new_y, power_icon_size, col, 0.1f, 0, 0.0f);
                            if (roll_on && (ghosts[index].hand_flags & HAND_PLACE)) {
                                draw_panel_sprite(hand_id, new_x + 70.0f + hand_offset, new_y, 1.0f, 0x80808080, 0.1f, 0, 0.0f);
                            }
                        }
                    }
                }
            }

            if (ghosts[index].npc_handle) {
                if (ghosts[index].doing_power_time > 0.0f) {
                    ghosts[index].doing_power_time -= frames;
                    if (ghosts[index].doing_power_time < 0.0f) {
                        ghosts[index].doing_power_time = 0.0f;
                    }
                    ring_colour = 0x80802020;
                } else {
                    if (ghosts[index].near_human) {
                        ring_colour = col_pulse << 8 | 0x80000000;
                        ghosts[index].idle_time = 0.0f;
                    } else {
                        ghosts[index].idle_time += frames;
                        if (ghosts[index].idle_time > 3000.0f) {
                            ring_colour = 0x80008080;
                        } else {
                            ring_colour = 0x80808080;
                        }
                    }
                }
            } else {
                ring_colour = 0x40808080;
            }

            if (index == ghost_panel_slot) {
                colour = 0x80808080;
            } else {
                colour = 0x40808080;
            }
        }
    } else {
        if (human_panel_slot == index && draw_panel_side && !humans[index].busted) {
            float start_rad;
            unsigned int col;

            start_rad = humans_start_rad - human_power_angle * (2 - humans[index].num_fears);
            for (int i2 = 0; i2 < humans[index].num_fears + 1; i2++) {
                if (i2 < humans[index].num_fears) {
                    int ring_id;
                    float new_power_icon_size;

                    if (select_panel_mode == PS_SELECT_HUMAN) {
                        col = 0x30808080;
                    } else {
                        col = 0x80606060;
                    }

                    // fear_icon_ids has another order than power_type_e
                    switch (humans[index].fear[i2]) {
                    case POWER_TYPE_NONE:
                        ring_id = 6;
                        break;

                    case POWER_TYPE_CHASE:
                        ring_id = 1;
                        break;

                    case POWER_TYPE_TAMPER:
                        ring_id = 2;
                        break;

                    case POWER_TYPE_ATTRACT:
                        ring_id = 3;
                        break;

                    case POWER_TYPE_MIND:
                        ring_id = 4;
                        break;

                    case POWER_TYPE_RESIST:
                        ring_id = 5;
                        break;
                    }

                    power_icon_size = power_icon_start_size + -0.15f;
                    new_power_icon_size = power_icon_start_size2 + piss_off * -0.15f;
                    new_x = pos_x + cosf(start_rad * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                    new_y = pos_y + sinf(start_rad * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                    draw_panel_sprite(fear_icon_ids[ring_id], new_x, new_y, power_icon_size, col, 0.1f, 0, 0.0f);
                } else {
                    float new_power_icon_size;

                    if (select_panel_mode == PS_SELECT_HUMAN) {
                        col = 0x30808080;
                    } else {
                        col = 0x80808080;
                    }
                    power_icon_size = power_icon_start_size + 0.2f;
                    new_power_icon_size = power_icon_start_size2 + piss_off * 0.2f;
                    new_x = pos_x + cosf(start_rad * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                    new_y = pos_y + sinf(start_rad * geom3d::PI / 180.0f) * (-circ_rad * new_power_icon_size);
                    draw_panel_sprite(power_tex_ids[POWER_GOTO], new_x, new_y, power_icon_size, col, 0.1f, 0, 0.0f);
                }

                if (i2 == humans[index].num_fears && select_panel_mode == PS_SELECT_HUMAN_INFO) {
                    int hi_colour = col_pulse << 24 | 0x00C000;

                    if (game.get_level_number() == LEVEL_MASTERCLASS) {
                        if (tutorial_stage < MASTERCLASS_STAGE_21) {
                            hi_colour = col_pulse << 24 | 0x0000C0;
                        }
                    }
                    draw_panel_sprite(hilight_small_id, new_x, new_y, power_icon_size, hi_colour, 0.1f, 0, 0.0f);
                }
                start_rad -= human_power_angle;
            }
        }

        if (humans[index].busted) {
            ring_colour = 0x60808080;
            colour = 0x30808080;
        } else {
            if (select_panel_mode == PS_SELECT_HUMAN_INFO) {
                if (human_panel_slot == index) {
                    ring_colour = 0x80808080;
                    colour = 0x80808080;
                } else {
                    ring_colour = 0x30808080;
                    colour = 0x30808080;
                }
            } else {
                ring_colour = 0x80808080;
                colour = 0x80808080;
            }
        }
    }

    rotate = 0.0f;
    real_scale = (off_scale + new_size) * 0.5f;
    if (ghost) {
        // A ghost that isn't calm any more shakes
        if (ghosts[index].calm > 0.0001f) {
            float frac_rotate;
            float frac_real_scale;
            float frac_pos_x;
            float frac_pos_y;
            float time = app_timer.get_total_time();    // our name

            frac_rotate = sinf(time * rotate_shake_rate * geom3d::PI / 180.0f) * ((rotate_shake_max - rotate_shake_min) * 0.5f) + 0.0f;
            frac_real_scale = sinf(time * scale_shake_rate * geom3d::PI / 180.0f) * ((scale_shake_max - scale_shake_min) * 0.5f) + 0.0f;
            frac_pos_x = sinf(time * x_shake_rate * geom3d::PI / 180.0f) * ((x_shake_max - x_shake_min) * 0.5f) + 0.0f;
            frac_pos_y = sinf(time * y_shake_rate * geom3d::PI / 180.0f) * ((y_shake_max - y_shake_min) * 0.5f) + 0.0f;

            rotate += frac_rotate * ghosts[index].calm;
            pos_x += frac_pos_x * ghosts[index].calm * real_scale;
            pos_y += frac_pos_y * ghosts[index].calm * real_scale;
            real_scale += frac_real_scale * ghosts[index].calm;
        }
    }

    if (ghost) {
        if (index == ghost_panel_slot && select_panel_mode == PS_SELECT_GHOST) {
            int hi_colour = 0x00C000;

            if (ghosts[index].limbo_count > 0.0f) {
                hi_colour = 0x0000C0;
            }
            if (master_class_error != -1) {
                if (master_class_error == -2) {
                    hi_colour = 0x0000C0;
                } else {
                    if (master_class_error != index) {
                        hi_colour = 0x0000C0;
                    }
                }
            }
            hi_colour |= col_pulse << 24;
            draw_panel_sprite(hilight_id, pos_x, pos_y, real_scale, hi_colour, 0.0f, 0, rotate);
        }
    } else {
        if (index == human_panel_slot && select_panel_mode == PS_SELECT_HUMAN) {
            int hi_colour = 0x00C000;

            // The master class allows only the human that it talks about
            if (game.get_level_number() == LEVEL_MASTERCLASS) {
                switch (index) {
                case 1:
                    if (tutorial_stage <= MASTERCLASS_STAGE_24) {
                        hi_colour = 0x0000C0;
                    }
                    break;

                case 0:
                case 2:
                    if (tutorial_stage >= MASTERCLASS_STAGE_34) {
                        hi_colour = 0x0000C0;
                    }
                    break;
                }
            }
            if (humans[index].busted) {
                hi_colour = 0x0000C0;
            }
            hi_colour |= col_pulse << 24;
            draw_panel_sprite(hilight_id, pos_x, pos_y, real_scale, hi_colour, 0.0f, 0, 0.0f);
        }

        if (humans[index].busted) {
            if (((int) humans[index].busted_count & busted_mask) == 0) {
                draw_panel_sprite(busted_id, pos_x, pos_y, real_scale + real_scale, ring_colour, 0.0f, 0, 0.0f);
            }
        }
    }

    if (tex_id != -1) {
        draw_panel_sprite(ring_grey_id, pos_x, pos_y, real_scale, colour, 0.0f, 0, rotate);
        draw_panel_sprite(tex_id, pos_x, pos_y, real_scale, colour, 0.0f, 0, rotate);

        if (ghost) {
            int ring_id;

            switch (ghost_power_table[ghosts[index].power_p[0].power_type].type) {
            case POWER_TYPE_NONE:
                ring_id = 6;
                break;

            case POWER_TYPE_CHASE:
                ring_id = 1;
                break;

            case POWER_TYPE_TAMPER:
                ring_id = 2;
                break;

            case POWER_TYPE_ATTRACT:
                ring_id = 3;
                break;

            case POWER_TYPE_MIND:
                ring_id = 4;
                break;

            case POWER_TYPE_RESIST:
                ring_id = 5;
                break;
            }
            draw_panel_sprite(fear_icon_ids[ring_id], pos_x - ghost_type_offset_x * real_scale, pos_y - ghost_type_offset_y * real_scale,
                    real_scale * ghost_type_scale, colour, 0.0f, 0, 0.0f);
            draw_panel_sprite(movement_type_ids[ghosts[index].movement_type], pos_x - ghost_move_type_offset_x * real_scale,
                    pos_y - ghost_move_type_offset_y * real_scale, real_scale * ghost_type_scale, colour, 0.0f, 0, 0.0f);
            if (roll_on && (ghosts[index].hand_flags & HAND_GHOST)) {
                draw_panel_sprite(hand_id, pos_x, pos_y + 100.0f + hand_offset, 1.0f, 0x80808080, -0.1f, 0, 90.0f);
            }
        } else {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[index].npc_handle);    // our name

            if (actor_p && actor_p->is_bubble_enabled()) {
                draw_panel_sprite(bubble_blank_id, pos_x + human_panel_bub_off_x * real_scale, pos_y + human_panel_bub_off_y * real_scale,
                        real_scale * human_panel_bub_scale, colour, 0.0f, 0, 0.0f);
                int bubble_tex_id = actor_p->get_bubble_tex_id();    // our name

                if (bubble_tex_id != -1) {
                    draw_panel_sprite(bubble_tex_id, pos_x + human_panel_bub_off_x * real_scale,
                            pos_y + human_panel_bub_off_y * real_scale, real_scale * human_panel_bub_scale, colour, 0.0f, 0, 0.0f);
                }
            }
            if (humans[index].sleep > 0.0f) {
                draw_panel_sprite(bubble_blank_id, pos_x + human_panel_bub_off_x * real_scale, pos_y + human_panel_bub_off_y * real_scale,
                        real_scale * human_panel_bub_scale, colour, 0.0f, 0, 0.0f);
                draw_panel_sprite(bubble_sleep_id, pos_x + human_panel_bub_off_x * real_scale, pos_y + human_panel_bub_off_y * real_scale,
                        real_scale * human_panel_bub_scale, colour, 0.0f, 0, 0.0f);
            }
        }
    } else {
        draw_panel_sprite(ring_grey_id, pos_x, pos_y, real_scale, 0x40808080, 0.0f, 0, rotate);
    }

    // The seconds that a ghost still has to stay in limbo
    if (ghost) {
        if (ghosts[index].limbo_count > 0.0f) {
            if (ghosts[index].limbo_count + 1.0f < 10.0f) {
                int left_num = (int) ghosts[index].limbo_count + 1;

                draw_panel_sprite(numbers_id[left_num], pos_x, pos_y, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
            } else {
                if (ghosts[index].limbo_count + 1.0f < 100.0f) {
                    int left_num = (int) (ghosts[index].limbo_count + 1.0f) / 10;
                    int right_num = (int) (ghosts[index].limbo_count + 1.0f) - left_num * 10;

                    draw_panel_sprite(numbers_id[left_num], pos_x - new_number_width, pos_y, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
                    draw_panel_sprite(numbers_id[right_num], pos_x + new_number_width, pos_y, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
                } else {
                    int left_num = (int) (ghosts[index].limbo_count + 1.0f) / 100;
                    int mid_num = (int) (ghosts[index].limbo_count + 1.0f - left_num * 100.0f) / 10;    // our name
                    int right_num = (int) (ghosts[index].limbo_count + 1.0f) - mid_num * 10 - left_num * 100;

                    draw_panel_sprite(numbers_id[left_num], pos_x - new_number_width * 2.0f, pos_y, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
                    draw_panel_sprite(numbers_id[mid_num], pos_x, pos_y, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
                    draw_panel_sprite(numbers_id[right_num], pos_x + new_number_width * 2.0f, pos_y, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
                }
            }

            ghosts[index].limbo_count -= app_timer.get_frametime_passed_in_seconds();
            if (ghosts[index].limbo_count < 0.0f) {
                ghosts[index].limbo_count = 0.0f;
            }
        }
    }

    // The bars under the face; overide_texel_x cuts a bar off where its value ends
    bar_scale = real_scale * health_bar_scale;
    if (ghost) {
        draw_panel_sprite(ghealth_empty_bar_id, pos_x, pos_y + health_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
        overide_texel_x = ghosts[index].life / 100.0f;
        draw_panel_sprite(ghealth_bar_id, pos_x, pos_y + health_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
        overide_texel_x = 1.0f;
    } else {
        if (humans[index].sleep > 0.00001f) {
            draw_panel_sprite(sleep_empty_bar_id, pos_x, pos_y + health_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
            overide_texel_x = humans[index].sleep / 100.0f;
            draw_panel_sprite(sleep_bar_id, pos_x, pos_y + health_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
            overide_texel_x = 1.0f;
        } else {
            draw_panel_sprite(health_empty_bar_id, pos_x, pos_y + health_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
            overide_texel_x = humans[index].health / 100.0f;
            draw_panel_sprite(ghealth_bar_id, pos_x, pos_y + health_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
            overide_texel_x = 1.0f;

            draw_panel_sprite(resist_empty_bar_id, pos_x, pos_y + resist_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
            overide_texel_x = humans[index].resistance / 100.0f;
            draw_panel_sprite(resist_bar_id, pos_x, pos_y + resist_bar_offset * bar_scale, bar_scale, colour, 0.0f, 0, rotate);
            overide_texel_x = 1.0f;
        }
    }

    // The last fight: the health of the Darkling and of Stay Kold
    if (final_fight_on_last_level_display_health_bars) {
        float both_scale = 0.85f;

        draw_panel_sprite(darkling_tag_id, 198.0f, 390.0f, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
        draw_panel_sprite(ghealth_empty_bar_id, 200.0f, 415.0f, both_scale, 0x80808080, 0.0f, 0, 0.0f);
        overide_texel_x = ghosts[5].life / ghosts[5].max_life;
        draw_panel_sprite(ghealth_bar_id, 200.0f, 415.0f, both_scale, 0x80808080, 0.0f, 0, 0.0f);
        overide_texel_x = 1.0f;

        draw_panel_sprite(staykold_tag_id, 438.0f, 390.0f, 1.0f, 0x80808080, 0.0f, 0, 0.0f);
        draw_panel_sprite(ghealth_empty_bar_id, 440.0f, 415.0f, both_scale, 0x80808080, 0.0f, 0, 0.0f);
        overide_texel_x = ghosts[6].life / ghosts[6].max_life;
        draw_panel_sprite(ghealth_bar_id, 440.0f, 415.0f, both_scale, 0x80808080, 0.0f, 0, 0.0f);
        overide_texel_x = 1.0f;
    }
}

/*
================
draw_panel_sprite

Draws a sprite for the panel centred at (pos_x, pos_y), scaled, tinted and optionally flipped or turned.
Bit 0 of flip mirrors it across x, bit 1 across y; sprites with scale below 0.1 are skipped.
================
*/
void draw_panel_sprite(int tex_id, float pos_x, float pos_y, float scale, unsigned int colour, float z_offset, int flip,
        float angle)
{
    Vec4 pv1;
    Vec4 pv2;
    float new_width;
    float new_height;

    if (scale < 0.1f) {
        return;
    }

    new_width = scale * texture_mgr.get_texture_width(tex_id);
    new_height = scale * texture_mgr.get_texture_height(tex_id);

    if (flip & 1) {
        pv2.x = pos_x - new_width * 0.5f;
        pv1.x = pos_x + new_width * 0.5f;
    } else {
        pv1.x = pos_x - new_width * 0.5f;
        pv2.x = pv1.x + new_width * overide_texel_x;
    }

    if (flip & 2) {
        pv2.y = pos_y - new_height * 0.5f;
        pv1.y = pos_y + new_height * 0.5f;
    } else {
        pv1.y = pos_y - new_height * 0.5f;
        pv2.y = pos_y + new_height * 0.5f;
    }

    pv1.z = pv2.z = (z_offset + 0.04f) * 65535.0f;

    if (angle != 0.0f) {
        draw_panel_sprite_rot(pv1, pv2, colour, tex_id, angle);
    } else {
        draw_panel_sprite_raw(pv1, pv2, colour, tex_id);
    }
}

/*
================
draw_panel_sprite_raw

Draws a screen-space quad between corners pv1 and pv2 with the full texture.
================
*/
void draw_panel_sprite_raw(Vec4 &pv1, Vec4 &pv2, unsigned int colour, int tex_id)
{
    fe_vert_s verts[4];
    float texal_w = 0.0f;

    verts[0].position = pv1;
    verts[0].color = colour;
    verts[0].tu = texal_w;
    verts[0].tv = 0.0f;

    verts[1].position = pv1;
    verts[1].position.x = pv2.x;
    verts[1].color = colour;
    verts[1].tu = overide_texel_x - texal_w;
    verts[1].tv = 0.0f;

    verts[2].position = pv1;
    verts[2].position.y = pv2.y;
    verts[2].color = colour;
    verts[2].tu = texal_w;
    verts[2].tv = 1.0f;

    verts[3].position = pv2;
    verts[3].color = colour;
    verts[3].tu = overide_texel_x - texal_w;
    verts[3].tv = 1.0f;

    draw_screen_space_strip(tex_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);
}

/*
================
draw_panel_sprite_raw_uv

Draws a screen-space quad between corners pv1 and pv2 using the texture rectangle from uv1 to uv2.
================
*/
void draw_panel_sprite_raw_uv(Vec4 &pv1, Vec4 &pv2, unsigned int colour, int tex_id, Vec2 &uv1, Vec2 &uv2)
{
    fe_vert_s verts[4];

    verts[0].position = pv1;
    verts[0].color = colour;
    verts[0].tu = uv1.x;
    verts[0].tv = uv1.y;

    verts[1].position = pv1;
    verts[1].position.x = pv2.x;
    verts[1].color = colour;
    verts[1].tu = uv2.x;
    verts[1].tv = uv1.y;

    verts[2].position = pv1;
    verts[2].position.y = pv2.y;
    verts[2].color = colour;
    verts[2].tu = uv1.x;
    verts[2].tv = uv2.y;

    verts[3].position = pv2;
    verts[3].color = colour;
    verts[3].tu = uv2.x;
    verts[3].tv = uv2.y;

    draw_screen_space_strip(tex_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);
}

/*
================
draw_panel_sprite_rot

Draws a screen-space quad between corners pv1 and pv2 turned by angle degrees around its centre.
================
*/
void draw_panel_sprite_rot(Vec4 &pv1, Vec4 &pv2, unsigned int colour, int tex_id, float angle)
{
    fe_vert_s verts[4];
    Vec3 points[4];
    Vec3 center;
    float half_width = (pv2.x - pv1.x) * 0.5f;
    float half_height = (pv2.y - pv1.y) * 0.5f;
    Matrix matrix;

    center.x = pv1.x + half_width;
    center.y = pv1.y + half_height;
    center.z = 0.0f;

    points[0].x = -half_width;
    points[0].y = -half_height;
    points[0].z = 0.0f;

    points[1].x = half_width;
    points[1].y = -half_height;
    points[1].z = 0.0f;

    points[2].x = -half_width;
    points[2].y = half_height;
    points[2].z = 0.0f;

    points[3].x = half_width;
    points[3].y = half_height;
    points[3].z = 0.0f;

    matrix.do_glRotatef(-angle, 0.0f, 0.0f, 1.0f);
    matrix.set_translation(center);

    verts[0].position = points[0] * matrix;
    verts[0].position.z = pv1.z;
    verts[0].color = colour;
    verts[0].tu = 0.0f;
    verts[0].tv = 0.0f;

    verts[1].position = points[1] * matrix;
    verts[1].position.z = pv1.z;
    verts[1].color = colour;
    verts[1].tu = 1.0f;
    verts[1].tv = 0.0f;

    verts[2].position = points[2] * matrix;
    verts[2].position.z = pv1.z;
    verts[2].color = colour;
    verts[2].tu = 0.0f;
    verts[2].tv = 1.0f;

    verts[3].position = points[3] * matrix;
    verts[3].position.z = pv1.z;
    verts[3].color = colour;
    verts[3].tu = 1.0f;
    verts[3].tv = 1.0f;

    draw_screen_space_strip(tex_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);
}

/*
================
get_floor_from_ypos

Returns the storey number (0 to 4) that a height y_pos falls on, using the current level's floor_y table.
================
*/
int get_floor_from_ypos(float y_pos)
{
    int floor;

    if (y_pos < floor_y[0]) {
        floor = 0;
    } else if (y_pos < floor_y[1]) {
        floor = 1;
    } else if (y_pos < floor_y[2]) {
        floor = 2;
    } else if (y_pos < floor_y[3]) {
        floor = 3;
    } else {
        floor = 4;
    }
    return floor;
}

/*
================
get_floor_room_based_on_pos

Finds the floor from pos.y and the room on it whose nearest waypoint lies closest to pos in x and z.
Returns 0 with floor and room set to -1 when that floor has no rooms.
================
*/
lbool get_floor_room_based_on_pos(Vec4 &pos, int &floor, int &room)
{
    float closest;
    int save_room;

    if (pos.y < floor_y[0]) {
        floor = 0;
    } else if (pos.y < floor_y[1]) {
        floor = 1;
    } else if (pos.y < floor_y[2]) {
        floor = 2;
    } else if (pos.y < floor_y[3]) {
        floor = 3;
    } else {
        floor = 4;
    }

    if (current_scene_p->floors_p[floor].num_rooms == 0) {
        floor = -1;
        room = -1;
        return 0;
    }

    closest = 100000000.0f;
    save_room = 0;
    for (int i = 0; i < current_scene_p->floors_p[floor].num_rooms; i++) {
        for (int i2 = 0; i2 < current_scene_p->floors_p[floor].rooms_p[i].num_things_todo; i2++) {
            Vec4 *point_p = (Vec4 *) &current_scene_p->floors_p[floor].rooms_p[i].ai_waypoint_p[i2].point_x;

            if (point_p) {
                float distance = point_p->distance_xz2(pos);

                if (distance < closest) {
                    closest = distance;
                    save_room = i;
                }
            }
        }
    }

    room = save_room;
    return 1;
}

/*
================
find_next_useable_power_slot

Steps through a ghost's powers in direction dir until it finds one that is ready and affordable,
or one of the action slots behind the powers.
================
*/
void find_next_useable_power_slot(int ghost, int dir)
{
    power_s *powers_p = ghosts[ghost].power_p;
    int cur_power = ghosts[ghost].power_place;

    if (ghosts[ghost].npc_handle) {
        do {
            cur_power += dir;
            if (cur_power < 0) {
                cur_power = ghosts[ghost].num_powers + 2;
            }
            if (cur_power > ghosts[ghost].num_powers + 2) {
                cur_power = 0;
            }
            if ((get_ghost_power_index(ghost, cur_power) <= plasm
                    && powers_p[cur_power].timer < 0.0001f
                    && ghosts[ghost].power_p[cur_power].power_type != POWER_NONE)
                    || cur_power >= ghosts[ghost].num_powers) {
                ghosts[ghost].power_place = cur_power;
                break;
            }
        } while (cur_power != ghosts[ghost].power_place);
    }
}

/*
================
limbo_ghost

Removes the ghost in this slot from the level and plays the appear effect at its last place.
================
*/
void limbo_ghost(int panel_slot)
{
    if (ghosts[panel_slot].npc_handle) {
        Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[panel_slot].npc_handle);    // our name
        Vec4 pos = ghost_p->get_pos();                        // never read

        object_mgr.remove_object(ghosts[panel_slot].npc_handle, __FILE__, 5530, 0);
        ghosts[panel_slot].npc_handle = 0;
        // the object is still there: remove_object() only marks it, and it goes at the end of the frame
        trigger_appear_effect((Vec3 &) ghost_p->get_rendered_centre());
    }
}

/*
================
undangle_ghost

Drops the hand, clears any bound particle effect on the chosen ghost, and returns the ghost to limbo
when it is being dangled.
================
*/
void undangle_ghost()
{
    detatch_hand();

    if (object_mgr.get_object_ptr(ghosts[ghost_panel_slot].bound_particle_handle)) {
        ParticleSystem *psys_p = (ParticleSystem *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].bound_particle_handle);    // our name

        if (psys_p) {
            psys_p->delete_particles();
            object_mgr.remove_object(ghosts[ghost_panel_slot].bound_particle_handle, __FILE__, 5555, 0);
        }
    }

    if (select_panel_mode == PS_DANGLE_GHOST) {
        if (g_user_data.m_config.m_rumble_on_off) {
            input_mgr.set_rumble(20.0f, 1.0f);
        }
        limbo_ghost(ghost_panel_slot);
    }
}

/*
================
reset_bar_pos

Places every ghost and person back into their resting position and size on the panel wheels.
================
*/
void reset_bar_pos()
{
    for (int i = 0; i < num_ghosts; i++) {
        if (i == ghost_panel_slot) {
            ghosts_slot[i].bar_pos = -ghost_panel_wheel_angle + i * angle_of_ghosts;
        } else {
            if (i < ghost_panel_slot) {
                ghosts_slot[i].bar_pos = -ghost_panel_wheel_angle + i * angle_of_ghosts - bar_move_gap;
            } else {
                ghosts_slot[i].bar_pos = -ghost_panel_wheel_angle + i * angle_of_ghosts + bar_move_gap;
            }
        }

        ghosts_slot[i].old_bar_pos = ghosts_slot[i].bar_pos;
        ghosts_slot[i].face_size = 0.0f;
        ghosts[i].power_place = ghosts[i].num_powers;
        ghosts[i].old_power_turn_radius = ghosts[i].power_turn_radius = 180.0f - ghosts[i].power_place * power_angle;
        for (int i2 = 0; i2 < ghosts[i].num_powers; i2++) {
            ghosts[i].power_p[i2].icon_size = 0.0f;
        }
        ghosts[i].move_icon_size = ghosts[i].bench_icon_size = 0.0f;
    }

    for (int i = 0; i < num_humans; i++) {
        if (i == human_panel_slot) {
            humans[i].bar_pos = human_panel_wheel_angle + 180.0f + i * -angle_of_humans;
        } else if (i < human_panel_slot) {
            humans[i].bar_pos = human_panel_wheel_angle + 180.0f + i * -angle_of_humans + bar_move_gap;
        } else {
            humans[i].bar_pos = human_panel_wheel_angle + 180.0f + i * -angle_of_humans - bar_move_gap;
        }

        humans[i].old_bar_pos = humans[i].bar_pos;
        humans[i].power_turn_radius = humans[i].old_power_turn_radius = human_power_angle * 0.5f;
        humans[i].face_size = 1.0f;
    }
}

/*
================
check_for_ghost_attached_particles

Starts the particle effect named on the chosen ghost, at its named limb if one is given
or otherwise at the ghost's position.
================
*/
void check_for_ghost_attached_particles(Npc *ghost_p)
{
    if (strcmp(ghosts[ghost_panel_slot].attached_particle_effect, "") != 0) {
        Vec3 limb_pos;

        if (strcmp(ghosts[ghost_panel_slot].attached_particle_effect_limb, "") != 0) {
            int limb = ghost_p->find_limb(ghosts[ghost_panel_slot].attached_particle_effect_limb);    // our name

            limb_pos = *(Vec3 *) ghost_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        } else {
            limb_pos = ghost_p->get_pos();
        }
        ghosts[ghost_panel_slot].particle_handle = run_effect(ghosts[ghost_panel_slot].attached_particle_effect, limb_pos, NULL);
    }
}

/*
================
materialise_ghost

Lets the chosen ghost hang from the hand, with three lights, and with particles if they are wanted
================
*/
void materialise_ghost(lbool particles)
{
    Npc *ghost_p = new Npc;
    DynamicLight *light_p;

    ghost_p->set_name(ghosts[ghost_panel_slot].name);
    object_mgr.add_object(ghost_p);
    ghost_p->init(ghosts[ghost_panel_slot].name, dangle_pos, 1, 8.0f, NULL, 1, NULL);
    init_hand();

    Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
    light_p = new DynamicLight;
    light_p->set_name("GLight1");
    object_mgr.add_object(light_p);
    light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
    ghost_p->add_child_entity(*light_p);

    Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
    light_p = new DynamicLight;
    light_p->set_name("GLight2");
    object_mgr.add_object(light_p);
    light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, LIGHT_NOT_IN_LIST);
    ghost_p->add_child_entity(*light_p);
    ghost_p->set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);

    Vec4 colour3(32.0f, 128.0f, 32.0f, 1.0f);
    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(0, (Vec4 &) ghost_p->get_pos(), 180.0f, colour3, 0);
    get_hand_object_p()->add_child_entity(*light_p);

    {
        Vec3 pos = ghost_p->get_pos();

        pos.y -= ghosts[ghost_panel_slot].dangle_y_offset;
        ghost_p->set_pos(pos);
    }
    ghost_p->m_dangle = 1;
    ghost_p->set_fade(0.0f);
    ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

    if (object_mgr.get_object_ptr(ghosts[ghost_panel_slot].bound_particle_handle)) {
        ParticleSystem *psys_p = (ParticleSystem *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].bound_particle_handle);    // our name

        if (psys_p) {
            psys_p->delete_particles();
            object_mgr.remove_object(ghosts[ghost_panel_slot].bound_particle_handle, __FILE__, 5722, 0);
        }
    }

    if (particles) {
        Vec3 pos;

        pos = ghost_p->get_pos();
        pos.y += ghosts[ghost_panel_slot].fx_y_offset;
        ghosts[ghost_panel_slot].bound_particle_handle = run_effect("Ghost_Appear", pos, NULL);
        ghost_p->add_child_entity(*(Entity *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].bound_particle_handle));
    }
    check_for_ghost_attached_particles(ghost_p);
    ghosts[ghost_panel_slot].npc_handle = ghost_p->get_handle();

    Vec4 pos = ghost_p->get_pos();
    get_floor_room_based_on_pos(pos, ghosts[ghost_panel_slot].floor, ghosts[ghost_panel_slot].room);
    if (ghosts[ghost_panel_slot].dont_render) {
        ghost_p->set_render_body(false);
    }
    ghost_p->set_pivot_point(Vec4(0.0f, ghosts[ghost_panel_slot].render_y_offset, 0.0f, 1.0f));
    sound_mgr.play_sfx(SFX_HAUNTER_BIND_3, 1.0f, false, pos);
    if (g_user_data.m_config.m_rumble_on_off) {
        input_mgr.set_rumble(15.0f, 1.0f);
    }
}

/*
================
print_human_debug_text

Does nothing in the release
================
*/
void print_human_debug_text(int i)
{
}

/*
================
Panel::check_hard_right

Returns 1 once when right has been held longer than push_hard_amount frames, then 0 until the button is released.
================
*/
lbool Panel::check_hard_right()
{
    float frames = app_timer.get_frames_passed();         // our name

    if (input_mgr.button_down(m_input_handle, BUTTON_RIGHT)) {
        push_hard_right += frames;
        if (!push_hard_right_done) {
            if (push_hard_right > push_hard_amount) {
                push_hard_right_done = 1;
                return 1;
            }
        }
    } else {
        push_hard_right_done = 0;
        push_hard_right = 0.0f;
    }

    return 0;
}

/*
================
Panel::check_hard_left

Returns 1 once when left has been held longer than push_hard_amount frames, then 0 until the button is released.
================
*/
lbool Panel::check_hard_left()
{
    float frames = app_timer.get_frames_passed();         // our name

    if (input_mgr.button_down(m_input_handle, BUTTON_LEFT)) {
        push_hard_left += frames;
        if (!push_hard_left_done) {
            if (push_hard_left > push_hard_amount) {
                push_hard_left_done = 1;
                return 1;
            }
        }
    } else {
        push_hard_left_done = 0;
        push_hard_left = 0.0f;
    }

    return 0;
}

float seconds_in_hour = 1.2f;

/*
================
Panel::render_clock

The clock with its two hands. It fades with the panel and goes over to the other side with it, strikes every hour and shakes then
================
*/
void Panel::render_clock()
{
    float frames = app_timer.get_frames_passed();
    float time = app_timer.get_frametime_passed_in_seconds();
    float rotate;
    float pos_x;
    float pos_y;
    float real_scale;
    float hand_rotate;

    if (last_panel_on != panel_on) {
        if (panel_on) {
            clock_fade_dir = clock_fade_rate;
            if (draw_panel_side) {
                clock_x = rclock_x;
            } else {
                clock_x = lclock_x;
            }
        } else {
            clock_fade_dir = -clock_fade_rate;
        }
    } else if (draw_panel_side != last_draw_panel_side) {
        clock_fade_dir = -clock_fade_rate;
        clock_back_up = 1;
        if (last_draw_panel_side) {
            clock_x = rclock_x;
        } else {
            clock_x = lclock_x;
        }
    }

    clock_fade += clock_fade_dir;
    if (clock_fade > 128.0f) {
        clock_fade = 128.0f;
    } else if (clock_fade < 0.0f) {
        clock_fade = 0.0f;
        if (clock_back_up) {
            clock_back_up = 0;
            clock_fade_dir = clock_fade_rate;
            if (draw_panel_side) {
                clock_x = rclock_x;
            } else {
                clock_x = lclock_x;
            }
        }
    }

    hand_angle += seconds_in_hour * time;
    if (wait_for_bong <= 0.0f) {
        wait_for_bong = 0.0f;
    } else {
        wait_for_bong -= frames;
    }
    if ((int) (hand_angle - hour_adjust) % 360 == 0) {
        if (wait_for_bong == 0.0f) {
            sound_mgr.play_sfx(SFX_UI_CLOCK, 0.5f);
            wait_for_bong = 200.0f;
            clock_calm = 1.0f;
        }
    }

    rotate = 0.0f;
    pos_x = clock_x;
    pos_y = clock_y;
    real_scale = clock_scale;
    hand_rotate = hand_angle;
    if (clock_calm > 0.0001f) {
        float tt = app_timer.get_total_time();
        float frac_rotate;
        float frac_real_scale;
        float frac_pos_x;
        float frac_pos_y;

        clock_calm -= clock_calm_down_rate * app_timer.get_frametime_passed_in_seconds();
        if (clock_calm < 0.0f) {
            clock_calm = 0.0f;
        }
        frac_rotate = sinf(tt * clock_rotate_shake_rate * geom3d::PI / 180.0f) * ((clock_rotate_shake_max - clock_rotate_shake_min) * 0.5f) + 0.0f;
        frac_real_scale = sinf(tt * clock_scale_shake_rate * geom3d::PI / 180.0f) * ((clock_scale_shake_max - clock_scale_shake_min) * 0.5f) + 0.0f;
        frac_pos_x = sinf(tt * clock_x_shake_rate * geom3d::PI / 180.0f) * ((clock_x_shake_max - clock_x_shake_min) * 0.5f) + 0.0f;
        frac_pos_y = sinf(tt * clock_y_shake_rate * geom3d::PI / 180.0f) * ((clock_y_shake_max - clock_y_shake_min) * 0.5f) + 0.0f;
        rotate += frac_rotate * clock_calm;
        hand_rotate += frac_rotate * clock_calm;
        pos_x += frac_pos_x * clock_calm * real_scale;
        pos_y += frac_pos_y * clock_calm * real_scale;
        real_scale += frac_real_scale * clock_calm;
    }

    if (panel_on || clock_fade != 0.0f) {
        draw_panel_sprite(clock_id, pos_x, pos_y, real_scale, (int) clock_fade << 24 | 0x808080, 0.0f, 0, rotate);
        draw_panel_sprite(small_hand_id, pos_x, pos_y, real_scale, (int) clock_fade << 24 | 0x808080, 0.0f, 0, hand_rotate / 12.0f);
        draw_panel_sprite(big_hand_id, pos_x, pos_y, real_scale, (int) clock_fade << 24 | 0x808080, 0.0f, 0, hand_rotate);
    }
    last_draw_panel_side = draw_panel_side;
    last_panel_on = panel_on;
}

/*
================
Panel::its_past_the_hour

An hour is one turn of the big hand, 360 degrees. am tells whether it is one behind midnight
================
*/
lbool Panel::its_past_the_hour(int hour, lbool am)
{
    if (hand_angle > hour_adjust + hour * 360.0f + 10.0f - (am ? 0.0f : 4320.0f)) {
        return 1;
    }
    return 0;
}

/*
================
Panel::get_game_time

As the angle of the big hand
================
*/
float Panel::get_game_time()
{
    return hand_angle;
}

/*
================
Panel::check_time_passed
================
*/
lbool Panel::check_time_passed(int orig_time, int hours_past)
{
    if (hand_angle > orig_time + hours_past * 360.0f + 10.0f) {
        return 1;
    }
    return 0;
}

/*
================
Panel::display_help

A box with a text about what is chosen on the panel, while m_display_help is set. It fades in and out
================
*/
void Panel::display_help()
{
    static char help_text[512];
    static float pos_x;
    static float pos_y;
    static float height;
    static float fade_time_start;
    static bool fade_on;
    static int last_select_panel_mode;
    static int last_select_panel_place_or_slot;
    static char *power_text_ids[6] = { "", "CHASE", "MIND", "ATTRACT", "TAMPER", "RESIST" };
    bool setup_text;
    float fade_value;

    if (m_init_display_help) {
        fade_on = false;
        last_select_panel_mode = PS_OFF;
        m_init_display_help = 0;
    }

    setup_text = false;
    if (m_display_help) {
        setup_text = select_panel_mode != last_select_panel_mode;
        if ((select_panel_mode == PS_SELECT_GHOST && last_select_panel_place_or_slot != ghost_panel_slot)
                || (select_panel_mode == PS_SELECT_GHOST_POWER && last_select_panel_place_or_slot != ghosts[ghost_panel_slot].power_place)
                || (select_panel_mode == PS_SELECT_HUMAN && last_select_panel_place_or_slot != human_panel_slot)) {
            setup_text = true;
        }
    }
    if (setup_text) {
        char temp_text[256];
        char text_id[64];
        char *text_p;
        bool lookup_text = true;
        bool text_box_on_right = false;
        Font *font_p;

        last_select_panel_mode = select_panel_mode;
        switch (select_panel_mode) {
        case PS_SELECT_GHOST:
            sprintf(text_id, "TEXT_ID_GHOST_HELP_%s", ghosts[ghost_panel_slot].name);
            last_select_panel_place_or_slot = ghost_panel_slot;
            break;

        // While the ghost hangs or moves, the text is that of a place behind the powers: two cases jump into this chain
        case PS_SELECT_GHOST_POWER:
            if (ghosts[ghost_panel_slot].power_place < ghosts[ghost_panel_slot].num_powers) {
                ghost_s *ghost_p = &ghosts[ghost_panel_slot];
                power_s *power_p = &ghost_p->power_p[ghost_p->power_place];
                ghost_power_table_s *power_table_p = &ghost_power_table[power_p->power_type];

                sprintf(text_id, "TEXT_ID_GHOST_POWER_HELP_%s", power_table_p->name_p);
            } else if (ghosts[ghost_panel_slot].npc_handle == 0) {
        case PS_DANGLE_GHOST:
                strcpy(text_id, "TEXT_ID_GHOST_HELP_PLACE");
            } else if (ghosts[ghost_panel_slot].power_place == ghosts[ghost_panel_slot].num_powers) {
        case PS_MOVE_GHOST:
                strcpy(text_id, "TEXT_ID_GHOST_HELP_MOVE");
            } else if (ghosts[ghost_panel_slot].power_place == ghosts[ghost_panel_slot].num_powers + 1) {
                strcpy(text_id, "TEXT_ID_GHOST_HELP_GOTO");
            } else {
                strcpy(text_id, "TEXT_ID_GHOST_HELP_LIMBO");
            }
            last_select_panel_place_or_slot = ghosts[ghost_panel_slot].power_place;
            break;

        case PS_SELECT_HUMAN: {
            power_type_e fear1 = humans[human_panel_slot].fear[0];
            power_type_e fear2 = humans[human_panel_slot].fear[1];
            char *fear1_text_p;
            char *fear2_text_p;

            sprintf(temp_text, "TEXT_ID_GHOST_POWER_TYPE_%s", power_text_ids[fear1]);
            fear1_text_p = game_text.get(temp_text);
            sprintf(temp_text, "TEXT_ID_GHOST_POWER_TYPE_%s", power_text_ids[fear2]);
            fear2_text_p = game_text.get(temp_text);
            if (fear2 == POWER_TYPE_NONE) {
                if (fear1 == POWER_TYPE_NONE) {
                    text_p = game_text.get("TEXT_ID_HUMAN_HELP_NO_INNER_FEARS");
                } else {
                    text_p = game_text.get("TEXT_ID_HUMAN_HELP_ONE_INNER_FEAR");
                }
            } else {
                text_p = game_text.get("TEXT_ID_HUMAN_HELP_TWO_INNER_FEARS");
            }
            sprintf(temp_text, text_p, fear1_text_p, fear2_text_p);
            sprintf(help_text, "%s. %s", humans[human_panel_slot].name, temp_text);
            lookup_text = false;
            text_box_on_right = true;
            last_select_panel_place_or_slot = human_panel_slot;
            break;
        }

        case PS_SELECT_HUMAN_INFO:
            strcpy(text_id, "TEXT_ID_HUMAN_HELP_GOTO");
            text_box_on_right = true;
            break;

        default:
            help_text[0] = '\0';
            lookup_text = false;
            break;
        }

        if (lookup_text) {
            strupr(text_id);
            while (char *spc_p = strchr(text_id, ' ')) {
                *spc_p = '_';
            }
            text_p = game_text.get(text_id);
            strcpy(help_text, text_p);
        }

        pos_x = 260.0f;
        if (text_box_on_right) {
            pos_x = 60.0f;
        }
        font_p = big_font_p;
        font_p->set_pos(0.0f, 0.0f);
        height = 0.0f;
        do {
            height += font_p->get_line_offset();
            pos_y = 240.0f - height * 0.5f;
            font_p->set_window(pos_x + 6.0f, pos_y + 6.0f, 320.0f - 6.0f - 6.0f, height - 6.0f - -5.0f);
        } while (!font_p->FitInBox(help_text));

        if (!fade_on) {
            fade_time_start = app_timer.get_total_time();
            fade_on = true;
        }
    }

    fade_value = (app_timer.get_total_time() - fade_time_start) * 4.0f;
    if (fade_value > 1.0f) {
        fade_value = 1.0f;
    }
    if (!m_display_help) {
        if (fade_on) {
            fade_time_start = app_timer.get_total_time();
            fade_on = false;
            fade_value = 1.0f;
            last_select_panel_mode = PS_OFF;
        } else {
            fade_value = 1.0f - fade_value;
            if (fade_value == 0.0f) {
                return;
            }
        }
    }
    draw_text_box(pos_x, pos_y, 320.0f, height, help_text, FONT_FORMAT_LEFT, fade_value);
}

/*
================
Panel::display_error_text
================
*/
void Panel::display_error_text()
{
    Font *font_p;

    if (!render_mgr.drawing_enabled() || !m_error_text_p) {
        return;
    }
    font_p = big_font_p;
    font_p->reset_pos();
    font_p->set_colour(0xFFFFFFFF);
    font_p->set_window(50.0f, 100.0f, 540.0f, 280.0f);
    font_p->set_mode(FONT_FORMAT_LEFT);
    font_p->set_pos(0.0f, 0.0f);
    font_p->print(m_error_text_p);
}

float mcl_value[4] = { 128.0f, 370.0f, 462.0f, 50.0f };
float mcr_value[4] = { 50.0f, 370.0f, 442.0f, 50.0f };
float mcc_value[4] = { 50.0f, 370.0f, 540.0f, 50.0f };
float mc_value[4] = { 50.0f, 370.0f, 540.0f, 50.0f };
float mc_blend_rate = 0.2f;

/*
================
Panel::draw_text_in_box

Slides the text box to the free side of the panel, grows it upwards until the text fits, and draws it.
Hidden while drawing is disabled or a cutscene camera is active.
================
*/
void Panel::draw_text_in_box()
{
    float frames;
    float hight_adjust;

    if (!render_mgr.drawing_enabled() || m_box_text_p == NULL) {
        return;
    }
    if (camera_mgr.get_cut_scene_camera_p() != NULL) {
        set_box_text_pause(20.0f);
        return;
    }

    frames = app_timer.get_frames_passed();

    if (select_panel_mode == PS_SELECT_GHOST || select_panel_mode == PS_SELECT_GHOST_POWER
            || select_panel_mode == PS_MOVE_GHOST || select_panel_mode == PS_DANGLE_GHOST) {
        for (int i = 0; i < 4; i++) {
            mc_value[i] += (mcl_value[i] - mc_value[i]) * (mc_blend_rate * frames);
        }
    } else {
        if (select_panel_mode == PS_SELECT_HUMAN_INFO || select_panel_mode == PS_SELECT_HUMAN) {
            for (int i = 0; i < 4; i++) {
                mc_value[i] += (mcr_value[i] - mc_value[i]) * (mc_blend_rate * frames);
            }
        } else {
            for (int i = 0; i < 4; i++) {
                mc_value[i] += (mcc_value[i] - mc_value[i]) * (mc_blend_rate * frames);
            }
        }
    }

    big_font_p->set_window(mc_value[0] + 4.0f, mc_value[1] + 4.0f, mc_value[2] - 8.0f, mc_value[3] - 8.0f);
    big_font_p->set_pos(0.0f, 0.0f);
    hight_adjust = 0.0f;

    if (!big_font_p->FitInBox(m_box_text_p)) {
        for (;;) {
            hight_adjust += big_font_p->get_line_offset();
            big_font_p->set_window(mc_value[0] + 4.0f, mc_value[1] + 4.0f - hight_adjust, mc_value[2] - 8.0f,
                    mc_value[3] - 8.0f + hight_adjust);
            if (big_font_p->FitInBox(m_box_text_p)) {
                break;
            }
        }
    }

    draw_text_box(mc_value[0], mc_value[1] - hight_adjust, mc_value[2], mc_value[3] + hight_adjust,
            m_box_text_p, 0, 1.0f);
}

/*
================
Panel::draw_text_box

A green box with a dark edge inside, a shadow and a white frame, and the text in it. fade_value goes from 0 to 1
================
*/
void Panel::draw_text_box(float pos_x, float pos_y, float width, float height, char *text, int text_alignment, float fade_value)
{
    float fudge_factor = 0.0f;
    Vec4 background(pos_x, pos_y, 1.0f, 0.0f);
    Vec4 top(pos_x + fudge_factor - 5.0f, pos_y + fudge_factor - 5.0f, 1.0f, 0.0f);
    Vec4 left(pos_x + fudge_factor - 5.0f, pos_y, 1.0f, 0.0f);
    Vec4 right(pos_x - 1.0f + width, pos_y, 1.0f, 0.0f);
    Vec4 bottom(pos_x + fudge_factor - 5.0f, pos_y - fudge_factor + height, 1.0f, 0.0f);
    float alpha = fade_value * 100.0f;
    float alpha2 = alpha * 4.0f;

    if (alpha2 > 255.0f) {
        alpha2 = 255.0f;
    }

    Vec4 background2 = background + Vec4(2.0f, 2.0f, 0.0f);
    Vec4 background3 = background + Vec4(0.0f, 2.0f, 0.0f);
    draw_screen_space_rectangle(background2, width - 2.0f, height - 2.0f, 47, 127, 92, true, (int) alpha);
    draw_screen_space_rectangle(background, width, 2.0f, 9, 25, 18, true, (int) alpha2);
    draw_screen_space_rectangle(background3, 2.0f, height - 2.0f, 9, 25, 18, true, (int) alpha2);

    Vec4 bottom2 = bottom + Vec4(3.0f, 5.0f, 0.0f);
    Vec4 right2 = right + Vec4(5.0f, -2.0f, 0.0f);
    draw_screen_space_rectangle(bottom2, width + 10.0f - fudge_factor, 3.0f, 9, 25, 18, true, (int) alpha2);
    draw_screen_space_rectangle(right2, 3.0f, height - 3.0f + 10.0f - fudge_factor, 9, 25, 18, true, (int) alpha2);

    draw_screen_space_rectangle(top, width + 10.0f - 2.0f, 5.0f, 255, 255, 255, true, (int) alpha);
    draw_screen_space_rectangle(bottom, width + 10.0f - 2.0f, 5.0f, 255, 255, 255, true, (int) alpha);
    draw_screen_space_rectangle(left, 5.0f, height, 255, 255, 255, true, (int) alpha);
    draw_screen_space_rectangle(right, 5.0f, height, 255, 255, 255, true, (int) alpha);

    Font *font_p = big_font_p;
    font_p->reset_pos();
    alpha = fade_value * 128.0f;
    font_p->set_colour((int) alpha << 24 | 0xFFFFFF);
    font_p->set_window(pos_x + 6.0f, pos_y + 6.0f, width - 6.0f - 6.0f, height - 6.0f - -5.0f);
    font_p->set_mode((font_mode_e) text_alignment);
    font_p->set_pos(0.0f, 0.0f);
    font_p->print(text);
}

/*
================
Panel::set_box_text

NULL takes the box away. display_last_box_text can bring back the text before
================
*/
void Panel::set_box_text(char *box_text_p)
{
    if (m_box_text_p) {
        m_last_box_text_p = m_box_text_p;
    }
    m_box_text_p = box_text_p;
    m_box_text_pause_start_time = app_timer.get_total_time();
    set_box_text_pause(0.0f);
}

/*
================
Panel::display_last_box_text
================
*/
void Panel::display_last_box_text()
{
    set_box_text(m_last_box_text_p);
}

/*
================
Panel::done_pause_after_speech_finished
================
*/
lbool Panel::done_pause_after_speech_finished()
{
    float duration = app_timer.get_total_time() - m_box_text_pause_start_time;

    return duration > m_box_text_pause_duration;
}
