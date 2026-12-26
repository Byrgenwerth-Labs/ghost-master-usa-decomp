// CamdoFuncs.cpp -- the steps of the things that people do: small functions that the tables of can_dos_s call

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Matrix.h"
#include "List.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "MiniFindpath.h"
#include "CheatMgr.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "BaseInputMgr.h"
#include "BaseAI.h"
#include "BaseBody.h"
#include "SceneGraph.h"
#include "LevelData.h"
#include "Light.h"
#include "LightRay.h"
#include "Ribbon.h"
#include "GFXSystem.h"
#include "Target.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "TrapDoors.h"
#include "Panel.h"
#include "game.h"
#include "Objective.h"
#include "logging.h"

lbool do_summoning;
lbool summoners_mortals_leave;
int book_effect_handle;
int evidence_colected;
int chest_room;
int chest_floor;
lbool barracks_mortals_finished_in_room;
lbool start_brief;

/*
================
find_cando

The first thing to do of this kind on a floor, or with -1 in the whole level. NULL when there is none
================
*/
ai_waypoint_s *find_cando(int cando, int floor)
{
    if (floor == -1) {
        for (int i = 0; i < current_scene_p->num_floors; i++) {
            for (int i2 = 0; i2 < current_scene_p->floors_p[i].num_rooms; i2++) {
                for (int i3 = 0; i3 < current_scene_p->floors_p[i].rooms_p[i2].num_things_todo; i3++) {
                    if (current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[i3].anim_info == cando) {
                        return &current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[i3];
                    }
                }
            }
        }
    } else {
        for (int i2 = 0; i2 < current_scene_p->floors_p[floor].num_rooms; i2++) {
            for (int i3 = 0; i3 < current_scene_p->floors_p[floor].rooms_p[i2].num_things_todo; i3++) {
                if (current_scene_p->floors_p[floor].rooms_p[i2].ai_waypoint_p[i3].anim_info == cando) {
                    return &current_scene_p->floors_p[floor].rooms_p[i2].ai_waypoint_p[i3];
                }
            }
        }
    }
    return NULL;
}

/*
================
get_human_by_name_copy

The same as BaseObjective::get_human_by_name, for the functions of this file. NULL when the level has nobody of this name
================
*/
Actor *get_human_by_name_copy(char *name_p)
{
    for (int i = 0; i < num_humans; i++) {
        if (strcasecmp(humans[i].name, name_p) == 0) {
            return (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);
        }
    }
    return NULL;
}

/*
================
cando_tutorial_idle

Stands about, and trembles once half of the courage is gone
================
*/
lbool cando_tutorial_idle(Actor *actor_p, int not_used)
{
    if (humans[actor_p->m_panel_index].health >= 50.0f) {
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_NORMAL);
        actor_p->get_ai_p()->actor_clear_bored();
    } else {
        actor_p->get_ai_p()->actor_play_anim(ANIM_IDLE_SCARED);
        actor_p->get_ai_p()->actor_clear_bored();
    }
    return 1;
}

/*
================
cando_set_doctor_awaiting_embrace
================
*/
lbool cando_set_doctor_awaiting_embrace(Actor *actor_p, int flag)
{
    doctor_awaiting_embrace = flag;
    humans[actor_p->m_panel_index].urgency = 0;
    return 1;
}

/*
================
cando_wait_for_camera

Until the camera that shows StayKold has started
================
*/
lbool cando_wait_for_camera(Actor *actor_p, int not_used)
{
    return otcn_staykold_camera_started != 0;
}

/*
================
cando_wait_for_famale_ready
================
*/
lbool cando_wait_for_famale_ready(Actor *actor_p, int not_used)
{
    return nurse_ready != 0;
}

/*
================
cando_wait_for_male_ready
================
*/
lbool cando_wait_for_male_ready(Actor *actor_p, int not_used)
{
    return doctor_ready != 0;
}

/*
================
cando_set_female_ready
================
*/
lbool cando_set_female_ready(Actor *actor_p, int not_used)
{
    nurse_ready = 1;
    return 1;
}

/*
================
cando_set_male_ready
================
*/
lbool cando_set_male_ready(Actor *actor_p, int not_used)
{
    doctor_ready = 1;
    return 1;
}

/*
================
cando_set_nurse_awaiting_embrace
================
*/
lbool cando_set_nurse_awaiting_embrace(Actor *actor_p, int flag)
{
    nurse_awaiting_embrace = flag;
    humans[actor_p->m_panel_index].urgency = 0;
    return 1;
}

/*
================
cando_inspector_in_same_room

Returns 0 while doctor and nurse wait for their embrace and Greenwood is in Merkin's room
================
*/
lbool cando_inspector_in_same_room(Actor *actor_p, int not_used)
{
    if (doctor_awaiting_embrace && nurse_awaiting_embrace) {
        Sector *sector_p[2];

        sector_p[0] = get_human_by_name_copy("Greenwood")->get_tracker().get_current_sector();
        sector_p[1] = get_human_by_name_copy("Merkin")->get_tracker().get_current_sector();
        if (sector_p[0] == sector_p[1]) {
            return 0;
        }
    }
    return 1;
}

/*
================
cando_human_wait_until_nurse_arrives
================
*/
lbool cando_human_wait_until_nurse_arrives(Actor *actor_p, int not_used)
{
    if (doctor_awaiting_embrace && nurse_awaiting_embrace) {
        return 1;
    }
    return 0;
}

/*
================
cando_human_wait_until_doctor_arrives

Hearts rise above the head when he comes
================
*/
lbool cando_human_wait_until_doctor_arrives(Actor *actor_p, int not_used)
{
    if (doctor_awaiting_embrace && nurse_awaiting_embrace) {
        Vec3 pos = actor_p->get_pos();

        pos.y += 50.0f;
        run_effect("Heart2", pos, NULL);
        return 1;
    }
    return 0;
}

/*
================
cando_kill_wasps

Takes the wasps' nest of the level Summoners away, and sends the actor to the toilet
================
*/
lbool cando_kill_wasps(Actor *actor_p, int not_used)
{
    if (summoners_wasp_nest) {
        object_mgr.remove_object(summoners_wasp_nest, __FILE__, 243, 0);
        summoners_wasp_nest = 0;
        humans[actor_p->m_panel_index].got_to_do_cando = CANDO_TOILET;
    }
    return 1;
}

/*
================
cando_masterclass_camera_for_chest

Shows the chest for eight seconds, if no other scene is on
================
*/
lbool cando_masterclass_camera_for_chest(Actor *actor_p, int not_used)
{
    CutsceneCamera *csc_p = camera_mgr.get_cut_scene_camera_p();    // our name

    if (!csc_p && game.get_level_number() == LEVEL_MASTERCLASS) {
        Vec4 from(67.834f, 65.501f, -141.678f, 1.0f);
        Vec4 lookat(170.98f, 70.519f, -47.508f, 1.0f);
        Target cam_pos;
        Target cam_target;

        cam_pos.set(from, 5.0f);
        cam_target.set(lookat, 100.0f);
        camera_mgr.create_cutscene_camera(cam_pos, cam_target, 1, 0.0f, CSC_TIMED);
        camera_mgr.get_cut_scene_camera_p()->set_from_dest(lookat, 0.1f);
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(480.0f);
    }
    return 1;
}

/*
================
cando_fifty_fifty
================
*/
lbool cando_fifty_fifty(Actor *actor_p, int not_used)
{
    if (get_frandom_number(0.0f, 50.0f) < 25.0f) {
        return 0;
    }
    return 1;
}

/*
================
cando_haunting101_camera_for_chest

Shows the chest for fourteen seconds, if no other scene is on
================
*/
lbool cando_haunting101_camera_for_chest(Actor *actor_p, int not_used)
{
    CutsceneCamera *csc_p = camera_mgr.get_cut_scene_camera_p();    // our name

    if (!csc_p && game.get_level_number() == LEVEL_HAUNTING101) {
        Vec4 from(-20.0f, 79.0f, 53.0f, 1.0f);
        Vec4 lookat(-223.0f, -33.0f, -100.0f, 1.0f);
        Target cam_pos;
        Target cam_target;

        cam_pos.set(from, 5.0f);
        cam_target.set(lookat, 100.0f);
        camera_mgr.create_cutscene_camera(cam_pos, cam_target, 0, 0.0f, CSC_TIMED);
        camera_mgr.get_cut_scene_camera_p()->set_from_dest(lookat, 0.03f);
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(840.0f);
    }
    return 1;
}

int light_handle = 0;

