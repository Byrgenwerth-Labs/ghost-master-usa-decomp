// Haunting101.cpp -- the objective of the level Haunting 101: two girls are frightened until they phone for company, then all of them have to flee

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
#include "Target.h"
#include "MiniFindpath.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "Objective.h"

/*
================
ObjectiveH101::ObjectiveH101
================
*/
ObjectiveH101::ObjectiveH101()
{
    had_time_warning = 0;
    task1_complete = 0;

    cut_actor_p = NULL;

    tutorial_stage = H101_STAGE_0;

    intro_cams = 0;
    set_game_cams(0);
}

/*
================
ObjectiveH101::~ObjectiveH101
================
*/
ObjectiveH101::~ObjectiveH101()
{
}

/*
================
ObjectiveH101::IntroCameras

Shows the level before the game begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveH101::IntroCameras()
{
    if (get_finished_early()) {
        if (intro_cams < 4) {
            intro_cams = 4;
        }
        set_finished_early(0);
    }

    switch (intro_cams) {
    case 0: {
        Vec4 from(550.0f, 90.221f, 1201.558f, 1.0f);
        Vec4 to(550.0f, 90.221f, 745.286f, 1.0f);
        Vec4 lookat(3.2929f, 241.888f, 270.201f, 1.0f);

        if (play_cut_cam(from, to, lookat, 3, 0.5f, 0.5f, 480.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        intro_cams++;
        break;
    }

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-168.184f, 173.307f, -201.004f, 1.0f);
            Vec4 to(-168.184f, 98.676f, -201.004f, 1.0f);
            Vec4 lookat(315.554f, 116.428f, -203.404f, 1.0f);

            if (play_cut_cam(from, to, lookat, 1, 0.5f, 0.09f, 720.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-95.586f, -12.447f, 103.889f, 1.0f);
            Vec4 to(-96.471f, -12.447f, -13.21f, 1.0f);
            Vec4 lookat(-220.596f, -42.879f, -99.191f, 1.0f);

            if (play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 600.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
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
ObjectiveH101::GameCameras

Shows the second girl in her bed when the first task begins. Returns 0 when there is nothing to show
================
*/
lbool ObjectiveH101::GameCameras()
{
    switch (get_game_cams()) {
    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_speech("hc_101_task_01", 1);

            Actor *girl_p = (Actor *) object_mgr.get_object_ptr(humans[1].npc_handle);    // our name
            int limb = girl_p->find_limb("MDL-jnt-HEADBONE");                             // our name
            Vec4 lookat = *(Vec3 *) girl_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
            Vec4 from(-170.069f, 113.03f, 58.198f, 1.0f);
            Vec4 to(-208.657f, 123.937f, -5.62f, 1.0f);

            play_cut_cam(from, to, lookat, 1, 0.5f, 0.05f, 420.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 0:
        return 0;

    default:
        return 0;
    }
    return 1;
}

/*
================
ObjectiveH101::do_execute

First the two girls who live here, then the friends that they call. Whoever has less than so much health goes to the phone.
Returns 0 when the level is over
================
*/
lbool ObjectiveH101::do_execute()
{
    Actor *girl1_p;
    Actor *girl2_p;
    Actor *girl3_p;
    Actor *girl4_p;

    if (IntroCameras()) {
        return 1;
    }

    update_music();

    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    GameCameras();

    girl1_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);
    girl2_p = (Actor *) object_mgr.get_object_ptr(humans[1].npc_handle);
    girl3_p = (Actor *) object_mgr.get_object_ptr(humans[2].npc_handle);
    girl4_p = (Actor *) object_mgr.get_object_ptr(humans[3].npc_handle);

    int girl_on_phone[4] = { 0, 0, 0, 0 };

    if (!m_g_unlimited_time_cheat_enabled) {
        if (g_panel_p->its_past_the_hour(6, 1)) {
            g_panel_p->roll_in();
            play_speech("hc_1_6", 1);
            input_mgr.set_client_exclusive(m_input_handle);
            set_state(OBJECTIVE_FAILED_OUT_OF_TIME);
            return 0;
        }
        if (!had_time_warning && g_panel_p->its_past_the_hour(3, 1)) {
            play_speech("hc_gen_01", 1);
            had_time_warning = 1;
        }
    }

    // the first two must not flee before they have phoned
    if (tutorial_stage < H101_STAGE_3) {
        humans[0].vital |= 1;
        humans[1].vital |= 1;
    } else {
        humans[0].vital = 0;
        humans[1].vital = 0;
    }

    if (tutorial_stage >= H101_STAGE_3 && tutorial_stage <= H101_STAGE_5) {
        if (humans[0].busted && humans[1].busted && humans[2].busted && humans[3].busted) {
            play_speech("SCARED_VITAL_MORTAL_FAILURE", 0);
            g_panel_p->roll_out();
            set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED_VITAL_MORTAL_SCARED_AWAY);
            return 1;
        }
    }

    switch (tutorial_stage) {
    case H101_STAGE_0:
        set_game_cams(1);
        tutorial_stage = H101_STAGE_1;
        break;

    case H101_STAGE_1:                                  // the second girl has to wake up
        if (humans[1].sleep < 0.00001f) {
            int room1 = -1;
            int room2 = -2;
            int floor1 = -1;
            int floor2 = -2;

            if (girl1_p) {
                floor1 = girl1_p->get_floor();
                room1 = girl1_p->get_room();
            }
            if (girl2_p) {
                floor2 = girl2_p->get_floor();
                room2 = girl2_p->get_room();
            }

            if (floor1 == floor2 && room1 == room2) {
                tutorial_stage = H101_STAGE_2;
            } else {
                Vec4 cut_cam_from_pos;

                start_interlude("hc_101_task_02", 1);
                cut_cam_from_pos.set(-268.0f, 213.0f, 60.0f, 1.0f);
                init_camera_cut(girl2_p, 2, 420.0f, cut_cam_from_pos, -1);
                tutorial_stage = H101_STAGE_1b;
            }
        }
        break;

    case H101_STAGE_1b:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 cut_cam_from_pos;

            cut_cam_from_pos.set(68.0f, 120.0f, -200.0f, 1.0f);
            init_camera_cut(girl1_p, 2, 300.0f, cut_cam_from_pos, -1);
            tutorial_stage = H101_STAGE_2;
        }
        break;

    case H101_STAGE_2:                                  // both have to be in one room
        if (!camera_mgr.get_cut_scene_camera_p()) {
            int room1 = -1;
            int room2 = -2;
            int floor1 = -1;
            int floor2 = -2;

            if (girl1_p) {
                floor1 = girl1_p->get_floor();
                room1 = girl1_p->get_room();
            }
            if (girl2_p) {
                floor2 = girl2_p->get_floor();
                room2 = girl2_p->get_room();
            }

            if (floor1 == floor2 && room1 == room2) {
                play_speech("hc_101_task_03", 1);
                tutorial_stage = H101_STAGE_2b;

                Target from;
                Target to;
                Vec4 pos = camera_mgr.get_current_camera().get_pos();
                int floor = girl1_p->get_floor();

                pos.y = floor_y[floor] + 60.0f;
                from.set(pos, 200.0f);
                to.set(girl1_p, &cam_actor_head_offset);
                camera_mgr.create_cutscene_camera(from, to, floor, 0.0f, CSC_TIMED);
                camera_mgr.get_cut_scene_camera_p()->set_die_timer(180.0f);
            }
        }
        break;

    case H101_STAGE_2b:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Target from;
            Target to;
            Vec4 pos = camera_mgr.get_current_camera().get_pos();
            int floor = girl2_p->get_floor();

            pos.y = floor_y[floor] + 60.0f;
            from.set(pos, 200.0f);
            to.set(girl2_p, &cam_actor_head_offset);
            camera_mgr.create_cutscene_camera(from, to, floor, 0.0f, CSC_TIMED);
            camera_mgr.get_cut_scene_camera_p()->set_die_timer(180.0f);
            tutorial_stage = H101_STAGE_3;
        }
        break;

    case H101_STAGE_3:                                  // one of them has to be frightened so much that she goes to the phone
        if (girl1_p && girl1_p->m_use_telephone) {
            girl_on_phone[0] = 1;
        }
        if (girl2_p && girl2_p->m_use_telephone) {
            girl_on_phone[1] = 1;
        }

        if (humans[0].health < 70.0f && !girl_on_phone[0] && !girl_on_phone[1]) {
            if (girl1_p) {
                girl1_p->m_use_telephone++;
            }
        } else if (humans[1].health < 70.0f && !girl_on_phone[0] && !girl_on_phone[1]) {
            if (girl2_p) {
                girl2_p->m_use_telephone++;
            }
        }

        cut_actor_p = NULL;
        if (girl1_p && girl1_p->m_use_telephone == 2) {
            cut_actor_p = girl1_p;
        } else if (girl2_p && girl2_p->m_use_telephone == 2) {
            cut_actor_p = girl2_p;
        }

        if (cut_actor_p) {
            tutorial_stage = H101_STAGE_3b;
        }
        break;

    case H101_STAGE_3b:
        if (cut_actor_p) {
            Vec4 phone_from(-17.0f, 165.0f, 86.0f, 1.0f);
            Vec4 phone_to(-116.0f, 115.0f, 200.0f, 1.0f);

            if (cut_actor_p->get_floor() == 1 && cut_actor_p->get_pos().distance_xz((Vec3 &) phone_to) < 120.0f) {
                init_camera_cut(phone_to, 2, 540.0f, phone_from, 1);
                tutorial_stage = H101_STAGE_4;
            }
        }
        break;

    case H101_STAGE_4:                                  // two friends come
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (girl1_p) {
                girl1_p->m_use_telephone = 0;
            }
            if (girl2_p) {
                girl2_p->m_use_telephone = 0;
            }
            if (girl3_p) {
                girl3_p->m_use_telephone = 0;
            }
            if (girl4_p) {
                girl4_p->m_use_telephone = 0;
            }

            init_h101_girls();

            if (num_ghosts < 3) {
                Vec4 from(0.0f, 90.221f, 1201.558f, 1.0f);
                Vec4 to(0.0f, 90.221f, 745.286f, 1.0f);
                Vec4 lookat(3.2929f, 141.888f, 270.201f, 1.0f);

                play_cut_cam(from, to, lookat, 3, 0.0f, 0.5f, 660.0f, CSC_TIMED);
                play_speech("hc_101_task_04_ps", 0);
            }
            tutorial_stage = H101_STAGE_4b;
        }
        break;

    case H101_STAGE_4b:                                 // the chest with the third ghost
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 chest_from(-20.0f, 79.0f, 53.0f, 1.0f);
            Vec4 chest_to(-223.0f, -33.0f, -100.0f, 1.0f);

            init_camera_cut(chest_to, 2, 480.0f, chest_from, 0);
            tutorial_stage = H101_STAGE_5;
        }
        break;

    case H101_STAGE_5:                                  // which has to be freed
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (num_ghosts == 3) {
                play_speech("hc_101_task_05", 0);
                tutorial_stage = H101_STAGE_6;
            }
        }
        break;

    case H101_STAGE_6: {                                // and one of the four girls has to go to the phone once more
        lbool nobody_on_phone;

        if (girl1_p && girl1_p->m_use_telephone && !humans[girl1_p->m_panel_index].busted) {
            girl_on_phone[0] = 1;
        }
        if (girl2_p && girl2_p->m_use_telephone && !humans[girl2_p->m_panel_index].busted) {
            girl_on_phone[1] = 1;
        }
        if (girl3_p && girl3_p->m_use_telephone && !humans[girl3_p->m_panel_index].busted) {
            girl_on_phone[2] = 1;
        }
        if (girl4_p && girl4_p->m_use_telephone && !humans[girl4_p->m_panel_index].busted) {
            girl_on_phone[3] = 1;
        }

        nobody_on_phone = !girl_on_phone[0] && !girl_on_phone[1] && !girl_on_phone[2] && !girl_on_phone[3];

        if (humans[0].health < 40.0f && nobody_on_phone && !humans[0].busted) {
            if (girl1_p) {
                girl1_p->m_use_telephone++;
            }
        } else if (humans[1].health < 40.0f && nobody_on_phone && !humans[1].busted) {
            if (girl2_p) {
                girl2_p->m_use_telephone++;
            }
        } else if (humans[2].health < 40.0f && nobody_on_phone && !humans[2].busted) {
            if (girl3_p) {
                girl3_p->m_use_telephone++;
            }
        } else if (humans[3].health < 40.0f && nobody_on_phone && !humans[3].busted) {
            if (girl4_p) {
                girl4_p->m_use_telephone++;
            }
        }

        cut_actor_p = NULL;
        if (girl1_p && girl1_p->m_use_telephone == 2 && !humans[girl1_p->m_panel_index].busted) {
            cut_actor_p = girl1_p;
        } else if (girl2_p && girl2_p->m_use_telephone == 2 && !humans[girl2_p->m_panel_index].busted) {
            cut_actor_p = girl2_p;
        } else if (girl3_p && girl3_p->m_use_telephone == 2 && !humans[girl3_p->m_panel_index].busted) {
            cut_actor_p = girl3_p;
        } else if (girl4_p && girl4_p->m_use_telephone == 2 && !humans[girl4_p->m_panel_index].busted) {
            cut_actor_p = girl4_p;
        }

        if (cut_actor_p) {
            tutorial_stage = H101_STAGE_6b;
        }
        break;
    }

    case H101_STAGE_6b:
        if (cut_actor_p) {
            Vec4 phone_pos(-116.0f, 115.0f, 200.0f, 1.0f);
            Vec4 phone_from(-17.0f, 165.0f, 86.0f, 1.0f);
            Vec4 phone_to(-116.0f, 115.0f, 200.0f, 1.0f);

            if (cut_actor_p->get_floor() == 1 && cut_actor_p->get_pos().distance_xz((Vec3 &) phone_pos) < 140.0f) {
                if (camera_mgr.get_cut_scene_camera_p()) {
                    camera_mgr.remove_cutscene_camera();
                }
                init_camera_cut(phone_to, 2, 420.0f, phone_from, 1);
                tutorial_stage = H101_STAGE_7;
            }
        }
        break;

    case H101_STAGE_7:                                  // the witch comes
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (girl1_p) {
                girl1_p->m_use_telephone = 0;
            }
            if (girl2_p) {
                girl2_p->m_use_telephone = 0;
            }
            if (girl3_p) {
                girl3_p->m_use_telephone = 0;
            }
            if (girl4_p) {
                girl4_p->m_use_telephone = 0;
            }

            play_speech("hc_101_task_06", 0);
            tutorial_stage = H101_STAGE_8;
            init_h101_witch();

            Vec4 from(0.0f, 90.221f, 1201.558f, 1.0f);
            Vec4 to(0.0f, 90.221f, 745.286f, 1.0f);
            Vec4 lookat(3.2929f, 141.888f, 270.201f, 1.0f);

            play_cut_cam(from, to, lookat, 3, 0.0f, 0.5f, 660.0f, CSC_TIMED);
            tutorial_stage = H101_STAGE_8;
        }
        break;

    case H101_STAGE_8:                                  // all of them have to flee
        break;
    }

    if (all_humans_busted()) {
        set_complete();
        return 0;
    }
    return 1;
}

