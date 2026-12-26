// FratHouse.cpp -- the objective of the level Frat House: the people sleep, and the ghosts have to wake them one after the other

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
#include "BaseAI.h"
#include "MiniFindpath.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "Panel.h"
#include "Objective.h"

can_dos_e frat_karen_like_todos[3] = { CANDO_ROOM_CHECK_1, CANDO_ROOM_CHECK_5, CANDO_ROOM_CHECK_6 };
can_dos_e frat_helen_like_todos[3] = { CANDO_ROOM_CHECK_1, CANDO_ROOM_CHECK_2, CANDO_ROOM_CHECK_6 };
can_dos_e frat_betsy_like_todos[3] = { CANDO_ROOM_CHECK_1, CANDO_ROOM_CHECK_2, CANDO_ROOM_CHECK_5 };
can_dos_e frat_natasha_like_todos[3] = { CANDO_ROOM_CHECK_2, CANDO_ROOM_CHECK_5, CANDO_ROOM_CHECK_6 };
can_dos_e frat_1_and_2_like_todos[2] = { CANDO_ROOM_CHECK_1, CANDO_ROOM_CHECK_2 };
can_dos_e frat_1_and_5_like_todos[2] = { CANDO_ROOM_CHECK_1, CANDO_ROOM_CHECK_5 };
can_dos_e frat_1_and_6_like_todos[2] = { CANDO_ROOM_CHECK_1, CANDO_ROOM_CHECK_6 };
can_dos_e frat_2_and_5_like_todos[2] = { CANDO_ROOM_CHECK_2, CANDO_ROOM_CHECK_5 };
can_dos_e frat_2_and_6_like_todos[2] = { CANDO_ROOM_CHECK_2, CANDO_ROOM_CHECK_6 };
can_dos_e frat_5_and_6_like_todos[2] = { CANDO_ROOM_CHECK_5, CANDO_ROOM_CHECK_6 };
can_dos_e frat_witch_like_todos[3] = { CANDO_SIT_WATCH_TV, CANDO_LOOK_MIRROR, CANDO_WATCH_PINBALL };
int next_camera = 0;
obj_handle pinball_machine_back_light_handle;
obj_handle pinball_machine_bottom_light_handle;
obj_handle pinball_machine_back_handle;
obj_handle pinball_machine_bottom_handle;

Vec4 room_1_from(251.1f, 163.0f, -317.5f, 1.0f);
Vec4 room_1_to(251.1f, 112.5f, -317.5f, 1.0f);
Vec4 room_1_lookat(340.7f, 121.1f, -305.6f, 1.0f);

Vec4 room_2_from(186.2f, 112.5f, -260.6f, 1.0f);
Vec4 room_2_to(136.0f, 112.5f, -260.6f, 1.0f);
Vec4 room_2_lookat(71.0f, 90.0f, -295.1f, 1.0f);

Vec4 room_5_from(-261.4f, 123.9f, 209.9f, 1.0f);
Vec4 room_5_lookat(-436.4f, 85.4f, 321.0f, 1.0f);

Vec4 room_6_from(-35.3f, 111.1f, 80.6f, 1.0f);
Vec4 room_6_to(-27.9f, 115.7f, 119.7f, 1.0f);
Vec4 room_6_lookat(-201.7f, 93.8f, 110.5f, 1.0f);

/*
================
ObjectiveFratHouse::ObjectiveFratHouse
================
*/
ObjectiveFratHouse::ObjectiveFratHouse()
{
    had_time_warning = 0;

    level_task = 0;
    played_level_task_speech = 0;

    play_speech("fb_intro", 0);

    intro_cams = 0;

    first_awake = -1;
    second_awake = -1;
    whos_still_asleep = -1;

    first_witch_awake = -1;
    second_witch_awake = -1;
    third_witch_awake = -1;

    release_ghost_delay = 0;

    next_camera = 0;

    woken_karen_speech = 0;
    woken_helen_speech = 0;
    woken_betsy_speech = 0;
    woken_natasha_speech = 0;
}

