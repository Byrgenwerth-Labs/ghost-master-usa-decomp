// FreeWillyAndBilly.cpp -- the objective of the level Free Willy and Billy: two prisoners have to get out of the police station

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "List.h"
#include "Object.h"
#include "entity.h"
#include "BaseBody.h"
#include "Actor.h"
#include "npc.h"
#include "BaseAI.h"
#include "LevelData.h"
#include "MiniFindpath.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "ItemText.h"
#include "Panel.h"
#include "game.h"
#include "geomobj.h"
#include "CheatMgr.h"
#include "Objective.h"

// HumanData::m_flags in this level, besides those of names.h. What the higher ones mean depends on who has them
#define HUMAN_IS_PRISONER 0x100             // our name, as all of these
#define HUMAN_LEAVES_DOORS_OPEN 0x200       // our name
#define HUMAN_SHUTS_DOORS 0x400             // our name
#define PRISONER_FREE 0x10000               // our name
#define PRISONER_COMES_ALONG 0x20000        // our name: to a cell, with the officer
#define PRISONER_GOES_IN 0x40000            // our name: into the cell
#define PRISONER_GOES_FOR_KEY 0x80000       // our name
#define PRISONER_IS_OUT 0x100000            // our name: has reached the way out
#define PRISONER_HIDES 0x200000             // our name
#define OFFICER_GOES_FOR_KEY 0x10000        // our name
#define OFFICER_PICKS_KEY_UP 0x20000        // our name
#define OFFICER_EATS_PIZZA 0x40000          // our name
#define SERGEANT_SEARCHES 0x80000           // our name: the rooms, after an alarm
#define SERGEANT_GOES_BACK 0x100000         // our name: upstairs

// m_g_cell_key_location: 0 on the wall, 1 falls, 2 on the floor of the corridor, 3 slides into cell 2, 4 there, 5 somebody has it

int ObjectiveFreeWillyAndBilly::m_g_in_choose_random_flag_function = 0;
bool ObjectiveFreeWillyAndBilly::m_g_ignore_escaped_prisoners_cheat_enabled = 0;
bool ObjectiveFreeWillyAndBilly::m_g_skeleton_keys_cheat_enabled = 0;
PrisonerData *ObjectiveFreeWillyAndBilly::m_g_willy_data_p = NULL;
PrisonerData *ObjectiveFreeWillyAndBilly::m_g_billy_data_p = NULL;
HumanData *ObjectiveFreeWillyAndBilly::m_g_luke_data_p = NULL;
can_dos_first_s ObjectiveFreeWillyAndBilly::willy_locked_in_cell_first_todos[3] = {
    { CANDO_SIT_UPRIGHT, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 0 },
    { CANDO_SLEEP_RIGHT, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 1 },
    { CANDO_SET_ME_FREE, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 2 }
};
can_dos_first_s ObjectiveFreeWillyAndBilly::billy_locked_in_cell_first_todos[3] = {
    { CANDO_SIT_UPRIGHT, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 0 },
    { CANDO_SLEEP_RIGHT, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 1 },
    { CANDO_SET_ME_FREE, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 2 }
};
can_dos_first_s ObjectiveFreeWillyAndBilly::diane_locked_in_cell_first_todos[2] = {
    { CANDO_SET_ME_FREE, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 0 },
    { CANDO_SIT_UPRIGHT, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 1 }
};
can_dos_e ObjectiveFreeWillyAndBilly::officer_like_todos[8] = {
    CANDO_PATROL_POINT, CANDO_SIT_AT_DESK_LEFT, CANDO_SIT_AT_DESK_RIGHT, CANDO_CURIOUS_ONE, CANDO_SRC_MED_SLF,
    CANDO_WASH_HANDS, CANDO_DRY_HANDS, CANDO_STAND_TOILET
};
can_dos_e ObjectiveFreeWillyAndBilly::officer_less_frequent_patrolling_like_todos[19] = {
    CANDO_SIT_AT_DESK_RIGHT, CANDO_CURIOUS_ONE, CANDO_SRC_MED_SLF, CANDO_WASH_HANDS, CANDO_DRY_HANDS,
    CANDO_STAND_TOILET, CANDO_SIT_AT_DESK_LEFT, CANDO_PATROL_POINT, CANDO_SIT_AT_DESK_RIGHT, CANDO_CURIOUS_ONE,
    CANDO_SRC_MED_SLF, CANDO_WASH_HANDS, CANDO_DRY_HANDS, CANDO_STAND_TOILET, CANDO_CURIOUS_ONE, CANDO_SRC_MED_SLF,
    CANDO_WASH_HANDS, CANDO_DRY_HANDS, CANDO_STAND_TOILET
};
can_dos_first_s ObjectiveFreeWillyAndBilly::officer_not_alert_first_todos[4] = {
    { CANDO_CURIOUS_ONE, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 0 },
    { CANDO_SIT_AT_DESK_RIGHT, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 1 },
    { CANDO_SIT_AT_DESK_LEFT, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 2 },
    { CANDO_WASH_HANDS, (int) ObjectiveFreeWillyAndBilly::cando_is_not_already_done, 3 }
};
can_dos_e ObjectiveFreeWillyAndBilly::sergeant_like_todos[6] = {
    CANDO_PATROL_POINT, CANDO_SIT_AT_DESK_LEFT, CANDO_SIT_AT_DESK_RIGHT, CANDO_CURIOUS_ONE, CANDO_SRC_MED_SLF,
    CANDO_WASH_HANDS
};
can_dos_e ObjectiveFreeWillyAndBilly::sergeant_panicking_like_todos[6] = {
    CANDO_ROOM_CHECK_1, CANDO_ROOM_CHECK_2, CANDO_ROOM_CHECK_3, CANDO_ROOM_CHECK_4, CANDO_ROOM_CHECK_5,
    CANDO_ROOM_CHECK_6
};
can_dos_e ObjectiveFreeWillyAndBilly::luke_like_todos[2] = { CANDO_CURIOUS_ONE, CANDO_SIT_UPRIGHT };
can_dos_e ObjectiveFreeWillyAndBilly::luke_panicking_like_todos[6] = {
    CANDO_ROOM_CHECK_6, CANDO_ROOM_CHECK_5, CANDO_ROOM_CHECK_4, CANDO_ROOM_CHECK_3, CANDO_ROOM_CHECK_2,
    CANDO_ROOM_CHECK_1
};
can_dos_e ObjectiveFreeWillyAndBilly::dr_begley_like_todos[2] = { CANDO_CURIOUS_ONE, CANDO_SIT_UPRIGHT };

PrisonerData ObjectiveFreeWillyAndBilly::prisoner_data[3] = {
    PrisonerData(human_Willy, "FratBoy3", 10.0f, 2.0f, 8.0f, Vec3(145.0f, -178.0f, -216.0f),
            willy_locked_in_cell_first_todos, 3, NULL, 0, &bubble_map_id, "MAPz"),
    PrisonerData(human_Billy, "FratBoy4", 10.0f, 6.0f, 8.0f, Vec3(245.0f, -178.0f, -216.0f),
            billy_locked_in_cell_first_todos, 3, NULL, 0, &bubble_map_id, "MAPz"),
    PrisonerData(human_Diane, "TeenWitch1", 10.0f, 8.0f, 9.0f, Vec3(345.0f, -178.0f, -216.0f),
            diane_locked_in_cell_first_todos, 2, NULL, 0, &bubble_book_id, "OLDBOOK")
};

OfficerData ObjectiveFreeWillyAndBilly::officer_data[2] = {
    OfficerData(human_OfficerHaid, "PS_CopFat", 10.0f, 6.0f, 10.0f, Vec3(117.0f, -178.0f, 227.0f),
            officer_not_alert_first_todos, 4, NULL, 0, &bubble_pizza_id, "MENUz"),
    OfficerData(human_OfficerSutton, "PS_CopFem", 10.0f, 5.0f, 9.0f, Vec3(-200.0f, -178.0f, 134.0f),
            officer_not_alert_first_todos, 4, NULL, 0, &bubble_toilet_roll_id, "PICKUP_TROLLz")
};

SergeantData ObjectiveFreeWillyAndBilly::sergeant_data[1] = {
    SergeantData(human_SgtProsky, "PS_Policeman", 10.0f, 7.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f), NULL, 0, sergeant_like_todos, 6, NULL, "")
};

HumanData ObjectiveFreeWillyAndBilly::others_data[2] = {
    HumanData(human_DrBegley, "HL_Doctor", 10.0f, 4.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f), NULL, 0, dr_begley_like_todos, 2, NULL, ""),
    HumanData(human_Luke, "FratGeek2", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f), NULL, 0, luke_like_todos, 2, NULL, "")
};

int ObjectiveFreeWillyAndBilly::m_g_cell_key_location;
obj_handle ObjectiveFreeWillyAndBilly::m_g_cell_key_object_handle;
lbool ObjectiveFreeWillyAndBilly::m_g_cell_key_being_recovered;
bool ObjectiveFreeWillyAndBilly::m_g_panic_mode;
float ObjectiveFreeWillyAndBilly::m_g_time_last_panic_finished;
bool ObjectiveFreeWillyAndBilly::m_g_panic_cutscene_done_before;
float ObjectiveFreeWillyAndBilly::m_g_time_ordered_pizza;
bool ObjectiveFreeWillyAndBilly::m_g_willy_freed_first;
int ObjectiveFreeWillyAndBilly::m_g_panic_button_geom_obj_handle;
bool ObjectiveFreeWillyAndBilly::m_g_release_electrospasm_cheat_enabled;

