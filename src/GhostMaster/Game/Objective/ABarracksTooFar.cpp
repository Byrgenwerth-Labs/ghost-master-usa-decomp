// ABarracksTooFar.cpp -- the objective of the level A Barracks Too Far: the soldiers find the evidence and are briefed, the priest and the C.O. meet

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
#include "SceneGraph.h"
#include "BaseBody.h"
#include "Target.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "Animator.h"
#include "Panel.h"
#include "Objective.h"

// Where the cameras stand, where they move to, and what they look at
Vec4 barracks_cut_1_from(-1962.8f, -118.5f, 444.9f, 1.0f);
Vec4 barracks_cut_1_to(-1962.8f, -118.5f, 107.3f, 1.0f);
Vec4 barracks_cut_1_lookat(-224.7f, -125.9f, 404.2f, 1.0f);

Vec4 barracks_cut_2_from(240.0f, -116.1f, -452.1f, 1.0f);
Vec4 barracks_cut_2_to(166.6f, -116.1f, -452.1f, 1.0f);
Vec4 barracks_cut_2_lookat(176.4f, -136.0f, -203.2f, 1.0f);

Vec4 barracks_cut_3_from(502.83f, 185.39f, -874.23f, 1.0f);
Vec4 barracks_cut_3_to(1140.27f, 185.39f, -874.23f, 1.0f);
Vec4 barracks_cut_3_lookat(833.57f, -89.47f, -1336.97f, 1.0f);

Vec4 bless_grave_from(697.0f, -25.0f, -1157.0f, 1.0f);
Vec4 bless_grave_to(944.0f, -25.0f, -1157.0f, 1.0f);
Vec4 bless_grave_lookat(694.0f, -95.0f, -1357.0f, 1.0f);

Vec4 office_from(252.0f, 67.0f, -520.0f, 1.0f);
Vec4 office_lookat(450.0f, -77.0f, -400.0f, 1.0f);

Vec4 briefing_from(-233.0f, 185.0f, -360.0f, 1.0f);
Vec4 briefing_lookat(157.0f, -82.0f, -337.0f, 1.0f);

Vec4 briefing2_from(467.0f, 185.0f, -334.0f, 1.0f);
Vec4 briefing2_lookat(77.0f, -82.0f, -330.0f, 1.0f);

/*
================
ObjectiveABarracksTooFar::ObjectiveABarracksTooFar
================
*/
ObjectiveABarracksTooFar::ObjectiveABarracksTooFar()
{
    had_time_warning = 0;

    brief_start_time = 0;

    level_task = 1;
    played_level_task_speech = 0;

    tomb_priest_in_game = 0;
    priest_handle = 0;

    evidence_colected = old_evidence_colected = 0;

    intro_cams = 0;
    set_game_cams(0);

    barracks_mortals_finished_in_room = 0;
    start_brief = 0;
}

/*
================
ObjectiveABarracksTooFar::~ObjectiveABarracksTooFar
================
*/
ObjectiveABarracksTooFar::~ObjectiveABarracksTooFar()
{
}