/*
================
cando_frozen_stiff_add_light

Somebody frozen gets a blue light and turns pale
================
*/
lbool cando_frozen_stiff_add_light(Actor *actor_p, int not_used)
{
    if (light_handle == 0) {
        DynamicLight *light_p;
        Vec4 colour(0.0f, 0.0f, 128.0f, 1.0f);

        light_p = new DynamicLight;
        light_p->set_name("GLight1");
        object_mgr.add_object(light_p);
        light_p->init(7, (Vec4 &) actor_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
        light_handle = light_p->get_handle();
        actor_p->add_child_entity(*light_p);
    }
    actor_p->set_fade_data(-0.1f, 0.3f, 1.0f);
    return 1;
}

/*
================
cando_worm_effect_to_brigit

A ribbon from the actor's head to Brigit's
================
*/
lbool cando_worm_effect_to_brigit(Actor *actor_p, int not_used)
{
    Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[actor_p->find_limb("MDL-jnt-HEADBONE")].m_elements.m_4x4[3];
    Npc *npc_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
    Vec3 position = *(Vec3 *) npc_p->m_skeleton_matrix_p[npc_p->find_limb("MDL-jnt-HEADBONE")].m_elements.m_4x4[3];
    RibbonEffect *re_p;

    re_p = new RibbonEffect;
    re_p->set_name("RibbonEffect");
    object_mgr.add_object(re_p);
    re_p->init(pos, 16, 16, (Vec4 &) position, actor_p->get_handle());
    re_p->set_life(1000);
    re_p->set_fade_in_life(40);
    re_p->set_fade_out_life(20);
    re_p->set_behaviour(RIBBON_B_HOME_IN_WITH_RND);
    re_p->set_width(4.5f);
    re_p->set_target(position, 0.5f);
    re_p->load_texture("StandAloneTex\\pscord3.tga");
    re_p->set_colour(150, 30, 20, 255);
    return 1;
}

/*
================
cando_frozen_stiff_remove_light
================
*/
lbool cando_frozen_stiff_remove_light(Actor *actor_p, int not_used)
{
    if (light_handle) {
        object_mgr.remove_object(light_handle, __FILE__, 355, 0);
        light_handle = 0;
    }
    actor_p->set_fade_data(0.1f, 0.3f, 1.0f);
    return 1;
}

/*
================
cando_set_patient_waiting
================
*/
lbool cando_set_patient_waiting(Actor *actor_p, int flag)
{
    patient_waiting = flag;
    return 1;
}

/*
================
cando_wait_until_examined
================
*/
lbool cando_wait_until_examined(Actor *actor_p, int not_used)
{
    return patient_waiting == 0;
}

/*
================
cando_set_witch_type
================
*/
lbool cando_set_witch_type(Actor *actor_p, int type)
{
    humans[actor_p->m_panel_index].witch = type;
    return 1;
}

/*
================
cando_set_bar_drawing
================
*/
lbool cando_set_bar_drawing(Actor *actor_p, int set)
{
    actor_p->set_bar_drawing(set);
    return 1;
}

/*
================
cando_set_max_y_offset
================
*/
lbool cando_set_max_y_offset(Actor *actor_p, int value)
{
    actor_p->set_max_y_offset(value);
    return 1;
}

/*
================
cando_told_off_by_inspector
================
*/
lbool cando_told_off_by_inspector(Actor *actor_p, int not_used)
{
    return finished_bollocking;
}

/*
================
cando_set_told_off_by_inspector
================
*/
lbool cando_set_told_off_by_inspector(Actor *actor_p, int flag)
{
    finished_bollocking = flag;
    return 1;
}

/*
================
cando_set_y_offset_state
================
*/
lbool cando_set_y_offset_state(Actor *actor_p, int state)
{
    actor_p->set_y_offset_state(state);
    return 1;
}

/*
================
cando_reset_y_offsets
================
*/
lbool cando_reset_y_offsets(Actor *actor_p, int not_used)
{
    actor_p->reset_y_offsets();
    return 1;
}

/*
================
cando_ce_at_tape_machine
================
*/
lbool cando_ce_at_tape_machine(Actor *actor_p, int not_used)
{
    actor_p->m_at_target = 1;
    return 1;
}

/*
================
cando_check_ce_tapes_done
================
*/
lbool cando_check_ce_tapes_done(Actor *actor_p, int not_used)
{
    return actor_p->m_at_target;
}

/*
================
cando_can_talk_flag
================
*/
lbool cando_can_talk_flag(Actor *actor_p, int can_talk)
{
    humans[actor_p->m_panel_index].can_talk = can_talk;
    return 1;
}

/*
================
cando_check_witch_last_to_wake

Frat Boyz: returns 1 when only one of the four witches still sleeps and somebody asleep lies in the actor's room
================
*/
lbool cando_check_witch_last_to_wake(Actor *actor_p, int not_used)
{
    if (game.get_level_number() == LEVEL_FRAT_BOYZ) {
        int num_asleep = 0;

        if (humans[4].sleep > 0.0001f) {
            num_asleep++;
        }
        if (humans[5].sleep > 0.0001f) {
            num_asleep++;
        }
        if (humans[6].sleep > 0.0001f) {
            num_asleep++;
        }
        if (humans[7].sleep > 0.0001f) {
            num_asleep++;
        }
        if (num_asleep == 1) {
            int floor = actor_p->get_floor();
            int room = actor_p->get_room();

            for (int i = 0; i < num_humans; i++) {
                if (humans[i].witch) {
                    Actor *other_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

                    if (other_p && other_p != actor_p) {
                        if (floor == other_p->get_floor() && room == other_p->get_room()) {
                            if (humans[i].sleep > 0.0f) {
                                return 1;
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}

/*
================
cando_is_frat_boyz
================
*/
lbool cando_is_frat_boyz(Actor *actor_p, int not_used)
{
    if (game.get_level_number() == LEVEL_FRAT_BOYZ) {
        return 1;
    }
    return 0;
}

/*
================
cando_set_toilet_door_opens
================
*/
lbool cando_set_toilet_door_opens(Actor *actor_p, int flag)
{
    game.objective()->set_toilet_door_opens(flag);
    return 1;
}

/*
================
cando_set_game_camera
================
*/
lbool cando_set_game_camera(Actor *actor_p, int camera_num)
{
    game.objective()->set_game_cams(camera_num);
    return 1;
}

/*
================
cando_ce_camera_start
================
*/
lbool cando_ce_camera_start(Actor *actor_p, int not_used)
{
    game.objective()->set_game_cams(1);
    return 1;
}

/*
================
cando_clear_power_callback
================
*/
lbool cando_clear_power_callback(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].m_power_hit_callback_fp = NULL;
    actor_p->get_ai_p()->actor_set_human_scared(0);
    return 1;
}

/*
================
cando_check_and_remove_camera

Ends the scene when it shows somebody who leaves the level
================
*/
lbool cando_check_and_remove_camera(Actor *actor_p, int not_used)
{
    CutsceneCamera *csc_p = camera_mgr.get_cut_scene_camera_p();    // our name

    if (csc_p->is_mortal_exit_camera()) {
        camera_mgr.remove_cutscene_camera();
    }
    return 1;
}

/*
================
cando_pickup_evidence_func

Circumstantial Evidence: takes the piece of evidence of this room out of sight and carries it on
================
*/
lbool cando_pickup_evidence_func(Actor *actor_p, int not_used)
{
    Vec4 pos = actor_p->get_pos();
    Vec4 pos2 = pos;
    Vec4 intersection;
    zone_polygon_s *zone_poly_p;
    int room;

    pos.y += 10.0f;
    pos2.y -= 10.0f;
    zone_poly_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
    room = zone_poly_p->room;

    switch (room) {
    case 51:
        cando_hide_object2_same_sector(actor_p, (int *) "DATA_ONEZ");
        humans[actor_p->m_panel_index].mind_control_cando = CANDO_PUTDOWN_EVIDENCE1;
        break;
    case 40:
        cando_hide_object2_same_sector(actor_p, (int *) "DATA_TWOZ");
        humans[actor_p->m_panel_index].mind_control_cando = CANDO_PUTDOWN_EVIDENCE2;
        break;
    case 11:
        cando_hide_object2_same_sector(actor_p, (int *) "DATA_THREEZ");
        humans[actor_p->m_panel_index].mind_control_cando = CANDO_PUTDOWN_EVIDENCE3;
        break;
    }
    return 1;
}

/*
================
cando_barracks_task_7
================
*/
lbool cando_barracks_task_7(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].health = 30.0f;
    humans[actor_p->m_panel_index].resistance = 0.0f;
    return 1;
}

/*
================
cando_putdown_evidence

Circumstantial Evidence: shows note number num where it is put down. With three of them the task is done
================
*/
lbool cando_putdown_evidence(Actor *actor_p, int num)
{
    char name[32];
    int num_visable;

    sprintf(name, "LOD0_120_R36_NOTE0%d", num);
    num_visable = 0;

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];

        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];

            if (strcmp(object.m_name, name) == 0) {
                if (object.m_flags & GEOM_HIDDEN) {
                    object.m_flags &= ~GEOM_HIDDEN;
                }
            }
            if (stristr(object.m_name, "LOD0_120_R36_NOTE0")) {
                num_visable += !(object.m_flags & GEOM_HIDDEN);
            }
        }
    }

    if (num_visable == 3) {
        game.objective()->set_game_cams(2);
        cando_set_level_task_flag(actor_p, 4);
    }
    return 1;
}

/*
================
cando_dont_do_again

Forgets where to go and what for, so that the actor decides anew
================
*/
lbool cando_dont_do_again(Actor *actor_p, int not_used)
{
    actor_p->get_ai_p()->m_waypoint_p = NULL;
    actor_p->get_ai_p()->m_decision_p = NULL;
    return 1;
}

/*
================
cando_set_level_task_flag
================
*/
lbool cando_set_level_task_flag(Actor *actor_p, int flag)
{
    level_task |= flag;
    return 1;
}

/*
================
cando_skip_level_task_flag

The task is done, and nobody says anything about it
================
*/
lbool cando_skip_level_task_flag(Actor *actor_p, int flag)
{
    level_task |= flag;
    played_level_task_speech |= flag;
    return 1;
}

/*
================
cando_check_level_task_flag
================
*/
lbool cando_check_level_task_flag(Actor *actor_p, int flag)
{
    return (level_task & flag) != 0;
}

/*
================
cando_wait_for_random_time

On average 2000 frames
================
*/
lbool cando_wait_for_random_time(Actor *actor_p, int not_used)
{
    return get_random_number(0, 2000) == 1000;
}

/*
================
cando_init_darkling
================
*/
lbool cando_init_darkling(Actor *actor_p, int not_used)
{
    level_init_the_darkling();
    return 1;
}

/*
================
cando_set_next_cando
================
*/
lbool cando_set_next_cando(Actor *actor_p, int cando)
{
    humans[actor_p->m_panel_index].mind_control_cando = (can_dos_e) cando;
    return 1;
}

/*
================
cando_force_next_cando
================
*/
lbool cando_force_next_cando(Actor *actor_p, int cando)
{
    humans[actor_p->m_panel_index].got_to_do_cando = (can_dos_e) cando;
    return 1;
}

/*
================
cando_clear_thought_bubble

blank_bubble: the person's button in the panel gets an empty bubble with a tick
================
*/
lbool cando_clear_thought_bubble(Actor *actor_p, int blank_bubble)
{
    humans[actor_p->m_panel_index].display_highlight = 0;
    actor_p->bubble_disable();
    if (blank_bubble) {
        humans[actor_p->m_panel_index].thought_bubble_mission_complete = 1;
        humans[actor_p->m_panel_index].thought_bubble_id = bubble_blank_id;
    }
    return 1;
}

/*
================
cando_set_thought_bubble

bubble_icon_id_p is the address of the picture's number, which isn't known before the level is loaded
================
*/
lbool cando_set_thought_bubble(Actor *actor_p, int bubble_icon_id_p)
{
    actor_p->bubble_enable(*(int *) bubble_icon_id_p, BUBBLE_BRAINWAVE, -1.0f);
    return 1;
}

/*
================
cando_set_detect_bubble
================
*/
lbool cando_set_detect_bubble(Actor *actor_p, int na)
{
    actor_p->bubble_enable(bubble_enemy_detect_id, BUBBLE_ENEMY, -1.0f);
    return 1;
}

/*
================
cando_set_attack_bubble
================
*/
lbool cando_set_attack_bubble(Actor *actor_p, int na)
{
    actor_p->bubble_enable(bubble_enemy_attack_id, BUBBLE_ENEMY, -1.0f);
    return 1;
}

/*
================
cando_set_target_bubble
================
*/
lbool cando_set_target_bubble(Actor *actor_p, int na)
{
    actor_p->bubble_enable(bubble_enemy_target_id, BUBBLE_ENEMY, -1.0f);
    return 1;
}

/*
================
cando_set_shield_bubble
================
*/
lbool cando_set_shield_bubble(Actor *actor_p, int na)
{
    actor_p->bubble_enable(bubble_enemy_shield_id, BUBBLE_ENEMY, -1.0f);
    return 1;
}

/*
================
cando_pickup_axe_func
================
*/
lbool cando_pickup_axe_func(Actor *actor_p, int not_used)
{
    return 1;
}

/*
================
cando_putdown_axe_func
================
*/
lbool cando_putdown_axe_func(Actor *actor_p, int not_used)
{
    return 1;
}

/*
================
cando_hide_summoners_book
================
*/
lbool cando_hide_summoners_book(Actor *actor_p, int not_used)
{
    ((Entity *) object_mgr.get_object_ptr(summoners_book_handle))->set_flag(ENT_FLAG_ENT_HIDDEN);
    return 1;
}

/*
================
cando_fix_light_camera
================
*/
lbool cando_fix_light_camera(Actor *actor_p, int not_used)
{
    cando_attach_camera(actor_p, 13, Vec4(-77.0f, 100.0f, 435.0f, 1.0f), 1);
    return 1;
}

/*
================
cando_insecticide_camera
================
*/
lbool cando_insecticide_camera(Actor *actor_p, int not_used)
{
    game.objective()->set_game_cams(3);
    return 1;
}

/*
================
cando_bless_grave_camera
================
*/
lbool cando_bless_grave_camera(Actor *actor_p, int not_used)
{
    game.objective()->set_game_cams(1);
    return 1;
}

/*
================
cando_stand_by_grave_camera
================
*/
lbool cando_stand_by_grave_camera(Actor *actor_p, int not_used)
{
    game.objective()->set_game_cams(6);
    return 1;
}

/*
================
cando_read_evidence_camera
================
*/
lbool cando_read_evidence_camera(Actor *actor_p, int not_used)
{
    game.objective()->set_game_cams(3);
    return 1;
}

/*
================
cando_add_spray

The insecticide comes out of the can in the right hand
================
*/
lbool cando_add_spray(Actor *actor_p, int not_used)
{
    Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[actor_p->find_limb("MDL-J_R-HandBone")].m_elements.m_4x4[3];

    pos.y += 10.0f;
    run_effect("Spray", pos, NULL);
    return 1;
}

/*
================
cando_pickup_evidence_camera

Shows for five seconds how a piece of evidence is taken away, in each of the three rooms from another place
================
*/
lbool cando_pickup_evidence_camera(Actor *actor_p, int not_used)
{
    Sector *actor_sector_p = actor_p->get_tracker().get_current_sector();
    Sector *grave_sector_p = get_sector_from_floor_and_room(1, 51);
    Sector *security_sector_p = get_sector_from_floor_and_room(1, 40);
    Sector *bedroom_sector_p = get_sector_from_floor_and_room(1, 11);

    if (actor_sector_p == grave_sector_p) {
        cando_attach_camera(actor_p, 5, Vec4(1120.0f, -25.0f, -1226.0f, 1.0f), 1);
    } else if (actor_sector_p == security_sector_p) {
        cando_attach_camera(actor_p, 5, Vec4(-2012.0f, 40.0f, 568.0f, 1.0f), 1);
    } else if (actor_sector_p == bedroom_sector_p) {
        cando_attach_camera(actor_p, 5, Vec4(-1165.0f, 73.0f, -539.0f, 1.0f), 1);
    }
    return 1;
}

/*
================
cando_attach_camera

A camera at from_vec4 follows the actor's head. With 0 seconds it stays until somebody removes it
================
*/
lbool cando_attach_camera(Actor *actor_p, int time_in_seconds, Vec4 from_vec4, int floor)
{
    if (camera_mgr.get_cut_scene_camera_p()) {
        camera_mgr.remove_cutscene_camera();
    }

    Target from;
    Target to;
    int flags;
    float cut_time = 0.0f;

    if (time_in_seconds) {
        flags = CSC_TIMED;
        cut_time = time_in_seconds * 60.0f;
    } else {
        flags = CSC_SKIPPABLE;
    }

    from.set(from_vec4, 1000000.0f);
    to.set(actor_p, actor_p->find_limb("MDL-jnt-HEADBONE"), 50.0f);
    camera_mgr.create_cutscene_camera(from, to, floor, 0.0f, flags);
    if (flags & CSC_TIMED) {
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(cut_time);
    }
    return 1;
}

/*
================
cando_move_and_show_summoners_book

Puts the book on the barrel in the cellar and tells the player about it
================
*/
lbool cando_move_and_show_summoners_book(Actor *actor_p, int not_used)
{
    Vec3 new_pos;                                             // never used
    GeomObj *book_actor_p = (GeomObj *) object_mgr.get_object_ptr(summoners_book_handle);

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];

        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];    // our name

            if (strcmp(object.m_name, "LOD0_00O_R1_BARREL15") == 0) {
                Vec3 new_pos = object.m_centre;

                new_pos.y += 17.0f;
                book_actor_p->set_pos(new_pos);
                summoners_call_summoning = 1;
                g_panel_p->set_box_text(game_text.get("TEXT_ID_BRAINWAVE_SUMMONERS_BASEMENT_BOOK"));
                g_panel_p->set_box_text_pause(10.0f);
            }
        }
    }
    book_actor_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
    return 1;
}

