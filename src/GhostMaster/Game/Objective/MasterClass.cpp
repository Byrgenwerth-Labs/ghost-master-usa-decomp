// MasterClass.cpp -- the objective of the second level, the Masterclass: a lesson in stages about fears, places, sleep, and witches

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "List.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "npc.h"
#include "Target.h"
#include "MiniFindpath.h"
#include "CheatMgr.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "Objective.h"

int said_o = 0;                     // never read
can_dos_e masterclass_girl_sleep_like_todos[2] = { CANDO_SLEEP_LEFT, CANDO_SLEEP_RIGHT };
can_dos_e masterclass_girl_like_todos[1] = { CANDO_CURIOUS_ONE };
float ghost_life;

/*
================
ObjectiveMasterClass::ObjectiveMasterClass
================
*/
ObjectiveMasterClass::ObjectiveMasterClass()
{
    had_time_warning = 0;
    old_tutorial_stage = old_stage = new_stage = 0;

    tutorial_stage = MASTERCLASS_STAGE_1;

    hight_adjust = 0.0f;
    check_box_fits = 0;
    second_start_time = app_timer.get_total_time();

    m_string[0] = 0;
    m_align = 0;

    font_p = big_font_p;

    sound_playing = 0;
    sound_allready_played = 0;
    input_mgr.add_client(m_input_handle, 4);

    said_o = 0;

    intro_cams = 0;
}

// Which of the humans StartCutSceneCamera() looks at
int cut_human = 0;

/*
================
ObjectiveMasterClass::~ObjectiveMasterClass
================
*/
ObjectiveMasterClass::~ObjectiveMasterClass()
{
}

/*
================
ObjectiveMasterClass::IntroCameras

Shows the level before the lesson begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveMasterClass::IntroCameras()
{
    switch (intro_cams) {
    case 0: {
        Vec4 from(604.929f, 756.232f, -1175.609f, 1.0f);
        Vec4 lookat(16.315f, 61.125f, -50.325f, 1.0f);
        Target cam_pos;
        Target cam_target;

        cam_pos.set(from, 5.0f);
        cam_target.set(lookat, 100.0f);
        camera_mgr.create_cutscene_camera(cam_pos, cam_target, 1, 0.5f, CSC_TIMED | CSC_FADES);
        camera_mgr.get_cut_scene_camera_p()->set_from_dest(lookat, 1.2f);
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(480.0f);
        intro_cams++;
        break;
    }

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-377.457f, 76.619f, -64.768f, 1.0f);
            Vec4 to(-401.823f, 121.07f, -166.64f, 1.0f);
            Vec4 lookat(-17.546f, 103.921f, -382.562f, 1.0f);
            Target cam_pos;
            Target cam_target;

            cam_pos.set(from, 5.0f);
            cam_target.set(lookat, 100.0f);
            camera_mgr.create_cutscene_camera(cam_pos, cam_target, 1, 0.5f, CSC_TIMED | CSC_FADES);
            camera_mgr.get_cut_scene_camera_p()->set_from_dest(to, 0.2f);
            camera_mgr.get_cut_scene_camera_p()->set_die_timer(510.0f);
            intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-112.505f, 128.07f, -53.44f, 1.0f);
            Vec4 to(-42.209f, 128.07f, -53.44f, 1.0f);
            Vec4 lookat(170.519f, 52.816f, -47.401f, 1.0f);
            Target cam_pos;
            Target cam_target;

            cam_pos.set(from, 5.0f);
            cam_target.set(lookat, 100.0f);
            camera_mgr.create_cutscene_camera(cam_pos, cam_target, 1, 0.5f, CSC_TIMED | CSC_FADES);
            camera_mgr.get_cut_scene_camera_p()->set_from_dest(to, 0.1f);
            camera_mgr.get_cut_scene_camera_p()->set_die_timer(510.0f);
            intro_cams++;
        }
        break;

    case 3:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            ScreenFadeObject *screen_fade_p = new ScreenFadeObject;
            screen_fade_p->set_name("ScreenFade");
            object_mgr.add_object(screen_fade_p);
            screen_fade_p->init(0.5f, 1.0f, 0.0f, 0, 0, 0, 1);

            intro_cams++;
        }
        break;

    default:
        return 0;
    }
    return 1;
}

/*
================
ObjectiveMasterClass::do_execute
================
*/
lbool ObjectiveMasterClass::do_execute()
{
    if (IntroCameras()) {
        return 1;
    }
    MasterClass();
    return 1;
}

