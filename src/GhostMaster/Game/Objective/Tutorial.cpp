// Tutorial.cpp -- the objective of the first level, the Ghoul Room: a lesson in stages, each with a speech and a text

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
#include "CheatMgr.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "SimCam.h"
#include "RenderMgr.h"
#include "LayoutObject.h"
#include "Font.h"
#include "Objective.h"

Font *font_p;

/*
================
ObjectiveTutorial::ObjectiveTutorial
================
*/
ObjectiveTutorial::ObjectiveTutorial()
{
    had_time_warning = 0;
    old_tutorial_stage = old_stage = new_stage = 0;

    tutorial_stage = TUTORIAL_ERROR;

    hight_adjust = 0.0f;
    check_box_fits = 0;
    ten_secound_start_time = app_timer.get_total_time();

    m_string[0] = 0;
    m_align = 0;

    font_p = big_font_p;

    sound_playing = 0;
    sound_already_played = 0;

    intro_cams = 0;
    set_game_cams(0);

    done_exit_cameras = 0;
}

/*
================
ObjectiveTutorial::~ObjectiveTutorial
================
*/
ObjectiveTutorial::~ObjectiveTutorial()
{
}

/*
================
ObjectiveTutorial::IntroCameras

Shows the level before the lesson begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveTutorial::IntroCameras()
{
    switch (intro_cams) {
    case 0: {
        play_speech("hc_tran_01", 0);

        Vec4 from(-838.15f, 152.441f, -1023.228f, 1.0f);
        Vec4 to(-695.898f, 330.0f, -1023.228f, 1.0f);
        Vec4 lookat(-773.441f, 99.795f, -15.366f, 1.0f);

        play_cut_cam(from, to, lookat, 1, 0.5f, 0.3f, 690.0f, CSC_TIMED | CSC_FADES);
        intro_cams++;
        break;
    }

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-1083.825f, 94.593f, -238.981f, 1.0f);
            Vec4 to(-1083.825f, 233.66f, -238.981f, 1.0f);
            Vec4 lookat(-773.441f, 99.795f, -15.366f, 1.0f);

            play_cut_cam(from, to, lookat, 1, 0.5f, 0.17f, 810.0f, CSC_TIMED | CSC_FADES);
            intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            ScreenFadeObject *screen_fade_p = new ScreenFadeObject;
            screen_fade_p->set_name("ScreenFade");
            object_mgr.add_object(screen_fade_p);
            screen_fade_p->init(0.5f, 1.0f, 0.0f, 0, 0, 0, 1);

            tutorial_stage = TUTORIAL_STAGE_1;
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
ObjectiveTutorial::GameCameras

Shows what the player has just brought about; set_game_cams() chooses what. Returns 0 when there is nothing to show
================
*/
lbool ObjectiveTutorial::GameCameras()
{
    switch (get_game_cams()) {
    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-994.208f, 72.972f, -509.792f, 1.0f);
            Vec4 to(-994.208f, 72.972f, -451.686f, 1.0f);
            Vec4 lookat(-630.021f, 84.016f, -392.08f, 1.0f);

            play_cut_cam(from, to, lookat, 1, 0.5f, 0.1f, 360.0f, CSC_TIMED | CSC_FADE_IN);
            set_game_cams(0);
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-995.0f, 72.972f, -39.013f, 1.0f);
            Vec4 lookat(-669.702f, 97.151f, -310.944f, 1.0f);

            play_cut_cam(from, lookat, 1, 0.5f, 0.4f, 120.0f, CSC_TIMED | CSC_FADE_OUT);
            set_game_cams(1);
        }
        break;

    case 3:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-993.515f, 72.972f, 275.993f, 1.0f);
            Vec4 lookat(-669.702f, 97.151f, -310.944f, 1.0f);

            play_cut_cam(from, lookat, 1, 0.5f, 0.4f, 360.0f, CSC_TIMED | CSC_FADE_OUT);
            set_game_cams(1);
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
ObjectiveTutorial::do_execute
================
*/
lbool ObjectiveTutorial::do_execute()
{
    if (IntroCameras()) {
        return 1;
    }
    GameCameras();
    Tutorial();
    return 1;
}

/*
================
display_tutorial_text

Puts the text with this name into the box of the panel. A name without a text empties the box
================
*/
void display_tutorial_text(char *string)
{
    char *text_p = game_text.get(string);

    if (strcmp(text_p, "<MISSING>") != 0) {
        g_panel_p->set_box_text(text_p);
    } else {
        g_panel_p->set_box_text(NULL);
    }
}

