// Summoners.cpp -- the objective of the level Summoners' Folly: open the trap doors to the cellar and bring everybody to the summoning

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
#include "MiniFindpath.h"
#include "LevelData.h"
#include "Light.h"
#include "TrapDoors.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "Animator.h"
#include "Panel.h"
#include "Objective.h"

lbool sf_bgndsfx_flag = 0;
flyby_cam_data_s summonering_flyby = { "SPL_00O_PATH_SUMMONING", 10.0f, 150.0f, 1, 0, NULL, 1 };

Vec4 doctor_from(-70.142f, -106.477f, -75.126f, 1.0f);
Vec4 doctor_to(-70.142f, -110.661f, -24.498f, 1.0f);
Vec4 doctor_lookat(27.813f, -136.629f, 35.51f, 1.0f);

Vec4 cellar_from(36.26f, 100.0f, 353.0f, 1.0f);
Vec4 cellar_to(160.0f, 100.0f, 353.0f, 1.0f);
Vec4 cellar_lookat(107.0f, -40.0f, 454.0f, 1.0f);

Vec4 toilet_from(-243.398f, 144.41f, 275.728f, 1.0f);
Vec4 toilet_to(-347.824f, 144.41f, 275.728f, 1.0f);
Vec4 toilet_lookat(-554.955f, 24.554f, 245.272f, 1.0f);

Vec4 book_from(-125.318f, -110.661f, 39.201f, 1.0f);
Vec4 book_to(-125.318f, -110.661f, 12.517f, 1.0f);
Vec4 book_lookat(-171.206f, -145.955f, -105.427f, 1.0f);

Vec4 toilet2_from(-556.854f, -9.968f, 69.05f, 1.0f);
Vec4 toilet2_to(-501.173f, 148.267f, 165.825f, 1.0f);
Vec4 toilet2_lookat(-571.019f, 28.025f, 232.064f, 1.0f);

Vec4 trees_from(65.828f, 68.081f, -1459.264f, 1.0f);
Vec4 trees_to(95.582f, 418.146f, -1423.017f, 1.0f);
Vec4 trees_lookat(90.905f, 8.051f, -14.831f, 1.0f);

Vec4 back_from(531.439f, -25.537f, 487.388f, 1.0f);
Vec4 back_lookat(-554.955f, 24.554f, 254.272f, 1.0f);

Vec4 inside_from(-146.532f, -25.537f, 21.795f, 1.0f);
Vec4 inside_lookat(226.703f, -11.443f, 16.61f, 1.0f);

Vec4 norris_from(-113.347f, 2.67f, -501.768f, 1.0f);
Vec4 norris_to(-113.347f, 2.67f, -646.957f, 1.0f);
Vec4 norris_lookat(-656.148f, -27.636f, -864.259f, 1.0f);

Vec4 basement_from(54.0f, -98.24f, 41.87f, 1.0f);
Vec4 basement_to(183.19f, -98.24f, -43.25f, 1.0f);
Vec4 basement_lookat(105.67f, -147.43f, 338.76f, 1.0f);

Vec4 reveal_from(-377.936f, -25.182f, 508.837f, 1.0f);
Vec4 reveal_lookat(173.336f, 0.0f, 375.0f, 1.0f);

Vec4 sf_sfx_pos1(698.3f, -40.2f, -746.4f, 1.0f);
Vec4 sf_sfx_pos2(300.0f, 0.0f, 0.0f, 1.0f);
Vec4 sf_sfx_pos3(-300.0f, 0.0f, 0.0f, 1.0f);
Vec4 sf_sfx_pos4(-698.3f, -40.2f, -746.4f, 1.0f);
Font *summoners_font_p;

/*
================
ObjectiveSummoners::ObjectiveSummoners
================
*/
ObjectiveSummoners::ObjectiveSummoners()
{
    had_time_warning = 0;
    summoners_book_moved = 1;
    book_moving = 0;
    summoners_call_summoning = 0;
    norris_in_scene = 0;

    summoners_mortals_leave = 0;
    do_summoning = 0;
    book_effect_handle = 0;
    doctor_in_scene = 0;

    set_door_angle(0);
    set_door_handle(0);

    summoners_font_p = big_font_p;

    for (int i = 0; i < num_humans; i++) {
        humans[i].carrying_objects = 0;
    }

    summoners_doctor_flag = 0;

    intro_cams = 0;
    set_game_cams(0);

    cellar_door_camera_already_done = 0;

    played_level_task_speech = 0;

    sf_bgndsfx_flag = 0;
    StartBackgroundSFX();
}