/*
================
cando_start_particle_effect_on_book
================
*/
lbool cando_start_particle_effect_on_book(Actor *actor_p, int not_used)
{
    Entity *book_p = (Entity *) object_mgr.get_object_ptr(summoners_book_handle);    // our name
    Vec4 pos = book_p->get_pos();

    if (book_effect_handle == 0) {
        book_effect_handle = run_effect("OPENCHEST", pos, NULL);
    }
    return 1;
}

/*
================
cando_hide_object

Hides the objects of this name in the whole level, and removes the effect at the place in the level data that has the name
================
*/
lbool cando_hide_object(Actor *actor_p, int *string_p)
{
    char gfx_name[32];
    char *gfx_name_p;
    lbool found;

    gfx_name_p = gfx_name;
    found = 0;

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p;

        sector_p = g_scene_graph.m_sectors_p[s];
        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];    // our name

            if (strcmp(object.m_name, (char *) string_p) == 0) {
                object.m_flags |= GEOM_HIDDEN;
                found = 1;
                sprintf(gfx_name, "GFX%s", (char *) string_p + 4);
            }
        }
    }

    if (found) {
        Locator *locator_p;

        locator_p = game.get_world().get_level_locator_p(gfx_name_p);
        if (locator_p) {
            if (locator_p->m_handle) {
                object_mgr.remove_object(locator_p->m_handle, __FILE__, 952, 0);
                locator_p->m_handle = 0;
            }
        }
    }

    return 1;
}

/*
================
cando_hide_object2

As cando_hide_object, but string_p has only to be a part of the name, and upper and lower case are the same
================
*/
lbool cando_hide_object2(Actor *actor_p, int *string_p)
{
    char gfx_name[32];
    char *gfx_name_p;
    lbool found;

    gfx_name_p = gfx_name;
    found = 0;

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p;

        sector_p = g_scene_graph.m_sectors_p[s];
        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];    // our name

            if (stristr(object.m_name, (char *) string_p)) {
                object.m_flags |= GEOM_HIDDEN;
                found = 1;
                sprintf(gfx_name, "GFX%s", (char *) string_p + 4);
            }
        }
    }

    if (found) {
        Locator *locator_p;

        locator_p = game.get_world().get_level_locator_p(gfx_name_p);
        if (locator_p) {
            if (locator_p->m_handle) {
                object_mgr.remove_object(locator_p->m_handle, __FILE__, 993, 0);
                locator_p->m_handle = 0;
            }
        }
    }

    return 1;
}

/*
================
cando_hide_or_show_object2_same_sector

Hides or shows the objects in the actor's sector whose names contain string_p, and removes the effect that belongs to them
================
*/
lbool cando_hide_or_show_object2_same_sector(Actor *actor_p, int *string_p, lbool hide)
{
    char gfx_name[32];
    char *gfx_name_p = gfx_name;
    Vec4 pos = actor_p->get_pos();
    Vec4 pos2 = pos;
    Vec4 intersection;
    zone_polygon_s *zone_poly_p;
    Sector *actor_sector_p;
    lbool found;

    pos.y += 10.0f;
    pos2.y -= 10.0f;

    zone_poly_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
    actor_sector_p = get_sector_from_floor_and_room(zone_poly_p->floor, zone_poly_p->room);

    found = 0;

    for (int i = 0; i < actor_sector_p->m_num_objects; i++) {
        GeometryObject &object = actor_sector_p->m_objects_p[i];

        if (stristr(object.m_name, (char *) string_p)) {
            if (hide) {
                object.m_flags |= GEOM_HIDDEN;
            } else {
                object.m_flags &= ~GEOM_HIDDEN;
            }
            found = 1;
            sprintf(gfx_name, "GFX%s", (char *) string_p + 4);
        }
    }

    if (found) {
        Locator *locator_p;

        locator_p = game.get_world().get_level_locator_p(gfx_name_p);
        if (locator_p) {
            if (locator_p->m_handle) {
                object_mgr.remove_object(locator_p->m_handle, __FILE__, 1046, 0);
                locator_p->m_handle = 0;
            }
        }
    }

    return 1;
}

/*
================
cando_hide_object2_same_sector
================
*/
lbool cando_hide_object2_same_sector(Actor *actor_p, int *string_p)
{
    return cando_hide_or_show_object2_same_sector(actor_p, string_p, 1);
}

/*
================
cando_show_object2_same_sector
================
*/
lbool cando_show_object2_same_sector(Actor *actor_p, int *string_p)
{
    return cando_hide_or_show_object2_same_sector(actor_p, string_p, 0);
}

/*
================
cando_pickup_key_next_cando
================
*/
lbool cando_pickup_key_next_cando(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].mind_control_cando = CANDO_OPEN_TD;
    return 1;
}

/*
================
cando_show_object

Shows the objects of this name in the whole level again
================
*/
lbool cando_show_object(Actor *actor_p, int *string_p)
{
    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p;

        sector_p = g_scene_graph.m_sectors_p[s];
        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];    // our name

            if (strcmp(object.m_name, (char *) string_p) == 0) {
                object.m_flags &= ~GEOM_HIDDEN;
            }
        }
    }

    return 1;
}

/*
================
cando_open_fridge_door

Every closed fridge door of the level starts to swing open
================
*/
lbool cando_open_fridge_door(Actor *actor_p, int not_used)
{
    List<GeometryObject *>::Element *door_node_p;
    GeometryObject *door_p;

    door_node_p = door_list.Head();

    while (!door_list.IsEnd(door_node_p)) {
        door_p = door_node_p->Item;

        if (door_p->m_behaviour_p->m_type == OBH_ROPEN_FDOOR_N90Z ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_FDOOR_N90Z ||
                door_p->m_behaviour_p->m_type == OBH_ROPEN_FDOOR_N90X ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_FDOOR_N90X) {
            door_p->m_behaviour_p->m_type = OBH_LOPEN_FDOOR;
        } else if (door_p->m_behaviour_p->m_type == OBH_ROPEN_FDOOR_P90Z ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_FDOOR_P90Z ||
                door_p->m_behaviour_p->m_type == OBH_ROPEN_FDOOR_P90X ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_FDOOR_P90X) {
            door_p->m_behaviour_p->m_type = OBH_ROPEN_FDOOR;
        }

        door_node_p = door_node_p->Next;
    }

    return 1;
}

/*
================
cando_close_fridge_door

Every fridge door of the level that stands open starts to close
================
*/
lbool cando_close_fridge_door(Actor *actor_p, int not_used)
{
    List<GeometryObject *>::Element *door_node_p;
    GeometryObject *door_p;

    door_node_p = door_list.Head();

    while (!door_list.IsEnd(door_node_p)) {
        door_p = door_node_p->Item;

        if (door_p->m_behaviour_p->m_type == OBH_LWAIT_FDOOR) {
            door_p->m_behaviour_p->m_type = OBH_LCLOSE_FDOOR;
        } else if (door_p->m_behaviour_p->m_type == OBH_RWAIT_FDOOR) {
            door_p->m_behaviour_p->m_type = OBH_RCLOSE_FDOOR;
        }

        door_node_p = door_node_p->Next;
    }

    return 1;
}

/*
================
pos_to_sector

The room that this place lies in, or NULL
================
*/
Sector *pos_to_sector(const Vec4 &pos)
{
    Vec4 local_pos = pos;
    Sector *sector_p = NULL;
    int room;
    int floor;

    if (get_floor_room_based_on_pos(local_pos, floor, room)) {
        sector_p = get_sector_from_floor_and_room(floor, room);
    }
    return sector_p;
}

/*
================
check_if_in_same_room
================
*/
lbool check_if_in_same_room(Sector *actor_sector_p, GeometryObject *door_p)
{
    return actor_sector_p->m_floor == door_p->get_floor() && actor_sector_p->m_room == door_p->get_room();
}

/*
================
big_glowing_light_thing

Rays of light and a blue glow, for a ghost that comes out of a chest
================
*/
void big_glowing_light_thing(Vec4 pos)
{
    LightRay *lr_p;
    DynamicLight *light_p;

    lr_p = new LightRay;
    lr_p->set_name("LightRay");
    object_mgr.add_object(lr_p);
    lr_p->init((Vec3 &) pos, 64, LIGHTRAY_B_ORBIT_INC);

    Vec4 colour3(32.0f, 32.0f, 128.0f, 1.0f);

    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(0, pos, 180.0f, colour3, 0);
    lr_p->add_child_entity(*light_p);
}

/*
================
add_ghost

Brings the next ghost of ghosts[] into the level and returns its number there. With jump it leaps out of the chest in
chest_room, and counts among the ghosts of the player only once it has landed
================
*/
int add_ghost(Vec4 ghost_pos, lbool jump)
{
    int panel_index = num_ghosts;
    Npc *ghost_p;

    num_ghosts++;

    ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[panel_index].npc_handle);
    if (!ghost_p) {
        ghost_p = new Npc;
        ghost_p->set_name(ghosts[panel_index].name);
        object_mgr.add_object(ghost_p);
        ghost_p->init(ghosts[panel_index].name, ghost_pos, 1, 8.0f, NULL, 1, NULL);

        DynamicLight *light_p;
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

        ghost_p->BaseBody::set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);
    }
    // it floats above the place
    {
        Vec3 npos = ghost_p->get_pos();

        npos.y -= ghosts[panel_index].dangle_y_offset;
        ghost_p->set_pos(npos);
    }

    if (jump) {
        num_ghosts--;
        ghost_p->m_dangle = 3;
        ghost_p->m_accel_to_point = ghost_p->get_pos();
        ghost_p->m_accel_to_point.y += 80.0f;
        bounce_from_chest_cycle = 0.0f;
        bounce_from_chest_wait = 0.0f;
        if (!ghost_p->get_ai_p()) {
            ghost_p->set_ai(ghost_p->get_name());
        }
        ghosts[ghost_p->m_panel_index].floor = chest_floor;
        ghosts[ghost_p->m_panel_index].room = chest_room;

        Actor *close_actor_p = ghost_p->get_ai_p()->near_human(10000.0f);

        if (close_actor_p) {
            Vec3 dir = close_actor_p->get_pos() - ghost_p->get_pos();

            dir.y = 0.0f;
            dir.normalize();
            ghost_p->set_dir(dir);
        }
    }

    ghost_p->set_fade(0.0f);
    ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);
    check_for_ghost_attached_particles(ghost_p);
    ghosts[panel_index].npc_handle = ghost_p->get_handle();

    Vec4 pos = ghost_p->get_pos();

    get_floor_room_based_on_pos(pos, ghosts[panel_index].floor, ghosts[panel_index].room);
    if (ghosts[panel_index].dont_render) {
        ghost_p->set_render_body(false);
    }
    sound_mgr.play_sfx(SFX_POWERCAST_3, 1.0f, false, pos);
    sound_mgr.play_sfx(SFX_HAUNTER_FLOWERPOWER, 1.0f, false, pos);
    ghost_p->set_ai(ghost_p->get_name());
    ghost_p->set_bar_drawing(1);
    return panel_index;
}