/*
================
ObjectiveFreeWillyAndBilly::ObjectiveFreeWillyAndBilly

Makes an object of the panic button that can be shown pressed, and offers the cheats of this level
================
*/
ObjectiveFreeWillyAndBilly::ObjectiveFreeWillyAndBilly()
{
    had_time_warning = 0;
    level_task = 1;
    played_level_task_speech = 0;

    m_entity_animator.set_callback(entity_animator_callback);

    m_g_cell_key_location = 0;
    m_g_cell_key_object_handle = 0;
    m_g_cell_key_being_recovered = 0;

    set_door_angle(0);
    set_door_handle(0);

    GeometryObject *object_p = find_object_in_room("LOD0_00O_R4_SWITCH01", 0, 4);
    GeomObj *go_p;
    Vec3 pos = object_p->m_centre;

    go_p = new GeomObj;
    go_p->set_name("panic button");
    object_mgr.add_object(go_p);
    go_p->init(pos, object_p->m_name);
    m_g_panic_button_geom_obj_handle = go_p->get_handle();

    set_cutscene(0, 0.0f);
    m_g_panic_cutscene_done_before = false;

    ai_waypoint_s *ai_waypoint_p = find_cando_in_room(CANDO_KEY_FLOOR, 0, 6, 0);

    ai_waypoint_p->point_y += 5.0f;
    ai_waypoint_p->point_z += 13.0f;

    cheat_mgr.add_cheat("Ignore escaped prisoners", "XXAA", &m_g_ignore_escaped_prisoners_cheat_enabled, NULL);
    cheat_mgr.add_cheat("Everyone has skeleton keys", "XXAB", &m_g_skeleton_keys_cheat_enabled, NULL);
    cheat_mgr.add_cheat("Release Electrospasm", "XXAY", &m_g_release_electrospasm_cheat_enabled, NULL);

    m_g_release_electrospasm_cheat_enabled = false;
}

/*
================
ObjectiveFreeWillyAndBilly::~ObjectiveFreeWillyAndBilly
================
*/
ObjectiveFreeWillyAndBilly::~ObjectiveFreeWillyAndBilly()
{
    remove_animated_cell_key();
    object_mgr.remove_object(m_g_panic_button_geom_obj_handle, __FILE__, 342, 0);
}

/*
================
ObjectiveFreeWillyAndBilly::remove_animated_cell_key

Removes the moving cell key object if one exists
================
*/
void ObjectiveFreeWillyAndBilly::remove_animated_cell_key()
{
    if (m_g_cell_key_object_handle) {
        object_mgr.remove_object(m_g_cell_key_object_handle, __FILE__, 358, 0);
        m_g_cell_key_object_handle = 0;
        m_g_cell_key_being_recovered = 0;
    }
}

/*
================
ObjectiveFreeWillyAndBilly::do_execute

The tasks, as bits of level_task: 1 get the key off the wall, 2 free Electrospasm, 4 one of the brothers is out of the cell,
8 one is in a safe place, 0x10 both are out, 0x20 both are in a safe place or one is through the security door, 0x40 the security
door is open. When they are caught again the tasks go back
================
*/
lbool ObjectiveFreeWillyAndBilly::do_execute()
{
    static int s_old_level_task = 0;
    static bool still_doing_last_kinesis_power = false;
    bool willy_is_free;
    bool billy_is_free;

    check_humans_for_cleanup(1);

    if (process_cutscenes()) {
        return 1;
    }

    update_music();

    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    willy_is_free = m_g_willy_data_p && (m_g_willy_data_p->m_flags & PRISONER_FREE);
    billy_is_free = m_g_billy_data_p && (m_g_billy_data_p->m_flags & PRISONER_FREE);

    Check_Toilet_Door();

    if (need_to_play_task_speech(4, prisoner_freed_not_doing_swap_places)) {
        if (willy_is_free) {
            play_speech("FWAB_Task_03a", 0);
            set_cutscene(8, 0.0f);
        } else {
            play_speech("FWAB_Task_03b", 0);
            set_cutscene(9, 0.0f);
        }
    }

    if (need_to_play_task_speech(8, NULL)) {
        level_task |= 4;
        played_level_task_speech |= 4;

        if (willy_is_free) {
            play_speech("FWAB_Task_04b", 0);
            set_cutscene(10, 0.0f);
        } else {
            play_speech("FWAB_Task_04a", 0);
            set_cutscene(11, 0.0f);
        }
    }

    if (need_to_play_task_speech(0x10, prisoner_freed_not_doing_swap_places)) {
        if (m_g_willy_freed_first) {
            play_speech("FWAB_Task_05b", 0);
            set_cutscene(9, 0.0f);
        } else {
            play_speech("FWAB_Task_05a", 0);
            set_cutscene(8, 0.0f);
        }
    }

    if (need_to_play_task_speech(0x20, NULL)) {
        level_task |= 0x10;
        played_level_task_speech |= 0x10;
        play_speech("FWAB_Task_06", 0);

        if (s_old_level_task & 0x40) {
            set_cutscene(12, 0.0f);
        } else if (m_g_willy_freed_first) {
            set_cutscene(11, 0.0f);
        } else {
            set_cutscene(10, 0.0f);
        }
    }

    if (need_to_play_task_speech(0x40, NULL)) {
        play_speech("FWAB_Task_07", 0);
        set_cutscene(13, 0.0f);
    }

    if (!m_g_unlimited_time_cheat_enabled) {
        if (g_panel_p->its_past_the_hour(6, 1)) {
            g_panel_p->roll_out();
            play_speech("hc_gen_02", 0);
            input_mgr.set_client_exclusive(m_input_handle);
            set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED_OUT_OF_TIME);
        }
        if (!had_time_warning && g_panel_p->its_past_the_hour(3, 1)) {
            play_speech("hc_gen_01", 0);
            had_time_warning = 1;
        }
    }

    // Kinesis in front of the cells lets the key fall off the wall, once for each time
    if (still_doing_last_kinesis_power) {
        if (!is_power_going_off_in_room(POWER_KINESIS, BASEMENT_FLOOR, JAIL_CELLS_CORRIDOR_ROOM)) {
            still_doing_last_kinesis_power = false;
        }
    }
    if (!still_doing_last_kinesis_power) {
        if (m_g_cell_key_location == 0) {
            if (is_power_going_off_in_room(POWER_KINESIS, BASEMENT_FLOOR, JAIL_CELLS_CORRIDOR_ROOM)) {
                set_cutscene(21, 2.0f);
                still_doing_last_kinesis_power = true;
            }
        }
    }

    if (num_ghosts == 4 && (is_power_going_off_in_room(POWER_SPARKS, BASEMENT_FLOOR, 8) || m_g_release_electrospasm_cheat_enabled)) {
        release_trapped_ghost(4, 0);
        put_officers_on_alert(true, false);
        set_cutscene(5, 1.0f);
    }

    s_old_level_task = level_task;

    if (num_ghosts == 5) {
        level_task |= 2;
    }

    if (willy_is_free) {
        level_task |= 4;
        if (is_a_safe_area(m_g_willy_data_p->m_floor, m_g_willy_data_p->m_room)) {
            level_task |= 8;
        }
        if (!billy_is_free) {
            m_g_willy_freed_first = true;
        }
    }

    if (billy_is_free) {
        level_task |= 4;
        if (is_a_safe_area(m_g_billy_data_p->m_floor, m_g_billy_data_p->m_room)) {
            level_task |= 8;
        }
        if (!willy_is_free) {
            m_g_willy_freed_first = false;
        }
    }

    if (willy_is_free && billy_is_free) {
        level_task |= 0x10;

        if (!(level_task & 0x20)) {
            if ((is_a_safe_area(m_g_willy_data_p->m_floor, m_g_willy_data_p->m_room) && m_g_willy_data_p->is_in_same_sector(m_g_billy_data_p))
                    || is_through_security_door(m_g_willy_data_p) || is_through_security_door(m_g_billy_data_p)) {
                level_task |= 0x20;
                put_officers_on_alert(true, true);
            }
        }
    }

    // one of the two was caught again
    if ((level_task & ~0xF) && (played_level_task_speech & ~0xF)) {
        if (!willy_is_free || !billy_is_free) {
            if (level_task & 0x20) {
                put_officers_on_alert(true, false);
            }
            level_task = 0xF;
            played_level_task_speech = 7;
        }
    }

    // or both
    if ((level_task & ~7) && (played_level_task_speech & ~7)) {
        if (!willy_is_free && !billy_is_free) {
            if (level_task & 0x40) {
                put_officers_on_alert(true, false);
            }
            level_task = 3;
            played_level_task_speech = 1;
        }
    }

    if (level_task & 0x20) {
        if (security_door_open()) {
            level_task |= 0x40;
        }
    }

    if (level_task & 0x40) {
        if (!security_door_open() && (!is_through_security_door(m_g_willy_data_p) || !is_through_security_door(m_g_billy_data_p))) {
            level_task &= ~0x40;
            played_level_task_speech &= ~0x60;
        }
    }
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::prisoner_freed_not_doing_swap_places

Whether the brother who was freed last is in the picture, so that a camera can show him
================
*/
bool ObjectiveFreeWillyAndBilly::prisoner_freed_not_doing_swap_places()
{
    PrisonerData *prisoner_data_p;

    if (level_task & 0x10) {
        prisoner_data_p = m_g_willy_freed_first ? m_g_billy_data_p : m_g_willy_data_p;
    } else {
        prisoner_data_p = (m_g_willy_data_p->m_flags & PRISONER_FREE) ? m_g_willy_data_p : m_g_billy_data_p;
    }
    return prisoner_data_p->get_actor(NULL) && prisoner_data_p->get_actor(NULL)->get_render_body();
}

/*
================
ObjectiveFreeWillyAndBilly::security_door_open

The door between the basement and the stairs
================
*/
bool ObjectiveFreeWillyAndBilly::security_door_open()
{
    return door_stays_open(find_object_in_room("LOD0_00D_R-90X_R15_R07_LOCK", BASEMENT_FLOOR, STAIR_WELL_ROOM));
}

/*
================
ObjectiveFreeWillyAndBilly::is_through_security_door

Whether somebody is on the stairs or on the ground floor
================
*/
bool ObjectiveFreeWillyAndBilly::is_through_security_door(HumanData *human_data_p)
{
    return human_data_p && (human_data_p->m_floor == GROUND_FLOOR || human_data_p->m_room == STAIR_WELL_ROOM);
}

/*
================
ObjectiveFreeWillyAndBilly::entity_animator_callback

Called when something that moves has arrived: the key on the floor or in the cell, or Electrospasm. The camera that shows it is over then
================
*/
void ObjectiveFreeWillyAndBilly::entity_animator_callback(EntityAnimator *entity_animator_p, int action)
{
    if (action == 0) {
        if (entity_animator_p->m_object_handle == m_g_cell_key_object_handle) {
            if (m_g_cell_key_location == 1) {
                m_g_cell_key_location = 2;
            } else if (m_g_cell_key_location == 3) {
                m_g_cell_key_location = 4;
            }
            stop_cut_camera();
        } else if (entity_animator_p->m_object_handle == ghosts[4].npc_handle) {
            stop_cut_camera();
        }
    }
}