/*
================
ObjectiveSummoners::~ObjectiveSummoners
================
*/
ObjectiveSummoners::~ObjectiveSummoners()
{
    summoners_trap_doors.clear_open_doors();
}

/*
================
ObjectiveSummoners::StartBackgroundSFX

The sounds of the night at two places outside, unless they are playing already
================
*/
void ObjectiveSummoners::StartBackgroundSFX()
{
    if (!sf_bgndsfx_flag) {
        sound_mgr.play_sfx(SFX_SF_NIGHT, 1.0f, true, sf_sfx_pos1);
        sound_mgr.play_sfx(SFX_SF_NIGHT, 1.0f, true, sf_sfx_pos4);

        sf_bgndsfx_flag = 1;
    }
}

/*
================
ObjectiveSummoners::IntroCameras

Shows the level before the game begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveSummoners::IntroCameras()
{
    if (get_finished_early()) {
        if (intro_cams < 4) {
            intro_cams = 4;
        }
        set_finished_early(0);
    }

    switch (intro_cams) {
    case 0:
        play_speech("hc_sf_01", 0);

        if (play_cut_cam(trees_from, trees_to, trees_lookat, 2, 0.5f, 0.6f, 540.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        intro_cams++;
        break;

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (play_cut_cam(back_from, back_lookat, -1, 0.5f, 0.6f, 528.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (play_cut_cam(inside_from, inside_lookat, 1, 0.5f, 0.2f, 528.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            intro_cams = 4;
        }
        break;

    case 4:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            ScreenFadeObject *screen_fade_p = new ScreenFadeObject;
            screen_fade_p->set_name("ScreenFade");
            object_mgr.add_object(screen_fade_p);
            screen_fade_p->init(0.5f, 1.0f, 0.0f, 0, 0, 0, 1);

            level_task = 1;
            intro_cams++;

            current_floor = 1;
        }
        break;

    default:
        return 0;
    }
    return 1;
}

/*
================
ObjectiveSummoners::GameCameras

Shows what the player has just brought about; set_game_cams() chooses what. Returns 0 when there is nothing to show
================
*/
lbool ObjectiveSummoners::GameCameras()
{
    switch (get_game_cams()) {
    case 1:                                             // the doctor comes
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(doctor_from, doctor_to, doctor_lookat, 0, 0.5f, 0.04f, 1440.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 2:
        if (!cellar_door_camera_already_done) {
            if (!camera_mgr.get_cut_scene_camera_p()) {
                play_cut_cam(cellar_from, cellar_to, cellar_lookat, 1, 0.5f, 0.25f, 480.0f, CSC_TIMED);
                set_game_cams(0);
                cellar_door_camera_already_done = 1;
            }
        } else {
            set_game_cams(0);
        }
        break;

    case 3:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            switch (get_game_cams_level()) {
            case 0:
                play_cut_cam(toilet_from, toilet_to, toilet_lookat, 1, 0.5f, 0.075f, 960.0f, CSC_TIMED | CSC_FADE_OUT);
                set_game_cams_level(1);
                break;

            case 1:
                play_cut_cam(toilet2_from, toilet2_to, toilet2_lookat, 1, 0.5f, 0.2f, 840.0f, CSC_TIMED | CSC_FADES);
                set_game_cams_level(2);
                break;

            case 2:
                play_cut_cam(reveal_from, reveal_lookat, 1, 0.5f, 0.6f, 360.0f, CSC_TIMED | CSC_FADE_IN);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 4:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            switch (get_game_cams_level()) {
            case 0:
                play_cut_cam(book_from, book_to, book_lookat, 0, 0.5f, 0.05f, 240.0f, CSC_TIMED | CSC_FADE_OUT);
                set_game_cams_level(1);
                break;

            case 1:
                play_cut_cam(basement_from, basement_to, basement_lookat, 0, 0.5f, 0.5f, 480.0f, CSC_TIMED | CSC_FADE_IN);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 5:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            switch (get_game_cams_level()) {
            case 0:
                play_cut_cam(cellar_from, cellar_to, cellar_lookat, 1, 0.5f, 0.5f, 300.0f, CSC_TIMED | CSC_FADE_OUT);
                set_game_cams_level(1);
                break;

            case 1:
                play_cut_cam(book_from, book_to, book_lookat, 0, 0.5f, 0.05f, 240.0f, CSC_TIMED | CSC_FADE_IN);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 6:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(norris_from, norris_to, norris_lookat, 1, 0.5f, 0.4f, 360.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 7:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(basement_from, basement_to, basement_lookat, 0, 0.5f, 0.3f, 480.0f, CSC_TIMED | CSC_FADE_IN);
            set_game_cams(0);
        }
        break;

    case 8:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_speech("hc_sf_task_01", 0);
            play_cut_cam(toilet2_from, toilet2_to, toilet2_lookat, 1, 0.5f, 0.3f, 480.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 666:                                           // the wasps, and the can of insecticide
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 wasps_from(-651.0f, 108.0f, 414.0f, 1.0f);
            Vec4 wasps_lookat(-438.0f, 10.0f, 172.0f, 1.0f);
            Vec4 can_from(-425.0f, 160.0f, 78.0f, 1.0f);
            Vec4 can_lookat(-278.0f, 0.0f, 140.0f, 1.0f);

            switch (get_game_cams_level()) {
            case 0:
                play_cut_cam(wasps_from, wasps_lookat, 1, 0.5f, 0.01f, 300.0f, CSC_TIMED | CSC_FADE_OUT);
                set_game_cams_level(1);
                break;

            case 1:
                play_cut_cam(can_from, can_lookat, 1, 0.5f, 0.01f, 300.0f, CSC_TIMED | CSC_FADE_IN);
                set_game_cams_level(2);
                break;

            case 2:
                for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
                    Sector *sector_p = g_scene_graph.m_sectors_p[s];

                    for (int si = 0; si < sector_p->m_num_objects; si++) {
                        GeometryObject &object = sector_p->m_objects_p[si];    // our name

                        if (stristr(object.m_name, "LOD0_11O_R7_INSECTISIDE")) {
                            object.m_centre.w = 1.0f;
                            object.m_data_segment[2] = 0;
                        }
                    }
                }
                set_game_cams(0);
                break;
            }
        } else if (get_game_cams_level() == 2) {
            // meanwhile the can glows
            for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
                Sector *sector_p = g_scene_graph.m_sectors_p[s];

                for (int si = 0; si < sector_p->m_num_objects; si++) {
                    GeometryObject &object = sector_p->m_objects_p[si];

                    if (stristr(object.m_name, "LOD0_11O_R7_INSECTISIDE")) {
                        if (!object.m_data_segment[2]) {
                            StaticLight *light_p = &staticlight;

                            init_light_for_glowing_objects();
                            object.m_data_segment[2] = (int) light_p;
                        }
                        object.m_centre.w = sinf(app_timer.get_total_time() * 3.0f);
                        if (object.m_centre.w < 0.0f) {
                            object.m_centre.w = -object.m_centre.w;
                        }
                    }
                }
            }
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
ObjectiveSummoners::do_execute

The tasks come one after the other: each bit of level_task is one, and the speech about it is played once. The four students
have to find the way into the cellar and stand at their places: then the doctor comes. When he is frightened, Norris comes.
With everybody at the second place the summoning begins, and with everybody at the third the level is won
================
*/
lbool ObjectiveSummoners::do_execute()
{
    int num_at_target;

    if (IntroCameras()) {
        return 1;
    }
    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    update_music();

    GameCameras();

    num_at_target = 0;
    for (int i = 0; i < 4; i++) {
        if (!humans[i].busted) {
            Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name
            num_at_target += human_p->m_at_target;
        }
    }

    if (doctor_in_scene && num_at_target >> 2 == 3) {
        set_complete();
        return 1;
    }

    if (get_flyby_camera_p()) {
        return 1;
    }

    if (!(level_task & 2)) {
        humans[0].vital |= 1;
    } else {
        humans[0].vital = 0;
    }
    if (!(level_task & 8)) {
        humans[2].vital |= 1;
    } else {
        humans[2].vital = 0;
    }
    if (!(level_task & 0x20)) {
        humans[3].vital |= 1;
    } else {
        humans[3].vital = 0;
    }

    if ((level_task & 1) && !(played_level_task_speech & 1)) {
        set_game_cams(8);
        played_level_task_speech |= 1;
    }

    if ((level_task & 2) && !(played_level_task_speech & 2)) {
        play_speech("hc_sf_task_02", 0);
        played_level_task_speech |= 2;

        // the fifth ghost moves aside
        Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
        Vec3 pos = ghost_p->get_pos();
        Vec3 end_pos = pos + Vec3(70.0f, 0.0f, -30.0f);

        m_entity_animator.set_entity(ghost_p);
        m_entity_animator.set_pos(pos, end_pos, 4.0f);
    }

    if ((level_task & 4) && !(played_level_task_speech & 4)) {
        play_speech("hc_sf_task_03", 0);
        played_level_task_speech |= 4;
    }

    if ((level_task & 8) && !(played_level_task_speech & 8)) {
        play_speech("hc_sf_task_05", 0);
        g_panel_p->set_box_text_pause(10.0f);
        played_level_task_speech |= 8;
        floor_access[0] = 1;
    }

    if ((level_task & 0x20) && !(played_level_task_speech & 0x20)) {
        play_speech("hc_sf_task_06", 0);
        played_level_task_speech |= 0x20;
        doctor_in_scene = 1;
    }

    if ((level_task & 0x40) && !(played_level_task_speech & 0x40)) {
        play_speech("hc_sf_task_07", 0);
        played_level_task_speech |= 0x40;
    }

    if ((level_task & 0x80) && !(played_level_task_speech & 0x80)) {
        play_speech("hc_sf_task_08", 0);
        played_level_task_speech |= 0x80;
    }

    if (!m_g_unlimited_time_cheat_enabled) {
        if (g_panel_p->its_past_the_hour(6, 1)) {
            g_panel_p->roll_in();
            play_speech("hc_gen_02", 0);
            input_mgr.set_client_exclusive(m_input_handle);
            set_state(OBJECTIVE_FAILED_OUT_OF_TIME);
            return 1;
        }
        if (!had_time_warning && g_panel_p->its_past_the_hour(3, 1)) {
            play_speech("hc_gen_01", 0);
            had_time_warning = 1;
        }
    }

    summoners_trap_doors.execute();

    // three of the four students are needed for the summoning
    {
        int num_mortals_left = 0;

        for (int i = 0; i < 4; i++) {
            if (!humans[i].busted) {
                num_mortals_left++;
            }
        }

        if (num_mortals_left < 3) {
            play_speech("hc_sf_13", 0);
            g_panel_p->roll_out();
            set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED);
            return 1;
        } else {
            if (doctor_in_scene && humans[4].busted && summoners_call_summoning == 1) {
                if (norris_in_scene && humans[5].busted) {
                    set_game_cams(7);
                    summoners_call_summoning = 2;
                    level_task |= 0x80;
                }
            }
        }
    }

    if (!doctor_in_scene) {
        if (num_at_target == 3) {
            init_summoners_doctor();
            set_game_cams(1);
            level_task |= 0x20;
        }
    } else {
        if (num_at_target >> 1 == 3) {
            if (!do_summoning) {
                g_panel_p->roll_in();

                for (int i = 0; i < num_humans; i++) {
                    if (humans[i].npc_handle) {
                        Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name
                        if (human_p) {
                            human_p->set_bar_drawing(0);
                        }
                    }
                }
                current_floor = 0;
                start_flyby_camera(&summonering_flyby);
            }
            do_summoning = 1;
        }

        if (!norris_in_scene) {
            if (humans[4].health <= 50.0f) {
                init_summoners_Norris();
                norris_in_scene = 1;
                level_task |= 0x40;
            }
        } else {
            // Norris looks for the doctor until he has found him
            Actor *doctor_p = (Actor *) object_mgr.get_object_ptr(humans[4].npc_handle);
            Actor *norris_p = (Actor *) object_mgr.get_object_ptr(humans[5].npc_handle);

            if (norris_p) {
                HumanData *human_data_p = (HumanData *) norris_p->get_user_data_p();

                if (human_data_p->check_following_target()) {
                    if (humans[4].busted) {
                        human_data_p->stop_following_target();
                    }

                    Vec3 doctor_pos = doctor_p->get_pos();
                    Vec3 norris_pos = norris_p->get_pos();
                    float dist = doctor_pos.distance(norris_pos);    // our name

                    if (dist < 100.0f) {
                        human_data_p->stop_following_target();
                    }
                }
            }
        }
    }

    // the old book in the cellar becomes an object that can be moved
    if (!book_moving) {
        Sector *sector_p = current_scene_p->floors_p->rooms_p[1].sector_p;

        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];    // our name

            if (strcmp(object.m_name, "LOD0_00O_R1_OLDBOOK") == 0) {
                GeomObj *go_p;
                Vec3 pos = object.m_centre;

                go_p = new GeomObj;
                go_p->set_name("summon_book");
                object_mgr.add_object(go_p);
                go_p->init(pos, object.m_name);
                summoners_book_handle = go_p->get_handle();
                book_moving = 1;
                break;
            }
        }
    }

    BaseObjective::Check_Toilet_Door();
    return 1;
}