/*
================
free_trapped_ghost

The ghost in this chest leaps out, if the player has room for one more
================
*/
void free_trapped_ghost(GeometryObject *door_p)
{
    Vec4 pos = door_p->m_centre;

    pos.y -= 10.0f;
    chest_floor = door_p->get_floor();
    chest_room = door_p->get_room();
    run_effect("OPENCHEST", pos, NULL);
    big_glowing_light_thing(pos);
    if (max_ghosts > num_ghosts) {
        int panel_index = add_ghost(pos, 1);    // our name

        ghosts[panel_index].life = 10.0f;
    }
}

/*
================
cando_free_staykold
================
*/
lbool cando_free_staykold(Actor *actor_p, int not_used)
{
    level_init_CuckoosNest_Staykold();

    Vec4 pos(382.0f, -400.0f, -374.0f, 1.0f);

    run_effect("OPENCHEST", pos, NULL);
    big_glowing_light_thing(pos);
    return 1;
}

/*
================
cando_open_chest_lid

Every closed chest in the actor's room opens. With free_ghost, the ghost in it comes out
================
*/
lbool cando_open_chest_lid(Actor *actor_p, int free_ghost)
{
    List<GeometryObject *>::Element *door_node_p;
    GeometryObject *door_p;
    Vec4 pos = actor_p->get_pos();
    Vec4 pos2 = pos;
    Vec4 intersection;
    zone_polygon_s *zone_poly_p;
    Sector *actor_sector_p;

    pos.y += 10.0f;
    pos2.y -= 10.0f;

    zone_poly_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
    actor_sector_p = get_sector_from_floor_and_room(zone_poly_p->floor, zone_poly_p->room);

    door_node_p = door_list.Head();

    while (!door_list.IsEnd(door_node_p)) {
        door_p = door_node_p->Item;

        if (door_p->m_behaviour_p->m_type == OBH_LOPEN_TLID_N ||
                door_p->m_behaviour_p->m_type == OBH_ROPEN_TLID_N) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                if (free_ghost == 1) {
                    free_trapped_ghost(door_p);
                }
                door_p->m_behaviour_p->m_type = OBH_LOPEN_TLID;
            }
        } else if (door_p->m_behaviour_p->m_type == OBH_ROPEN_TLID_P ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_TLID_P) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                if (free_ghost == 1) {
                    free_trapped_ghost(door_p);
                }
                door_p->m_behaviour_p->m_type = OBH_ROPEN_TLID;
            }
        } else if (door_p->m_behaviour_p->m_type == OBH_FOPEN_TLID_N ||
                door_p->m_behaviour_p->m_type == OBH_BOPEN_TLID_N) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                if (free_ghost == 1) {
                    free_trapped_ghost(door_p);
                }
                door_p->m_behaviour_p->m_type = OBH_FOPEN_TLID;
            }
        } else if (door_p->m_behaviour_p->m_type == OBH_FOPEN_TLID_P ||
                door_p->m_behaviour_p->m_type == OBH_BOPEN_TLID_P) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                if (free_ghost == 1) {
                    free_trapped_ghost(door_p);
                }
                door_p->m_behaviour_p->m_type = OBH_BOPEN_TLID;
            }
        }

        door_node_p = door_node_p->Next;
    }

    return 1;
}

/*
================
cando_close_chest_lid

Every open chest in the actor's room closes
================
*/
lbool cando_close_chest_lid(Actor *actor_p, int not_used)
{
    List<GeometryObject *>::Element *door_node_p;
    GeometryObject *door_p;
    Vec4 pos = actor_p->get_pos();
    Vec4 pos2 = pos;
    Vec4 intersection;
    zone_polygon_s *zone_poly_p;
    Sector *actor_sector_p;

    pos.y += 10.0f;
    pos2.y -= 10.0f;

    zone_poly_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
    actor_sector_p = get_sector_from_floor_and_room(zone_poly_p->floor, zone_poly_p->room);

    door_node_p = door_list.Head();

    while (!door_list.IsEnd(door_node_p)) {
        door_p = door_node_p->Item;

        if (door_p->m_behaviour_p->m_type == OBH_LWAIT_TLID) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                door_p->m_behaviour_p->m_type = OBH_LCLOSE_TLID;
            }
        } else if (door_p->m_behaviour_p->m_type == OBH_RWAIT_TLID) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                door_p->m_behaviour_p->m_type = OBH_RCLOSE_TLID;
            }
        } else if (door_p->m_behaviour_p->m_type == OBH_FWAIT_TLID) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                door_p->m_behaviour_p->m_type = OBH_FCLOSE_TLID;
            }
        } else if (door_p->m_behaviour_p->m_type == OBH_BWAIT_TLID) {
            if (check_if_in_same_room(actor_sector_p, door_p)) {
                door_p->m_behaviour_p->m_type = OBH_BCLOSE_TLID;
            }
        }

        door_node_p = door_node_p->Next;
    }

    return 1;
}

/*
================
cando_open_special_door

Every closed special door in the actor's room opens
================
*/
lbool cando_open_special_door(Actor *actor_p, int not_used)
{
    List<GeometryObject *>::Element *door_node_p;
    GeometryObject *door_p;
    Vec4 pos = actor_p->get_pos();
    Vec4 pos2 = pos;
    Vec4 intersection;
    zone_polygon_s *zone_poly_p;
    char sector_name[16];

    pos.y += 10.0f;
    pos2.y -= 10.0f;

    zone_poly_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
    strcpy(sector_name, get_sector_from_floor_and_room(zone_poly_p->floor, zone_poly_p->room)->get_name());

    door_node_p = door_list.Head();

    while (!door_list.IsEnd(door_node_p)) {
        door_p = door_node_p->Item;

        if (door_p->m_behaviour_p->m_type == OBH_ROPEN_SDOOR_N90Z ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_SDOOR_N90Z ||
                door_p->m_behaviour_p->m_type == OBH_ROPEN_SDOOR_N90X ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_SDOOR_N90X) {
            Vec4 door_pos = door_p->m_behaviour_p->m_centre;
            char sector_name2[16];
            Sector *sector = pos_to_sector(door_pos);

            if (sector) {
                strcpy(sector_name2, sector->get_name());
            }
            if (strcmp(sector_name, sector_name2) == 0) {
                door_p->m_behaviour_p->m_type = OBH_LOPEN_SDOOR;
            }
        } else if (door_p->m_behaviour_p->m_type == OBH_ROPEN_SDOOR_P90Z ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_SDOOR_P90Z ||
                door_p->m_behaviour_p->m_type == OBH_ROPEN_SDOOR_P90X ||
                door_p->m_behaviour_p->m_type == OBH_LOPEN_SDOOR_P90X) {
            Vec4 door_pos = door_p->m_behaviour_p->m_centre;
            char sector_name2[16];
            Sector *sector = pos_to_sector(door_pos);

            if (sector) {
                strcpy(sector_name2, sector->get_name());
            }
            if (strcmp(sector_name, sector_name2) == 0) {
                door_p->m_behaviour_p->m_type = OBH_ROPEN_SDOOR;
            }
        }

        door_node_p = door_node_p->Next;
    }

    return 1;
}

/*
================
cando_close_special_door

Every special door of the level that stands open starts to close
================
*/
lbool cando_close_special_door(Actor *actor_p, int not_used)
{
    List<GeometryObject *>::Element *door_node_p;
    GeometryObject *door_p;

    door_node_p = door_list.Head();

    while (!door_list.IsEnd(door_node_p)) {
        door_p = door_node_p->Item;

        if (door_p->m_behaviour_p->m_type == OBH_LWAIT_SDOOR) {
            door_p->m_behaviour_p->m_type = OBH_LCLOSE_SDOOR;
        } else if (door_p->m_behaviour_p->m_type == OBH_RWAIT_SDOOR) {
            door_p->m_behaviour_p->m_type = OBH_RCLOSE_SDOOR;
        }

        door_node_p = door_node_p->Next;
    }

    return 1;
}

/*
================
cando_check_toilet_flush

In the level Summoner's Folly: when there is no wasps' nest any more, the ghost in the toilet, the fifth one, comes free. It is
made again on the floor below
================
*/
lbool cando_check_toilet_flush(Actor *actor_p, int not_used)
{
    if (game.get_level_number() == LEVEL_SUMMONERS_FOLLY) {
        if (summoners_wasp_nest) {
            return 1;
        }

        if (num_ghosts == 4) {
            if (ghosts[4].npc_handle) {
                Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
                Vec4 ghost_pos = ghost_p->get_pos();
                Vec4 pos = ghost_p->get_pos();
                Vec4 pos2 = pos;
                Vec4 intersection;
                zone_polygon_s *zone_poly_p;

                pos.y += 20.0f;
                pos2.y -= 20.0f;
                zone_poly_p = ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
                ghost_pos.y = zone_poly_p->centroid.y;

                object_mgr.remove_object(ghosts[4].npc_handle, __FILE__, 1589, 0);
                ghosts[4].npc_handle = 0;
                ghosts[4].life = 10.0f;
                ghost_pos.y += ghosts[4].dangle_y_offset;
                add_ghost(ghost_pos, 0);

                ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);
                Vec3 dir = ghost_p->get_dir();

                dir.rotate(220.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
                ghost_p->set_dir(dir);
                cando_set_level_task_flag(actor_p, 2);
            }
        }
    }
    return 1;
}

/*
================
cando_free_watching_ghost

The ghost that has only watched, the fifth one, joins the player's. It is made again on the floor below
================
*/
lbool cando_free_watching_ghost(Actor *actor_p, int not_used)
{
    if (num_ghosts == 4) {
        if (ghosts[4].npc_handle) {
            object_mgr.remove_object(ghosts[4].cursor_moveto_handle, __FILE__, 1620, 0);
            ghosts[4].cursor_moveto_handle = 0;

            Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
            Vec4 ghost_pos = ghost_p->get_pos();
            Vec4 pos = ghost_p->get_pos();
            Vec4 pos2 = pos;
            Vec4 intersection;
            zone_polygon_s *zone_poly_p;

            pos.y += 20.0f;
            pos2.y -= 20.0f;
            zone_poly_p = ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
            ghost_pos.y = zone_poly_p->centroid.y;

            object_mgr.remove_object(ghosts[4].npc_handle, __FILE__, 1637, 0);
            ghosts[4].npc_handle = 0;
            ghosts[4].life = 10.0f;
            ghost_pos.y += ghosts[4].dangle_y_offset;
            add_ghost(ghost_pos, 0);

            ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);
            Vec3 dir = ghost_p->get_dir();

            dir.rotate(220.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
            ghost_p->set_dir(dir);
        }
    }
    return 1;
}

