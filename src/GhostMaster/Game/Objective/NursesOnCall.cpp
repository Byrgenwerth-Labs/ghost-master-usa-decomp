// NursesOnCall.cpp -- the objective of the level Cuckoo's Nest: the doctor and his nurses, the inspector who mustn't be missed, and the patients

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
#include "npc.h"
#include "MiniFindpath.h"
#include "SceneGraph.h"
#include "LevelData.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "Animator.h"
#include "Objective.h"

char *nurses[3] = { "Walker", "Hodge", "Keenan" };
lbool doctor_awaiting_embrace;
lbool nurse_awaiting_embrace;
lbool doctor_ready;
lbool nurse_ready;
lbool patient_waiting;
lbool finished_bollocking;
lbool otcn_staykold_camera_started;
lbool final_fight_on_last_level_display_health_bars;

/*
================
ObjectiveCuckoosNest::IntroCameras

Shows the level before the game begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveCuckoosNest::IntroCameras()
{
    if (get_finished_early()) {
        if (intro_cams < 4) {
            intro_cams = 4;
        }
        set_finished_early(0);
    }

    switch (intro_cams) {
    case 0: {
        play_speech("hc_cuck_01", 0);

        Vec4 from(157.4f, -644.8f, 2028.8f, 1.0f);
        Vec4 to(-115.9f, -644.8f, 2028.8f, 1.0f);
        Vec4 lookat(-4.742f, -419.3f, 791.315f, 1.0f);

        if (play_cut_cam(from, to, lookat, 3, 0.5f, 0.1f, 1050.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        intro_cams++;
        break;
    }

    case 1: {
        if (camera_mgr.get_cut_scene_camera_p()) {
            return 1;
        }

        Vec4 from(-4.6f, -606.1f, 779.0f, 1.0f);
        Vec4 to(-4.6f, -520.3f, 779.0f, 1.0f);
        Vec4 lookat(-6.158f, -613.422f, 378.28f, 1.0f);

        if (play_cut_cam(from, to, lookat, 1, 0.5f, 0.1f, 630.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        intro_cams++;
        break;
    }

    case 2: {
        if (camera_mgr.get_cut_scene_camera_p()) {
            return 1;
        }

        Vec4 from(-42.5f, -776.3f, 202.9f, 1.0f);
        Vec4 to(-42.5f, -776.3f, 59.1f, 1.0f);
        Vec4 lookat(-183.3f, -802.8f, 382.7f, 1.0f);

        if (play_cut_cam(from, to, lookat, 0, 0.5f, 0.15f, 630.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        intro_cams++;
        break;
    }

    case 4: {
        if (camera_mgr.get_cut_scene_camera_p()) {
            return 1;
        }

        ScreenFadeObject *screen_fade_p = new ScreenFadeObject;

        screen_fade_p->set_name("ScreenFade");
        object_mgr.add_object(screen_fade_p);
        screen_fade_p->init(0.5f, 1.0f, 0.0f, 0, 0, 0, 1);
        current_floor = 1;
        intro_cams++;
        break;
    }

    default:
        return 0;
    }
    return 1;
}

/*
================
ObjectiveCuckoosNest::move_the_inspector_out_of_the_way

The inspector must not stand in the picture while the first camera shows the basement
================
*/
void ObjectiveCuckoosNest::move_the_inspector_out_of_the_way()
{
    Actor *inspector_p = get_human_by_name("Merkin");           // our name
    Vec3 pos(-746.01f, -663.26f, 1210.62f);

    inspector_p->teleport(pos);
}

/*
================
ObjectiveCuckoosNest::place_the_inspector_for_the_door_camera

The second camera shows the inspector in front of the door
================
*/
void ObjectiveCuckoosNest::place_the_inspector_for_the_door_camera()
{
    Actor *inspector_p = get_human_by_name("Merkin");           // our name
    Vec3 pos(-57.04f, -628.06f, -688.59f);

    inspector_p->teleport(pos);
}