/*
================
ObjectiveABarracksTooFar::IntroCameras

Shows the level before the game begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveABarracksTooFar::IntroCameras()
{
    if (get_finished_early()) {
        if (intro_cams < 2) {
            intro_cams = 2;
        }
        set_finished_early(0);
    }

    switch (intro_cams) {
    case 0:
        play_speech("btf_intro", 0);

        if (play_cut_cam(barracks_cut_1_from, barracks_cut_1_to, barracks_cut_1_lookat, 2, 0.5f, 0.1f, 480.0f,
                CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        intro_cams++;
        break;

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (play_cut_cam(barracks_cut_2_from, barracks_cut_2_to, barracks_cut_2_lookat, 1, 0.5f, 0.075f, 720.0f,
                    CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_speech("hc_btf_task_01", 0);
            played_level_task_speech = 1;

            play_cut_cam(barracks_cut_3_from, barracks_cut_3_to, barracks_cut_3_lookat, 1, 0.5f, 1.0f, 660.0f, CSC_TIMED | CSC_FADES);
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
ObjectiveABarracksTooFar::GameCameras

Shows what the player has just brought about; set_game_cams() chooses what. Returns 0 when there is nothing to show
================
*/
lbool ObjectiveABarracksTooFar::GameCameras()
{
    switch (get_game_cams()) {
    case 1:                                             // Father Mulcahy blesses the grave
        if (!camera_mgr.get_cut_scene_camera_p()) {
            switch (get_game_cams_level()) {
            case 0:
                play_cut_cam(bless_grave_from, bless_grave_to, bless_grave_lookat, 1, 0.5f, 0.4f, 600.0f, CSC_TIMED | CSC_FADE_OUT);
                set_game_cams_level(1);
                break;

            case 1:
                play_cut_cam(office_from, office_lookat, 1, 0.5f, 0.5f, 300.0f, CSC_TIMED | CSC_FADE_IN);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(office_from, office_lookat, 1, 0.5f, 0.25f, 600.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 3:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            switch (get_game_cams_level()) {
            case 0:
                play_cut_cam(office_from, office_lookat, 1, 0.5f, 0.25f, 600.0f, CSC_TIMED | CSC_FADE_OUT);
                set_game_cams_level(1);
                break;

            case 1:
                play_cut_cam(briefing_from, briefing_lookat, 1, 0.5f, 0.5f, 300.0f, CSC_TIMED | CSC_FADE_IN);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 4:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(briefing2_from, briefing2_lookat, 1, 0.5f, 0.5f, 300.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 5:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(barracks_cut_3_from, barracks_cut_3_to, barracks_cut_3_lookat, 1, 0.5f, 1.25f, 480.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 6:                                             // the priest who haunts the monument
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (!tomb_priest_in_game) {
                priest_handle = init_priest_over_monument();
                tomb_priest_in_game = 1;
            }

            Vec4 from(700.0f, -93.0f, -973.0f, 1.0f);
            Vec4 lookat(934.0f, -110.0f, -1385.0f, 1.0f);

            play_cut_cam(from, lookat, 1, 0.5f, 0.1f, 480.0f, CSC_TIMED);
            set_game_cams(0);
        }
        break;

    case 7:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_cut_cam(briefing2_from, briefing2_lookat, 1, 0.5f, 0.3f, 480.0f, CSC_TIMED);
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
ObjectiveABarracksTooFar::make_the_CO_find_the_priest
================
*/
void ObjectiveABarracksTooFar::make_the_CO_find_the_priest()
{
    Actor *mulcahy_p = (Actor *) object_mgr.get_object_ptr(humans[5].npc_handle);    // our name
    Actor *the_CO_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);     // our name
    HumanData *human_data_p = (HumanData *) the_CO_p->get_user_data_p();             // our name

    human_data_p->follow_target(humans[mulcahy_p->m_panel_index].npc_handle);
}

/*
================
ObjectiveABarracksTooFar::has_the_CO_found_the_priest

The search is over then, and also when the priest has fled
================
*/
lbool ObjectiveABarracksTooFar::has_the_CO_found_the_priest()
{
    Actor *mulcahy_p = (Actor *) object_mgr.get_object_ptr(humans[5].npc_handle);
    Actor *the_CO_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);
    HumanData *human_data_p = (HumanData *) the_CO_p->get_user_data_p();

    if (humans[mulcahy_p->m_panel_index].busted) {
        human_data_p->stop_following_target();
    }

    if (human_data_p->check_following_target()) {
        Vec3 the_co_pos = the_CO_p->get_pos();
        Vec3 priest_pos = mulcahy_p->get_pos();

        float dist = the_co_pos.distance(priest_pos);    // our name

        if (dist < 50.0f) {
            human_data_p->stop_following_target();
            return 1;
        }
    }
    return 0;
}

/*
================
ObjectiveABarracksTooFar::has_anyone_else_bumped_into_the_priest

Whether one of the four others is in the same sector
================
*/
lbool ObjectiveABarracksTooFar::has_anyone_else_bumped_into_the_priest()
{
    Sector *sector_p[4];
    Sector *priest_sector_p;    // our name

    priest_sector_p = ((Actor *) object_mgr.get_object_ptr(humans[5].npc_handle))->get_tracker().get_current_sector();
    sector_p[0] = ((Actor *) object_mgr.get_object_ptr(humans[1].npc_handle))->get_tracker().get_current_sector();
    sector_p[1] = ((Actor *) object_mgr.get_object_ptr(humans[2].npc_handle))->get_tracker().get_current_sector();
    sector_p[2] = ((Actor *) object_mgr.get_object_ptr(humans[3].npc_handle))->get_tracker().get_current_sector();
    sector_p[3] = ((Actor *) object_mgr.get_object_ptr(humans[4].npc_handle))->get_tracker().get_current_sector();

    if (priest_sector_p == sector_p[0] || priest_sector_p == sector_p[1] || priest_sector_p == sector_p[2]
            || priest_sector_p == sector_p[3]) {
        return 1;
    }
    return 0;
}

/*
================
ObjectiveABarracksTooFar::do_execute

What has happened so far, as bits of level_task: 1 from the start, 2 the grave is blessed, 4 all papers are collected, 8 they are read,
0x10 the soldiers are briefed, 0x20 they are on the way to the monument, 0x40 O'Reilly runs to the CO: the level is won when they meet.
humans[0] is Morgan, the CO, [1] Williams, [2] Ermey, [3] O'Reilly, [4] Pierce, [5] father Mulcahy, the priest
================
*/
lbool ObjectiveABarracksTooFar::do_execute()
{
    if (IntroCameras()) {
        return 1;
    }

    update_music();

    GameCameras();

    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    humans[3].vital |= 1;

    if ((level_task & 1) && !(played_level_task_speech & 1)) {
        play_speech("hc_btf_task_01", 0);
        played_level_task_speech |= 1;
    }

    if ((level_task & 2) && !(played_level_task_speech & 2)) {
        play_speech("hc_btf_task_02", 0);
        played_level_task_speech |= 2;

        // the ghost at the monument moves aside
        Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[4].npc_handle);    // our name
        Vec3 pos = ghost_p->get_pos();
        Vec3 end_pos = pos + Vec3(-70.0f, 0.0f, 0.0f);

        m_entity_animator.set_entity(ghost_p);
        m_entity_animator.set_pos(pos, end_pos, 4.0f);
    }

    if ((level_task & 4) && !(played_level_task_speech & 4)) {
        play_speech("hc_btf_task_03", 0);
        played_level_task_speech |= 4;
    }

    if ((level_task & 8) && !(played_level_task_speech & 8)) {
        play_speech("hc_btf_task_04", 0);
        played_level_task_speech |= 8;
    }

    if ((level_task & 0x10) && !(played_level_task_speech & 0x10)) {
        play_speech("hc_btf_task_05", 0);
        played_level_task_speech |= 0x10;
    }

    if ((level_task & 0x20) && !(played_level_task_speech & 0x20)) {
        play_speech("hc_btf_task_06", 0);
        played_level_task_speech |= 0x20;
    }

    if ((level_task & 0x40) && !(played_level_task_speech & 0x40)) {
        play_speech("hc_btf_task_07", 0);
        played_level_task_speech |= 0x40;
    }

    if (evidence_colected != old_evidence_colected) {
        char name[64];

        sprintf(name, "TEXT_ID_NARRATED_HC_BTF_EVIDENCE_0%d", evidence_colected);
        g_panel_p->set_box_text(game_text.get(name));
        g_panel_p->set_box_text_pause(10.0f);
        old_evidence_colected = evidence_colected;
    }

    if (level_task & 0x20) {
        barracks_mortals_finished_in_room = 1;
    }

    if (level_task & 4) {
        Sector *sector_p[5];

        for (int i = 0; i < 5; i++) {
            Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name
            sector_p[i] = human_p->get_tracker().get_current_sector();
        }

        // the briefing begins as soon as all five soldiers are in the room for it
        if (sector_p[0] == sector_p[1] && sector_p[0] == sector_p[2] && sector_p[0] == sector_p[3]
                && sector_p[0] == sector_p[4]) {
            if (stristr(sector_p[0]->m_name, "SEC_1_32") && !brief_start_time) {
                start_brief = 1;
                brief_start_time = (int) g_panel_p->get_game_time();
                level_task |= 0x10;
                set_game_cams(4);
            }
        }

        if (brief_start_time) {
            if (g_panel_p->check_time_passed(brief_start_time, 2)) {
                if (!barracks_mortals_finished_in_room) {
                    barracks_mortals_finished_in_room = 1;
                    if (!humans[5].busted) {
                        make_the_CO_find_the_priest();
                        set_game_cams(7);
                    }
                } else if (has_the_CO_found_the_priest() || has_anyone_else_bumped_into_the_priest()) {
                    // the player had to keep the priest away from the others
                    play_speech("BTF_APPREHENDED", 0);
                    g_panel_p->roll_out();

                    if (camera_mgr.get_cut_scene_camera_p()) {
                        camera_mgr.remove_cutscene_camera();
                    }

                    Actor *priest_p = (Actor *) object_mgr.get_object_ptr(humans[5].npc_handle);    // our name
                    Target from;
                    Target to;
                    Vec4 pos = camera_mgr.get_current_camera().get_pos();
                    int floor = priest_p->get_floor();

                    pos.y = floor_y[floor] + 60.0f;
                    from.set(pos, 200.0f);
                    to.set(priest_p, &cam_actor_head_offset);
                    camera_mgr.create_cutscene_camera(from, to, floor, 0.0f, CSC_TIMED);
                    camera_mgr.get_cut_scene_camera_p()->set_die_timer(300.0f);

                    set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED);
                    return 1;
                }
            } else if (!(level_task & 0x20)) {
                lbool failed = 0;

                for (int i = 0; i < 5; i++) {
                    if (!stristr(sector_p[i]->m_name, "SEC_1_32")) {
                        failed = 1;
                    }
                }

                if (failed) {
                    play_speech("HC_BTF_FAILURE_06", 0);
                    set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED);
                    return 1;
                }
            }
        }
    }

    if (level_task & 0x40) {
        if (tomb_priest_in_game) {
            Actor *priest_actor_p = (Actor *) object_mgr.get_object_ptr(priest_handle);

            if (priest_actor_p) {
                if (get_random_number(0, 100) < 10) {
                    if (get_random_number(0, 2)) {
                        priest_actor_p->set_fade(0.0f);
                        priest_actor_p->set_fade_data(0.03f, 0.0f, 0.3f);
                    } else {
                        priest_actor_p->set_fade(0.0f);
                        priest_actor_p->set_fade_data(-0.03f, 0.0f, 0.3f);
                    }
                }
            }
        }

        if (camera_mgr.get_cut_scene_camera_p()) {
            return 1;
        }

        Actor *Oreilly_p = (Actor *) object_mgr.get_object_ptr(humans[3].npc_handle);    // our name
        Sector *Oreilly_sector_p = Oreilly_p->get_tracker().get_current_sector();        // our name
        Actor *the_CO_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);     // our name
        Sector *the_CO_sector_p = the_CO_p->get_tracker().get_current_sector();          // our name

        Vec3 Oreilly_pos = Oreilly_p->get_pos();
        Vec3 TheCOs_pos = the_CO_p->get_pos();

        TheCOs_pos.y = Oreilly_pos.y;

        if (Oreilly_sector_p == the_CO_sector_p && Oreilly_pos.distance(TheCOs_pos) < 50.0f) {
            set_complete();
            return 1;
        }
    }

    if ((level_task & 0x10) && humans[5].busted && !(level_task & 0x20)) {
        level_task |= 0x20;
    }

    if (!m_g_unlimited_time_cheat_enabled) {
        if (g_panel_p->its_past_the_hour(6, 1)) {
            g_panel_p->roll_in();
            play_speech("hc_1_6", 0);
            input_mgr.set_client_exclusive(m_input_handle);
            set_state(OBJECTIVE_FAILED_OUT_OF_TIME);
            return 1;
        }
    }

    if (humans[5].busted && !(level_task & 2)) {
        play_speech("BTF_FLEE_BEFORE_BLESS", 0);
        input_mgr.set_client_exclusive(m_input_handle);
        set_state(OBJECTIVE_FAILED);
        return 1;
    }
    if (humans[5].busted && !(level_task & 0x10)) {
        play_speech("BTF_FLEE_AFTER_BLESS", 0);
        input_mgr.set_client_exclusive(m_input_handle);
        set_state(OBJECTIVE_FAILED);
        return 1;
    }

    if (!m_g_unlimited_time_cheat_enabled) {
        if (!had_time_warning && g_panel_p->its_past_the_hour(3, 1)) {
            play_speech("hc_gen_01", 0);
            had_time_warning = 1;
        }
    }
    return 1;
}