/*
================
ObjectiveFreeWillyAndBilly::process_cutscenes

Plays the scene that somebody has asked for with set_cutscene, once its delay is over; many scenes ask for the next one. -1 is none.
Returns true during the introduction, 0 to 4: the level stands still then
================
*/
bool ObjectiveFreeWillyAndBilly::process_cutscenes()
{
    static bool s_stop_prisoners_being_attracted = false;
    CutsceneCamera *camera_p;
    Vec4 from_offset;
    Vec4 from;
    Vec4 to;
    Vec4 lookat;

    if (get_cutscene() == -1) {
        return false;
    }
    if (decrement_cutscene_start_delay()) {
        return false;
    }

    camera_p = camera_mgr.get_cut_scene_camera_p();

    if (get_finished_early()) {
        set_cutscene(4, 0.0f);
    }

    // the brothers forget what attracts them while a camera shows them in their safe place
    if (s_stop_prisoners_being_attracted) {
        for (int i = 0; i < sizeof(prisoner_data) / sizeof(prisoner_data[0]); i++) {    // our name
            PrisonerData *prisoner_data_p = &prisoner_data[i];    // our name
            AIHuman *prisoner_ai_p;
            Actor *prisoner_p = prisoner_data_p->get_actor(&prisoner_ai_p);

            if (is_a_safe_area(prisoner_data_p->m_floor, prisoner_data_p->m_room)) {
                if (prisoner_ai_p->m_present_cando_p == cando_attracted_by_power) {
                    cando_clear_attract_bubble(prisoner_p, 0);
                    prisoner_data_p->stop_current_cando();
                    prisoner_data_p->m_hide_delay = 0.0f;
                }
            }
        }
        if (!camera_p) {
            s_stop_prisoners_being_attracted = false;
        }
    }

    switch (get_cutscene()) {
    case 0:                                 // the police station, floor by floor
        play_speech("FWAB_Intro", 0);
        from.set(-328.0f, 310.0f, -919.0f, 1.0f);
        to.set(367.0f, 316.0f, -1005.0f, 1.0f);
        lookat.set(138.0f, 58.0f, -311.0f, 1.0f);

        if (play_cut_cam(from, to, lookat, 2, 0.5f, 0.7f, 900.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        set_cutscene(1, 0.0f);
        break;
    case 1:
        if (!camera_p) {
            from.set(438.0f, -98.0f, -70.0f, 1.0f);
            to.set(-7.0f, -98.0f, -69.0f, 1.0f);
            lookat.set(217.0f, -164.0f, -240.0f, 1.0f);

            if (play_cut_cam(from, to, lookat, 0, 0.5f, 0.2f, 900.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            set_cutscene(2, 0.0f);
        }
        break;
    case 2:
        if (!camera_p) {
            from.set(162.0f, -98.0f, 305.0f, 1.0f);
            to.set(162.0f, -98.0f, 7.0f, 1.0f);
            lookat.set(75.0f, -130.0f, 111.0f, 1.0f);

            if (play_cut_cam(from, to, lookat, 0, 0.5f, 0.2f, 900.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            set_cutscene(3, 0.0f);
        }
        break;
    case 3:
        if (!camera_p) {
            if (get_finished_early()) {
                ScreenFadeObject *screen_fade_p = new ScreenFadeObject;

                screen_fade_p->set_name("ScreenFade");
                object_mgr.add_object(screen_fade_p);
                screen_fade_p->init(0.5f, 1.0f, 0.0f, 0, 0, 0, 1);
                set_finished_early(0);
            } else {
                from.set(-282.0f, -152.0f, -161.0f, 1.0f);
                to.set(-341.0f, -153.0f, -265.0f, 1.0f);
                lookat.set(-192.0f, -151.0f, -252.0f, 1.0f);

                if (play_cut_cam(from, to, lookat, 0, 0.5f, 0.13f, 600.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                    camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
                }
            }
            set_cutscene(4, 0.0f);
        }
        break;
    case 4:
        if (!camera_p) {
            if (need_to_play_task_speech(1, NULL)) {
                play_speech("FWAB_Task_01", 0);
            }
            set_cutscene(-1, 0.0f);
            set_finished_early(0);
        }
        break;
    case 5: {                               // Electrospasm comes out of the wall
        Entity *ghost_p = (Entity *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
        Vec3 pos = ghost_p->get_pos();
        Vec3 end_pos = pos + Vec3(-100.0f, 0.0f, 0.0f);
        Vec3 rot(0.0f, 180.0f, 0.0f);
        Vec3 end_rot(0.0f, 90.0f, 0.0f);

        m_entity_animator.set_entity(ghost_p);
        m_entity_animator.set_pos(pos, end_pos, 4.0f);
        m_entity_animator.set_rot(rot, end_rot, 4.0f);

        from_offset.set(-180.0f, 200.0f, 90.0f, 1.0f);
        start_cut_camera(ghosts[4].npc_handle, &from_offset, 0.0f, 1.0f, false);
        set_cutscene(6, 0.0f);
        break;
    }
    case 6:                                 // the cells
        if (is_cut_camera_finished()) {
            if (need_to_play_task_speech(2, NULL)) {
                play_speech("FWAB_Task_02", 0);
            }
            from.set(112.0f, 2.0f, -84.0f, 1.0f);
            to.set(242.0f, -2.0f, -77.0f, 1.0f);
            lookat.set(152.0f, -179.0f, -230.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.25f, 300.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            if (level_task == 3) {
                set_cutscene(7, 0.0f);
            } else {
                set_cutscene(-1, 0.0f);
            }
        }
        break;
    case 7:
        if (!camera_p) {
            from.set(174.0f, -141.0f, -186.0f, 1.0f);
            to.set(111.0f, -125.0f, -40.0f, 1.0f);
            lookat.set(111.0f, -125.0f, -40.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 480.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(-1, 0.0f);
        }
        break;
    case 8:                                 // Willy is out of the cell
    case 9:                                 // Billy is
        if (!camera_p) {
            PrisonerData *prisoner_data_p = (get_cutscene() == 8) ? m_g_willy_data_p : m_g_billy_data_p;

            if (prisoner_data_p->m_room == 9) {
                from.set(-454.0f, -81.0f, -288.0f, 1.0f);
                to.set(-453.0f, -111.0f, -282.0f, 1.0f);
                lookat.set(-366.0f, -178.0f, -127.0f, 1.0f);
                play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 300.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            } else {
                from_offset.set(-50.0f, 400.0f, 50.0f, 1.0f);
                start_cut_camera(prisoner_data_p->m_object_handle, 5.0f, &from_offset, false);
            }

            if (level_task & 0x10) {
                if (prisoner_data_p == m_g_willy_data_p) {
                    set_cutscene(11, 0.0f);
                } else {
                    set_cutscene(10, 0.0f);
                }
            } else {
                set_cutscene(-1, 0.0f);
            }
        }
        break;
    case 10:                                // Willy is in a safe place
    case 11:                                // Billy is
        if (is_cut_camera_finished()) {
            PrisonerData *prisoner_data_p = (get_cutscene() == 10) ? m_g_willy_data_p : m_g_billy_data_p;

            if (!prisoner_data_p->get_actor(NULL)) {
                set_cutscene(-1, 0.0f);
                return false;
            }

            s_stop_prisoners_being_attracted = true;

            if (prisoner_data_p->m_room == 9) {
                float time = (level_task & 0x10) ? 480.0f : 600.0f;

                from.set(-454.0f, -81.0f, -288.0f, 1.0f);
                to.set(-453.0f, -111.0f, -282.0f, 1.0f);
                lookat.set(-366.0f, -154.0f, -127.0f, 1.0f);
                play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, time, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            } else {
                from_offset.set(100.0f, 400.0f, 100.0f, 1.0f);
                start_cut_camera(prisoner_data_p->m_object_handle, 5.0f, &from_offset, false);
            }

            if (level_task & 0x20) {
                set_cutscene(12, 0.0f);
            } else if (!(level_task & 0x10)) {
                set_cutscene(6, 0.0f);
            } else {
                set_cutscene(-1, 0.0f);
            }
        }
        break;
    case 12:                                // the security door
        if (is_cut_camera_finished()) {
            from.set(0.0f, -113.0f, 16.0f, 1.0f);
            to.set(0.0f, -113.0f, -5.0f, 1.0f);
            lookat.set(-4.0f, -115.0f, -114.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 240.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(-1, 0.0f);
        }
        break;
    case 13:                                // the security door is open: the way out
        if (!camera_p) {
            from.set(-449.0f, -146.0f, -72.0f, 1.0f);
            to.set(-418.0f, -146.0f, -72.0f, 1.0f);
            lookat.set(-157.0f, -132.0f, -73.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.15f, 240.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(14, 0.0f);
        }
        break;
    case 14:
        if (!camera_p) {
            from.set(0.0f, -113.0f, 16.0f, 1.0f);
            to.set(0.0f, -113.0f, -5.0f, 1.0f);
            lookat.set(-4.0f, -115.0f, -114.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 240.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(15, 0.0f);
        }
        break;
    case 15:
        if (!camera_p) {
            from.set(-138.0f, -133.0f, -282.0f, 1.0f);
            to.set(-138.0f, 192.0f, -282.0f, 1.0f);
            lookat.set(16.0f, -16.0f, -112.0f, 1.0f);
            play_cut_cam(from, to, lookat, 1, 0.5f, 0.45f, 300.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(16, 0.0f);
        }
        break;
    case 16:
        if (!camera_p) {
            from.set(31.0f, 8.0f, -86.0f, 1.0f);
            to.set(85.0f, 11.0f, -21.0f, 1.0f);
            lookat.set(-363.0f, 32.0f, 127.0f, 1.0f);
            play_cut_cam(from, to, lookat, 1, 0.5f, 0.15f, 240.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(17, 0.0f);
        }
        break;
    case 17:
        if (!camera_p) {
            from.set(137.0f, -9.0f, 166.0f, 1.0f);
            to.set(106.0f, 4.0f, 197.0f, 1.0f);
            lookat.set(-2.0f, 1.0f, 326.0f, 1.0f);
            play_cut_cam(from, to, lookat, 1, 0.5f, 0.12f, 600.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(-1, 0.0f);
        }
        break;
    case 18:                                // an officer runs to the panic button
        if (is_cut_camera_finished()) {
            from.set(254.0f, -136.0f, -87.0f, 1.0f);
            to.set(154.0f, -132.0f, -87.0f, 1.0f);
            lookat.set(59.0f, -128.0f, -73.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.2f, 300.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(19, 0.0f);
        }
        break;
    case 19:
        if (is_cut_camera_finished()) {
            from.set(-50.0f, -136.0f, 78.0f, 1.0f);
            to.set(-50.0f, -136.0f, 77.0f, 1.0f);
            lookat.set(1.0f, -132.0f, 15.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.01f, 150.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(20, 0.0f);
        }
        break;
    case 20:
        if (is_cut_camera_finished()) {
            from.set(114.0f, -136.0f, -11.0f, 1.0f);
            to.set(74.0f, -112.0f, 260.0f, 1.0f);
            lookat.set(74.0f, -112.0f, 260.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.4f, 300.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            play_speech("FWAB_Panic_Button_Pressed", 0);
            set_cutscene(-1, 0.0f);
        }
        break;
    case 21:                                // the key falls off the wall
        if (is_cut_camera_finished()) {
            GeometryObject *object_p = find_object_in_room("LOD0_00O_R6_KEY", BASEMENT_FLOOR, JAIL_CELLS_CORRIDOR_ROOM);
            GeomObj *go_p;
            Vec3 pos = object_p->m_centre;

            go_p = new GeomObj;
            go_p->set_name("jail cell key");
            object_mgr.add_object(go_p);
            go_p->init(pos, object_p->m_name);

            m_g_cell_key_location = 1;
            m_g_cell_key_object_handle = go_p->get_handle();
            m_entity_animator.set_entity(m_g_cell_key_object_handle);

            ai_waypoint_s *ai_waypoint_p = find_cando_in_room(CANDO_KEY_FLOOR, BASEMENT_FLOOR, JAIL_CELLS_CORRIDOR_ROOM, 0);
            m_entity_animator.set_end_pos(ai_waypoint_p->point_x, ai_waypoint_p->point_y, ai_waypoint_p->point_z, 2.0f);
            m_entity_animator.make_freefall(true);

            from.set(232.0f, -136.0f, -87.0f, 1.0f);
            to.set(232.0f, -136.0f, -86.0f, 1.0f);
            lookat.set(155.0f, -150.0f, -71.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.01f, 300.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(22, 0.0f);
        }
        break;
    case 22:                                // and slides into cell 2
        if (is_cut_camera_finished()) {
            m_g_cell_key_location = 3;
            m_entity_animator.set_entity(m_g_cell_key_object_handle);

            ai_waypoint_s *ai_waypoint_p = find_cando_in_room(CANDO_KEY_FLOOR, BASEMENT_FLOOR, JAIL_CELL_2_ROOM, 0);
            m_entity_animator.set_end_pos(ai_waypoint_p->point_x, ai_waypoint_p->point_y, ai_waypoint_p->point_z, 4.0f);
            m_entity_animator.make_bounce(false);
            m_entity_animator.make_jitter(true);

            from.set(186.0f, -166.0f, -50.0f, 1.0f);
            to.set(186.0f, -166.0f, -51.0f, 1.0f);
            lookat.set(110.0f, -166.0f, -110.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 240.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(-1, 0.0f);
        }
        break;
    case 23:                                // somebody else has picked it up
        if (is_cut_camera_finished()) {
            from.set(232.0f, -136.0f, -87.0f, 1.0f);
            to.set(232.0f, -136.0f, -86.0f, 1.0f);
            lookat.set(155.0f, -140.0f, -71.0f, 1.0f);
            play_cut_cam(from, to, lookat, 0, 0.5f, 0.01f, 300.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES);
            set_cutscene(-1, 0.0f);
        }
        break;
    }

    return get_cutscene() >= 0 && get_cutscene() < 5;
}

/*
================
ObjectiveFreeWillyAndBilly::is_a_jail_cell
================
*/
bool ObjectiveFreeWillyAndBilly::is_a_jail_cell(int floor, int room)
{
    return floor == BASEMENT_FLOOR && room >= JAIL_CELL_2_ROOM && room <= JAIL_CELL_4_ROOM;
}

/*
================
ObjectiveFreeWillyAndBilly::is_in_jail_cell_area

A cell, or the corridor in front of the cells
================
*/
bool ObjectiveFreeWillyAndBilly::is_in_jail_cell_area(int floor, int room)
{
    return floor == BASEMENT_FLOOR
            && (room == JAIL_CELL_2_ROOM || room == JAIL_CELL_3_ROOM || room == JAIL_CELL_4_ROOM || room == JAIL_CELLS_CORRIDOR_ROOM);
}

/*
================
ObjectiveFreeWillyAndBilly::is_jail_cell_unoccupied

Whether no other prisoner is in the cell or on the way to the same place in it
================
*/
bool ObjectiveFreeWillyAndBilly::is_jail_cell_unoccupied(int cell_room, ai_waypoint_s *goto_jail_cando_ai_waypoint_p,
        Npc *prisoner_p)
{
    for (int i = 0; i < sizeof(prisoner_data) / sizeof(prisoner_data[0]); i++) {    // our name
        if (prisoner_data[i].m_object_handle != prisoner_p->get_handle()) {
            if (prisoner_data[i].m_floor == 0 && prisoner_data[i].m_room == cell_room) {
                return false;
            }

            ai_waypoint_s *waypoint_p = prisoner_data[i].get_ai()->m_waypoint_p;    // our name

            if (waypoint_p) {
                if (waypoint_p->point_x == goto_jail_cando_ai_waypoint_p->point_x
                        && waypoint_p->point_y == goto_jail_cando_ai_waypoint_p->point_y
                        && waypoint_p->point_z == goto_jail_cando_ai_waypoint_p->point_z) {
                    return false;
                }
            }
        }
    }
    return true;
}

/*
================
ObjectiveFreeWillyAndBilly::move_to_unoccupied_jail_cell

Sends a caught prisoner to the first empty cell. Returns false when there is none
================
*/
bool ObjectiveFreeWillyAndBilly::move_to_unoccupied_jail_cell(Npc *prisoner_p)
{
    for (int i = JAIL_CELL_2_ROOM; i <= JAIL_CELL_4_ROOM; i++) {
        ai_waypoint_s *goto_jail_cando_ai_waypoint_p = find_cando_in_room(CANDO_GO_TO_JAIL, 0, i, 0);

        if (goto_jail_cando_ai_waypoint_p && is_jail_cell_unoccupied(i, goto_jail_cando_ai_waypoint_p, prisoner_p)) {
            stop_current_cando((AIHuman *) prisoner_p->get_ai_p());
            move_to_cando(prisoner_p, goto_jail_cando_ai_waypoint_p, true);
            return true;
        }
    }
    return false;
}

/*
================
ObjectiveFreeWillyAndBilly::is_a_safe_area

The rooms where the brothers can wait for each other
================
*/
bool ObjectiveFreeWillyAndBilly::is_a_safe_area(int floor, int room)
{
    return (floor == BASEMENT_FLOOR && (room == 9 || room == 2 || room == STAIR_WELL_ROOM)) || (floor == GROUND_FLOOR && (room == 10 || room == 11));
}

/*
================
ObjectiveFreeWillyAndBilly::set_prisoner_free

Free prisoners do as they like and can flee. The others stay with what there is to do in a cell
================
*/
void ObjectiveFreeWillyAndBilly::set_prisoner_free(Npc *prisoner_p, bool set_free)
{
    PrisonerData *prisoner_data_p = (PrisonerData *) prisoner_p->get_user_data_p();

    if (set_free) {
        prisoner_p->set_like_todo_first_table(NULL, 0);
        humans[prisoner_p->m_panel_index].scare_reaction_flags = 0;
        humans[prisoner_p->m_panel_index].urgency = 1;
        prisoner_data_p->m_flags |= PRISONER_FREE;
    } else {
        prisoner_p->set_like_todo_first_table(prisoner_data_p->m_first_todos_p, prisoner_data_p->m_num_first_todos);
        humans[prisoner_p->m_panel_index].scare_reaction_flags = 1;
        humans[prisoner_p->m_panel_index].urgency = 0;
        prisoner_data_p->m_flags &= ~(PRISONER_FREE | PRISONER_GOES_FOR_KEY);
    }
}

/*
================
ObjectiveFreeWillyAndBilly::prisoner_ai_callback

Called often for Willy, Billy and Diane. Sets them free outside the cells and locks them up inside, hides them in safe places, puts the one
an officer has caught back to bed, and lets them take the key. The level is won when both brothers have reached the way out
================
*/
void ObjectiveFreeWillyAndBilly::prisoner_ai_callback(BaseAI *base_ai_p, AICallbackData ai_callback_data)
{
    HumanData::human_ai_callback_proxy(base_ai_p, ai_callback_data);

    if (ai_callback_data.reason != 0 && ai_callback_data.reason != 1) {
        return;
    }

    AIHuman *human_ai_p = (AIHuman *) base_ai_p;              // our name
    Npc *human_p = (Npc *) base_ai_p->get_parent_actor();     // our name
    PrisonerData *prisoner_data_p = (PrisonerData *) human_p->get_user_data_p();

    if (prisoner_data_p->has_changed_sector()) {
        bool coming_from_cell = is_a_jail_cell(prisoner_data_p->m_last_floor, prisoner_data_p->m_last_room);
        bool both_boyz_thru_security_door;

        if (is_a_jail_cell(prisoner_data_p->m_floor, prisoner_data_p->m_room) && !humans[human_p->m_panel_index].carrying_objects) {
            set_prisoner_free(human_p, false);
        } else if (coming_from_cell && !(prisoner_data_p->m_flags & PRISONER_COMES_ALONG)) {
            set_prisoner_free(human_p, true);
        }

        // the officers may flee only when both brothers don't need them any more
        both_boyz_thru_security_door = is_through_security_door(m_g_willy_data_p) && is_through_security_door(m_g_billy_data_p);

        for (int i = 0; i < sizeof(officer_data) / sizeof(officer_data[0]); i++) {    // our name
            Actor *officer_p = officer_data[i].get_actor(NULL);

            if (officer_p) {
                humans[officer_p->m_panel_index].vital = 0;
                if (!both_boyz_thru_security_door) {
                    humans[officer_p->m_panel_index].vital |= 1;
                }
            } else if (!both_boyz_thru_security_door) {
                play_speech("SCARED_VITAL_MORTAL_FAILURE", 0);
                g_panel_p->roll_out();
                set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED_VITAL_MORTAL_SCARED_AWAY);
            }
        }
        prisoner_data_p->m_hide_delay = 0.0f;
    }

    if (is_a_safe_area(prisoner_data_p->m_floor, prisoner_data_p->m_room) && human_ai_p->m_state_fp == &AIHuman::idle) {
        if (!(prisoner_data_p->m_flags & PRISONER_HIDES)) {
            if (prisoner_data_p->m_hide_delay <= 0.0f) {
                if (!base_ai_p->m_waypoint_p || base_ai_p->m_waypoint_p->anim_info != CANDO_HIDE) {
                    base_ai_p->actor_stop_findpath();
                    human_ai_p->set_new_cando_waypoint_any_floor(CANDO_HIDE);
                }
            }
        }
    }

    if (prisoner_data_p->m_flags & PRISONER_HIDES) {
        Vec3 hide_pos = prisoner_data_p->m_hide_pos;
        Vec3 pos = human_p->get_pos();

        if (pos.distance_xz2(hide_pos) > 100.0f) {
            cando_set_hidden(human_p, 0);
            prisoner_data_p->m_hide_delay = 30.0f;
        }
    }

    if (prisoner_data_p->m_hide_delay > 0.0f) {
        prisoner_data_p->m_hide_delay -= app_timer.get_frametime_passed_in_seconds();
    }

    // an officer was quicker
    if (base_ai_p->m_present_cando_p == cando_prisoner_pick_up_cell_key && m_g_cell_key_being_recovered) {
        prisoner_data_p->stop_current_cando();
    }

    if (prisoner_data_p->m_flags & PRISONER_GOES_IN) {
        if (base_ai_p->m_waypoint_p) {
            Vec3 target_pos;
            Vec3 prisoner_pos = human_p->get_pos();

            target_pos.x = base_ai_p->m_waypoint_p->point_x;
            target_pos.y = base_ai_p->m_waypoint_p->point_y;
            target_pos.z = base_ai_p->m_waypoint_p->point_z;

            if (target_pos.distance_xz2(prisoner_pos) < 25.0f) {
                set_prisoner_free(human_p, false);
                prisoner_data_p->stop_current_cando();
                prisoner_data_p->m_first_todos_done_flags = ~(1 << find_first_todo_index(CANDO_SIT_UPRIGHT, base_ai_p->m_like_todo_first_table_p,
                        base_ai_p->m_num_like_first_todos));

                // whoever comes to cell 2 takes the key from the others
                if (prisoner_data_p->m_floor == BASEMENT_FLOOR && prisoner_data_p->m_room == JAIL_CELL_2_ROOM) {
                    for (int i = 0; i < sizeof(prisoner_data) / sizeof(prisoner_data[0]); i++) {    // our name
                        Actor *prisoner2_p = prisoner_data[i].get_actor(NULL);

                        if (prisoner2_p != human_p && (humans[prisoner2_p->m_panel_index].carrying_objects & CARRY_KEY)) {
                            humans[prisoner2_p->m_panel_index].carrying_objects &= ~CARRY_KEY;
                            humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;
                        }
                    }
                }
            }
        }

        if (!base_ai_p->m_waypoint_p) {
            prisoner_data_p->m_flags &= ~(PRISONER_COMES_ALONG | PRISONER_GOES_IN);
        }

        if (!(prisoner_data_p->m_flags & PRISONER_GOES_IN)) {
            Actor *officer_p = (Actor *) object_mgr.get_object_ptr(prisoner_data_p->m_follower_handle);
            OfficerData *officer_data_p = (OfficerData *) officer_p->get_user_data_p();
            AIHuman *officer_ai_p = (AIHuman *) officer_p->get_ai_p();

            officer_ai_p->m_cando_uninterruptable = 0;
            officer_data_p->stop_following_target();

            if (&officer_data_p->m_human_s == &human_SgtProsky) {
                if ((m_g_willy_data_p && (m_g_willy_data_p->m_flags & PRISONER_FREE)) ||
                        (m_g_billy_data_p && (m_g_billy_data_p->m_flags & PRISONER_FREE))) {
                    humans[officer_p->m_panel_index].urgency = 2;
                }
            }

            if (officer_data_p->m_flags & OFFICER_PICKS_KEY_UP) {
                officer_ai_p->m_state_fp = &AIHuman::init_cando;
                officer_ai_p->do_cando(cando_officer_recover_cell_key);
                officer_ai_p->m_cando_uninterruptable = 1;
            }
        }
    } else if (m_g_cell_key_location == 4) {
        if (prisoner_data_p->m_floor == BASEMENT_FLOOR && prisoner_data_p->m_room == JAIL_CELL_2_ROOM) {
            prisoner_data_p->m_flags &= ~PRISONER_GOES_FOR_KEY;
        }
    }

    if ((m_g_cell_key_location == 2 || m_g_cell_key_location == 4) && !(prisoner_data_p->m_flags & PRISONER_GOES_FOR_KEY)
            && prisoner_data_p->m_floor == BASEMENT_FLOOR && prisoner_data_p->m_room == JAIL_CELL_2_ROOM) {
        prisoner_data_p->m_first_todos_done_flags = ~(1 << find_first_todo_index(CANDO_SET_ME_FREE, base_ai_p->m_like_todo_first_table_p,
                base_ai_p->m_num_like_first_todos));
        prisoner_data_p->m_flags |= PRISONER_GOES_FOR_KEY;
        human_p->get_ai_p()->stop_timers();
    }

    // the hidden key goes with the one who has it
    if (humans[human_p->m_panel_index].carrying_objects & CARRY_KEY) {
        Entity *key_p = (Entity *) object_mgr.get_object_ptr(m_g_cell_key_object_handle);    // our name

        if (key_p) {
            Vec3 pos = human_p->get_pos();
            key_p->set_pos(pos);
        }
    }

    if (!(prisoner_data_p->m_flags & PRISONER_IS_OUT)) {
        if (prisoner_data_p->m_floor == GROUND_FLOOR && prisoner_data_p->m_room == 14 && human_p->get_render_body()) {
            prisoner_data_p->m_flags |= PRISONER_IS_OUT;
            base_ai_p->m_cando_uninterruptable = 1;
            base_ai_p->actor_stop_findpath();
            human_ai_p->clear_waypoint_in_use();
            human_ai_p->set_new_cando_waypoint_any_floor(CANDO_END);
            humans[human_p->m_panel_index].urgency = 2;

            if (is_cut_camera_finished()) {
                Vec4 from_offset(450.0f, 150.0f, 100.0f, 1.0f);
                start_cut_camera(prisoner_data_p->m_object_handle, &from_offset, 0.0f, 0.0f, false);
            }

            if (m_g_willy_data_p && (m_g_willy_data_p->m_flags & PRISONER_IS_OUT) &&
                    m_g_billy_data_p && (m_g_billy_data_p->m_flags & PRISONER_IS_OUT)) {
                play_speech("FWAB_Success", 0);
                set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_RUNNING);    // the level is won
            }
        }
    }
}

/*
================
ObjectiveFreeWillyAndBilly::officer_ai_callback

Called often for the officers and the sergeant. Who follows a prisoner brings them to an empty cell; who has lost one, or misses one in the
cells, runs to the panic button. The one who finds the key picks it up and hangs it up again. Haid also fetches the pizza
================
*/
void ObjectiveFreeWillyAndBilly::officer_ai_callback(BaseAI *base_ai_p, AICallbackData ai_callback_data)
{
    HumanData::human_ai_callback_proxy(base_ai_p, ai_callback_data);

    if (ai_callback_data.reason != 0 && ai_callback_data.reason != 1) {
        return;
    }

    Npc *officer_p = (Npc *) base_ai_p->get_parent_actor();    // our name
    OfficerData *officer_data_p = (OfficerData *) officer_p->get_user_data_p();
    bool do_panic_button = false;

    if (&officer_data_p->m_human_s != &human_SgtProsky) {
        if (officer_data_p->m_floor != BASEMENT_FLOOR) {
            humans[officer_p->m_panel_index].cando_floor_check = -1;
        } else {
            humans[officer_p->m_panel_index].cando_floor_check = 0;
        }
    }

    if (officer_data_p->m_flags & HUMAN_FOLLOWS_HUMAN) {
        Npc *prisoner_p = (Npc *) object_mgr.get_object_ptr(officer_data_p->m_target_handle);
        BaseAI *prisoner_ai_p = prisoner_p->get_ai_p();         // our name
        PrisonerData *prisoner_data_p = (PrisonerData *) prisoner_p->get_user_data_p();

        if (!(prisoner_data_p->m_flags & PRISONER_COMES_ALONG)) {
            if (officer_data_p->m_target_dist2 < 1600.0f) {
                if (officer_data_p->calc_target_y_dist() < 40.0f) {
                    humans[officer_p->m_panel_index].urgency = 0;
                    humans[prisoner_p->m_panel_index].urgency = 0;

                    if (move_to_unoccupied_jail_cell(prisoner_p)) {
                        prisoner_data_p->m_flags |= PRISONER_COMES_ALONG;
                    }
                } else {
                    officer_data_p->stop_following_target();
                    humans[officer_p->m_panel_index].urgency = 1;
                }
            }
        } else if (!(prisoner_data_p->m_flags & PRISONER_GOES_IN)) {
            if (is_in_jail_cell_area(prisoner_data_p->m_floor, prisoner_data_p->m_room)) {
                if (move_to_unoccupied_jail_cell(prisoner_p)) {
                    prisoner_data_p->m_flags |= PRISONER_GOES_IN;
                }
            }
        }

        // not seen for five seconds, or hidden
        if (app_timer.get_total_time() - officer_data_p->m_time_target_last_sensed >= 5.0f || (prisoner_data_p->m_flags & PRISONER_HIDES)) {
            if (prisoner_data_p->m_flags & PRISONER_COMES_ALONG) {
                prisoner_ai_p->m_cando_uninterruptable = 0;
                prisoner_data_p->stop_current_cando();
                prisoner_data_p->m_flags &= ~(PRISONER_COMES_ALONG | PRISONER_GOES_IN);
            }
            officer_data_p->stop_following_target();
            do_panic_button = true;
            humans[officer_p->m_panel_index].urgency = 0;
            base_ai_p->m_cando_uninterruptable = 0;
        }
    }

    if (!(officer_data_p->m_flags & (HUMAN_FOLLOWS_OBJECT | HUMAN_FOLLOWS_HUMAN)) && !m_g_ignore_escaped_prisoners_cheat_enabled) {
        for (int i = 0; i < sizeof(prisoner_data) / sizeof(prisoner_data[0]); i++) {
            PrisonerData *prisoner_data_p = &prisoner_data[i];
            Actor *prisoner_p = (Actor *) object_mgr.get_object_ptr(prisoner_data_p->m_object_handle);

            if (!(prisoner_data_p->m_flags & (HUMAN_IS_FOLLOWED | PRISONER_COMES_ALONG))) {
                if (prisoner_data_p->m_floor == officer_data_p->m_floor && prisoner_data_p->m_room == officer_data_p->m_room
                        && prisoner_p->get_render_body()
                        && !(prisoner_data_p->m_flags & PRISONER_HIDES) && !is_a_jail_cell(prisoner_data_p->m_floor, prisoner_data_p->m_room)) {
                    float angle;
                    float distance = 500.0f;

                    if (officer_p->get_distance_to_target_within_viewcone(prisoner_p, 80.0f, -80.0f, distance, angle, 0)) {
                        // BUG: ABS has no brackets round its argument, so for a higher prisoner this is -y - y
                        if (ABS(officer_p->get_pos().y - prisoner_p->get_pos().y) < 500.0f) {
                            do_panic_button = false;
                            officer_data_p->stop_current_cando();
                            officer_data_p->follow_target(prisoner_data_p, false);
                            humans[officer_p->m_panel_index].urgency = 1;
                            break;
                        }
                    }
                }

                // an empty cell is seen from the corridor
                if (is_in_jail_cell_area(officer_data_p->m_floor, officer_data_p->m_room)) {
                    if (!is_a_jail_cell(prisoner_data_p->m_floor, prisoner_data_p->m_room)) {
                        do_panic_button = true;
                    }
                }
            }
        }
    }

    if (!(officer_data_p->m_flags & HUMAN_FOLLOWS_HUMAN)) {
        if (officer_data_p->m_flags & OFFICER_GOES_FOR_KEY) {
            if (officer_data_p->m_flags & OFFICER_PICKS_KEY_UP) {
                return;
            }
            if (!(officer_data_p->m_flags & HUMAN_FOLLOWS_OBJECT)) {
                officer_data_p->stop_current_cando();
                officer_data_p->follow_target(m_g_cell_key_object_handle);
            }
            if (officer_data_p->m_target_dist2 < 625.0f) {
                officer_data_p->stop_following_target();
                officer_data_p->start_new_cando(cando_officer_recover_cell_key);
                base_ai_p->m_cando_uninterruptable = 1;
                officer_data_p->m_flags |= OFFICER_PICKS_KEY_UP;

                for (int i = 0; i < sizeof(prisoner_data) / sizeof(prisoner_data[0]); i++) {
                    PrisonerData *prisoner_data_p = &prisoner_data[i];                                                // our name
                    Actor *prisoner_p = (Actor *) object_mgr.get_object_ptr(prisoner_data_p->m_object_handle);        // our name

                    prisoner_data_p->m_flags &= ~PRISONER_GOES_FOR_KEY;
                    humans[prisoner_p->m_panel_index].carrying_objects &= ~CARRY_KEY;
                }
            }
            return;
        }
    }

    if (!base_ai_p->m_cando_uninterruptable) {
        if (is_in_jail_cell_area(officer_data_p->m_floor, officer_data_p->m_room)) {
            if (!m_g_cell_key_being_recovered) {
                if (m_g_cell_key_location == 2 || m_g_cell_key_location == 4
                        || (m_g_cell_key_location == 5 && can_detect_keyholder(officer_data_p))) {
                    officer_data_p->m_flags |= OFFICER_GOES_FOR_KEY;
                    m_g_cell_key_being_recovered = true;
                }
            }
        }
    }

    // the pizza comes half a minute after somebody has ordered it
    if (&officer_data_p->m_human_s == &human_OfficerHaid && !(officer_data_p->m_flags & HUMAN_FOLLOWS_HUMAN)) {
        if (!base_ai_p->m_cando_uninterruptable && m_g_time_ordered_pizza != 0.0f) {
            if (app_timer.get_total_time() - m_g_time_ordered_pizza > 30.0f) {
                m_g_time_ordered_pizza = 0.0f;
                base_ai_p->actor_stop_findpath();
                ((AIHuman *) base_ai_p)->set_new_cando_waypoint_any_floor(CANDO_PICKUP_PIZZA);
                humans[officer_p->m_panel_index].mind_control_cando = CANDO_PICKUP_PIZZA;
                cando_keep_doors_open(officer_p, 1);
                cando_set_thought_bubble(officer_p, (int) &bubble_pizza_id);
                hide_pizza_box(0, true);
                hide_pizza_box(1, false);
            }
        }
    }

    if (do_panic_button && !m_g_panic_mode && &officer_data_p->m_human_s != &human_SgtProsky
            && app_timer.get_total_time() - m_g_time_last_panic_finished > 600.0f) {
        if (base_ai_p->m_present_cando_p != cando_panic_attack && ((AIHuman *) base_ai_p)->find_cando(CANDO_PANIC_BUTTON, 0)) {
            humans[officer_p->m_panel_index].urgency = 2;
            officer_data_p->start_new_cando(cando_panic_attack);

            if (!camera_mgr.get_cut_scene_camera_p() && !m_g_panic_cutscene_done_before) {
                m_g_panic_cutscene_done_before = true;
                set_cutscene(18, 0.0f);
            }
        }
    }

    if (officer_data_p->has_changed_sector() && base_ai_p->m_num_like_todos == 0) {
        put_officer_on_alert(officer_p, true, false);
    }
}

/*
================
ObjectiveFreeWillyAndBilly::sergeant_ai_callback

Called often for sergeant Prosky, who does what the officers do and more: in an alarm the sergeant and Luke run about downstairs and look
into every room. Afterwards Luke goes back with the sergeant
================
*/
void ObjectiveFreeWillyAndBilly::sergeant_ai_callback(BaseAI *base_ai_p, AICallbackData ai_callback_data)
{
    officer_ai_callback(base_ai_p, ai_callback_data);

    if (ai_callback_data.reason != 0 && ai_callback_data.reason != 1) {
        return;
    }

    SergeantData *sergeant_data_p = (SergeantData *) base_ai_p->get_parent_actor()->get_user_data_p();
    Npc *sergeant_p = (Npc *) base_ai_p->get_parent_actor();                                                        // our name
    Npc *luke_p = m_g_luke_data_p ? (Npc *) object_mgr.get_object_ptr(m_g_luke_data_p->m_object_handle) : NULL;     // our name

    if (m_g_panic_mode) {
        if (!(sergeant_data_p->m_flags & SERGEANT_SEARCHES)) {
            sergeant_data_p->m_flags |= SERGEANT_SEARCHES;
            sergeant_data_p->m_room_check_count = 0;
            base_ai_p->stop_timers();
            sergeant_data_p->stop_current_cando();
            sergeant_p->set_like_todo_first_table(NULL, 0);
            sergeant_p->set_like_todo_table(sergeant_panicking_like_todos, 6);
            humans[sergeant_p->m_panel_index].cando_floor_check = 0;
            humans[sergeant_p->m_panel_index].urgency = 2;

            if (m_g_luke_data_p) {
                luke_p->get_ai_p()->stop_timers();
                m_g_luke_data_p->stop_current_cando();
                m_g_luke_data_p->follow_target(sergeant_data_p, false);
                luke_p->set_like_todo_first_table(NULL, 0);
                luke_p->set_like_todo_table(luke_panicking_like_todos, 6);
                humans[luke_p->m_panel_index].cando_floor_check = 0;
                humans[luke_p->m_panel_index].urgency = 2;
            }
        }

        if (m_g_luke_data_p && (m_g_luke_data_p->m_flags & HUMAN_FOLLOWS_HUMAN)) {
            if (m_g_luke_data_p->m_floor == BASEMENT_FLOOR && m_g_luke_data_p->m_room == 7) {
                m_g_luke_data_p->stop_following_target();
            }
        }
    } else {
        if (sergeant_data_p->m_flags & SERGEANT_SEARCHES) {
            sergeant_data_p->m_flags &= ~SERGEANT_SEARCHES;
            sergeant_p->set_like_todo_first_table(sergeant_data_p->m_first_todos_p, sergeant_data_p->m_num_first_todos);
            sergeant_p->set_like_todo_table(sergeant_data_p->m_like_todos_p, sergeant_data_p->m_num_like_todos);
            humans[sergeant_p->m_panel_index].cando_floor_check = 1;
            humans[sergeant_p->m_panel_index].urgency = 0;
            sergeant_data_p->m_flags |= SERGEANT_GOES_BACK;
            m_g_luke_data_p->follow_target(sergeant_data_p, false);

            if (m_g_luke_data_p) {
                luke_p->set_like_todo_first_table(m_g_luke_data_p->m_first_todos_p, m_g_luke_data_p->m_num_first_todos);
                luke_p->set_like_todo_table(m_g_luke_data_p->m_like_todos_p, m_g_luke_data_p->m_num_like_todos);
                humans[luke_p->m_panel_index].cando_floor_check = 1;
                humans[luke_p->m_panel_index].urgency = 0;
            }
        }

        if (sergeant_data_p->m_flags & SERGEANT_GOES_BACK) {
            // Luke waits downstairs until the sergeant is on the stairs
            if (sergeant_data_p->m_floor == BASEMENT_FLOOR && sergeant_data_p->m_room == STAIR_WELL_ROOM) {
                m_g_luke_data_p->follow_target(sergeant_data_p, false);
                sergeant_data_p->m_flags &= ~SERGEANT_GOES_BACK;
            }
        } else if (m_g_luke_data_p->m_flags & HUMAN_FOLLOWS_HUMAN) {
            if (m_g_luke_data_p->m_floor == GROUND_FLOOR && m_g_luke_data_p->m_room == 3) {
                m_g_luke_data_p->stop_following_target();
            }
        }
    }
}

/*
================
ObjectiveFreeWillyAndBilly::can_detect_keyholder

Whether somebody notices the prisoner who has the key: both are in the same room, or both in the cells or the corridor in front of them
================
*/
bool ObjectiveFreeWillyAndBilly::can_detect_keyholder(HumanData *human_data_p)
{
    bool human_is_in_jail_cell_area = is_in_jail_cell_area(human_data_p->m_floor, human_data_p->m_room);

    for (int i = 0; i < sizeof(prisoner_data) / sizeof(prisoner_data[0]); i++) {    // our name
        PrisonerData *prisoner_data_p = &prisoner_data[i];    // our name
        Actor *prisoner_p = (Actor *) object_mgr.get_object_ptr(prisoner_data_p->m_object_handle);    // our name

        if (humans[prisoner_p->m_panel_index].carrying_objects & CARRY_KEY) {
            if ((human_is_in_jail_cell_area && is_in_jail_cell_area(prisoner_data_p->m_floor, prisoner_data_p->m_room))
                    || human_data_p->is_in_same_sector(prisoner_data_p)) {
                return true;
            }
        }
    }
    return false;
}

/*
================
ObjectiveFreeWillyAndBilly::can_unlock_door

Decides at every locked door whether this person can open it: with the key, but no prisoner can open the security door, and everybody who is
being led to a cell. The others have to turn back. Whoever leaves doors open or shuts them does so here
================
*/
bool ObjectiveFreeWillyAndBilly::can_unlock_door(Actor *actor_p, GeometryObject *door_p)
{
    HumanData *human_data_p = (HumanData *) actor_p->get_user_data_p();
    bool door_will_open;

    if (m_g_skeleton_keys_cheat_enabled ||
            (human_data_p->m_flags & (HUMAN_IS_PRISONER | PRISONER_COMES_ALONG)) == (HUMAN_IS_PRISONER | PRISONER_COMES_ALONG)) {
        door_will_open = true;
    } else if ((human_data_p->m_flags & HUMAN_IS_PRISONER) && stristr(door_p->m_name, "R15_R07")) {
        door_will_open = false;
    } else {
        door_will_open = humans[actor_p->m_panel_index].carrying_objects & CARRY_KEY;
    }

    if (door_will_open) {
        if (human_data_p->m_flags & HUMAN_LEAVES_DOORS_OPEN) {
            if (!is_a_jail_cell(human_data_p->m_floor, human_data_p->m_room)) {
                keep_door_open(door_p, 1);
            }
        } else if (human_data_p->m_flags & HUMAN_SHUTS_DOORS) {
            keep_door_open(door_p, 0);
        }
    } else {
        actor_p->stop_findpath_if_needs_to_go_through_door_and_its_not_already_open(door_p);
    }

    return door_will_open;
}

/*
================
ObjectiveFreeWillyAndBilly::hide_pizza_box

Hides or shows the open box on the table downstairs (0) or the one on the ground floor (1)
================
*/
void ObjectiveFreeWillyAndBilly::hide_pizza_box(int which_box, bool hide)
{
    GeometryObject *objects_p[2];

    if (which_box == 0) {
        objects_p[0] = find_object_in_room("LOD0_00O_PIZZABOX02", 0, 4);
        objects_p[1] = find_object_in_room("LOD0_00O_PIZZABOX03", 0, 4);
    } else {
        objects_p[0] = find_object_in_room("LOD0_12O_PIZZABOX00", 1, 14);
        objects_p[1] = find_object_in_room("LOD0_12O_PIZZABOX01", 1, 14);
    }

    for (int i = 0; i < 2; i++) {
        if (hide) {
            objects_p[i]->m_flags |= GEOM_HIDDEN;
        } else {
            objects_p[i]->m_flags &= ~GEOM_HIDDEN;
        }
    }
}

/*
================
ObjectiveFreeWillyAndBilly::put_officers_on_alert

Haid and Sutton patrol, or they go about their usual things
================
*/
void ObjectiveFreeWillyAndBilly::put_officers_on_alert(bool make_alert, bool do_less_patrolling)
{
    for (int i = 0; i < sizeof(officer_data) / sizeof(officer_data[0]); i++) {
        Npc *officer_p = (Npc *) object_mgr.get_object_ptr(officer_data[i].m_object_handle);    // our name

        put_officer_on_alert(officer_p, make_alert, do_less_patrolling);
    }
}

/*
================
ObjectiveFreeWillyAndBilly::put_officer_on_alert

With do_less_patrolling the officer patrols less often
================
*/
void ObjectiveFreeWillyAndBilly::put_officer_on_alert(Npc *officer_p, bool make_alert, bool do_less_patrolling)
{
    if (make_alert) {
        officer_p->set_like_todo_first_table(NULL, 0);

        if (do_less_patrolling) {
            officer_p->set_like_todo_table(officer_less_frequent_patrolling_like_todos, 19);
        } else {
            officer_p->set_like_todo_table(officer_like_todos, 8);
        }
    } else {
        officer_p->set_like_todo_first_table(officer_not_alert_first_todos, 4);
        officer_p->set_like_todo_table(NULL, 0);
    }
}

/*
================
ObjectiveFreeWillyAndBilly::init_human

Called for every person of the level after it is made. Everybody but the prisoners has a key; Luke and Dr Begley stay on the ground floor
================
*/
void ObjectiveFreeWillyAndBilly::init_human(Npc *human_p, HumanData *human_data_p)
{
    if (&human_data_p->m_human_s == &human_Willy) {
        m_g_willy_data_p = (PrisonerData *) human_data_p;
    } else if (&human_data_p->m_human_s == &human_Billy) {
        m_g_billy_data_p = (PrisonerData *) human_data_p;
    } else if (&human_data_p->m_human_s != &human_Diane) {
        humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;

        if (&human_data_p->m_human_s == &human_Luke) {
            m_g_luke_data_p = human_data_p;
        }
    }

    if (&human_data_p->m_human_s == &human_Luke || &human_data_p->m_human_s == &human_DrBegley) {
        humans[human_p->m_panel_index].cando_floor_check = 1;
    }

    human_p->m_can_unlock_door_callback = &ObjectiveFreeWillyAndBilly::can_unlock_door;
    human_p->get_ai_p()->m_sociable = 0;
}

/*
================
ObjectiveFreeWillyAndBilly::init_prisoner

The level is lost when Willy or Billy flees
================
*/
void ObjectiveFreeWillyAndBilly::init_prisoner(Npc *human_p, HumanData *human_data_p)
{
    init_human(human_p, human_data_p);

    human_data_p->m_flags |= HUMAN_IS_PRISONER;
    humans[human_p->m_panel_index].scare_reaction_flags = 1;

    if (&human_data_p->m_human_s != &human_Diane) {
        humans[human_p->m_panel_index].vital |= 1;
    }
}

/*
================
ObjectiveFreeWillyAndBilly::init_officer

Haid and Sutton stay in the basement, and the level is lost when one of them flees. The sergeant stays on the ground floor
================
*/
void ObjectiveFreeWillyAndBilly::init_officer(Npc *human_p, HumanData *human_data_p)
{
    init_human(human_p, human_data_p);

    if (&human_data_p->m_human_s == &human_OfficerHaid || &human_data_p->m_human_s == &human_OfficerSutton) {
        humans[human_p->m_panel_index].cando_floor_check = 0;
    } else if (&human_data_p->m_human_s == &human_SgtProsky) {
        humans[human_p->m_panel_index].cando_floor_check = 1;
    }

    if (&human_data_p->m_human_s != &human_SgtProsky) {
        humans[human_p->m_panel_index].vital |= 1;
    }
}

/*
================
ObjectiveFreeWillyAndBilly::level_init

The five ghosts, of which Electrospasm is still trapped in the basement, and the eight people
================
*/
void ObjectiveFreeWillyAndBilly::level_init()
{
    preload_character_resources("ClatterClaws", 1);
    preload_character_resources("TerrorEyes", 1);
    preload_character_resources("RainDancer", 1);
    preload_character_resources("CogJammer", 1);
    preload_character_resources("Electrospasm", 1);

    ghosts[0] = ghost_clatterclaws;
    ghosts[1] = ghost_terroreyes;
    ghosts[2] = ghost_raindancer;
    ghosts[3] = ghost_cogjammer;
    ghosts[4] = ghost_electrospasm;
    ghosts[4].life = 10.0f;

    num_ghosts = 5;
    max_ghosts = 5;

    Npc *ghost_p = create_trapped_ghost(4, Vec3(-172.0f, -176.0f, -240.0f));    // our name
    ghost_p->set_dir(Vec3(-1.0f, 0.0f, 0.0f));

    num_humans = 0;
    __create_humans(prisoner_data, sizeof(prisoner_data) / sizeof(prisoner_data[0]), sizeof(prisoner_data[0]), init_prisoner, prisoner_ai_callback);
    __create_humans(officer_data, sizeof(officer_data) / sizeof(officer_data[0]), sizeof(officer_data[0]), init_officer, officer_ai_callback);
    __create_humans(sergeant_data, sizeof(sergeant_data) / sizeof(sergeant_data[0]), sizeof(sergeant_data[0]), init_officer, sergeant_ai_callback);
    __create_humans(others_data, sizeof(others_data) / sizeof(others_data[0]), sizeof(others_data[0]), init_human,
            HumanData::human_ai_callback_proxy);

    g_panel_p->load_ghost_panel_level_resources();

    num_ghosts--;
    current_floor = 0;
    plasm = 3;
    display_plasm = 0;
    max_plasm = global_max_plasm;
    hours_before_midnight = 5;
    plasm_level_regen = 3;

    m_g_time_last_panic_finished = app_timer.get_total_time() - 999.0f;
    m_g_time_ordered_pizza = 0.0f;
    m_g_panic_mode = false;
    hide_pizza_box(0, true);
    hide_pizza_box(1, true);

    sound_mgr.play_music_stream("level_start_1", 1);
}

/*
================
ObjectiveFreeWillyAndBilly::cando_is_not_already_done

Asked for each thing in the table of a person's first things to do: only the one that choose_random_flag has chosen may be done. It is chosen
anew each time, so that nobody does the same thing twice in a row. Nobody does any while a power attracts them or controls their mind
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_is_not_already_done(Actor *actor_p, int flag_bit_num, ai_waypoint_s *waypoint_p)
{
    HumanData *human_data_p;
    can_dos_first_s *first_todos_p;
    int num_first_todos;
    int flag;

    if (m_g_in_choose_random_flag_function) {
        return 1;
    }

    if (actor_p->get_ai_p()->m_waypoint_p && actor_p->get_ai_p()->m_waypoint_p->anim_info == CANDO_ATTRACTED_BY_POWER) {
        return 0;
    }

    if (humans[actor_p->m_panel_index].mind_control_cando != CANDO_NULL
            || (humans[actor_p->m_panel_index].mind_control_first_todo_p
                    && humans[actor_p->m_panel_index].mind_control_first_todo_p->cando != CANDO_NULL)) {
        return 0;
    }

    human_data_p = (HumanData *) actor_p->get_user_data_p();
    first_todos_p = actor_p->get_ai_p()->m_like_todo_first_table_p;
    num_first_todos = actor_p->get_ai_p()->m_num_like_first_todos;
    flag = 1 << flag_bit_num;

    if (human_data_p->m_first_todos_done_flags == -1) {
        human_data_p->m_first_todos_done_flags = ~choose_random_flag(actor_p, first_todos_p, num_first_todos, 0);
    }

    if (!(human_data_p->m_first_todos_done_flags & flag)) {
        if (num_first_todos > 1) {
            human_data_p->m_first_todos_done_flags = ~choose_random_flag(actor_p, first_todos_p, num_first_todos, flag);
        }
        return 1;
    }
    return 0;
}

/*
================
ObjectiveFreeWillyAndBilly::choose_random_flag

Chooses one of the things to do by chance, as a bit, but none of flags_to_exclude and none that can't be done in this room now. Returns 0 when
it finds none in ten tries for each
================
*/
int ObjectiveFreeWillyAndBilly::choose_random_flag(Actor *actor_p, can_dos_first_s *first_todos_p, int num_flags,
        int flags_to_exclude)
{
    for (int tries = 0; tries < num_flags * 10; tries++) {
        int n = (int) get_random_number((float) (num_flags - 1));
        int flag = 1 << n;

        if (!(flags_to_exclude & flag)) {
            ai_waypoint_s *ai_waypoint_p;
            bool can_be_done;

            ai_waypoint_p = ((AIHuman *) actor_p->get_ai_p())->get_new_cando_waypoint_room_only(first_todos_p[n].cando);
            if (ai_waypoint_p) {
                if (first_todos_p[n].data) {
                    m_g_in_choose_random_flag_function = 1;
                    can_be_done = ((lbool (*)(Actor *, int, ai_waypoint_s *)) first_todos_p[n].data)(actor_p,
                            first_todos_p[n].data2, ai_waypoint_p);
                    m_g_in_choose_random_flag_function = 0;
                } else {
                    can_be_done = true;
                }
            } else {
                can_be_done = false;
            }

            if (can_be_done) {
                return flag;
            }
        }
    }
    return 0;
}

/*
================
ObjectiveFreeWillyAndBilly::find_first_todo_index

The place of something to do in a table, or -1
================
*/
int ObjectiveFreeWillyAndBilly::find_first_todo_index(can_dos_e cando, can_dos_first_s *like_todo_first_table_p, int num_like_first_todos)
{
    for (int i = 0; i < num_like_first_todos; i++) {
        if (like_todo_first_table_p[i].cando == cando) {
            return i;
        }
    }
    return -1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_set_panic_mode

Somebody has pressed the panic button (flag is 1), or the alarm is over
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_set_panic_mode(Actor *actor_p, int flag)
{
    m_g_panic_mode = flag != 0;
    humans[actor_p->m_panel_index].urgency = 0;
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_all_rooms_checked

Counts the rooms that the sergeant has looked into. After nine the alarm is over. Returns 1 then
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_all_rooms_checked(Actor *actor_p, int not_used)
{
    SergeantData *sergeant_data_p = (SergeantData *) actor_p->get_user_data_p();    // our name

    if (&sergeant_data_p->m_human_s == &human_SgtProsky) {
        sergeant_data_p->m_room_check_count++;
        if (sergeant_data_p->m_room_check_count == 9) {
            m_g_panic_mode = false;
            m_g_time_last_panic_finished = app_timer.get_total_time();
            humans[actor_p->m_panel_index].cando_floor_check = 1;
            return 1;
        }
    }
    return 0;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_actor_not_in_jail_cell_2

Cell 2 is the one that the key slides into
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_actor_not_in_jail_cell_2(Actor *actor_p, int not_used)
{
    HumanData *human_data_p = (HumanData *) actor_p->get_user_data_p();    // our name

    return human_data_p->m_floor != BASEMENT_FLOOR || human_data_p->m_room != JAIL_CELL_2_ROOM;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_check_key_on_floor

Whether the key lies on the floor of the corridor
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_check_key_on_floor(Actor *actor_p, int not_used)
{
    return m_g_cell_key_location == 2;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_check_key_in_cell_and_not_being_recovered

Whether the key lies in the cell of this person, and no officer is on the way to it
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_check_key_in_cell_and_not_being_recovered(Actor *actor_p, int not_used)
{
    if (cando_actor_not_in_jail_cell_2(actor_p, not_used) || m_g_cell_key_being_recovered) {
        return 0;
    }
    return m_g_cell_key_location == 4;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_pick_up_cell_key

Gives the key to somebody. When that isn't a prisoner and somebody is still locked up in cell 2, a camera shows it
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_pick_up_cell_key(Actor *actor_p, int not_used)
{
    Entity *key_p = (Entity *) object_mgr.get_object_ptr(m_g_cell_key_object_handle);    // our name

    if (key_p) {
        key_p->set_flag(ENT_FLAG_ENT_HIDDEN);
        key_p->set_flag(ENT_FLAG_HAS_BVOL);
        humans[actor_p->m_panel_index].carrying_objects |= CARRY_KEY;
        m_g_cell_key_location = 5;

        if (!(((HumanData *) actor_p->get_user_data_p())->m_flags & HUMAN_IS_PRISONER)) {
            for (unsigned int i = 0; i < sizeof(prisoner_data) / sizeof(prisoner_data[0]); i++) {    // our name
                Actor *prisoner_p = prisoner_data[i].get_actor(NULL);    // our name

                if (!cando_actor_not_in_jail_cell_2(prisoner_p, 0) && !(prisoner_data[i].m_flags & PRISONER_FREE)) {
                    set_cutscene(23, 0.0f);
                    break;
                }
            }
        }
    }
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_officer_replace_cell_key_on_wall

An officer hangs the key up again
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_officer_replace_cell_key_on_wall(Actor *actor_p, int not_used)
{
    ((HumanData *) actor_p->get_user_data_p())->m_flags &= ~(OFFICER_GOES_FOR_KEY | OFFICER_PICKS_KEY_UP);
    m_g_cell_key_location = 0;
    remove_animated_cell_key();
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_set_prisoner_free
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_set_prisoner_free(Actor *actor_p, int not_used)
{
    set_prisoner_free((Npc *) actor_p, true);
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_keep_doors_open

Whether this person leaves the doors open from now on
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_keep_doors_open(Actor *actor_p, int keep_open)
{
    HumanData *human_data_p = (HumanData *) actor_p->get_user_data_p();    // our name

    human_data_p->m_flags &= ~HUMAN_LEAVES_DOORS_OPEN;
    if (keep_open) {
        human_data_p->m_flags |= HUMAN_LEAVES_DOORS_OPEN;
    }
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_shut_open_doors

Whether this person shuts the doors that others have left open
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_shut_open_doors(Actor *actor_p, int shut_em)
{
    HumanData *human_data_p = (HumanData *) actor_p->get_user_data_p();    // our name

    human_data_p->m_flags &= ~HUMAN_SHUTS_DOORS;
    if (shut_em) {
        human_data_p->m_flags |= HUMAN_SHUTS_DOORS;
    }
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_order_pizza

Starts the time until the pizza comes, unless it is running already
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_order_pizza(Actor *actor_p, int not_used)
{
    if (m_g_time_ordered_pizza == 0.0f) {
        m_g_time_ordered_pizza = app_timer.get_total_time();
    }
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_hide_pizza_box
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_hide_pizza_box(Actor *actor_p, int which_one)
{
    hide_pizza_box(which_one, true);
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_show_pizza_box
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_show_pizza_box(Actor *actor_p, int which_one)
{
    hide_pizza_box(which_one, false);
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_set_eating_pizza
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_set_eating_pizza(Actor *actor_p, int is_eating)
{
    HumanData *human_data_p = (HumanData *) actor_p->get_user_data_p();    // our name

    human_data_p->m_flags &= ~OFFICER_EATS_PIZZA;
    if (is_eating) {
        human_data_p->m_flags |= OFFICER_EATS_PIZZA;
    }
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_is_level_fwab_and_eating_pizza

Whether this is officer Haid, who eats the pizza
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_is_level_fwab_and_eating_pizza(Actor *actor_p, int not_used)
{
    if (game.get_level_number() == LEVEL_FREE_WILLY_AND_BILLY) {
        HumanData *human_data_p = (HumanData *) actor_p->get_user_data_p();    // our name

        if (&human_data_p->m_human_s == &human_OfficerHaid) {
            if (human_data_p->m_flags & OFFICER_EATS_PIZZA) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_set_hidden

A prisoner hides, and is seen only faintly then, or comes out again
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_set_hidden(Actor *actor_p, int hide)
{
    PrisonerData *prisoner_data_p = (PrisonerData *) actor_p->get_user_data_p();

    if (hide) {
        prisoner_data_p->m_flags |= PRISONER_HIDES;
        prisoner_data_p->m_hide_pos = actor_p->get_pos();
        actor_p->set_fade_data(-0.025f, 0.2f, 1.0f);
    } else {
        prisoner_data_p->m_flags &= ~PRISONER_HIDES;
        actor_p->set_fade_data(0.025f, 0.2f, 1.0f);
    }
    return 1;
}

/*
================
ObjectiveFreeWillyAndBilly::cando_set_escaped

A prisoner is outside: fades out
================
*/
lbool ObjectiveFreeWillyAndBilly::cando_set_escaped(Actor *actor_p, int hide)
{
    AIHuman *human_ai_p = (AIHuman *) actor_p->get_ai_p();    // our name

    actor_p->set_fade_data(-0.02f, 0.0f, 1.0f);
    human_ai_p->actor_set_human_busted(2);
    human_ai_p->actor_clear_human_busted_count();
    human_ai_p->start_timer(1000000);
    human_ai_p->m_state_fp = &AIHuman::init_wait;
    cando_clear_attract_bubble(actor_p, 0);
    return 1;
}