/*
================
ObjectiveCuckoosNest::GameCameras

Shows what the player has just brought about; set_game_cams() chooses what. Returns 0 when there is nothing to show
================
*/
lbool ObjectiveCuckoosNest::GameCameras()
{
    CutsceneCamera *camera_p = camera_mgr.get_cut_scene_camera_p();

    switch (get_game_cams()) {
    case 1:
        if (!camera_p) {
            level_init_CuckoosNest_inspector();
            inspector_in_game = 1;

            Vec4 from(80.0f, -585.0f, 1638.0f, 1.0f);
            Vec4 to(80.0f, -585.0f, 1545.0f, 1.0f);
            Vec4 lookat(-261.0f, -553.0f, 673.0f, 1.0f);

            play_cut_cam(from, to, lookat, 1, 0.5f, 0.2f, 360.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 2:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(-936.0f, -565.0f, -232.0f, 1.0f);
                Vec4 to(-936.0f, -565.0f, -255.0f, 1.0f);
                Vec4 lookat(-777.0f, -575.0f, -336.0f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 0.02f, 600.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1: {
                level_init_CuckoosNest_patients();
                patients_in_game = 1;

                Vec4 from(80.0f, -585.0f, 1638.0f, 1.0f);
                Vec4 to(80.0f, -585.0f, 1545.0f, 1.0f);
                Vec4 lookat(-261.0f, -553.0f, 673.0f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 0.2f, 360.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
            }
        }
        break;

    case 3:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(677.0f, -565.0f, -195.0f, 1.0f);
                Vec4 to(677.0f, -565.0f, -229.0f, 1.0f);
                Vec4 lookat(868.0f, -575.0f, -333.0f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 0.02f, 600.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1: {
                level_init_CuckoosNest_patients();
                patients_in_game = 1;

                Vec4 from(80.0f, -585.0f, 1638.0f, 1.0f);
                Vec4 to(80.0f, -585.0f, 1545.0f, 1.0f);
                Vec4 lookat(-261.0f, -553.0f, 673.0f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 0.2f, 360.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
            }
        }
        break;

    case 4:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(-61.0f, -789.0f, 213.0f, 1.0f);
                Vec4 to(-7.0f, -789.0f, 213.0f, 1.0f);
                Vec4 lookat(-185.0f, -789.0f, 213.0f, 1.0f);

                play_cut_cam(from, to, lookat, 0, 0.5f, 0.02f, 600.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1:
                current_floor = 1;
                set_game_cams(0);
                break;
            }
        }
        break;

    case 5:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                move_the_inspector_out_of_the_way();

                Vec4 from(-182.0f, -781.0f, 358.0f, 1.0f);
                Vec4 to(-135.0f, -781.0f, 358.0f, 1.0f);
                Vec4 lookat(49.0f, -783.0f, 166.0f, 1.0f);

                play_cut_cam(from, to, lookat, 0, 0.5f, 0.02f, 600.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1: {
                place_the_inspector_for_the_door_camera();

                Vec4 from(-244.0f, -565.0f, -725.0f, 1.0f);
                Vec4 to(-191.0f, -565.0f, -725.0f, 1.0f);
                Vec4 lookat(14.0f, -567.0f, -634.0f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 0.1f, 360.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
            }
        }
        break;

    case 6:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(-244.0f, -565.0f, -725.0f, 1.0f);
                Vec4 to(-191.0f, -565.0f, -725.0f, 1.0f);
                Vec4 lookat(14.0f, -567.0f, -634.0f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 0.05f, 600.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1: {
                Vec4 from(-310.0f, -377.0f, 51.0f, 1.0f);
                Vec4 to(-310.0f, -377.0f, 115.0f, 1.0f);
                Vec4 lookat(126.0f, -331.0f, 349.0f, 1.0f);

                play_cut_cam(from, to, lookat, 2, 0.5f, 0.1f, 360.0f, CSC_TIMED);
                set_game_cams_level(2);
                break;
            }

            case 2: {
                Vec4 from(302.0f, -410.0f, -311.0f, 1.0f);
                Vec4 lookat(394.0f, -405.0f, -346.0f, 1.0f);

                play_cut_cam(from, lookat, 2, 0.5f, 0.1f, 360.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
            }
        }
        break;

    case 7:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(302.0f, -410.0f, -311.0f, 1.0f);
                Vec4 lookat(394.0f, -405.0f, -346.0f, 1.0f);

                play_cut_cam(from, lookat, 2, 0.5f, 0.05f, 360.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1: {
                Vec4 from(-82.0f, -577.0f, 892.0f, 1.0f);
                Vec4 to(-617.0f, 360.0f, 1009.0f, 1.0f);
                Vec4 lookat(7.0f, -627.0f, 864.0f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 1.0f, 720.0f, CSC_TIMED);
                set_game_cams(9);
                break;
            }
            }
        }
        break;

    case 8:
        if (!camera_p) {
            Vec4 from(-288.0f, -428.0f, 1530.0f, 1.0f);
            Vec4 to(270.0f, -428.0f, 1530.0f, 1.0f);
            Vec4 lookat(-5.0f, -419.0f, 791.0f, 1.0f);

            play_cut_cam(from, to, lookat, 3, 0.5f, 0.001f, 3000.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 9:
        if (!camera_p) {
            level_init_CuckoosNest_ghost_breakers();
            otcn_staykold_camera_started = 1;

            Vec4 from(-5.1f, -401.9f, -204.7f, 1.0f);
            Vec4 lookat(-6.6f, -304.6f, 350.1f, 1.0f);

            play_cut_cam(from, lookat, 2, 0.5f, 0.01f, 600.0f, CSC_TIMED);
            set_game_cams(0);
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
ObjectiveCuckoosNest::ObjectiveCuckoosNest
================
*/
ObjectiveCuckoosNest::ObjectiveCuckoosNest()
{
    had_time_warning = 0;

    level_task = 1;
    played_level_task_speech = 0;

    intro_cams = 0;
    set_game_cams(0);

    doctor_awaiting_embrace = 0;
    nurse_awaiting_embrace = 0;

    horny_doctor_time = -90.0f;

    doctor_chasing_nurse_number = -1;

    meet_in_examination_room_one = 1;

    patient_waiting = 0;

    patients_in_game = 0;

    m_left_door_handle = 0;
    m_right_door_handle = 0;
    m_movement_counter = 0;
    m_rotate = 0.0f;
    m_doors_open = 0;

    finished_bollocking = 0;

    inspector_in_game = 0;

    otcn_staykold_camera_started = 0;

    doctor_ready = 0;
    nurse_ready = 0;

    set_door_info();
}

/*
================
ObjectiveCuckoosNest::~ObjectiveCuckoosNest
================
*/
ObjectiveCuckoosNest::~ObjectiveCuckoosNest()
{
}

/*
================
ObjectiveCuckoosNest::do_execute

The tasks, as bits of level_task: 1 the inspector catches doctor Greenwood with a nurse, 2 the patients are driven away, 4 all the people
that would be in the way have fled, 8 the fifth ghost is free, 0x10 the inspector opens the door, 0x20 the seventh ghost has come, 0x40 the
fight of the last two ghosts
================
*/
lbool ObjectiveCuckoosNest::do_execute()
{
    Actor *greenwood_p;
    Actor *inspector_p;

    if (IntroCameras()) {
        return 1;
    }

    update_music();
    GameCameras();
    check_humans_for_cleanup(1);

    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    // nothing uses four of these people here
    greenwood_p = get_human_by_name("Greenwood");
    get_human_by_name("Whinnery");
    get_human_by_name("Walker");
    get_human_by_name("Hodge");
    get_human_by_name("Keenan");
    inspector_p = get_human_by_name("Merkin");

    if (need_to_play_task_speech(1, NULL)) {
        play_speech("NOC_Task_01", 0);
        set_game_cams(1);
    }

    if (need_to_play_task_speech(2, NULL)) {
        play_speech("NOC_Task_02", 0);

        if (inspector_p) {
            // the camera shows the examination room in which the inspector is
            Vec4 pos = inspector_p->get_pos();
            Vec4 pos2 = pos;
            Vec4 intersection;
            zone_polygon_s *zone_poly_p;
            int room;
            int floor;

            pos.y += 10.0f;
            pos2.y -= 10.0f;

            zone_poly_p = inspector_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
            room = zone_poly_p->room;
            floor = zone_poly_p->floor;

            if (room == 4 && floor == 1) {
                set_game_cams(2);
            } else if (room == 1 && floor == 1) {
                set_game_cams(3);
            }
        }
    }

    if (need_to_play_task_speech(4, NULL)) {
        play_speech("NOC_Task_03", 0);
    }

    if (need_to_play_task_speech(8, NULL)) {
        set_game_cams(4);
        play_speech("NOC_Task_04", 0);
    }

    if (need_to_play_task_speech(0x10, NULL)) {
        play_speech("NOC_Task_05", 0);
    }

    if (need_to_play_task_speech(0x20, NULL)) {
        play_speech("NOC_Task_06", 0);
    }

    if (need_to_play_task_speech(0x40, NULL)) {
        set_game_cams(7);
        play_speech("NOC_Task_07", 0);
    }

    // the level is lost when somebody flees who is needed for a later task
    if (inspector_p) {
        if (inspector_in_game && level_task < 0x40) {
            humans[inspector_p->m_panel_index].vital |= 1;
        } else {
            humans[inspector_p->m_panel_index].vital = 0;
        }
    }

    if (greenwood_p) {
        if (level_task <= 8) {
            humans[greenwood_p->m_panel_index].vital |= 1;
        } else {
            humans[greenwood_p->m_panel_index].vital = 0;
        }
    }

    if (level_task > 1) {
        Actor *nurse_p = get_human_by_name(nurses[doctor_chasing_nurse_number]);

        if (nurse_p) {
            if (level_task <= 8) {
                humans[nurse_p->m_panel_index].vital |= 1;
            } else {
                humans[nurse_p->m_panel_index].vital = 0;
            }
        }
    } else {
        Actor *walker_p = get_human_by_name("Walker");
        Actor *hodge_p = get_human_by_name("Hodge");
        Actor *keenan_p = get_human_by_name("Keenan");

        if ((!walker_p || humans[walker_p->m_panel_index].busted) && (!hodge_p || humans[hodge_p->m_panel_index].busted)
                && (!keenan_p || humans[keenan_p->m_panel_index].busted)) {
            play_speech("SCARED_VITAL_MORTAL_FAILURE", 0);
            set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED_VITAL_MORTAL_SCARED_AWAY);
            printf("All the nurse's have gone apparently\n");
            return 1;
        }
    }

    switch (level_task) {
    case 1:
        is_it_time_for_the_doctor_to_get_some();

        if (has_the_doctor_found_the_nurse_he_is_looking_for()) {
            get_the_doctor_and_the_nurse_to_face_each_other();
        }

        if (humans[greenwood_p->m_panel_index].busted) {
            ((HumanData *) greenwood_p->get_user_data_p())->stop_following_target();
        }

        if (inspector_p) {
            if (humans[inspector_p->m_panel_index].carrying_objects & 0x400) {
                humans[inspector_p->m_panel_index].carrying_objects &= ~0x400;
                get_the_doctor_and_the_nurse_to_face_the_inspector();
                level_task = 2;
                setup_task(2);
            }
        }
        break;

    case 2:
        if (check_if_patients_have_been_forced_to_leave()) {
            level_task = 4;
            setup_task(4);
        }
        break;

    case 4:
        if (have_all_of_the_correct_people_fled()) {
            level_task = 8;
            setup_task(8);
        }
        break;

    case 8:
        if (num_ghosts == 5) {
            Entity *ghost_p = (Entity *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
            Vec3 pos = ghost_p->get_pos();
            Vec3 end_pos = pos + Vec3(70.0f, 0.0f, 0.0f);

            m_entity_animator.set_entity(ghost_p);
            m_entity_animator.set_pos(pos, end_pos, 4.0f);
            level_task = 0x10;
            setup_task(0x10);
        }
        break;

    case 0x10:
        if (humans[inspector_p->m_panel_index].carrying_objects & 0x200) {
            if (open_doors()) {
                humans[inspector_p->m_panel_index].carrying_objects &= ~0x200;
                level_task = 0x20;
                setup_task(0x20);
            }
        }
        break;

    case 0x20:
        if (object_mgr.get_object_ptr(ghosts[6].npc_handle)) {
            level_task = 0x40;
            setup_task(0x40);
        }
        break;

    case 0x40:
        if (ghosts[6].life <= 0.0f) {
            g_panel_p->roll_in();
            input_mgr.set_client_exclusive(m_input_handle);
            set_state(OBJECTIVE_FAILED);
            return 1;
        }

        if (ghosts[5].life <= 0.0f) {
            play_speech("NOC_SUCCESS", 0);
            set_game_cams(8);
            set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_RUNNING);    // the level is won
            return 1;
        }
        break;
    }

    if (!m_g_unlimited_time_cheat_enabled) {
        if (g_panel_p->its_past_the_hour(6, 1)) {
            play_speech("hc_gen_02", 0);
            set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED_OUT_OF_TIME);
        }

        if (!had_time_warning && g_panel_p->its_past_the_hour(3, 1)) {
            play_speech("hc_gen_01", 0);
            had_time_warning = 1;
        }
    }
    return 1;
}

/*
================
ObjectiveCuckoosNest::set_door_info

Finds the left and right basement trap doors in the level and wraps each in a movable geometry object with its hinge pivot
================
*/
void ObjectiveCuckoosNest::set_door_info()
{
    int i;
    int j;

    for (i = 0; i < g_scene_graph.m_num_sectors; i++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[i];

        for (j = 0; j < sector_p->m_num_objects; j++) {
            GeometryObject &object = sector_p->m_objects_p[j];

            if (strcmp(object.m_name, "LOD0_15O_R7_BASEDOORL") == 0) {
                GeomObj *go_p;
                Vec3 pos(object.m_centre);

                pos.x -= 20.0f;

                go_p = new GeomObj;
                go_p->set_name("Left_Trap_door");
                object_mgr.add_object(go_p);
                go_p->init(pos, object.m_name);

                object.m_flags &= ~GEOM_HIDDEN;

                Vec4 pivot(0.0f, 0.0f, 0.0f, 0.0f);

                pivot += go_p->get_pos();
                go_p->set_pivot(pivot);

                m_left_door_handle = go_p->get_handle();
            } else if (strcmp(object.m_name, "LOD0_15O_R7_BASEDOORR") == 0) {
                GeomObj *go_p;
                Vec3 pos(object.m_centre);

                pos.x += 20.0f;

                go_p = new GeomObj;
                go_p->set_name("Right_Trap_door");
                object_mgr.add_object(go_p);
                go_p->init(pos, object.m_name);

                object.m_flags &= ~GEOM_HIDDEN;

                Vec4 pivot(0.0f, 0.0f, 0.0f, 0.0f);

                pivot += go_p->get_pos();
                go_p->set_pivot(pivot);

                m_right_door_handle = go_p->get_handle();
            }
        }
    }
}

/*
================
ObjectiveCuckoosNest::open_doors

Swings the basement trap doors open one degree per call. Returns 1 on the frame they finish opening, and 0 otherwise
================
*/
lbool ObjectiveCuckoosNest::open_doors()
{
    GeomObj *left_obj_p;
    GeomObj *right_obj_p;

    if (m_doors_open) {
        return 0;
    }

    left_obj_p = (GeomObj *) object_mgr.get_object_ptr(m_left_door_handle);
    right_obj_p = (GeomObj *) object_mgr.get_object_ptr(m_right_door_handle);

    if (m_movement_counter < 90) {
        m_movement_counter++;
        m_rotate = 1.0f;
    } else {
        m_rotate = 0.0f;
        m_doors_open = 1;
        return 1;
    }

    if (left_obj_p) {
        Matrix temp_matrix = left_obj_p->get_matrix();

        temp_matrix.do_glRotatef(-m_rotate, Vec3(0.0f, 1.0f, 0.0f));
        left_obj_p->set_matrix(temp_matrix);
    }

    if (right_obj_p) {
        Matrix temp_matrix = right_obj_p->get_matrix();

        temp_matrix.do_glRotatef(m_rotate, Vec3(0.0f, 1.0f, 0.0f));
        right_obj_p->set_matrix(temp_matrix);
    }
    return 0;
}

/*
================
ObjectiveCuckoosNest::check_if_patients_have_been_forced_to_leave

The second task is done when Mary and Father Scott have fled. They come only once a camera has shown them
================
*/
lbool ObjectiveCuckoosNest::check_if_patients_have_been_forced_to_leave()
{
    Actor *mary_p;
    Actor *father_scott_p;

    if (!patients_in_game) {
        return 0;
    }

    mary_p = get_human_by_name("Mary");
    father_scott_p = get_human_by_name("Priest");

    if ((!mary_p || humans[mary_p->m_panel_index].busted)
            && (!father_scott_p || humans[father_scott_p->m_panel_index].busted)) {
        return 1;
    }
    return 0;
}

/*
================
ObjectiveCuckoosNest::is_it_time_for_the_doctor_to_get_some

Every two and a half minutes doctor Greenwood goes after one of the three nurses, by chance
================
*/
void ObjectiveCuckoosNest::is_it_time_for_the_doctor_to_get_some()
{
    int nurse_number = get_random_number(0, 2);

    if (horny_doctor_time + 150.0f < app_timer.get_total_time()) {
        Actor *nurse_p;
        Actor *greenwood_p;

        nurse_p = get_human_by_name(nurses[nurse_number]);
        doctor_chasing_nurse_number = nurse_number;
        greenwood_p = get_human_by_name("Greenwood");

        if (nurse_p && greenwood_p) {
            ((HumanData *) greenwood_p->get_user_data_p())->follow_target(humans[nurse_p->m_panel_index].npc_handle);
        }

        horny_doctor_time = app_timer.get_total_time();
    }
}

/*
================
ObjectiveCuckoosNest::has_the_doctor_found_the_nurse_he_is_looking_for

Returns 1 once doctor Greenwood stands beside the nurse. Gives up when the nurse has fled
================
*/
lbool ObjectiveCuckoosNest::has_the_doctor_found_the_nurse_he_is_looking_for()
{
    if (doctor_chasing_nurse_number != -1) {
        Actor *doctor_p = get_human_by_name("Greenwood");
        Actor *nurse_p = get_human_by_name(nurses[doctor_chasing_nurse_number]);
        HumanData *human_data_p = (HumanData *) doctor_p->get_user_data_p();

        if (nurse_p) {
            if (humans[nurse_p->m_panel_index].busted) {
                human_data_p->stop_following_target();
            }

            if (human_data_p->check_following_target()) {
                Vec3 doctor_pos = doctor_p->get_pos();
                Vec3 nurse_pos = nurse_p->get_pos();

                if (doctor_pos.distance(nurse_pos) < 50.0f) {
                    human_data_p->stop_following_target();
                    return 1;
                }
            }
        } else {
            human_data_p->stop_following_target();
        }
    }
    return 0;
}

/*
================
male_sharking_callback

What the doctor does when a power hits the two while they embrace
================
*/
void male_sharking_callback(Actor *actor_p)
{
    AIHuman *ai_p = (AIHuman *) actor_p->get_ai_p();            // our name

    ai_p->actor_stop_findpath();
    ai_p->clear_waypoint_in_use();
    ai_p->do_cando(cando_male_sharking);
}

/*
================
female_sharking_callback

What the nurse does then
================
*/
void female_sharking_callback(Actor *actor_p)
{
    AIHuman *ai_p = (AIHuman *) actor_p->get_ai_p();            // our name

    ai_p->actor_stop_findpath();
    ai_p->clear_waypoint_in_use();
    ai_p->do_cando(cando_female_sharked);
}

/*
================
ObjectiveCuckoosNest::get_the_doctor_and_the_nurse_to_face_each_other

Doctor Greenwood and the nurse turn to each other and embrace, in one of the examination rooms and the next time in the other. They are
easier to frighten then
================
*/
void ObjectiveCuckoosNest::get_the_doctor_and_the_nurse_to_face_each_other()
{
    if (doctor_chasing_nurse_number != -1) {
        doctor_ready = 0;
        nurse_ready = 0;

        Actor *doctor_p = get_human_by_name("Greenwood");
        Actor *nurse_p = get_human_by_name(nurses[doctor_chasing_nurse_number]);

        Vec4 pos = doctor_p->get_pos() - nurse_p->get_pos();
        pos.normalize();
        nurse_p->get_ai_p()->set_actor_turn_to_dir(pos);

        Vec4 pos2 = nurse_p->get_pos() - doctor_p->get_pos();
        pos2.normalize();
        doctor_p->get_ai_p()->set_actor_turn_to_dir(pos2);

        humans[doctor_p->m_panel_index].m_power_hit_callback_fp = male_sharking_callback;
        ((AIHuman *) doctor_p->get_ai_p())->actor_set_human_scared(1);
        humans[doctor_p->m_panel_index].urgency = 1;

        humans[nurse_p->m_panel_index].m_power_hit_callback_fp = female_sharking_callback;
        ((AIHuman *) nurse_p->get_ai_p())->actor_set_human_scared(1);
        humans[nurse_p->m_panel_index].urgency = 1;

        if (meet_in_examination_room_one) {
            humans[doctor_p->m_panel_index].mind_control_cando = CANDO_EMBRACE_FEMALE;
            humans[nurse_p->m_panel_index].mind_control_cando = CANDO_EMBRACE_MALE;
            meet_in_examination_room_one = 0;
        } else {
            humans[doctor_p->m_panel_index].mind_control_cando = CANDO_EMBRACE_FEMALE_THREE;
            humans[nurse_p->m_panel_index].mind_control_cando = CANDO_EMBRACE_MALE_THREE;
            meet_in_examination_room_one = 1;
        }
    }
}

/*
================
caught_in_the_act_callback

What both do when a power hits them after the inspector has caught them
================
*/
void caught_in_the_act_callback(Actor *actor_p)
{
    AIHuman *ai_p = (AIHuman *) actor_p->get_ai_p();            // our name

    ai_p->actor_stop_findpath();
    ai_p->clear_waypoint_in_use();
    ai_p->do_cando(cando_caught_in_the_act);
}

/*
================
ObjectiveCuckoosNest::get_the_doctor_and_the_nurse_to_face_the_inspector

Both turn to the inspector, who has caught them, and are easier to frighten
================
*/
void ObjectiveCuckoosNest::get_the_doctor_and_the_nurse_to_face_the_inspector()
{
    if (doctor_chasing_nurse_number != -1) {
        Actor *doctor_p = get_human_by_name("Greenwood");
        Actor *nurse_p = get_human_by_name(nurses[doctor_chasing_nurse_number]);
        Actor *inspector_p = get_human_by_name("Merkin");

        Vec4 pos = inspector_p->get_pos() - nurse_p->get_pos();

        pos.normalize();
        nurse_p->get_ai_p()->set_actor_turn_to_dir(pos);

        Vec4 pos2 = inspector_p->get_pos() - doctor_p->get_pos();

        pos2.normalize();
        doctor_p->get_ai_p()->set_actor_turn_to_dir(pos2);

        humans[doctor_p->m_panel_index].m_power_hit_callback_fp = caught_in_the_act_callback;
        doctor_p->get_ai_p()->actor_set_human_scared(1);
        humans[doctor_p->m_panel_index].urgency = 1;

        humans[nurse_p->m_panel_index].m_power_hit_callback_fp = caught_in_the_act_callback;
        nurse_p->get_ai_p()->actor_set_human_scared(1);
        humans[nurse_p->m_panel_index].urgency = 1;
    }
}

/*
================
ObjectiveCuckoosNest::have_the_doctor_and_nurse_been_caught_by_the_inspector

Whether the two embrace in an examination room while the inspector is in the same room. Nothing calls this: the inspector's own things to do
tell the level (carrying_objects, 0x400)
================
*/
lbool ObjectiveCuckoosNest::have_the_doctor_and_nurse_been_caught_by_the_inspector()
{
    if (doctor_chasing_nurse_number != -1) {
        if (doctor_awaiting_embrace && nurse_awaiting_embrace) {
            Sector *sector_p[3];
            Actor *doctor_p;

            doctor_p = get_human_by_name("Greenwood");
            if (doctor_p) {
                Vec4 pos = doctor_p->get_pos();
                Vec4 pos2 = pos;
                Vec4 intersection;
                zone_polygon_s *zone_poly_p;
                int room;

                pos.y += 10.0f;
                pos2.y -= 10.0f;

                zone_poly_p = doctor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
                room = zone_poly_p->room;

                if (room == 4 || room == 1) {
                    sector_p[0] = get_human_by_name("Greenwood")->get_tracker().get_current_sector();
                    sector_p[1] = get_human_by_name(nurses[doctor_chasing_nurse_number])->get_tracker().get_current_sector();
                    sector_p[2] = get_human_by_name("Merkin")->get_tracker().get_current_sector();

                    if (sector_p[0] == sector_p[1] && sector_p[0] == sector_p[2]) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/*
================
ObjectiveCuckoosNest::have_all_of_the_correct_people_fled

The third task is done when Whinnery and the two other nurses have fled
================
*/
lbool ObjectiveCuckoosNest::have_all_of_the_correct_people_fled()
{
    lbool all_gone = 1;
    Actor *nurse_p;
    Actor *whinnery_p;
    Actor *walker_p;
    Actor *hodge_p;
    Actor *keenan_p;

    nurse_p = get_human_by_name(nurses[doctor_chasing_nurse_number]);
    if (!nurse_p) {
        return 0;
    }

    whinnery_p = get_human_by_name("Whinnery");
    walker_p = get_human_by_name("Walker");
    hodge_p = get_human_by_name("Hodge");
    keenan_p = get_human_by_name("Keenan");

    if (whinnery_p && !humans[whinnery_p->m_panel_index].busted && whinnery_p != nurse_p) {
        all_gone = 0;
    }

    if (walker_p && !humans[walker_p->m_panel_index].busted && walker_p != nurse_p) {
        all_gone = 0;
    }

    if (hodge_p && !humans[hodge_p->m_panel_index].busted && hodge_p != nurse_p) {
        all_gone = 0;
    }

    if (keenan_p && !humans[keenan_p->m_panel_index].busted && keenan_p != nurse_p) {
        all_gone = 0;
    }

    return all_gone;
}

can_dos_e caught_doctor_like_todos[1] = { CANDO_DOCTOR_WAIT };
can_dos_e caught_nurse_like_todos[1] = { CANDO_NURSE_WAIT };
can_dos_first_s nurse_first_todos[1] = { { CANDO_EXAMINE, (int) cando_is_anyone_waiting_to_be_examined, 0 } };
can_dos_first_s caught_doctor_first_todos[1] = { { CANDO_EMBRACE_FEMALE_TWO, 0, 0 } };
can_dos_first_s caught_nurse_first_todos[1] = { { CANDO_EMBRACE_MALE_TWO, 0, 0 } };

/*
================
ObjectiveCuckoosNest::remove_unwanted_humans

Takes away the inspector and Norris before the fight of the last two ghosts, as if they had fled
================
*/
void ObjectiveCuckoosNest::remove_unwanted_humans()
{
    Actor *inspector_p = get_human_by_name("Merkin");
    Actor *norris_p = get_human_by_name("Norris");

    if (inspector_p) {
        humans[inspector_p->m_panel_index].vital = 0;
        object_mgr.remove_object(inspector_p, __FILE__, 1266, 0);
        humans[inspector_p->m_panel_index].busted = 1;
    }

    if (norris_p) {
        object_mgr.remove_object(norris_p, __FILE__, 1272, 0);
        humans[norris_p->m_panel_index].busted = 1;
    }
}

/*
================
ObjectiveCuckoosNest::remove_unwanted_humans_TASK_6

Takes away doctor Greenwood and the nurse before doctor Krauss comes, as if they had fled
================
*/
void ObjectiveCuckoosNest::remove_unwanted_humans_TASK_6()
{
    Actor *doctor_p = get_human_by_name("Greenwood");
    Actor *nurse_p = get_human_by_name(nurses[doctor_chasing_nurse_number]);

    if (doctor_p) {
        object_mgr.remove_object(doctor_p, __FILE__, 1293, 0);
        humans[doctor_p->m_panel_index].busted = 1;
    }

    if (nurse_p) {
        object_mgr.remove_object(nurse_p, __FILE__, 1299, 0);
        humans[nurse_p->m_panel_index].busted = 1;
    }
}

/*
================
ObjectiveCuckoosNest::setup_task

What changes when a task begins: what people do, where they may go and who comes
================
*/
void ObjectiveCuckoosNest::setup_task(int task)
{
    switch (task) {
    case 2: {
        Npc *doctor_p = (Npc *) get_human_by_name("Greenwood"); // our name
        Npc *nurse_p = (Npc *) get_human_by_name(nurses[doctor_chasing_nurse_number]);
        Npc *walker_p;                                          // our name
        Npc *hodge_p;
        Npc *keenan_p;

        doctor_p->set_like_todo_table(caught_doctor_like_todos, 1);
        nurse_p->set_like_todo_table(caught_nurse_like_todos, 1);

        walker_p = (Npc *) get_human_by_name("Walker");
        hodge_p = (Npc *) get_human_by_name("Hodge");
        keenan_p = (Npc *) get_human_by_name("Keenan");

        if (walker_p != nurse_p) {
            walker_p->set_like_todo_first_table(nurse_first_todos, 1);
        }

        if (hodge_p != nurse_p) {
            hodge_p->set_like_todo_first_table(nurse_first_todos, 1);
        }

        if (keenan_p != nurse_p) {
            keenan_p->set_like_todo_first_table(nurse_first_todos, 1);
        }
        break;
    }

    case 4:
        break;

    case 8: {
        Npc *doctor_p;                                          // our name
        Npc *nurse_p;                                           // our name

        floor_access[0] = 1;

        doctor_p = (Npc *) get_human_by_name("Greenwood");
        nurse_p = (Npc *) get_human_by_name(nurses[doctor_chasing_nurse_number]);

        doctor_p->set_like_todo_first_table(caught_doctor_first_todos, 1);
        nurse_p->set_like_todo_first_table(caught_nurse_first_todos, 1);

        humans[doctor_p->m_panel_index].cando_floor_check = -1;
        humans[nurse_p->m_panel_index].cando_floor_check = -1;
        break;
    }

    case 0x10:
        break;

    case 0x20:
        remove_unwanted_humans_TASK_6();
        level_init_CuckoosNest_Dr_Kraus();
        floor_access[2] = 1;
        break;

    case 0x40: {
        Actor *DrKraus_p;

        set_hi_tension_music(1);
        remove_unwanted_humans();
        level_init_CuckoosNest_shaman();

        DrKraus_p = get_human_by_name("Dr Krauss");
        if (DrKraus_p) {
            update_CuckoosNest_DrKraus(DrKraus_p);
        }

        final_fight_on_last_level_display_health_bars = 1;
        break;
    }
    }
}