/*
================
cando_blessing

In the level A Barracks Too Far the blessing frees the fifth ghost. It is made again on the floor below
================
*/
lbool cando_blessing(Actor *actor_p, int not_used)
{
    if (game.get_level_number() == LEVEL_A_BARRACKS_TOO_FAR) {
        if (num_ghosts == 4) {
            if (ghosts[4].npc_handle) {
                Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
                Vec4 ghost_pos = ghost_p->get_pos();
                Vec4 pos = ghost_p->get_pos();
                Vec4 pos2 = pos;
                Vec4 intersection;
                zone_polygon_s *zone_poly_p;

                pos.y += 20.0f;
                pos2.y -= 20.0f;
                zone_poly_p = ghost_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
                ghost_pos.y = zone_poly_p->centroid.y;

                object_mgr.remove_object(ghosts[4].npc_handle, __FILE__, 1681, 0);
                ghosts[4].npc_handle = 0;
                ghosts[4].life = 10.0f;
                ghost_pos.y += ghosts[4].dangle_y_offset;
                add_ghost(ghost_pos, 0);

                ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);
                cando_set_level_task_flag(actor_p, 2);
            }
        }
    }
    return 1;
}

/*
================
cando_switch_light

Turns the light of the actor's room on or off, but not during a blackout
================
*/
lbool cando_switch_light(Actor *actor_p, int not_used)
{
    int floor;
    int room;                                                 // our name

    if (is_power_going_off_in_scene(POWER_BLACKOUT)) {
        return 1;
    }
    if (FindpathStatus *findpath_p = actor_p->get_findpath_p()) {    // our name
        floor = findpath_p->get_face_on_floor();
        room = findpath_p->get_face_on_room();

        if (current_scene_p->floors_p[floor].rooms_p[room].light_on) {
            current_scene_p->floors_p[floor].rooms_p[room].light_on = false;
            current_scene_p->floors_p[floor].rooms_p[room].set_light_state(0);
        } else {
            current_scene_p->floors_p[floor].rooms_p[room].light_on = true;
            current_scene_p->floors_p[floor].rooms_p[room].set_light_state(1);
        }
    }
    return 1;
}

/*
================
cando_is_mortal_carrying_key
================
*/
lbool cando_is_mortal_carrying_key(Actor *actor_p, int not_used)
{
    return humans[actor_p->m_panel_index].carrying_objects & CARRY_KEY;
}

/*
================
cando_is_mortal_carrying_axe

Without an axe the actor stops and thinks
================
*/
lbool cando_is_mortal_carrying_axe(Actor *actor_p, int not_used)
{
    if (!(humans[actor_p->m_panel_index].carrying_objects & CARRY_AXE)) {
        actor_p->get_ai_p()->actor_play_anim(ANIM_TRY_TRAP_DOOR);
        actor_p->get_ai_p()->actor_clear_bored();
        return 0;
    }
    return 1;
}

/*
================
cando_pick_up_object
================
*/
lbool cando_pick_up_object(Actor *actor_p, int object)
{
    humans[actor_p->m_panel_index].carrying_objects |= object;
    return 1;
}

/*
================
cando_put_down_object
================
*/
lbool cando_put_down_object(Actor *actor_p, int object)
{
    humans[actor_p->m_panel_index].carrying_objects &= ~object;
    return 1;
}

/*
================
cando_open_trap_door_func
================
*/
lbool cando_open_trap_door_func(Actor *actor_p, int not_used)
{
    summoners_trap_doors.set_open_doors();
    cando_dont_do_again(actor_p, 0);
    return 1;
}

/*
================
cando_is_mortal_carrying_key_trap_door

Opens the trap doors for somebody who has the key or the axe. Everybody else stops and thinks, and so does the
one with the key alone, once the doors open
================
*/
lbool cando_is_mortal_carrying_key_trap_door(Actor *actor_p, int not_used)
{
    if (!(humans[actor_p->m_panel_index].carrying_objects & CARRY_KEY) && !(humans[actor_p->m_panel_index].carrying_objects & CARRY_AXE)) {
        actor_p->get_ai_p()->actor_play_anim(ANIM_TRY_TRAP_DOOR);
        actor_p->get_ai_p()->actor_clear_bored();
        game.objective()->set_game_cams(2);
        return 0;
    } else {
        game.objective()->set_game_cams(5);
        if (humans[actor_p->m_panel_index].carrying_objects & CARRY_AXE) {
            return 1;
        }
        summoners_trap_doors.set_open_doors();
        cando_dont_do_again(actor_p, 0);
        actor_p->get_ai_p()->actor_play_anim(ANIM_OPEN_TRAP_DOOR);
        actor_p->get_ai_p()->actor_clear_bored();
        return 0;
    }
}

/*
================
cando_rotate_180

Switched off: it returns before it has turned the actor
================
*/
lbool cando_rotate_180(Actor *actor_p, int not_used)
{
    return 1;

    // never reached. guess: the angle, from the name
    Vec3 dir = actor_p->get_dir();

    dir.rotate(180.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    actor_p->set_dir(dir);
    return 1;
}

/*
================
cando_rotate_90_clockwise
================
*/
lbool cando_rotate_90_clockwise(Actor *actor_p, int not_used)
{
    Vec3 dir = actor_p->get_dir();

    dir.rotate(90.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    actor_p->set_dir(dir);
    return 1;
}

/*
================
cando_rotate_90_anticlockwise
================
*/
lbool cando_rotate_90_anticlockwise(Actor *actor_p, int not_used)
{
    Vec3 dir = actor_p->get_dir();

    dir.rotate(-90.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    actor_p->set_dir(dir);
    return 1;
}

/*
================
cando_fix_light

Mends the flickering light, once the player has five ghosts
================
*/
lbool cando_fix_light(Actor *actor_p, int not_used)
{
    DynamicLight *light_p = (DynamicLight *) object_mgr.get_object_ptr(summoners_light_handle);    // our name

    if (light_p->get_type() == 4 && num_ghosts == 5) {
        light_p->set_type(7);
        cando_dont_do_again(actor_p, not_used);
    }
    return 1;
}

/*
================
cando_check_trap_doors_open
================
*/
lbool cando_check_trap_doors_open(Actor *actor_p, int not_used)
{
    if (!summoners_trap_doors.will_trap_doors_open()) {
        return 1;
    }
    if (!cando_is_mortal_carrying_key(actor_p, not_used)) {
        cando_set_level_task_flag(actor_p, 4);
    } else {
        cando_skip_level_task_flag(actor_p, 4);
    }
    return 0;
}

/*
================
cando_switch_hi_fi

Turns the electrical object at the actor's waypoint on or off
================
*/
lbool cando_switch_hi_fi(Actor *actor_p, int not_used)
{
    int floor;
    int room;                                                 // our name

    if (FindpathStatus *findpath_p = actor_p->get_findpath_p()) {    // our name
        Sector *sector_p;                                     // our name
        Elec_Obj *elec_object;

        floor = findpath_p->get_face_on_floor();
        room = findpath_p->get_face_on_room();
        sector_p = get_sector_from_floor_and_room(floor, room);
        elec_object = find_elec_object_in_sector_by_name(actor_p->get_ai_p()->m_decision_p->waypoint_name, sector_p);
        if (elec_object) {
            if (!elec_object->object_on) {
                elec_object->object_on = true;
            } else {
                elec_object->object_on = false;
            }
        }
    }
    return 1;
}

/*
================
cando_is_hi_fi_on
================
*/
lbool cando_is_hi_fi_on(Actor *actor_p, int not_used)
{
    int floor;
    int room;                                                 // our name

    if (FindpathStatus *findpath_p = actor_p->get_findpath_p()) {    // our name
        Sector *sector_p;                                     // our name
        Elec_Obj *elec_object;

        floor = findpath_p->get_face_on_floor();
        room = findpath_p->get_face_on_room();
        sector_p = get_sector_from_floor_and_room(floor, room);
        elec_object = find_elec_object_in_sector_by_name(actor_p->get_ai_p()->m_decision_p->waypoint_name, sector_p);
        if (elec_object) {
            return elec_object->object_on;
        }
    }
    return 0;
}

/*
================
cando_align_to_point

Turns the actor towards the point that the last hit came from
================
*/
lbool cando_align_to_point(Actor *actor_p, int not_used)
{
    Vec4 dir;

    dir.x = -actor_p->m_hit_dir.x;
    dir.y = 0.0f;
    dir.z = -actor_p->m_hit_dir.z;
    dir.normalize3();
    actor_p->get_ai_p()->set_actor_turn_to_dir(dir);
    return 1;
}

/*
================
cando_check_turn

Whether the actor has stopped turning
================
*/
lbool cando_check_turn(Actor *actor_p, int not_used)
{
    return actor_p->m_general_state != TURNING;
}

/*
================
cando_check_not_stand

Whether the actor stands, in spite of the name
================
*/
lbool cando_check_not_stand(Actor *actor_p, int not_used)
{
    return actor_p->m_general_state == STANDING;
}

/*
================
cando_ghost_power

A ghost uses one of its powers. The controller shakes, but not for StayKold and the big Darkling
================
*/
lbool cando_ghost_power(Actor *actor_p, int power)
{
    if (strcasecmp(actor_p->get_name(), "StayKold") != 0 && strcasecmp(actor_p->get_name(), "Darkling_Big") != 0) {
        if (g_user_data.m_config.m_rumble_on_off) {
            input_mgr.set_rumble(32767.0f, 1000.0f);
        }
    }
    actor_p->get_ai_p()->m_hit_by_frame = app_timer.get_num_gameloops();
    init_ghost_power(actor_p, (power_e) power, ghosts[actor_p->m_panel_index].floor, ghosts[actor_p->m_panel_index].room,
            actor_p->m_active_power_handle);
    return 1;
}

/*
================
cando_emit_plasm

The fear of this person goes over to the player: plasm rises from the head
================
*/
lbool cando_emit_plasm(Actor *actor_p, int amount)
{
    int limb = actor_p->find_limb("MDL-jnt-HEADBONE");        // our name
    Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
    obj_handle effect_handle = run_effect("Plasm", pos, NULL);    // our name

    actor_p->add_child_entity(*(Entity *) object_mgr.get_object_ptr(effect_handle));
    printf("Plasm Add %d\n", humans[actor_p->m_panel_index].plasm_add);

    plasm += humans[actor_p->m_panel_index].plasm_add;
    humans[actor_p->m_panel_index].plasm_add = 0;
    if (plasm > max_plasm) {
        plasm = max_plasm;
    }
    return 1;
}

/*
================
cando_init_h101_girls
================
*/
lbool cando_init_h101_girls(Actor *actor_p, int not_used)
{
    init_h101_girls();
    return 1;
}

/*
================
cando_set_interupt
================
*/
lbool cando_set_interupt(Actor *actor_p, int flag)
{
    actor_p->get_ai_p()->m_cando_uninterruptable = flag;
    return 1;
}

/*
================
cando_increase_toilet
================
*/
lbool cando_increase_toilet(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].toilet_count++;
    return 1;
}

/*
================
cando_wait_bored_hungry_toilet

Whether one of the three needs has grown so much that the person has to do something else
================
*/
lbool cando_wait_bored_hungry_toilet(Actor *actor_p, int not_used)
{
    if (humans[actor_p->m_panel_index].bored_count >= humans[actor_p->m_panel_index].bored) {
        return 1;
    } else if (humans[actor_p->m_panel_index].hungry_count >= humans[actor_p->m_panel_index].hungry) {
        return 1;
    } else {
        return humans[actor_p->m_panel_index].toilet_count >= humans[actor_p->m_panel_index].toilet;
    }
}

/*
================
cando_reset_bored
================
*/
lbool cando_reset_bored(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].bored_count = 0.0f;
    return 1;
}

/*
================
cando_turn_on_off_pinball_machine

Turns the lights of the pinball machine on or off, and shows or hides the objects of its fetter
================
*/
lbool cando_turn_on_off_pinball_machine(Actor *actor_p, int on_off)
{
    DynamicLight *back_light_p = (DynamicLight *) object_mgr.get_object_ptr(pinball_machine_back_light_handle);
    DynamicLight *bottom_light_p = (DynamicLight *) object_mgr.get_object_ptr(pinball_machine_bottom_light_handle);

    if (on_off) {
        if (back_light_p) {
            back_light_p->set_type(9);
        }
        if (bottom_light_p) {
            bottom_light_p->set_type(4);
        }
    } else {
        if (back_light_p) {
            back_light_p->set_type(8);
        }
        if (bottom_light_p) {
            bottom_light_p->set_type(8);
        }
    }

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];

        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];

            if (stristr(object.m_name, "LOD0_11F1_R3_FETTER_PBALL0")) {
                if (on_off) {
                    object.m_flags &= ~GEOM_HIDDEN;
                } else {
                    object.m_flags |= GEOM_HIDDEN;
                }
            }
        }
    }
    return 1;
}