float masterclass_delay = 0.0f;     // never used
int hit_circle = 0;
lbool reset_two_seconds = 0;        // second_start_time counts from the end of the speech
lbool allready_scared = 0;
lbool masterclass_x_pressed = 0;

/*
================
ObjectiveMasterClass::MasterClass

One step of the lesson. A stage says what to do and goes on when the player has done it, the speech is over, and two more
seconds have passed
================
*/
void ObjectiveMasterClass::MasterClass()
{
    char string[512] = "";    // never read

    m_string[0] = 0;

    if (old_tutorial_stage != tutorial_stage) {
        check_box_fits = 0;
        old_tutorial_stage = tutorial_stage;
    }

    switch (tutorial_stage) {
    case MASTERCLASS_STAGE_1:
        play_speech("hc_trmast_task_01_ps", 0);
        tutorial_stage = MASTERCLASS_STAGE_2;
        sound_allready_played = 0;
        second_start_time = 0.0f;
        ghost_panel_slot = 0;
        hit_circle = 0;
        break;

    case MASTERCLASS_STAGE_2:                       // the list of the ghosts has to be open
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (select_panel_mode == PS_SELECT_GHOST) {
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_02_ps", 0);
                    tutorial_stage = MASTERCLASS_STAGE_2c;
                    second_start_time = 0.0f;
                    hit_circle = 0;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_2c:                      // and the circle pressed
        if (input_mgr.button_hit(m_input_handle, BUTTON_CIRCLE)) {
            hit_circle++;
        }
        if (sound_mgr.has_speech_finished() && hit_circle) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                tutorial_stage = MASTERCLASS_STAGE_3;
                play_speech("hc_trmast_task_04", 0);
                second_start_time = 0.0f;
            }
        }
        break;

    case MASTERCLASS_STAGE_3:                       // Boo has to be in the level
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (ghosts[0].npc_handle) {
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_03", 0);
                    tutorial_stage = MASTERCLASS_STAGE_3b;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_3b:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_03a", 0);
                tutorial_stage = MASTERCLASS_STAGE_4;
            }
        }
        break;

    case MASTERCLASS_STAGE_4:                       // and put down somewhere: then two girls come in
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (ghosts[0].npc_handle && select_panel_mode != PS_DANGLE_GHOST) {
                    reset_two_seconds = 0;
                    level_init_masterclass_part1();
                    play_speech("hc_trmast_task_07", 0);
                    tutorial_stage = MASTERCLASS_STAGE_6;
                    cut_human = 0;
                    Vec4 from(-800.0f, 250.0f, -400.0f);
                    StartCutSceneCamera(from, 200.0f);
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_6:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                StopCutSceneCamera();
                tutorial_stage = MASTERCLASS_STAGE_6b;
            }
        }
        break;

    case MASTERCLASS_STAGE_6b:                      // Boo has to scare somebody
        if (global_scared > 0.0f) {
            if (global_ghost_scared == 0) {
                play_speech("hc_trmast_task_06", 0);
                tutorial_stage = MASTERCLASS_STAGE_7;
                remove_ghost_cursor(-1);
                select_panel_mode = PS_SELECT_GHOST;
            }
        }
        break;

    case MASTERCLASS_STAGE_7:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_09", 0);
                tutorial_stage = MASTERCLASS_STAGE_8;
            }
        }
        break;

    case MASTERCLASS_STAGE_8:                       // Weatherwitch has to scare somebody
        if (global_scared > 0.0f) {
            if (global_ghost_scared == 2) {
                allready_scared = 1;
            }
        }
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (allready_scared) {
                    allready_scared = 0;
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_11b", 0);
                    tutorial_stage = MASTERCLASS_STAGE_13;
                    remove_ghost_cursor(-1);
                    select_panel_mode = PS_SELECT_GHOST;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_9:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_11b", 0);
                tutorial_stage = MASTERCLASS_STAGE_13;
            }
        }
        break;

    case MASTERCLASS_STAGE_13:                      // the fifth ghost, Whirlweird, has to be freed
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                if (num_ghosts == 5) {
                    remove_ghost_cursor(-1);
                    select_panel_mode = PS_SELECT_GHOST;
                    play_speech("hc_trmast_task_15", 0);
                    tutorial_stage = MASTERCLASS_STAGE_14;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_14:                      // and has to wait in limbo
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                if (ghosts[4].limbo_count > 0.00001f) {
                    play_speech("hc_trmast_task_16", 0);
                    tutorial_stage = MASTERCLASS_STAGE_15;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_15:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_17", 0);
                tutorial_stage = MASTERCLASS_STAGE_16;
            }
        }
        break;

    case MASTERCLASS_STAGE_16:                      // Moonscream has to scare somebody: then Nancy goes to bed
        if (global_scared > 0.0f) {
            if (global_ghost_scared == 3) {
                allready_scared = 1;
            }
        }
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (allready_scared) {
                    allready_scared = 0;
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_18", 0);
                    tutorial_stage = MASTERCLASS_STAGE_17;

                    Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name
                    human_p->set_like_todo_table(masterclass_girl_sleep_like_todos, 2);
                    humans[human_p->m_panel_index].sleep = 30.0f;
                    global_scared = 0;
                    remove_ghost_cursor(-1);
                    select_panel_mode = PS_SELECT_GHOST;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_17:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_19", 0);
                tutorial_stage = MASTERCLASS_STAGE_18;
            }
        }
        break;

    case MASTERCLASS_STAGE_18:                      // Whirlweird has to be put down
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (ghosts[4].npc_handle && select_panel_mode != PS_DANGLE_GHOST) {
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_20", 0);
                    tutorial_stage = MASTERCLASS_STAGE_19;
                    remove_ghost_cursor(-1);
                    select_panel_mode = PS_SELECT_GHOST;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_19:                      // Nancy has to be asleep
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (humans[0].sleep > 0.0001f) {
                    reset_two_seconds = 0;

                    Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name
                    human_p->set_like_todo_table(masterclass_girl_like_todos, 1);

                    play_speech("hc_trmast_task_21_ps", 0);
                    tutorial_stage = MASTERCLASS_STAGE_20;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_20:                      // the panel has to show what is known about Nancy
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (select_panel_mode == PS_SELECT_HUMAN_INFO) {
                    if (human_panel_slot == 0) {
                        reset_two_seconds = 0;
                        play_speech("hc_trmast_task_22_ps", 0);
                        masterclass_x_pressed = 0;
                        tutorial_stage = MASTERCLASS_STAGE_21;
                    }
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_21:                      // and the camera has to be sent to her
        if (goto_ghost) {
            masterclass_x_pressed = 1;
        }
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (masterclass_x_pressed) {
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_23", 0);
                    tutorial_stage = MASTERCLASS_STAGE_22;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_22:                      // Boo has to be in room 2
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (ghosts[0].npc_handle) {
                    Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[0].npc_handle);    // our name
                    FindpathStatus *findpath_p = ghost_p->get_findpath_p();                    // our name

                    if (findpath_p && !ghost_p->m_dangle) {
                        Vec4 pos = ghost_p->get_pos();
                        Vec4 pos2 = pos;
                        Vec4 intersection;
                        zone_polygon_s *zone_poly_p;

                        pos.y += 10.0f;
                        pos2.y -= 10.0f;
                        zone_poly_p = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;

                        if (zone_poly_p) {
                            int room = zone_poly_p->room;

                            if (room == 2) {
                                reset_two_seconds = 0;
                                play_speech("hc_trmast_task_24", 0);
                                tutorial_stage = MASTERCLASS_STAGE_23;
                            }
                        }
                    }
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_23:                      // Boo has to scare Nancy
        if (global_scared > 0.0f) {
            if (global_ghost_scared == 0) {
                if (global_who_scared == 0) {
                    allready_scared = 1;
                }
            }
        }
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (allready_scared) {
                allready_scared = 0;
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_25", 0);
                global_scared = 0;
                tutorial_stage = MASTERCLASS_STAGE_24;
            }
        }
        break;

    case MASTERCLASS_STAGE_24:                      // she has to be awake: then the witch comes in
        if (sound_mgr.has_speech_finished()) {
            if (humans[0].sleep < 0.0001f) {
                if (!reset_two_seconds) {
                    second_start_time = 0.0f;
                    reset_two_seconds = 1;
                }
                if (second_start_time > 6.0f) {
                    reset_two_seconds = 0;
                    level_init_masterclass_part2();
                    play_speech("hc_trmast_task_26", 0);
                    humans[2].witch = 0;
                    cut_human = 2;
                    Vec4 from(409.0f, 294.0f, 245.0f);
                    StartCutSceneCamera(from, 200.0f);
                    tutorial_stage = MASTERCLASS_STAGE_25b;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_25b:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                StopCutSceneCamera();
                tutorial_stage = MASTERCLASS_STAGE_25;
            }
        }
        break;

    case MASTERCLASS_STAGE_25:                      // Boo has to be in the room of the witch
        if (ghosts[0].npc_handle) {
            Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[0].npc_handle);    // our name
            FindpathStatus *findpath_p = ghost_p->get_findpath_p();                    // our name

            if (findpath_p && !ghost_p->m_dangle) {
                Vec4 pos = ghost_p->get_pos();
                Vec4 pos2 = pos;
                Vec4 intersection;
                zone_polygon_s *zone_poly_p;

                pos.y += 10.0f;
                pos2.y -= 10.0f;
                zone_poly_p = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;

                if (zone_poly_p) {
                    int room = zone_poly_p->room;

                    if (room == 4) {
                        play_speech("hc_trmast_task_27", 0);
                        tutorial_stage = MASTERCLASS_STAGE_26;
                        humans[2].witch = 1;
                    }
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_26:                      // and has to use a power there
        if (global_do_a_power > 0) {
            allready_scared = 1;
        }
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (ghosts[0].npc_handle) {
                    Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[0].npc_handle);    // our name
                    FindpathStatus *findpath_p = ghost_p->get_findpath_p();                    // our name

                    if (findpath_p && !ghost_p->m_dangle) {
                        Vec4 pos = ghost_p->get_pos();
                        Vec4 pos2 = pos;
                        Vec4 intersection;
                        zone_polygon_s *zone_poly_p;

                        pos.y += 10.0f;
                        pos2.y -= 10.0f;
                        zone_poly_p = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;

                        if (zone_poly_p) {
                            int room = zone_poly_p->room;

                            if (room == 4) {
                                if (allready_scared) {
                                    reset_two_seconds = 0;
                                    tutorial_stage = MASTERCLASS_STAGE_26b;
                                }
                            }
                        }
                    }
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_26b:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_28", 0);
                tutorial_stage = MASTERCLASS_STAGE_27;
                cut_human = 2;
                Vec4 from(409.0f, 294.0f, 245.0f);
                global_scared = 0;
                StartCutSceneCamera(from, 200.0f);
            }
        }
        break;

    case MASTERCLASS_STAGE_27:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                StopCutSceneCamera();
                play_speech("hc_trmast_task_29", 0);
                tutorial_stage = MASTERCLASS_STAGE_28;
                ghost_life = ghosts[0].life;
            }
        }
        break;

    case MASTERCLASS_STAGE_28:                      // Boo has to scare somebody from there
        if (ghosts[0].npc_handle) {
            Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[0].npc_handle);    // our name
            FindpathStatus *findpath_p = ghost_p->get_findpath_p();                    // our name

            if (findpath_p && !ghost_p->m_dangle) {
                Vec4 pos = ghost_p->get_pos();
                Vec4 pos2 = pos;
                Vec4 intersection;
                zone_polygon_s *zone_poly_p;

                pos.y += 10.0f;
                pos2.y -= 10.0f;
                zone_poly_p = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;

                if (zone_poly_p) {
                    int room = zone_poly_p->room;

                    if (room == 4) {
                        if (global_scared > 0.0f) {
                            if (global_ghost_scared == 0) {
                                play_speech("hc_trmast_task_30", 0);
                                tutorial_stage = MASTERCLASS_STAGE_29;
                                remove_ghost_cursor(-1);
                                select_panel_mode = PS_SELECT_GHOST;
                            }
                        }
                    }
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_29:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                tutorial_stage = MASTERCLASS_STAGE_30;
            }
        }
        break;

    case MASTERCLASS_STAGE_30:                      // the witch has to have hurt Boo
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (ghosts[0].life < ghost_life) {
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_32", 0);
                    tutorial_stage = MASTERCLASS_STAGE_31;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_31:
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                allready_scared = 0;
                reset_two_seconds = 0;
                play_speech("hc_trmast_task_33", 0);
                tutorial_stage = MASTERCLASS_STAGE_32;
            }
        }
        break;

    case MASTERCLASS_STAGE_32:                      // Boo has to scare the witch
        if (global_scared > 0.0f) {
            if (global_ghost_scared == 0) {
                if (global_who_scared == 2) {
                    humans[2].witch = 0;
                    allready_scared = 1;
                }
            }
        }
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (allready_scared) {
                    allready_scared = 0;
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_34", 0);
                    tutorial_stage = MASTERCLASS_STAGE_33;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_33:                      // Boo has to wait in limbo
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                reset_two_seconds = 0;
                if (ghosts[0].limbo_count > 0.00001f) {
                    play_speech("hc_trmast_task_35", 0);
                    tutorial_stage = MASTERCLASS_STAGE_34;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_34:                      // Weatherwitch has to scare Joanna
        if (global_scared > 0.0f) {
            if (global_ghost_scared == 2) {
                if (global_who_scared == 1) {
                    allready_scared = 1;
                }
            }
        }
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 2.0f) {
                if (allready_scared) {
                    allready_scared = 0;
                    reset_two_seconds = 0;
                    play_speech("hc_trmast_task_36", 0);
                    tutorial_stage = MASTERCLASS_STAGE_35;
                }
            }
        }
        break;

    case MASTERCLASS_STAGE_35:                      // the end
        if (sound_mgr.has_speech_finished()) {
            if (!reset_two_seconds) {
                second_start_time = 0.0f;
                reset_two_seconds = 1;
            }
            if (second_start_time > 5.0f) {
                reset_two_seconds = 0;
                set_complete();
                tutorial_stage = MASTERCLASS_STAGE_36;
            }
        }
        break;
    }
    second_start_time += app_timer.get_frametime_passed_in_seconds();
}

/*
================
ObjectiveMasterClass::StartCutSceneCamera

A camera at this place that looks at the head of the human cut_human. It stays until StopCutSceneCamera() is called
================
*/
void ObjectiveMasterClass::StartCutSceneCamera(Vec4 &from, float follow_distance)
{
    Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[cut_human].npc_handle);    // our name

    if (human_p) {
        Target to_target;
        Target from_target;

        to_target.set(human_p, human_p->find_limb("MDL-jnt-HEADBONE"), 5.0f);
        from_target.set(from, follow_distance);
        camera_mgr.create_cutscene_camera(from_target, to_target, -1, 0.0f, 0);
    }
}

/*
================
ObjectiveMasterClass::StopCutSceneCamera
================
*/
void ObjectiveMasterClass::StopCutSceneCamera()
{
    camera_mgr.remove_cutscene_camera();
}