/*
================
ObjectiveFratHouse::IntroCameras

Shows the level before the game begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveFratHouse::IntroCameras()
{
    if (get_finished_early()) {
        if (intro_cams < 3) {
            intro_cams = 3;
        }
        set_finished_early(0);
    }

    switch (intro_cams) {
    case 0: {
        Vec4 from(1021.9f, 42.1f, 975.8f, 1.0f);
        Vec4 to(1021.9f, 42.1f, 655.9f, 1.0f);
        Vec4 lookat(-188.5f, 141.5f, -146.5f, 1.0f);

        if (play_cut_cam(from, to, lookat, 3, 0.5f, 0.2f, 720.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        intro_cams++;
        break;
    }

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(581.4f, 179.2f, -452.0f, 1.0f);
            Vec4 to(581.4f, 179.2f, -357.2f, 1.0f);
            Vec4 lookat(306.9f, 68.1f, -285.8f, 1.0f);

            if (play_cut_cam(from, to, lookat, 2, 0.5f, 0.15f, 600.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(226.7f, 20.7f, 95.3f, 1.0f);
            Vec4 lookat(268.1f, -31.1f, 229.8f, 1.0f);

            if (play_cut_cam(from, lookat, 1, 0.5f, 0.05f, 600.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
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

            level_task = 1;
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
ObjectiveFratHouse::GameCameras

Shows what the player has just brought about; set_game_cams() chooses what. Returns 0 when there is nothing to show
================
*/
lbool ObjectiveFratHouse::GameCameras()
{
    switch (get_game_cams()) {
    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(room_1_from, room_1_to, room_1_lookat, 2, 0.5f, 0.05f, 480.0f, CSC_TIMED);
            set_game_cams(next_camera);
            next_camera = 0;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(room_2_from, room_2_to, room_2_lookat, 2, 0.5f, 0.05f, 300.0f, CSC_TIMED);
            set_game_cams(next_camera);
            next_camera = 0;
        }
        break;

    case 3:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(room_5_from, room_5_lookat, 2, 0.5f, 0.05f, 300.0f, CSC_TIMED);
            set_game_cams(next_camera);
            next_camera = 0;
        }
        break;

    case 4:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(room_6_from, room_6_to, room_6_lookat, 2, 0.5f, 0.05f, 300.0f, CSC_TIMED);
            set_game_cams(next_camera);
            next_camera = 0;
        }
        break;

    case 5:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_speech("hc_fb_task_03", 0);
            played_level_task_speech |= 4;

            Vec4 from(226.7f, 20.7f, 95.3f, 1.0f);
            Vec4 lookat(268.1f, -31.1f, 229.8f, 1.0f);

            play_cut_cam(from, lookat, 1, 0.5f, 0.1f, 300.0f, CSC_TIMED);
            set_game_cams(next_camera);
            next_camera = 0;
        }
        break;

    case 6:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(226.7f, 20.7f, 95.3f, 1.0f);
            Vec4 lookat(268.1f, -31.1f, 229.8f, 1.0f);

            play_cut_cam(from, lookat, 1, 0.5f, 0.1f, 540.0f, CSC_TIMED);
            set_game_cams(next_camera);
            next_camera = 0;
        }
        break;

    case 0:
    default:
        return 0;
    }
    return 1;
}

/*
================
ObjectiveFratHouse::~ObjectiveFratHouse
================
*/
ObjectiveFratHouse::~ObjectiveFratHouse()
{
}