/*
================
ObjectiveTutorial::Tutorial

One step of the lesson. Each stage says what to do, lets the player use only what it is about (the sticks, the powers of the
only ghost, the places the hand may point at), and goes on when that is done and the speech is over
================
*/
void ObjectiveTutorial::Tutorial()
{
    char string[512] = "";    // never read

    m_string[0] = 0;

    if (old_tutorial_stage != tutorial_stage) {
        check_box_fits = 0;
        old_tutorial_stage = tutorial_stage;
    }

    ghosts[0].hand_flags = 0;

    if (ghosts[0].power_p[0].timer <= 0.0f) {
        ghosts[0].power_p[0].can_use = 0;
    }
    if (ghosts[0].power_p[1].timer <= 0.0f) {
        ghosts[0].power_p[1].can_use = 0;
    }
    ghosts[0].power_p[2].can_use = 0;
    ghosts[0].power_p[3].can_use = 0;
    ghosts[0].power_p[4].can_use = 0;

    switch (tutorial_stage) {
    case TUTORIAL_STAGE_1:
        if (!sound_playing) {
            play_speech("hc_tran_02_ps", 0);
            sound_playing = 1;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_1");
        tutorial_controler_flags = TUTORIAL_LEFT_X | TUTORIAL_LEFT_Y;

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            tutorial_stage = TUTORIAL_STAGE_2;
            tutorial_start_time = 0.0f;
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_2:
        if (!sound_playing) {
            play_speech("hc_tran_03_ps", 0);
            sound_playing = 1;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_2");
        tutorial_controler_flags = TUTORIAL_LEFT_X | TUTORIAL_LEFT_Y | TUTORIAL_RIGHT_Y;

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            tutorial_stage = TUTORIAL_STAGE_3;
            tutorial_start_time = 0.0f;
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_3:
        if (!sound_playing) {
            play_speech("hc_tran_03b_ps", 0);
            sound_playing = 1;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_3");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            tutorial_stage = TUTORIAL_STAGE_4;
            tutorial_start_time = 0.0f;
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_4:
        if (!sound_playing) {
            play_speech("hc_tran_04_ps", 0);
            sound_playing = 1;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_4");
        tutorial_start_time = 0.0f;
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        break;

    case TUTORIAL_STAGE_5:
        new_stage = tutorial_stage;
        if (old_stage != new_stage) {
            if (sound_playing) {
                tutorial_stage = TUTORIAL_WAIT_FOR_SPEACH_TO_FINISH;
                old_stage = new_stage;
                break;
            }
            old_stage = new_stage;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_5");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        ghosts[0].hand_flags |= HAND_GHOST;

        if (!sound_playing) {
            play_speech("hc_tran_05_ps", 0);
            sound_playing = 1;
        }

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            tutorial_stage = TUTORIAL_STAGE_6;
            tutorial_start_time = 0.0f;
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_6:
        if (!sound_playing) {
            play_speech("hc_tran_05b_ps", 0);
            sound_playing = 1;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_6");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        ghosts[0].hand_flags |= HAND_PLACE;

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            tutorial_stage = TUTORIAL_STAGE_7;
            tutorial_start_time = 0.0f;
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_7:
        if (!sound_playing) {
            play_speech("hc_tran_06_ps", 0);
            sound_playing = 1;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_7");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        ghosts[0].hand_flags |= HAND_PLACE;

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            tutorial_stage = TUTORIAL_STAGE_8;
            tutorial_start_time = 0.0f;
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_8:
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_8");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;

        if (!sound_playing) {
            play_speech("hc_tran_07_ps", 0);
            sound_playing = 1;
        }
        ghosts[0].hand_flags |= HAND_POWER_1 | HAND_POWER_2;
        ghosts[0].power_p[2].can_use = 1;
        ghosts[0].power_p[3].can_use = 1;
        ghosts[0].power_p[4].can_use = 1;

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            // somebody comes in who can be scared
            tutorial_start_time = 0.0f;
            tutorial_stage = TUTORIAL_STAGE_9;
            init_tutorial_guy();
            set_game_cams(1);
            ten_secound_start_time = app_timer.get_total_time();
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_9: {
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_9");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;

        if (!sound_playing) {
            play_speech("hc_tran_08", 0);
            sound_playing = 1;
        }
        ghosts[0].hand_flags |= HAND_POWER_1 | HAND_POWER_2;
        ghosts[0].power_p[2].can_use = 1;
        ghosts[0].power_p[3].can_use = 1;
        ghosts[0].power_p[4].can_use = 1;

        Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name
        if (human_p && human_p->get_ai_p()->is_actor_at_end_of_findpath()) {
            if (sound_mgr.has_speech_finished()) {
                tutorial_stage = TUTORIAL_STAGE_10;
                tutorial_start_time = 0.0f;
                sound_playing = 0;
            }
        }
        break;
    }

    case TUTORIAL_STAGE_10:                             // BaseAI goes on to the next stage when a power hits
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_10");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        ghosts[0].hand_flags |= HAND_POWER_1 | HAND_POWER_2;
        ghosts[0].power_p[2].can_use = 1;
        ghosts[0].power_p[3].can_use = 1;
        ghosts[0].power_p[4].can_use = 1;
        break;

    case TUTORIAL_STAGE_11:
        new_stage = tutorial_stage;
        if (old_stage != new_stage) {
            if (sound_playing) {
                tutorial_stage = TUTORIAL_WAIT_FOR_SPEACH_TO_FINISH;
            } else {
                old_stage = new_stage;
            }
            break;
        }

        if (!sound_playing) {
            play_speech("hc_tran_10", 0);
            sound_playing = 1;
        }
        ghosts[0].hand_flags |= HAND_MOVE;
        ghosts[0].power_p[0].can_use = 1;
        ghosts[0].power_p[1].can_use = 1;
        ghosts[0].power_p[3].can_use = 1;
        ghosts[0].power_p[4].can_use = 1;
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_11");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        break;

    case TUTORIAL_STAGE_12:
        new_stage = tutorial_stage;
        if (old_stage != new_stage) {
            if (sound_playing) {
                tutorial_stage = TUTORIAL_WAIT_FOR_SPEACH_TO_FINISH;
                old_stage = new_stage;
                break;
            }
            old_stage = new_stage;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_12");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        ten_secound_start_time = app_timer.get_total_time();

        if (!sound_playing) {
            if (!sound_already_played) {
                play_speech("hc_tran_11_ps", 0);
                sound_playing = 1;
                sound_already_played = 1;
            }
        }
        break;

    case TUTORIAL_STAGE_13:
        new_stage = tutorial_stage;
        if (old_stage != new_stage) {
            if (sound_playing) {
                tutorial_stage = TUTORIAL_WAIT_FOR_SPEACH_TO_FINISH;
                old_stage = new_stage;
                break;
            }
            old_stage = new_stage;
        }
        ghosts[0].hand_flags |= HAND_POWER_1 | HAND_POWER_2;
        ghosts[0].power_p[2].can_use = 1;
        ghosts[0].power_p[3].can_use = 1;
        ghosts[0].power_p[4].can_use = 1;
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_13");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;

        if (!sound_playing) {
            play_speech("hc_tran_13", 0);
            sound_playing = 1;
        }

        if (tutorial_start_time != 0.0f && !done_exit_cameras) {
            Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name
            if (human_p) {
                Vec4 pos = human_p->get_pos();
                Vec4 pos2 = pos;
                Vec4 intersection;

                pos.y += 10.0f;
                pos2.y -= 10.0f;
                int room = human_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p->room;

                if (room == 1) {
                    set_game_cams(2);
                } else if (room == 2) {
                    set_game_cams(3);
                }
                done_exit_cameras = 1;
            }
        }

        if (tutorial_start_time != 0.0f && sound_mgr.has_speech_finished()) {
            tutorial_stage = TUTORIAL_STAGE_14;
            tutorial_start_time = 0.0f;
            sound_playing = 0;
        }
        break;

    case TUTORIAL_STAGE_14:
        new_stage = tutorial_stage;
        if (!sound_playing) {
            play_speech("hc_tran_14", 0);
            sound_playing = 1;
        }
        if (old_stage != new_stage) {
            tutorial_stage = TUTORIAL_STAGE_WAIT_FOR_HUMAN_OUT;
            old_stage = new_stage;
            break;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_14");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;

        if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            sound_mgr.stop_speech_stream(0);
            set_complete();
            return;
        }
        break;

    case TUTORIAL_STAGE_WAIT_FOR_HUMAN_OUT: {
        string[0] = 0;

        Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name
        if (human_p && human_p->get_ai_p()->is_actor_at_end_of_findpath()) {
            StopCutSceneCamera();
            tutorial_stage = TUTORIAL_STAGE_CONTINUE_DELAY;
            ten_secound_start_time = app_timer.get_total_time();
        }
        break;
    }

    case TUTORIAL_WRONG_ROOM:
        new_stage = tutorial_stage;
        if (old_stage != new_stage) {
            if (sound_playing) {
                tutorial_stage = TUTORIAL_WAIT_FOR_SPEACH_TO_FINISH;
                old_stage = new_stage;
                break;
            }
            old_stage = new_stage;
        }
        display_tutorial_text("TEXT_ID_TUTORIAL_WRONG_ROOM");
        tutorial_controler_flags = TUTORIAL_ALL_ANALOGUE;
        ghosts[0].hand_flags |= HAND_MOVE;
        ghosts[0].power_p[0].can_use = 1;
        ghosts[0].power_p[1].can_use = 1;
        ghosts[0].power_p[3].can_use = 1;
        ghosts[0].power_p[4].can_use = 1;

        if (!sound_playing) {
            play_speech("hc_tran_12_ps", 0);
            sound_playing = 1;
        }
        break;

    case TUTORIAL_STAGE_CONTINUE_DELAY:
        tutorial_stage = new_stage;
        break;

    case TUTORIAL_WAIT_FOR_SPEACH_TO_FINISH:
        if (sound_mgr.has_speech_finished()) {
            sound_playing = 0;
            tutorial_stage = TUTORIAL_STAGE_CONTINUE_DELAY;
        }
        break;

    case TUTORIAL_STAGE_CONTINUE_1:
        display_tutorial_text("TEXT_ID_TUTORIAL_CONTINUE_1");
        if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            tutorial_stage = TUTORIAL_STAGE_CONTINUE_DELAY;
            ten_secound_start_time = app_timer.get_total_time();
        }
        break;

    case TUTORIAL_STAGE_CONTINUE_2:
        display_tutorial_text("TEXT_ID_TUTORIAL_CONTINUE_2");
        if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            tutorial_stage = TUTORIAL_STAGE_CONTINUE_DELAY;
            ten_secound_start_time = app_timer.get_total_time();
        }
        break;

    case TUTORIAL_STAGE_CONTINUE_3:
        display_tutorial_text("TEXT_ID_TUTORIAL_CONTINUE_3");
        if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            tutorial_stage = TUTORIAL_STAGE_CONTINUE_DELAY;
            ten_secound_start_time = app_timer.get_total_time();
        }
        break;

    case TUTORIAL_STAGE_CONTINUE_4:
        display_tutorial_text("TEXT_ID_TUTORIAL_CONTINUE_4");
        if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            tutorial_stage = TUTORIAL_STAGE_CONTINUE_DELAY;
            ten_secound_start_time = app_timer.get_total_time();
        }
        break;

    case TUTORIAL_CHECK_ROOM:
        if (ghosts[0].dest_room == ghosts[0].room) {
            tutorial_stage = TUTORIAL_WRONG_ROOM;
        } else {
            tutorial_stage = TUTORIAL_STAGE_13;
        }
        break;

    default:
        display_tutorial_text("TEXT_ID_TUTORIAL_LINE_ERROR");
        break;
    }
}

/*
================
ObjectiveTutorial::StartCutSceneCamera

A camera at this place that looks at the head of the only human. It stays until StopCutSceneCamera() is called
================
*/
void ObjectiveTutorial::StartCutSceneCamera(Vec4 &from, float follow_distance)
{
    Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name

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
ObjectiveTutorial::StopCutSceneCamera
================
*/
void ObjectiveTutorial::StopCutSceneCamera()
{
    camera_mgr.remove_cutscene_camera();
}

/*
================
ObjectiveTutorial::TutorialTextWindow

Sets the text that render() draws in a box of its own. Tutorial() empties it again in each frame
================
*/
void ObjectiveTutorial::TutorialTextWindow(char *string, int align)
{
    strcpy(m_string, string);
    m_align = align;
}

/*
================
ObjectiveTutorial::render

Draws the text in a box at the bottom of the screen. The box grows upwards until the text fits in
================
*/
void ObjectiveTutorial::render()
{
    if (!render_mgr.drawing_enabled() || !m_string[0] || LayoutObject::get_paused()) {
        return;
    }
    if (camera_mgr.get_cut_scene_camera_p()) {
        return;
    }

    font_p->set_window(34.0f, 414.0f, 572.0f, 42.0f);
    font_p->set_pos(0.0f, 0.0f);

    if (!check_box_fits) {
        hight_adjust = 0.0f;
        if (!font_p->FitInBox(m_string)) {
            while (!font_p->FitInBox(m_string)) {
                hight_adjust += font_p->get_line_offset();
                font_p->set_window(34.0f, 414.0f - hight_adjust, 572.0f, hight_adjust + 42.0f);
            }
        }
        check_box_fits = 1;
    }
    Panel::draw_text_box(30.0f, 410.0f - hight_adjust, 580.0f, hight_adjust + 50.0f, m_string, m_align, 1.0f);
}