/*
================
cando_set_bored
================
*/
lbool cando_set_bored(Actor *actor_p, int seconds)
{
    humans[actor_p->m_panel_index].bored_count = 0.0f;
    humans[actor_p->m_panel_index].bored = seconds * humans[actor_p->m_panel_index].bored_factor;
    return 1;
}

/*
================
cando_scream_anim_based_on_health
================
*/
lbool cando_scream_anim_based_on_health(Actor *actor_p, int na)
{
    int anim;

    if (humans[actor_p->m_panel_index].freaked_out > 70.0f) {
        anim = ANIM_STAND_SLIGHT_SUPRISE;
    } else if (humans[actor_p->m_panel_index].freaked_out > 50.0f) {
        anim = ANIM_STAND_JUMP_SHOCKED;
    } else {
        anim = ANIM_STAND_SHIVER_SCREAM;
    }
    actor_p->get_ai_p()->actor_play_anim(anim);
    actor_p->get_ai_p()->actor_clear_bored();
    return 1;
}

/*
================
cando_freak_out
================
*/
lbool cando_freak_out(Actor *actor_p, int na)
{
    humans[actor_p->m_panel_index].freaked_out = 0.0f;
    return 1;
}

/*
================
cando_always_true
================
*/
lbool cando_always_true(Actor *actor_p, int not_used)
{
    return 1;
}

/*
================
cando_check_if_finished
================
*/
lbool cando_check_if_finished(Actor *actor_p, int not_used)
{
    return barracks_mortals_finished_in_room == 0;
}

/*
================
cando_is_everyone_in_the_room
================
*/
lbool cando_is_everyone_in_the_room(Actor *actor_p, int not_used)
{
    return start_brief == 0;
}

/*
================
cando_free_ghost

A ghost that somebody holds prisoner becomes one of the player's, if there is room for one more
================
*/
lbool cando_free_ghost(Actor *actor_p, int ghost_index)
{
    if (Entity *ghost_p = (Entity *) object_mgr.get_object_ptr(ghosts[ghost_index].npc_handle)) {    // our name
        Vec3 pos = ghost_p->get_pos();

        chest_room = ghosts[ghost_index].room;
        chest_floor = ghosts[ghost_index].floor;
        if (max_ghosts > num_ghosts) {
            run_effect("OPENCHEST", pos, NULL);
            big_glowing_light_thing(pos);

            int panel_index = add_ghost(pos, 1);              // our name

            ghosts[panel_index].life = 10.0f;
        }
    }
    return 1;
}

int g_normal_listen_animseq = 0;
int g_normal_talk_animseq = 0;
int g_scared_listen_animseq = 0;
int g_scared_talk_animseq = 0;
int g_terrorfied_listen_animseq = 0;
int g_terrorfied_talk_animseq = 0;
int g_speechseq = 0;
int g_fem_speechseq = 0;
int g_male_speechseq = 0;
int g_last_fem_sfx = 0;
int g_last_male_sfx = 0;

// Lists of animations for people who talk or listen, each ends with -1
int normal_listen_animseq[] = {
    ANIM_STAND_NORMAL, ANIM_STAND_SCRATCH_ARM, ANIM_STAND_NORMAL, ANIM_STAND_RUB_LEG, ANIM_STAND_NORMAL,
    ANIM_STAND_NORMAL, ANIM_STAND_SCRATCH_EAR, ANIM_STAND_NORMAL, ANIM_STAND_NORMAL, ANIM_STAND_NORMAL, ANIM_STAND_YAWN,
    ANIM_STAND_NORMAL, ANIM_STAND_LISTEN, ANIM_STAND_NORMAL, ANIM_STAND_NORMAL, ANIM_STAND_LISTEN_NOD, ANIM_STAND_NORMAL,
    ANIM_STAND_NORMAL, -1
};

int normal_talk_animseq[] = { ANIM_TALK_NORMAL1, ANIM_TALK_NORMAL2, ANIM_TALK_NORMAL3, ANIM_TALK_NORMAL2, ANIM_TALK_NORMAL3, -1 };

int scared_listen_animseq[] = { ANIM_LISTEN_SCARED1, ANIM_LISTEN_SCARED2, ANIM_LISTEN_SCARED3, -1 };

int scared_talk_animseq[] = { ANIM_TALK_SCARED1, ANIM_TALK_SCARED2, -1 };

int terrorfied_listen_animseq[] = { ANIM_LISTEN_TERRIFIED2, -1 };

int terrorfied_talk_animseq[] = { ANIM_TALK_TERRIFIED2, -1 };

float terrorfied_level = 30.0f;
float scared_level = 60.0f;
float witch_scared_level = 40.0f;

/*
================
cando_start_talk_animsequence

The next gesture of a speaker, from the list for calm, scared or terrified people
================
*/
lbool cando_start_talk_animsequence(Actor *actor_p, int not_used)
{
    int panel_index;
    int anim;

    panel_index = actor_p->m_panel_index;

    if (humans[panel_index].freaked_out < terrorfied_level) {
        anim = terrorfied_talk_animseq[g_terrorfied_talk_animseq];
        g_terrorfied_talk_animseq++;
        if (terrorfied_talk_animseq[g_terrorfied_talk_animseq] == -1) {
            g_terrorfied_talk_animseq = 0;
        }
    } else if (humans[panel_index].freaked_out < scared_level) {
        anim = scared_talk_animseq[g_scared_talk_animseq];
        g_scared_talk_animseq++;
        if (scared_talk_animseq[g_scared_talk_animseq] == -1) {
            g_scared_talk_animseq = 0;
        }
    } else {
        anim = normal_talk_animseq[g_normal_talk_animseq];
        g_normal_talk_animseq++;
        if (normal_talk_animseq[g_normal_talk_animseq] == -1) {
            g_normal_talk_animseq = 0;
        }
    }

    actor_p->get_ai_p()->actor_play_anim(anim);
    actor_p->get_ai_p()->actor_clear_bored();

    return 1;
}

/*
================
cando_maintain_talk_animseq

Goes on with the next gesture when the last one has ended
================
*/
lbool cando_maintain_talk_animseq(Actor *actor_p, int sequence_p)
{
    if (actor_p->get_ai_p()->actor_finished_last_anim()) {
        cando_start_talk_animsequence(actor_p, 0);
    }

    return 1;
}

/*
================
cando_start_listen_animsequence

The next gesture of a listener, from the list for calm, scared or terrified people
================
*/
lbool cando_start_listen_animsequence(Actor *actor_p, int not_used)
{
    int panel_index;
    int anim;

    panel_index = actor_p->m_panel_index;

    if (humans[panel_index].freaked_out < terrorfied_level) {
        anim = terrorfied_listen_animseq[g_terrorfied_listen_animseq];
        g_terrorfied_listen_animseq++;
        if (terrorfied_listen_animseq[g_terrorfied_listen_animseq] == -1) {
            g_terrorfied_listen_animseq = 0;
        }
    } else if (humans[panel_index].freaked_out < scared_level) {
        anim = scared_listen_animseq[g_scared_listen_animseq];
        g_scared_listen_animseq++;
        if (scared_listen_animseq[g_scared_listen_animseq] == -1) {
            g_scared_listen_animseq = 0;
        }
    } else {
        anim = normal_listen_animseq[g_normal_listen_animseq];
        g_normal_listen_animseq++;
        if (normal_listen_animseq[g_normal_listen_animseq] == -1) {
            g_normal_listen_animseq = 0;
        }
    }

    actor_p->get_ai_p()->actor_play_anim(anim);
    actor_p->get_ai_p()->actor_clear_bored();

    return 1;
}

/*
================
cando_maintain_listen_animseq

Goes on with the next gesture when the last one has ended
================
*/
lbool cando_maintain_listen_animseq(Actor *actor_p, int sequence_p)
{
    if (actor_p->get_ai_p()->actor_finished_last_anim()) {
        cando_start_listen_animsequence(actor_p, 0);
    }

    return 1;
}

float speech_vol = 0.5f;

/*
================
cando_start_talk_speech

Says the next of two lines at the actor's place. sfx is the first one for a woman, those for men are 42 further on
================
*/
lbool cando_start_talk_speech(Actor *actor_p, int sfx)
{
    Vec4 pos = actor_p->get_pos();
    int panel_index = actor_p->m_panel_index;
    int real_speech;

    if (humans[panel_index].freaked_out < terrorfied_level) {
        real_speech = sfx;                                    // guess: the value. Overwritten below
    } else if (humans[panel_index].freaked_out < scared_level) {
        real_speech = sfx;                                    // guess: the condition and the value. Overwritten below
    }

    real_speech = sfx + humans[panel_index].speechseq;
    humans[panel_index].speechseq++;
    if (humans[panel_index].speechseq >= 2) {
        humans[panel_index].speechseq = 0;
    }

    if (humans[panel_index].gender == 1) {
        real_speech += 42;
    } else if (humans[panel_index].gender != 2) {
        printf("Actor %s is not male or female???", humans[panel_index].icon_name);
    }

    actor_p->m_speech_channel = sound_mgr.play_sfx(real_speech, speech_vol, false, pos);

    return 1;
}

/*
================
cando_wait_speech

Goes on with the gestures until the actor's speech has ended
================
*/
lbool cando_wait_speech(Actor *actor_p, int not_used)
{
    cando_maintain_talk_animseq(actor_p, 0);

    return sound_mgr.has_channel_finished(actor_p->m_speech_channel) != 0;
}

/*
================
cando_start_play_scared_anim
================
*/
lbool cando_start_play_scared_anim(Actor *actor_p, int not_used)
{
    int panel_index;
    int anim;

    panel_index = actor_p->m_panel_index;

    if (humans[panel_index].freaked_out < terrorfied_level) {
        anim = ANIM_STAND_TERRORFIED;
    } else if (humans[panel_index].freaked_out < scared_level) {
        anim = ANIM_STAND_SCARED;
    } else {
        anim = ANIM_STAND_NORMAL;
    }

    actor_p->get_ai_p()->actor_play_anim(anim);
    actor_p->get_ai_p()->actor_clear_bored();

    return 1;
}

/*
================
cando_set_speech_handshake
================
*/
lbool cando_set_speech_handshake(Actor *actor_p, int set_to)
{
    actor_p->m_talking_handshake = set_to;
    return 1;
}

/*
================
cando_wait_speech_handshake

Listens until the other one has said something. When there is nobody to talk to any more, the actor gives up
================
*/
lbool cando_wait_speech_handshake(Actor *actor_p, int not_used)
{
    int panel_index = actor_p->m_panel_index;
    Actor *talk_actor_p = (Actor *) object_mgr.get_object_ptr(humans[humans[panel_index].talking_to].npc_handle);    // our name

    cando_maintain_listen_animseq(actor_p, 0);

    if (talk_actor_p) {
        if (talk_actor_p->m_talking_handshake) {
            talk_actor_p->m_talking_handshake = 0;
            return 1;
        }
    } else {
        actor_p->get_ai_p()->do_cando(cando_ende);
        return 1;
    }

    return 0;
}

/*
================
cando_at_target
================
*/
lbool cando_at_target(Actor *actor_p, int target)
{
    actor_p->m_at_target = target;
    return 1;
}

/*
================
cando_summoning_loop

Stands in the circle until the summoning has failed
================
*/
lbool cando_summoning_loop(Actor *actor_p, int not_used)
{
    if (!summoners_mortals_leave) {
        return 1;
    }
    actor_p->get_ai_p()->actor_set_human_scared_NO_react(1);
    humans[actor_p->m_panel_index].freaked_out = 29.0f;
    return 0;
}

/*
================
cando_summoning_two_loop
================
*/
lbool cando_summoning_two_loop(Actor *actor_p, int not_used)
{
    return do_summoning == 0;
}

/*
================
cando_summoning_make_mortals_leave_loop
================
*/
lbool cando_summoning_make_mortals_leave_loop(Actor *actor_p, int not_used)
{
    summoners_mortals_leave = 1;
    return 1;
}