/*
================
ObjectiveFratHouse::do_execute

humans[0] to [3] are the four who live here: Ted, Matt, Gregg and Tony. humans[4] to [7] are the witches Karen, Helen, Betsy
and Natasha. The tasks: wake one of Ted, Matt and Tony (1), then a second (2), free the ghost in the pinball machine (4), have
Gregg flee (8), wake the last of the three (0x10), have all four flee (0x20). Returns 0 when that is done
================
*/
lbool ObjectiveFratHouse::do_execute()
{
    CutsceneCamera *camera_p;

    if (IntroCameras()) {
        return 1;
    }

    update_music();

    GameCameras();

    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    if ((level_task & 1) && !(played_level_task_speech & 1)) {
        play_speech("hc_fb_task_01", 0);
        played_level_task_speech |= 1;
        set_game_cams(1);
        next_camera = 0;
    }

    if ((level_task & 2) && !(played_level_task_speech & 2)) {
        play_speech("hc_fb_task_02", 0);
        played_level_task_speech |= 2;
    }

    if ((level_task & 8) && !(played_level_task_speech & 8)) {
        play_speech("hc_fb_task_04", 0);
        played_level_task_speech |= 8;
    }

    if ((level_task & 0x10) && !(played_level_task_speech & 0x10)) {
        play_speech("hc_fb_task_05", 0);
        played_level_task_speech |= 0x10;
    }

    if ((level_task & 0x20) && !(played_level_task_speech & 0x20)) {
        play_speech("hc_fb_task_06", 0);
        played_level_task_speech |= 0x20;
    }

    camera_p = camera_mgr.get_cut_scene_camera_p();

    // the witches: whoever is awake looks into the rooms of those who still sleep
    if (first_witch_awake == -1) {
        if (humans[4].sleep < 0.0001f) {
            first_witch_awake = 4;
            ((Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle))->set_like_todo_table(frat_karen_like_todos, 3);
            humans[first_witch_awake].urgency = 2;
        } else if (humans[5].sleep < 0.0001f) {
            first_witch_awake = 5;
            ((Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle))->set_like_todo_table(frat_helen_like_todos, 3);
            humans[first_witch_awake].urgency = 2;
        } else if (humans[6].sleep < 0.0001f) {
            first_witch_awake = 6;
            ((Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle))->set_like_todo_table(frat_betsy_like_todos, 3);
            humans[first_witch_awake].urgency = 2;
        } else if (humans[7].sleep < 0.0001f) {
            first_witch_awake = 7;
            ((Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle))->set_like_todo_table(frat_natasha_like_todos, 3);
            humans[first_witch_awake].urgency = 2;
        }
    } else if (second_witch_awake == -1) {
        if (humans[4].sleep < 0.0001f && first_witch_awake != 4) {
            second_witch_awake = 4;
            Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle);

            switch (first_witch_awake) {
            case 5:
                human_p->set_like_todo_table(frat_1_and_6_like_todos, 2);
                break;
            case 6:
                human_p->set_like_todo_table(frat_1_and_5_like_todos, 2);
                break;
            case 7:
                human_p->set_like_todo_table(frat_5_and_6_like_todos, 2);
                break;
            }
        } else if (humans[5].sleep < 0.0001f && first_witch_awake != 5) {
            second_witch_awake = 5;
            Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle);

            switch (first_witch_awake) {
            case 4:
                human_p->set_like_todo_table(frat_1_and_6_like_todos, 2);
                break;
            case 6:
                human_p->set_like_todo_table(frat_1_and_2_like_todos, 2);
                break;
            case 7:
                human_p->set_like_todo_table(frat_2_and_6_like_todos, 2);
                break;
            }
        } else if (humans[6].sleep < 0.0001f && first_witch_awake != 6) {
            second_witch_awake = 6;
            Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle);

            switch (first_witch_awake) {
            case 4:
                human_p->set_like_todo_table(frat_1_and_5_like_todos, 2);
                break;
            case 5:
                human_p->set_like_todo_table(frat_1_and_2_like_todos, 2);
                break;
            case 7:
                human_p->set_like_todo_table(frat_2_and_5_like_todos, 2);
                break;
            }
        } else if (humans[7].sleep < 0.0001f && first_witch_awake != 7) {
            second_witch_awake = 7;
            Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle);

            switch (first_witch_awake) {
            case 4:
                human_p->set_like_todo_table(frat_5_and_6_like_todos, 2);
                break;
            case 5:
                human_p->set_like_todo_table(frat_2_and_6_like_todos, 2);
                break;
            case 6:
                human_p->set_like_todo_table(frat_2_and_5_like_todos, 2);
                break;
            }
        }
    } else if (third_witch_awake == -1) {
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
            ((Npc *) object_mgr.get_object_ptr(humans[first_witch_awake].npc_handle))->set_like_todo_table(frat_witch_like_todos, 3);

            if (humans[4].sleep > 0.0001f) {
                third_witch_awake = 4;
                humans[first_witch_awake].mind_control_cando = CANDO_ROOM_CHECK_2;
            } else if (humans[5].sleep > 0.0001f) {
                third_witch_awake = 5;
                humans[first_witch_awake].mind_control_cando = CANDO_ROOM_CHECK_5;
            } else if (humans[6].sleep > 0.0001f) {
                third_witch_awake = 6;
                humans[first_witch_awake].mind_control_cando = CANDO_ROOM_CHECK_6;
            } else if (humans[7].sleep > 0.0001f) {
                third_witch_awake = 7;
                humans[first_witch_awake].mind_control_cando = CANDO_ROOM_CHECK_1;
            }
        }
    }

    if (!camera_p) {
        switch (level_task) {
        case 1:                                         // one of the three has to wake up
            if (humans[0].sleep < 0.00001f || humans[1].sleep < 0.00001f || humans[3].sleep < 0.00001f) {
                if (humans[0].sleep < 0.0001f) {
                    first_awake = 0;
                    set_game_cams(2);
                    next_camera = 1;
                } else if (humans[1].sleep < 0.0001f) {
                    first_awake = 1;
                    set_game_cams(4);
                    next_camera = 2;
                } else if (humans[3].sleep < 0.0001f) {
                    first_awake = 3;
                    set_game_cams(1);
                    next_camera = 4;
                }
                level_task = 2;
            }
            break;

        case 2:                                         // and another one
            {
                lbool task_complete = 0;

                if (humans[0].sleep < 0.00001f && first_awake != 0) {
                    second_awake = 0;
                    task_complete = 1;
                    set_game_cams(2);
                    next_camera = 5;
                } else if (humans[1].sleep < 0.00001f && first_awake != 1) {
                    second_awake = 1;
                    task_complete = 1;
                    set_game_cams(4);
                    next_camera = 5;
                } else if (humans[3].sleep < 0.00001f && first_awake != 3) {
                    second_awake = 3;
                    task_complete = 1;
                    set_game_cams(1);
                    next_camera = 5;
                }

                if (!task_complete) {
                    break;
                }

                if (first_awake == 0) {
                    if (second_awake == 1) {
                        whos_still_asleep = 3;
                    } else {
                        whos_still_asleep = 1;
                    }
                } else if (first_awake == 1) {
                    if (second_awake == 0) {
                        whos_still_asleep = 3;
                    } else {
                        whos_still_asleep = 0;
                    }
                } else {
                    if (second_awake == 0) {
                        whos_still_asleep = 1;
                    } else {
                        whos_still_asleep = 0;
                    }
                }
            }
            go_back_to_sleep_count = 0.0f;
            level_task = 4;
            break;

        case 4:                                         // sparks at the pinball machine free the ghost in it
            if (is_power_going_off_in_room(POWER_SPARKS, 1, 3)) {
                Sector *check_sector_p = get_sector_from_floor_and_room(1, 3);

                if (check_sector_p) {
                    for (int i = 0; i < check_sector_p->m_num_objects; i++) {
                        GeometryObject &object = check_sector_p->m_objects_p[i];    // our name

                        if (strcmp(object.m_name, "LOD0_11F1_R3_FETTER_PBALL01") == 0) {
                            if (!(object.m_flags & GEOM_HIDDEN)) {
                                release_ghost_delay++;
                                if (release_ghost_delay >= 10) {
                                    set_game_cams(6);
                                    next_camera = 0;
                                    cando_turn_on_off_pinball_machine(NULL, 0);
                                    ghosts[4].room = 3;
                                    ghosts[4].floor = 1;
                                    cando_free_ghost(NULL, 4);

                                    Npc *gregg_p = (Npc *) object_mgr.get_object_ptr(humans[2].npc_handle);    // our name
                                    humans[2].urgency = 2;
                                    gregg_p->set_like_todo_table(frat_boyz_like_todos_gregg, 2);

                                    if (humans[6].busted || humans[6].sleep < 0.0001f) {
                                        if (humans[whos_still_asleep].sleep > 0.00001f) {
                                            level_task = 0x10;

                                            switch (whos_still_asleep) {
                                            case 0:
                                                next_camera = 2;
                                                break;
                                            case 1:
                                                next_camera = 4;
                                                break;
                                            case 3:
                                                next_camera = 1;
                                                break;
                                            }
                                        } else {
                                            level_task = 0x20;
                                        }
                                    } else {
                                        level_task = 8;
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                release_ghost_delay = 0;
            }
            break;

        case 8:                                         // Gregg has to flee
            if (!humans[6].busted) {
                if (humans[6].sleep < 0.0001f) {
                    if (!woken_betsy_speech) {
                        Npc *betsy_p = (Npc *) object_mgr.get_object_ptr(humans[6].npc_handle);    // our name
                        if (betsy_p && betsy_p->get_ai_p()->m_wakeup == 1) {
                            woken_betsy_speech = 1;
                            play_speech("hc_fb_gregg_betsy", 0);
                        }
                    }
                }
            }

            if (humans[2].busted) {
                if (humans[0].busted && humans[1].busted && humans[3].busted) {
                    set_complete();
                    return 0;
                }

                if (humans[whos_still_asleep].sleep > 0.00001f) {
                    level_task = 0x10;

                    switch (whos_still_asleep) {
                    case 0:
                        set_game_cams(2);
                        break;
                    case 1:
                        set_game_cams(4);
                        break;
                    case 3:
                        set_game_cams(1);
                        break;
                    }
                    next_camera = 0;
                } else {
                    level_task = 0x20;
                }
            }
            break;

        case 0x10:                                      // the last of the three has to wake up
            if (humans[whos_still_asleep].sleep < 0.00001f) {
                switch (whos_still_asleep) {
                case 0:
                    set_game_cams(2);
                    break;
                case 1:
                    set_game_cams(4);
                    break;
                case 3:
                    set_game_cams(1);
                    break;
                }
                next_camera = 0;
                level_task = 0x20;
            }
            break;

        case 0x20:                                      // all four have to flee
            if (humans[0].busted && humans[1].busted && humans[2].busted && humans[3].busted) {
                set_complete();
                return 0;
            }
            break;
        }

        if (!woken_karen_speech && humans[4].sleep < 0.0001f) {
            woken_karen_speech = 1;
            play_speech("hc_fb_woken_witch", 0);
        }

        if (!woken_helen_speech && humans[5].sleep < 0.0001f) {
            woken_helen_speech = 1;
            play_speech("hc_fb_woken_witch", 0);
        }

        if (!woken_betsy_speech && humans[6].sleep < 0.0001f) {
            Npc *betsy_p = (Npc *) object_mgr.get_object_ptr(humans[6].npc_handle);    // our name
            if (betsy_p && !betsy_p->get_ai_p()->m_wakeup) {
                woken_betsy_speech = 1;
                play_speech("hc_fb_woken_betsy", 0);
            }
        }

        if (!woken_natasha_speech && humans[7].sleep < 0.0001f) {
            woken_natasha_speech = 1;
            play_speech("hc_fb_woken_witch", 0);
        }

        if (!m_g_unlimited_time_cheat_enabled) {
            if (g_panel_p->its_past_the_hour(6, 1)) {
                g_panel_p->roll_in();
                play_speech("hc_gen_02", 0);
                input_mgr.set_client_exclusive(m_input_handle);
                set_state(OBJECTIVE_FAILED_OUT_OF_TIME);
            }
            if (!had_time_warning && g_panel_p->its_past_the_hour(3, 1)) {
                play_speech("hc_gen_01", 0);
                had_time_warning = 1;
            }
        }
    }
    return 1;
}