/*
================
ObjectiveH101::init_camera_cut

Cuts to a camera at cut_cam_from_pos that looks at a place and moves slowly towards it. With CSC_TIMED in cut_mode it is over after
cut_duration. Nothing happens as long as nobody is at the phone
================
*/
void ObjectiveH101::init_camera_cut(Vec4 &to_pos, int cut_mode, float cut_duration, Vec4 &cut_cam_from_pos, int floor)
{
    if (cut_actor_p) {
        Target to_target;
        to_target.set(to_pos, 5.0f);

        Target from_target;
        from_target.set(cut_cam_from_pos, 150.0f);
        camera_mgr.create_cutscene_camera(from_target, to_target, floor, 0.0f, cut_mode);

        CutsceneCamera *camera_p = camera_mgr.get_cut_scene_camera_p();
        if (cut_mode & CSC_TIMED) {
            camera_mgr.get_cut_scene_camera_p()->set_die_timer(cut_duration);
        }
        camera_p->set_from_dest(to_target.get_pos(), 0.1f);
    }
}

/*
================
ObjectiveH101::init_camera_cut

Cuts to a camera at cut_cam_from_pos that looks at the head of somebody. With CSC_TIMED in cut_mode it is over after cut_duration
================
*/
void ObjectiveH101::init_camera_cut(Actor *cut_actor_p, int cut_mode, float cut_duration, Vec4 &cut_cam_from_pos,
        int floor)
{
    if (cut_actor_p) {
        Target to_target;
        to_target.set(cut_actor_p, &cam_actor_head_offset);

        Target from_target;
        from_target.set(cut_cam_from_pos, 150.0f);
        camera_mgr.create_cutscene_camera(from_target, to_target, floor, 0.0f, cut_mode);

        CutsceneCamera *camera_p = camera_mgr.get_cut_scene_camera_p();    // our name
        if (cut_mode & CSC_TIMED) {
            camera_p->set_die_timer(cut_duration);
        }
    }
}