/*
================
cando_reset_speech

Ends the talk of the actor and of the one that listens
================
*/
lbool cando_reset_speech(Actor *actor_p, int not_used)
{
    int panel_index = actor_p->m_panel_index;

    if (humans[panel_index].talking_to != -1) {
        Actor *talk_to_p = (Actor *) object_mgr.get_object_ptr(humans[humans[panel_index].talking_to].npc_handle);    // our name

        actor_p->m_talking_handshake = 0;
        humans[panel_index].talking_to = -1;
        talk_to_p->m_talking_handshake = 0;
        humans[talk_to_p->m_panel_index].talking_to = -1;
    }
    return 1;
}

/*
================
cando_set_sleep_duration

Sets how many seconds the actor sleeps. With 0 the level decides. Returns 1 for an actor who isn't sleeping
================
*/
lbool cando_set_sleep_duration(Actor *actor_p, int sleep_duration)
{
    float sleep_duration2;

    if (humans[actor_p->m_panel_index].sleep == 0.0f) {
        return 1;
    }
    if (sleep_duration == 0) {
        switch (game.get_level_number()) {
        case LEVEL_FREE_WILLY_AND_BILLY:
            sleep_duration2 = rand() % 10 + 10;
            break;

        case LEVEL_CIRCUMSTANTIAL_EVIDENCE:
            if (humans[actor_p->m_panel_index].witch) {
                sleep_duration2 = 300.0f;
            } else {
                sleep_duration2 = 50.0f;
            }
            break;

        default:
            sleep_duration2 = 99999.0f;
            break;
        }
    } else {
        sleep_duration2 = sleep_duration;
    }
    actor_p->get_ai_p()->start_sleep_timer(sleep_duration2);
    return 0;
}

/*
================
cando_set_sleep_direction

-1: sleeps upright, 0: on the left side, 1: on the right side
================
*/
lbool cando_set_sleep_direction(Actor *actor_p, int sleep_dir)
{
    if (sleep_dir == -1) {
        actor_p->get_ai_p()->m_misc_flags |= 2;
    } else if (sleep_dir == 0) {
        actor_p->get_ai_p()->m_misc_flags &= ~1;
    } else {
        actor_p->get_ai_p()->m_misc_flags |= 1;
    }
    return 1;
}

/*
================
cando_set_sleep_value
================
*/
lbool cando_set_sleep_value(Actor *actor_p, int sleep_value)
{
    humans[actor_p->m_panel_index].sleep = sleep_value;
    return 1;
}

/*
================
cando_set_sleep_value_if_fwab

Only in the level Free Willy and Billy
================
*/
lbool cando_set_sleep_value_if_fwab(Actor *actor_p, int sleep_value)
{
    if (game.get_level_number() == LEVEL_FREE_WILLY_AND_BILLY) {
        cando_set_sleep_value(actor_p, sleep_value);
    }
    return 1;
}

/*
================
cando_do_witch_attack

Bats fly out of the witch's head, and every ghost in the same room loses 10 of its life
================
*/
lbool cando_do_witch_attack(Actor *actor_p, int na)
{
    int limb = actor_p->find_limb("MDL-jnt-HEADBONE");        // our name
    Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

    Vec4 dir = actor_p->get_dir();
    Matrix matm = actor_p->get_matrix();

    matm.set_translation(pos);
    init_effect("BatHit", matm);
    sound_mgr.play_sfx(SFX_HAUNTER_THUNDER_3, 1.0f, false, pos);

    DynamicLight *light_p;
    Vec4 colour(200.0f, 32.0f, 32.0f, 1.0f);

    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(5, (Vec4 &) pos, 180.0f, colour, 0);

    FindpathStatus *findpath_p = actor_p->get_findpath_p();    // our name

    if (findpath_p) {
        Vec4 pos = actor_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;
        zone_polygon_s *zone_poly_p;

        pos.y += 10.0f;
        pos2.y -= 10.0f;
        zone_poly_p = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
        if (zone_poly_p) {
            for (int i = 0; i < num_ghosts; i++) {
                if (ghosts[i].floor == zone_poly_p->floor && ghosts[i].room == zone_poly_p->room) {
                    deduct_life_off_ghost(i, 10.0f);
                    ghosts[i].calm = 1.0f;
                }
            }
        }
    }
    return 1;
}

/*
================
cando_bloke_or_bird
================
*/
lbool cando_bloke_or_bird(Actor *actor_p, int not_used)
{
    return 1;
}

/*
================
cando_check_salute_for_loop

Whether the actor and the first person of the level are in different rooms
================
*/
lbool cando_check_salute_for_loop(Actor *actor_p, int not_used)
{
    Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name

    if (human_p->get_tracker().get_current_sector() == actor_p->get_tracker().get_current_sector()) {
        return 0;
    }
    return 1;
}

/*
================
cando_check_salute_for_jump

Whether the actor and the first person of the level are in the same room
================
*/
lbool cando_check_salute_for_jump(Actor *actor_p, int not_used)
{
    Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name

    if (human_p->get_tracker().get_current_sector() == actor_p->get_tracker().get_current_sector()) {
        return 1;
    }
    return 0;
}

/*
================
cando_force_actor_busted_walk
================
*/
lbool cando_force_actor_busted_walk(Actor *actor_p, int not_used)
{
    ai_waypoint_s *waypoint = find_cando(CANDO_END, -1);
    Vec3 point(waypoint->point_x, waypoint->point_y, waypoint->point_z);

    actor_p->get_ai_p()->force_actor_busted_walk(point);
    return 1;
}

/*
================
cando_force_actor_busted
================
*/
lbool cando_force_actor_busted(Actor *actor_p, int not_used)
{
    ai_waypoint_s *waypoint = find_cando(CANDO_END, -1);
    Vec3 point(waypoint->point_x, waypoint->point_y, waypoint->point_z);

    actor_p->get_ai_p()->force_actor_busted(point);
    return 1;
}

/*
================
cando_is_in_sector_0_5
================
*/
lbool cando_is_in_sector_0_5(Actor *actor_p, int not_used)
{
    FindpathStatus *findpath_p = actor_p->get_findpath_p();    // our name

    return findpath_p->get_face_on_floor() == 0 && findpath_p->get_face_on_room() == 5;
}

/*
================
cando_clear_attract_bubble
================
*/
lbool cando_clear_attract_bubble(Actor *actor_p, int not_used)
{
    if (actor_p->get_bubble_type() == BUBBLE_ATTRACT) {
        actor_p->bubble_disable();
    }
    return 1;
}

/*
================
cando_clear_brainwave_bubble
================
*/
lbool cando_clear_brainwave_bubble(Actor *actor_p, int not_used)
{
    if (actor_p->get_bubble_type() == BUBBLE_BRAINWAVE) {
        actor_p->bubble_disable();
    }
    return 1;
}

/*
================
cando_clear_enemy_bubble
================
*/
lbool cando_clear_enemy_bubble(Actor *actor_p, int not_used)
{
    if (actor_p->get_bubble_type() == BUBBLE_ENEMY) {
        actor_p->bubble_disable();
    }
    return 1;
}

/*
================
cando_clear_sleep_bubble
================
*/
lbool cando_clear_sleep_bubble(Actor *actor_p, int not_used)
{
    if (actor_p->get_bubble_type() == BUBBLE_SLEEP) {
        actor_p->bubble_disable();
    }
    return 1;
}

/*
================
cando_check_clear_sleep_bubble

Takes the sleep bubble away from somebody who isn't tired any more
================
*/
lbool cando_check_clear_sleep_bubble(Actor *actor_p, int not_used)
{
    if (actor_p->get_bubble_type() == BUBBLE_SLEEP && humans[actor_p->m_panel_index].sleep < 0.00001f) {
        actor_p->bubble_disable();
    }
    return 1;
}

/*
================
cando_set_attractable
================
*/
lbool cando_set_attractable(Actor *actor_p, int attractable)
{
    humans[actor_p->m_panel_index].attractable = attractable;
    return 1;
}

/*
================
cando_clear_waypoint_p
================
*/
lbool cando_clear_waypoint_p(Actor *actor_p, int not_used)
{
    actor_p->get_ai_p()->m_waypoint_p = NULL;
    return 1;
}

/*
================
cando_set_decision_cando
================
*/
lbool cando_set_decision_cando(Actor *actor_p, int cando)
{
    actor_p->get_ai_p()->m_decision_p->anim_info = (can_dos_e) cando;
    return 1;
}

/*
================
cando_clear_witch_attack
================
*/
lbool cando_clear_witch_attack(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].witch_attack_count = 0.0f;
    return 1;
}

/*
================
cando_clear_witch_defend
================
*/
lbool cando_clear_witch_defend(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].witch_defend_count = 0.0f;
    return 1;
}

/*
================
cando_set_witch_defend_delay
================
*/
lbool cando_set_witch_defend_delay(Actor *actor_p, int amount)
{
    humans[actor_p->m_panel_index].witch_defend_delay = amount;
    return 1;
}

/*
================
cando_use_telephone
================
*/
lbool cando_use_telephone(Actor *actor_p, int not_used)
{
    return 1;
}

/*
================
cando_set_sleep_state
================
*/
lbool cando_set_sleep_state(Actor *actor_p, int not_used)
{
    actor_p->get_ai_p()->m_goto_sleep = 1;
    return 1;
}

/*
================
cando_is_level_free_willy_and_billy
================
*/
lbool cando_is_level_free_willy_and_billy(Actor *actor_p, int not_used)
{
    return game.get_level_number() == LEVEL_FREE_WILLY_AND_BILLY;
}

/*
================
cando_set_collide_flag
================
*/
lbool cando_set_collide_flag(Actor *actor_p, int flag)
{
    if (flag) {
        actor_p->turn_collision_on();
    } else {
        actor_p->turn_collision_off();
    }
    return 1;
}

/*
================
cando_wake_people_a_little

Takes 10 off the sleep of everybody else in the actor's room. Who has none left wakes up
================
*/
lbool cando_wake_people_a_little(Actor *actor_p, int not_used)
{
    int floor = actor_p->get_floor();
    int room = actor_p->get_room();

    for (int i = 0; i < num_humans; i++) {
        Actor *other_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

        if (other_p && other_p != actor_p) {
            if (floor == other_p->get_floor() && room == other_p->get_room()) {
                if (humans[i].sleep > 0.0f) {
                    humans[i].sleep -= 10.0f;
                    if (humans[i].sleep < 0.0f) {
                        humans[i].sleep = 0.0f;
                        other_p->get_ai_p()->m_wakeup = 2;
                    }
                }
            }
        }
    }
    return 1;
}

/*
================
cando_wake_witch_a_little

Takes 20 off the sleep of every other witch in the actor's room. Who has none left wakes up
================
*/
lbool cando_wake_witch_a_little(Actor *actor_p, int not_used)
{
    int floor = actor_p->get_floor();
    int room = actor_p->get_room();

    for (int i = 0; i < num_humans; i++) {
        if (humans[i].witch) {
            Actor *other_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

            if (other_p && other_p != actor_p) {
                if (floor == other_p->get_floor() && room == other_p->get_room()) {
                    if (humans[i].sleep > 0.0f) {
                        humans[i].sleep -= 20.0f;
                        if (humans[i].sleep < 0.0f) {
                            humans[i].sleep = 0.0f;
                            other_p->get_ai_p()->m_wakeup = 2;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

/*
================
cando_check_if_charmed

Whether a charm works on this person and hasn't ended yet
================
*/
lbool cando_check_if_charmed(Actor *actor_p, int not_used)
{
    int panel_index = actor_p->m_panel_index;

    if (humans[panel_index].charmed_life < 0.0001f) {
        return 0;
    }
    if (humans[panel_index].charmed_life < humans[panel_index].health) {
        return 1;
    }
    return 0;
}

/*
================
cando_reset_charmed_life
================
*/
lbool cando_reset_charmed_life(Actor *actor_p, int not_used)
{
    int panel_index = actor_p->m_panel_index;

    humans[panel_index].charmed_life = 0.0f;
    return 1;
}

/*
================
cando_set_got_to_do_cando
================
*/
lbool cando_set_got_to_do_cando(Actor *actor_p, int cando)
{
    humans[actor_p->m_panel_index].got_to_do_cando = (can_dos_e) cando;
    return 1;
}

/*
================
cando_set_urgency
================
*/
lbool cando_set_urgency(Actor *actor_p, int urgency)
{
    humans[actor_p->m_panel_index].urgency = urgency;
    return 1;
}

/*
================
cando_move_local_zpos

Moves the actor forwards, by disp
================
*/
lbool cando_move_local_zpos(Actor *actor_p, int disp)
{
    Vec3 pos = actor_p->get_pos();
    Vec3 dir_z = actor_p->get_dir();

    dir_z *= disp;
    pos += dir_z;
    actor_p->set_pos(pos);
    return 1;
}

/*
================
cando_wait_until_turned
================
*/
lbool cando_wait_until_turned(Actor *actor_p, int not_used)
{
    return actor_p->get_ai_p()->actor_is_standing();
}

/*
================
cando_record_cando_in_use

Remembers the waypoint, so that it can be given back
================
*/
lbool cando_record_cando_in_use(Actor *actor_p, int not_used)
{
    int panel_index = actor_p->m_panel_index;

    humans[panel_index].saved_todo_p = actor_p->get_ai_p()->m_waypoint_p;
    return 1;
}

/*
================
cando_clear_recorded_cando_in_use

The remembered waypoint is free again for the others
================
*/
lbool cando_clear_recorded_cando_in_use(Actor *actor_p, int not_used)
{
    int panel_index = actor_p->m_panel_index;

    if (humans[panel_index].saved_todo_p) {
        humans[panel_index].saved_todo_p->in_use_by = 0;
        humans[panel_index].saved_todo_p = NULL;
    }
    return 1;
}

/*
================
cando_waited

Circumstantial Evidence: a student has waited long enough at the trap door. With three others there they go down into the
cellar, else the student goes away again
================
*/
lbool cando_waited(Actor *actor_p, int not_used)
{
    int idx = get_actor_idx(actor_p);                         // our name

    if (ce_students_wait_count[idx] < 0.0f) {
        if (ce_num_students_at_trap_door < 4) {
            ce_students_at_trap_door[idx] = 0;
            ce_students_wait_count[idx] = ce_students_wait[idx];
            ce_num_students_at_trap_door--;
            set_circumstantial_evidence_bht_cnt(ce_actors[idx]->m_panel_index, 0.0f, 0.0f, 0.0f, 0, true);
        } else {
            init_circumstantial_evidence_actor_for_cellar(ce_actors[idx]->m_panel_index);
            return 0;
        }
    }
    return 1;
}

/*
================
cando_check_wait_time

Whether this student still has to wait at the trap door
================
*/
lbool cando_check_wait_time(Actor *actor_p, int not_used)
{
    int idx = get_actor_idx(actor_p);                         // our name

    if (ce_students_wait_count[idx] >= ce_students_wait[idx]) {
        ce_students_wait_count[idx] = -1.0f;
        return 0;
    }
    return 1;
}

/*
================
cando_hide_ce_obj
================
*/
lbool cando_hide_ce_obj(Actor *actor_p, int not_used)
{
    Entity *ce_obj_p = (Entity *) object_mgr.get_object_ptr(ce_obj_handle);    // our name

    ce_obj_p->set_flag(ENT_FLAG_ENT_HIDDEN);
    return 1;
}

/*
================
cando_do_wait_anim

Circumstantial Evidence: a random gesture of somebody who waits at the trap door. With a second student there, some of the
gestures are talk
================
*/
lbool cando_do_wait_anim(Actor *actor_p, int not_used)
{
    switch (rand() % 40) {
    case 0:
    case 20:
        if (ce_num_students_at_trap_door < 2) {
            actor_p->get_ai_p()->actor_play_anim(ANIM_STOP_THINK1);
        } else {
            actor_p->get_ai_p()->actor_play_anim(ANIM_TALK_NORMAL1);
            cando_start_talk_speech(actor_p, SFX_VALLEYGIRL_NEUTRAL_QUESTION_3);
        }
        break;
    case 1:
    case 21:
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_YAWN);
        break;
    case 2:
    case 22:
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_SCRATCH_ARM);
        break;
    case 3:
    case 23:
        if (ce_num_students_at_trap_door < 2) {
            actor_p->get_ai_p()->actor_play_anim(ANIM_STOP_THINK2);
        } else {
            actor_p->get_ai_p()->actor_play_anim(ANIM_TALK_NORMAL2);
            cando_start_talk_speech(actor_p, SFX_VALLEYGIRL_NEUTRAL_QUESTION_1);
        }
        break;
    case 4:
    case 24:
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_RUB_LEG);
        break;
    case 5:
    case 25:
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_LISTEN);
        break;
    case 6:
    case 26:
        if (ce_num_students_at_trap_door < 2) {
            actor_p->get_ai_p()->actor_play_anim(ANIM_STOP_THINK3);
        } else {
            actor_p->get_ai_p()->actor_play_anim(ANIM_TALK_NORMAL3);
            cando_start_talk_speech(actor_p, SFX_VALLEYGIRL_NEUTRAL_QUESTION_1);
        }
        break;
    case 7:
    case 27:
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_SCRATCH_EAR);
        break;
    case 8:
    case 28:
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_LISTEN_NOD);
        break;
    default:
        actor_p->get_ai_p()->actor_play_anim(ANIM_STAND_NORMAL);
        break;
    }
    return 1;
}

/*
================
cando_clear_last_hit_power
================
*/
lbool cando_clear_last_hit_power(Actor *actor_p, int not_used)
{
    humans[actor_p->m_panel_index].last_hit_power = -1;
    return 1;
}

/*
================
cando_is_mortal_within_radius

Whether the actor is nearer to the waypoint than radius. The height doesn't count
================
*/
lbool cando_is_mortal_within_radius(Actor *actor_p, int radius, ai_waypoint_s *waypoint_p)
{
    Vec4 pos(waypoint_p->point_x, actor_p->get_pos().y, waypoint_p->point_z, waypoint_p->point_w);
    float dist = actor_p->get_pos().distance(pos);    // our name

    if (dist < radius) {
        return 1;
    }
    return 0;
}

/*
================
cando_can_mortal_open_chest

Whether the actor is near enough and has the key or the axe
================
*/
lbool cando_can_mortal_open_chest(Actor *actor_p, int radius, ai_waypoint_s *waypoint_p)
{
    if (cando_is_mortal_within_radius(actor_p, radius, waypoint_p)) {
        if ((humans[actor_p->m_panel_index].carrying_objects & CARRY_KEY) || (humans[actor_p->m_panel_index].carrying_objects & CARRY_AXE)) {
            return 1;
        }
    }
    return 0;
}

/*
================
cando_is_it_time_for_the_summoning
================
*/
lbool cando_is_it_time_for_the_summoning(Actor *actor_p, int stage, ai_waypoint_s *waypoint_p)
{
    return summoners_call_summoning == stage;
}

/*
================
cando_are_trap_doors_ready
================
*/
lbool cando_are_trap_doors_ready(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return summoners_trap_doors.will_trap_doors_open() != 0;
}

/*
================
cando_are_trap_doors_NOT_ready
================
*/
lbool cando_are_trap_doors_NOT_ready(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return summoners_trap_doors.will_trap_doors_open() == 0;
}

/*
================
cando_check_level_task
================
*/
lbool cando_check_level_task(Actor *actor_p, int task, ai_waypoint_s *waypoint_p)
{
    return (level_task & task) != 0;
}

/*
================
cando_is_book_there
================
*/
lbool cando_is_book_there(Actor *actor_p, int task, ai_waypoint_s *waypoint_p)
{
    if (cando_check_level_task(actor_p, task, waypoint_p)) {
        if (ce_book_is_there) {
            return 1;
        }
    }
    return 0;
}

/*
================
cando_tape_playing
================
*/
lbool cando_tape_playing(Actor *actor_p, int task, ai_waypoint_s *waypoint_p)
{
    if (cando_check_level_task(actor_p, task, waypoint_p)) {
        if (ce_tape_playing) {
            return 1;
        }
    }
    return 0;
}

/*
================
cando_is_student_within_radius
================
*/
lbool cando_is_student_within_radius(Actor *actor_p, int task, ai_waypoint_s *waypoint_p)
{
    if (cando_check_level_task(actor_p, task, waypoint_p)) {
        if (cando_is_mortal_within_radius(actor_p, ce_radius, waypoint_p)) {
            return 1;
        }
    }
    return 0;
}

/*
================
get_actor_idx

The number of this student in the level Circumstantial Evidence, or -1
================
*/
int get_actor_idx(Actor *actor_p)
{
    for (int i = 0; i < 12; i++) {
        if (actor_p == ce_actors[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
cando_gather_at_trap_door

Circumstantial Evidence: counts the students who arrive at the trap door. When four are there, they wait another 5 seconds
================
*/
lbool cando_gather_at_trap_door(Actor *actor_p, int task, ai_waypoint_s *waypoint_p)
{
    if (cando_check_level_task(actor_p, task, waypoint_p) && !cando_check_level_task(actor_p, 16, waypoint_p)) {
        if (cando_is_student_within_radius(actor_p, task, waypoint_p)) {
            int idx = get_actor_idx(actor_p);    // our name

            if (!ce_students_at_trap_door[idx]) {
                ce_students_at_trap_door[idx] = 1;
                ce_students_wait_count[idx] = 0.0f;
                ce_num_students_at_trap_door++;
                if (ce_num_students_at_trap_door == 4) {
                    for (int cnt = 0; cnt < 12; cnt++) {
                        if (ce_students_at_trap_door[cnt]) {
                            set_circumstantial_evidence_bht_cnt(cnt, 1.0f, 99999.0f, 99999.0f, 99999, 0);
                            ce_students_wait_count[cnt] = 0.0f;
                            ce_students_wait[cnt] = 5.0f;
                        }
                    }
                }
            }
            return 1;
        }
    }
    return 0;
}

/*
================
cando_check_witch_wake

Whether an awake witch has company in this room that is still shown as asleep. Only the first other witch here counts
================
*/
lbool cando_check_witch_wake(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    if (humans[actor_p->m_panel_index].sleep > 0.0001) {
        return 0;
    }

    for (int witch_number = 4; witch_number < 8; witch_number++) {
        if (actor_p->m_panel_index != witch_number) {
            Actor *witch_p = (Actor *) object_mgr.get_object_ptr(humans[witch_number].npc_handle);    // our name

            if (witch_p) {
                if (actor_p->get_room() == witch_p->get_room() && actor_p->get_floor() == witch_p->get_floor()) {
                    if (humans[witch_number].display_sleep > 0.0001) {
                        return 1;
                    }
                    return 0;
                }
            }
        }
    }
    return 0;
}

/*
================
cando_check_ready_for_examination
================
*/
lbool cando_check_ready_for_examination(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return 1;
}

/*
================
cando_is_anyone_waiting_to_be_examined
================
*/
lbool cando_is_anyone_waiting_to_be_examined(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return patient_waiting;
}

/*
================
cando_should_bruce_open_the_trap_door
================
*/
lbool cando_should_bruce_open_the_trap_door(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    if (cando_is_mortal_carrying_key(actor_p, not_used)) {
        if (cando_is_mortal_within_radius(actor_p, 100, waypoint_p)) {
            if (summoners_trap_doors.will_trap_doors_open()) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
cando_check_try_door
================
*/
lbool cando_check_try_door(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return cando_check_level_task(actor_p, 16, waypoint_p);
}

/*
================
cando_check_caught_kiss

Whether Greenwood and Merkin are in the same room while the doctor and the nurse are about to kiss
================
*/
lbool cando_check_caught_kiss(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    if (doctor_awaiting_embrace && nurse_awaiting_embrace) {
        Sector *sector_p[2];

        sector_p[0] = get_human_by_name_copy("Greenwood")->get_tracker().get_current_sector();
        sector_p[1] = get_human_by_name_copy("Merkin")->get_tracker().get_current_sector();
        if (sector_p[0] == sector_p[1]) {
            return 1;
        }
    }
    return 0;
}

/*
================
cando_check_carry_evidence
================
*/
lbool cando_check_carry_evidence(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    if (humans[actor_p->m_panel_index].carrying_objects & CARRY_EVIDENCE) {
        return 1;
    }
    return 0;
}
