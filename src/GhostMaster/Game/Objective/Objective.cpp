// Objective.cpp -- what all levels have in common: their course from the introduction to the end, the speeches, the cut camera and the people

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Matrix.h"
#include "geom3d.h"
#include "List.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "npc.h"
#include "geomobj.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "BaseInputMgr.h"
#include "BaseAI.h"
#include "BaseBody.h"
#include "LevelData.h"
#include "Light.h"
#include "Target.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "FlyByCamera.h"
#include "RenderMgr.h"
#include "LayoutObject.h"
#include "PauseMenuObject.h"
#include "CheatMgr.h"
#include "Animator.h"
#include "Panel.h"
#include "game.h"
#include "Objective.h"

lbool g_objective_used = false;

bool BaseObjective::m_g_unlimited_time_cheat_enabled = false;
int BaseObjective::m_g_todo_after_speech_and_cut_camera_finished;
int BaseObjective::m_g_current_cutscene;
float BaseObjective::m_g_cutscene_start_delay;

int level_task;
int played_level_task_speech;

obj_handle g_cut_camera_target_handle;
float g_cut_camera_time;
float g_cut_camera_stored_time;
float g_cut_camera_start_delay;
float g_cut_camera_end_delay;
Vec4 g_cut_camera_offset;
bool g_doing_cut_camera;
bool g_cut_camera_target_actors_head;
bool g_cut_camera_skippable;

toilet_door_stuff_s hut_toilet_door = { "LOD0_12O_TOILETDOOR", Vec3(-15.94f, 0.0f, -13.115f), 1, 9 };
toilet_door_stuff_s policestation_toilet_door = { "LOD0_13O_R6_TOLDOOR01", Vec3(-30.0f, 0.0f, 0.0f), 1, 6 };

/*
================
BaseObjective::BaseObjective
================
*/
BaseObjective::BaseObjective()
{
    input_mgr.add_client(m_input_handle, 4);

    m_is_complete = false;
    set_state(OBJECTIVE_INTRO_INIT);
    m_flyby_cam_handle = m_fade_object_id = 0;
    g_objective_used = true;
    toilet_door_opens = 1;
    m_entity_animator_waiting_for_cut_camera_to_begin = false;
    set_cutscene(-1, 0.0f);
    g_cut_camera_target_handle = 0;
    g_doing_cut_camera = false;
    m_g_todo_after_speech_and_cut_camera_finished = 0;
    set_blackout_time_level_adjust(0.0f);
    set_game_cams(0);
    finished_early = false;
    final_fight_on_last_level_display_health_bars = 0;

    cheat_mgr.set_fence();
    cheat_mgr.add_cheat("Increase plasm", "XYAA", &plasm, 0, 15, 1);
    cheat_mgr.add_cheat("Unlimited time", "XYAB", &m_g_unlimited_time_cheat_enabled, NULL);

    m_hi_tension = false;
}

/*
================
BaseObjective::~BaseObjective
================
*/
BaseObjective::~BaseObjective()
{
    g_objective_used = false;
    cheat_mgr.remove_cheats();
    cheat_mgr.clear_fence();
}

/*
================
BaseObjective::render
================
*/
void BaseObjective::render()
{
}

/*
================
BaseObjective::play_cut_cam

Cuts to a camera that moves from one place to another for a time and looks at lookat. Returns 0 when there is one already
================
*/
lbool BaseObjective::play_cut_cam(Vec4 from, Vec4 to, Vec4 lookat, int floor, float fade_time, float speed, float time,
        int flags)
{
    CutsceneCamera *csc_p = camera_mgr.get_cut_scene_camera_p();    // our name

    if (!csc_p) {
        Target cam_pos;
        Target cam_target;

        cam_pos.set(from, 5.0f);
        cam_target.set(lookat, 100.0f);
        camera_mgr.create_cutscene_camera(cam_pos, cam_target, floor, fade_time, flags);
        camera_mgr.get_cut_scene_camera_p()->set_from_dest(to, speed);
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(time);
        return 1;
    }
    return 0;
}

/*
================
BaseObjective::play_cut_cam

The same with a camera that moves towards the place it looks at
================
*/
lbool BaseObjective::play_cut_cam(Vec4 from, Vec4 lookat, int floor, float fade_time, float speed, float time,
        int flags)
{
    CutsceneCamera *csc_p = camera_mgr.get_cut_scene_camera_p();    // our name

    if (!csc_p) {
        Target cam_pos;
        Target cam_target;

        cam_pos.set(from, 5.0f);
        cam_target.set(lookat, 100.0f);
        camera_mgr.create_cutscene_camera(cam_pos, cam_target, floor, fade_time, flags);
        camera_mgr.get_cut_scene_camera_p()->set_from_dest(lookat, speed);
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(time);
        return 1;
    }
    return 0;
}

/*
================
new_objective

Makes the objective of a level and returns its handle. A level without one gets a free camera
================
*/
int new_objective(level_e level)
{
    BaseObjective *obj_p = NULL;

    walls_on_off = true;
    tutorial_stage = 0;

    switch (level) {
    case LEVEL_MASTERCLASS:
        obj_p = new ObjectiveMasterClass;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_HAUNTING101:
        obj_p = new ObjectiveH101;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_SUMMONERS_FOLLY:
        obj_p = new ObjectiveSummoners;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_GHOULROOM:
        obj_p = new ObjectiveTutorial;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_CUCKOOS_NEST:
        obj_p = new ObjectiveCuckoosNest;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_FREE_WILLY_AND_BILLY:
        obj_p = new ObjectiveFreeWillyAndBilly;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_FRAT_BOYZ:
        obj_p = new ObjectiveFratHouse;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_A_BARRACKS_TOO_FAR:
        obj_p = new ObjectiveABarracksTooFar;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_CALAMITYVILLE_HORROR:
        obj_p = new ObjectiveCalamityvilleHorror;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_CIRCUMSTANTIAL_EVIDENCE:
        obj_p = new ObjectiveCircumstantialEvidence;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    case LEVEL_GHOST_BREAKERS:
        obj_p = new ObjectiveGhostBreakers;
        obj_p->set_name("Objective");
        object_mgr.add_object(obj_p);
        break;

    default:
        printf("Please Add This Level To The Function 'new_objective' In '%s'\n", __FILE__);

        Vec3 camera_start(0.0f, 800.0f, 500.0f);

        init_sim_camera(camera_start);
        break;
    }

    if (obj_p) {
        return obj_p->get_handle();
    }
    return 0;
}

/*
================
request_next_level
================
*/
void request_next_level()
{
    if (game.objective()) {
        game.objective()->set_complete();
    }
}

/*
================
BaseObjective::set_complete
================
*/
void BaseObjective::set_complete()
{
    set_state(OBJECTIVE_OUTRO_INIT);
}

/*
================
BaseObjective::start_flyby_camera

A flight through the level, which begins where the camera is. The player can't do anything meanwhile
================
*/
void BaseObjective::start_flyby_camera(flyby_cam_data_s *data_p)
{
    if (!data_p) {
        return;
    }

    Vec3 camera_start = camera_mgr.get_current_camera().get_pos();

    m_flyby_cam_handle = init_flyby_camera(camera_start, data_p);
    input_mgr.set_client_exclusive(m_input_handle);
    get_flyby_camera_p();
}

/*
================
BaseObjective::execute

The course of the level: introduction, play, and the end, good or bad
================
*/
void BaseObjective::execute()
{
    switch (m_state) {
    case OBJECTIVE_RUNNING: {
        check_for_cut_camera();
        update_entity_animator();
        check_todo_after_speech_and_cut_camera_finished();
        check_vital_warnings();
        check_vital_failure();
        do_execute();

        FlyByCamera *cam_p = get_flyby_camera_p();
        lbool quit = input_mgr.button_hit(m_input_handle, BUTTON_CROSS) && game.get_level_number() != LEVEL_GHOULROOM;

        if (cam_p) {
            if (quit) {
                cam_p->bail_out();
            }
        } else {
            input_mgr.set_client_normal(m_input_handle);
        }
        break;
    }

    case OBJECTIVE_INTERLUDE:
        if (sound_mgr.has_speech_finished() || input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            sound_mgr.stop_speech_stream(0);
            set_state(OBJECTIVE_RUNNING);
            input_mgr.set_client_normal(m_input_handle);
        }
        break;

    case OBJECTIVE_FAILED:
        PauseMenuObject::get_global_instance()->set_state(PM_STATE_LEVEL_FAILED_INIT);
        object_mgr.remove_object(this, __FILE__, 465, 0);
        break;

    case OBJECTIVE_FAILED_OUT_OF_TIME:
        PauseMenuObject::get_global_instance()->set_state(PM_STATE_LEVEL_FAILED_OUT_OF_TIME_INIT);
        object_mgr.remove_object(this, __FILE__, 484, 0);
        break;

    case OBJECTIVE_FAILED_VITAL_MORTAL_SCARED_AWAY:
        PauseMenuObject::get_global_instance()->set_state(PM_STATE_LEVEL_FAILED_VITAL_MORTAL_SCARED_AWAY_INIT);
        object_mgr.remove_object(this, __FILE__, 518, 0);
        break;

    case OBJECTIVE_COMPLETE_INIT:
        start_fade_out(OBJECTIVE_COMPLETE);
        set_state(OBJECTIVE_FADING);
        break;

    case OBJECTIVE_FADING:
        if (!screen_fading()) {
            set_state(m_state_after_fade);
            m_fade_object_id = 0;
            render_mgr.disable_drawing();
            g_panel_p->m_active = false;
        }
        break;

    case OBJECTIVE_COMPLETE:
        m_is_complete = true;
        break;

    case OBJECTIVE_INTRO_INIT: {
        if (game.get_level_p()->intro_speech_name_p) {
            play_speech(game.get_level_p()->intro_speech_name_p, 0);
        }
        if (!game.get_level_p()->flyby_data_p) {
            Vec3 camera_start(0.0f, 800.0f, 500.0f);

            init_sim_camera(camera_start);
            set_state(OBJECTIVE_RUNNING);
            break;
        }

        Vec3 camera_start(0.0f, 800.0f, 500.0f);

        m_flyby_cam_handle = init_flyby_camera(camera_start, game.get_level_p()->flyby_data_p);
        input_mgr.set_client_exclusive(m_input_handle);
        set_state(OBJECTIVE_INTRO);
        break;
    }

    case OBJECTIVE_INTRO: {
        FlyByCamera *cam_p = get_flyby_camera_p();
        lbool quit = input_mgr.button_hit(m_input_handle, BUTTON_CROSS) && game.get_level_number() != LEVEL_GHOULROOM;

        if (cam_p) {
            if (quit) {
                cam_p->bail_out();
                sound_mgr.stop_speech_stream(0);
            }
        }
        if (!cam_p || (game.get_level_p()->intro_speech_name_p && sound_mgr.has_speech_finished())) {
            set_state(OBJECTIVE_RUNNING);
            input_mgr.set_client_normal(m_input_handle);
        }
        break;
    }

    case OBJECTIVE_OUTRO_INIT:
        if (game.get_level_p()->outro_speech_name_p) {
            play_speech(game.get_level_p()->outro_speech_name_p, 0);
            set_state(OBJECTIVE_OUTRO);
        } else {
            set_state(OBJECTIVE_COMPLETE_INIT);
        }
        break;

    case OBJECTIVE_OUTRO:
        if (sound_mgr.has_speech_finished() || input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            sound_mgr.stop_speech_stream(0);
            set_state(OBJECTIVE_COMPLETE_INIT);
        }
        break;
    }
}

/*
================
BaseObjective::check_vital_warnings

Warns the player when somebody whom the level needs (1 in vital) is about to flee, once for each of them (2)
================
*/
void BaseObjective::check_vital_warnings()
{
    if (get_todo_after_speech_and_cut_camera_finished()) {
        return;
    }
    for (int i = 0; i < num_humans; i++) {
        if (!humans[i].busted) {
            if (humans[i].vital & 1) {
                if (humans[i].health <= 20.0f) {
                    if (!(humans[i].vital & 2)) {
                        play_speech("hc_generic_01", 0);
                        humans[i].vital |= 2;
                    }
                }
            }
        }
    }
}

/*
================
BaseObjective::check_vital_failure

The level is lost when somebody whom it needs has fled
================
*/
void BaseObjective::check_vital_failure()
{
    if (get_todo_after_speech_and_cut_camera_finished()) {
        return;
    }
    for (int i = 0; i < num_humans; i++) {
        if (humans[i].vital & 1) {
            if (humans[i].busted) {
                play_speech("SCARED_VITAL_MORTAL_FAILURE", 0);
                g_panel_p->roll_out();
                set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED_VITAL_MORTAL_SCARED_AWAY);
            }
        }
    }
}

/*
================
BaseObjective::check_for_cut_camera

Starts the cut camera that start_cut_camera has asked for once its delay is over, and ends it when its target is gone or it has
run for 10.5 seconds and the delay at the end
================
*/
void BaseObjective::check_for_cut_camera()
{
    if (g_cut_camera_target_handle) {
        if (!camera_mgr.get_cut_scene_camera_p() && g_cut_camera_stored_time != 0.0f) {
            if (app_timer.get_total_time() - g_cut_camera_stored_time > g_cut_camera_start_delay) {
                Entity *entity_p = (Entity *) object_mgr.get_object_ptr(g_cut_camera_target_handle);    // our name

                cut_camera_to_entity(entity_p, (int) g_cut_camera_time, g_cut_camera_target_actors_head);
                m_entity_animator_waiting_for_cut_camera_to_begin = false;
                g_cut_camera_stored_time = 0.0f;
                g_cut_camera_target_handle = 0;
                g_doing_cut_camera = true;
            }
        }
    } else if (g_doing_cut_camera) {
        if (!camera_mgr.get_cut_scene_camera_p()) {
            g_doing_cut_camera = false;
        } else {
            if (!camera_mgr.get_cut_scene_camera_p()->get_lookat().is_valid()) {
                camera_mgr.remove_cutscene_camera();
                g_doing_cut_camera = false;
            }
            if (g_cut_camera_stored_time != 0.0f) {
                if (app_timer.get_total_time() - g_cut_camera_stored_time > g_cut_camera_end_delay + 10.5f) {
                    camera_mgr.remove_cutscene_camera();
                    g_doing_cut_camera = false;
                }
            }
        }
    }
}

/*
================
BaseObjective::update_entity_animator
================
*/
void BaseObjective::update_entity_animator()
{
    if (m_entity_animator.m_object_handle) {
        if (!m_entity_animator_waiting_for_cut_camera_to_begin) {
            m_entity_animator.update();
        }
    }
}

/*
================
BaseObjective::check_todo_after_speech_and_cut_camera_finished

Ends the level, won (1) or lost, once nobody speaks any more and the cut camera has finished
================
*/
void BaseObjective::check_todo_after_speech_and_cut_camera_finished()
{
    if (m_g_todo_after_speech_and_cut_camera_finished) {
        if (sound_mgr.has_speech_finished() && !camera_mgr.get_cut_scene_camera_p() && !g_cut_camera_target_handle) {
            if (m_g_todo_after_speech_and_cut_camera_finished == OBJECTIVE_RUNNING) {
                set_complete();
            } else if (m_g_todo_after_speech_and_cut_camera_finished == OBJECTIVE_FAILED) {
                set_state(OBJECTIVE_FAILED);
            } else if (m_g_todo_after_speech_and_cut_camera_finished == OBJECTIVE_FAILED_OUT_OF_TIME) {
                set_state(OBJECTIVE_FAILED_OUT_OF_TIME);
            } else if (m_g_todo_after_speech_and_cut_camera_finished == OBJECTIVE_FAILED_VITAL_MORTAL_SCARED_AWAY) {
                set_state(OBJECTIVE_FAILED_VITAL_MORTAL_SCARED_AWAY);
            }
        }
    }
}

/*
================
BaseObjective::start_fade_out
================
*/
void BaseObjective::start_fade_out(objective_state_e state_after_fade)
{
    ScreenFadeObject *screen_fade_p;

    screen_fade_p = new ScreenFadeObject;
    screen_fade_p->set_name("ScreenFade");
    object_mgr.add_object(screen_fade_p);
    screen_fade_p->init(1.0f, 0.0f, 1.0f, 0, 0, 0, true);
    m_fade_object_id = screen_fade_p->get_handle();
    m_state_after_fade = state_after_fade;
}

/*
================
BaseObjective::all_humans_busted
================
*/
lbool BaseObjective::all_humans_busted()
{
    lbool all_busted = true;

    for (int i = 0; i < num_humans; i++) {
        if (!humans[i].busted) {
            all_busted = false;
        }
    }
    return all_busted;
}

/*
================
BaseObjective::start_interlude

Plays a speech. With lock_control the player has to wait until it is over
================
*/
lbool BaseObjective::start_interlude(char *speech_name_p, lbool lock_control)
{
    play_speech(speech_name_p, 0);
    if (lock_control) {
        input_mgr.set_client_exclusive(m_input_handle);
        set_state(OBJECTIVE_INTERLUDE);
    }
    return 1;
}

/*
================
BaseObjective::display_debug_info
================
*/
int BaseObjective::display_debug_info()
{
    Object::display_debug_info();
    dbg_printf("State %d\n", m_state);
    dbg_printf("Input Handle %d\n", m_input_handle);
    dbg_printf("Fade Obj ID %d\n", m_fade_object_id);
    dbg_printf("State After Fade %d\n", m_state_after_fade);
    return 0;
}

/*
================
BaseObjective::get_flyby_camera_p
================
*/
FlyByCamera *BaseObjective::get_flyby_camera_p()
{
    return (FlyByCamera *) object_mgr.get_object_ptr(m_flyby_cam_handle);
}

/*
================
BaseObjective::play_speech

Plays a speech and shows its text in the panel. When the speech is missing, the text stays for ten seconds and the panel says so.
display_text is never used
================
*/
lbool BaseObjective::play_speech(char *speech_name_p, lbool display_text)
{
    lbool needs_pause = sound_mgr.play_speech_stream(speech_name_p, false) == -1;

    {
        char text_name[256];
        int len;
        char *text_p;

        sprintf(text_name, "TEXT_ID_NARRATED_%s", speech_name_p);
        strupr(text_name);

        // a speech with a version for each console (_XB, _PS) has one text for both
        len = strlen(text_name);
        text_p = text_name + len - 3;
        if (strcmp(text_p, "_XB") == 0 || strcmp(text_p, "_PS") == 0) {
            text_name[len - 3] = 0;
        }

        text_p = game_text.get(text_name);
        if (strcmp(text_p, "<MISSING>") != 0) {
            g_panel_p->set_box_text(text_p);
        } else {
            g_panel_p->set_box_text(NULL);
        }
    }

    if (needs_pause) {
        char error_text_name[256];
        char *error_text_p;

        g_panel_p->set_box_text_pause(10.0f);
        sprintf(error_text_name, "TEXT_ID_MISSING_NARRATION_%s", speech_name_p);
        strupr(error_text_name);
        error_text_p = game_text.get(error_text_name);
        if (strcmp(error_text_p, "<MISSING>") != 0) {
            g_panel_p->set_error_text(error_text_p);
        } else {
            g_panel_p->set_error_text(NULL);
        }
    }
    return 1;
}

/*
================
BaseObjective::set_door_angle
================
*/
void BaseObjective::set_door_angle(int a)
{
    m_door_angle = a;
}

/*
================
BaseObjective::set_door_handle
================
*/
void BaseObjective::set_door_handle(int h)
{
    m_door_handle = h;
}

/*
================
BaseObjective::human_within_radius

Whether somebody who is awake stands less than 80 away from this door, while toilet doors may open
================
*/
lbool BaseObjective::human_within_radius(GeometryObject &object, int floor)
{
    Actor *mortal_p = NULL;

    for (int search_pos = 0; search_pos < num_humans; search_pos++) {
        if (humans[search_pos].npc_handle
                && (mortal_p = (Actor *) object_mgr.get_object_ptr(humans[search_pos].npc_handle))
                && !humans[search_pos].busted
                && humans[search_pos].sleep <= 0.0f
                && mortal_p->get_current_floor() == floor) {
            Vec4 pos = mortal_p->get_pos();

            pos.y = object.m_centre.y;

            Vec4 door_pos = object.m_centre;

            float dist = door_pos.distance(pos);              // our name

            if (dist < 80.0f && toilet_door_opens) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
BaseObjective::human_within_radius

The same for the door while it moves, and 100 away
================
*/
lbool BaseObjective::human_within_radius(GeomObj *door_p, int floor)
{
    Actor *mortal_p = NULL;

    for (int search_pos = 0; search_pos < num_humans; search_pos++) {
        if (humans[search_pos].npc_handle
                && (mortal_p = (Actor *) object_mgr.get_object_ptr(humans[search_pos].npc_handle))
                && !humans[search_pos].busted
                && humans[search_pos].sleep <= 0.0f
                && door_p
                && mortal_p->get_current_floor() == floor) {
            Vec4 pos = mortal_p->get_pos();

            pos.y = door_p->get_pos().y;

            float dist = door_p->get_pos().distance(pos);     // our name

            if (dist < 100.0f && toilet_door_opens) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
BaseObjective::Check_Toilet_Door

The door of the level's toilet opens for somebody who stands near it, and closes again. While it moves, an object of its own
stands in its place
================
*/
void BaseObjective::Check_Toilet_Door()
{
    toilet_door_stuff_s *toilet_door_p = &hut_toilet_door;
    GeomObj *door_p;

    switch (game.get_level_number()) {
    case LEVEL_SUMMONERS_FOLLY:
    case LEVEL_CIRCUMSTANTIAL_EVIDENCE:
        toilet_door_p = &hut_toilet_door;
        break;

    case LEVEL_FREE_WILLY_AND_BILLY:
    case LEVEL_GHOST_BREAKERS:
        toilet_door_p = &policestation_toilet_door;
        break;

    default:
        toilet_door_p = &hut_toilet_door;
        break;
    }

    if (!m_door_handle) {
        Sector *check_sector_p = get_sector_from_floor_and_room(toilet_door_p->floor, toilet_door_p->room);

        if (check_sector_p) {
            for (int i = 0; i < check_sector_p->m_num_objects; i++) {
                GeometryObject &object = check_sector_p->m_objects_p[i];    // our name

                if (strcmp(object.m_name, toilet_door_p->name) == 0) {
                    if (human_within_radius(object, toilet_door_p->floor)) {
                        GeomObj *go_p;
                        Vec3 orig_pos = object.m_centre;
                        Vec3 pos = object.m_centre;

                        pos.x += toilet_door_p->offsets.x;
                        pos.y += toilet_door_p->offsets.y;
                        pos.z += toilet_door_p->offsets.z;

                        go_p = new GeomObj;
                        go_p->set_name(object.m_name);
                        object_mgr.add_object(go_p);
                        go_p->init(pos, object.m_name);
                        m_door_handle = go_p->get_handle();

                        Vec4 pivot(toilet_door_p->offsets.x, toilet_door_p->offsets.y, toilet_door_p->offsets.z, 0.0f);

                        pivot += orig_pos;
                        go_p->set_pivot(pivot);
                    } else {
                        return;
                    }
                }
            }
        }
    }

    door_p = (GeomObj *) object_mgr.get_object_ptr(m_door_handle);
    if (door_p) {
        if (human_within_radius(door_p, toilet_door_p->floor)) {
            m_door_angle += 2;
            if (m_door_angle > 90) {
                m_door_angle = 90;
            } else {
                Matrix temp_matrix = door_p->get_matrix();

                temp_matrix.do_glRotatef(2.0f, Vec3(0.0f, 1.0f, 0.0f));
                door_p->set_matrix(temp_matrix);
            }
        } else {
            m_door_angle -= 2;
            if (m_door_angle < 0) {
                m_door_angle = 0;
                door_p->get_geometry_object_p()->m_flags &= ~GEOM_HIDDEN;
                object_mgr.remove_object(m_door_handle, __FILE__, 1159, 0);
                m_door_handle = 0;
            } else {
                Matrix temp_matrix = door_p->get_matrix();

                temp_matrix.do_glRotatef(-2.0f, Vec3(0.0f, 1.0f, 0.0f));
                door_p->set_matrix(temp_matrix);
            }
        }

        if (toilet_door_p->floor == current_floor) {
            door_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
        } else {
            door_p->set_flag(ENT_FLAG_ENT_HIDDEN);
        }
    }
}

/*
================
BaseObjective::get_human_panel_index_by_name

-1 when there is nobody of this name
================
*/
int BaseObjective::get_human_panel_index_by_name(char *name_p)
{
    for (int i = 0; i < num_humans; i++) {
        if (strcasecmp(humans[i].name, name_p) == 0) {
            return i;
        }
    }
    return -1;
}

/*
================
BaseObjective::get_human_by_name
================
*/
Actor *BaseObjective::get_human_by_name(char *name_p)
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
BaseObjective::check_humans_for_cleanup

Takes those who have fled and have faded away out of humans[]. With kill_resources they are removed from the game as well
================
*/
lbool BaseObjective::check_humans_for_cleanup(lbool kill_resources)
{
    int num_busted = 0;
    int num_ok = 0;
    human_t ok_list[24];
    human_t busted_list[24];

    for (int i = 0; i < num_humans; i++) {
        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);
        lbool busted = humans[i].busted == 2 && actor_p && actor_p->get_fade() == 0.0f;

        if (busted) {
            busted_list[num_busted] = humans[i];
            actor_p->m_panel_index = num_busted;
            num_busted++;
        } else {
            ok_list[num_ok] = humans[i];
            if (actor_p) {
                actor_p->m_panel_index = num_ok;
            }
            num_ok++;
        }
    }

    if (num_busted) {
        memcpy(humans, ok_list, num_ok * sizeof(human_t));
        num_humans = num_ok;
        if (kill_resources) {
            for (int i = 0; i < num_busted; i++) {
                printf("Removing Busted Character '%s'\n", busted_list[i].name);
                object_mgr.remove_object(busted_list[i].npc_handle, __FILE__, 1290, 0);
            }
        }
        return 1;
    }
    return 0;
}

/*
================
BaseObjective::set_hi_tension_music
================
*/
void BaseObjective::set_hi_tension_music(lbool flag)
{
    m_hi_tension = flag;
}

char *level_music_fnames[9] = {
    "low_music", "low_1", "low_2", "low_3", "low_4", "med_1", "med_2", "med_3", "high_1"
};

float last_mood = 0.0f;
float mood_tune_timer = 0.0f;

/*
================
BaseObjective::update_music

Chooses the music by the mood, 0 for calm people to 100 for terrified ones. Music that has just become wilder stays for at least 15
seconds
================
*/
void BaseObjective::update_music()
{
    float mood = 0.0f;
    char *music_name_p = sound_mgr.get_music_stream_name();

    if ((!music_name_p || strcmp(music_name_p, "level_start_1") == 0) && !sound_mgr.music_fading()) {
        sound_mgr.fade_music_out(4.0f, level_music_fnames[0]);
        last_mood = 0.0f;
        mood_tune_timer = 0.0f;
        set_hi_tension_music(0);
        return;
    }

    if (!sound_mgr.music_fading()) {
        if (m_hi_tension) {
            if (strcmp(music_name_p, "high_1") != 0) {
                sound_mgr.fade_music_out(4.0f, level_music_fnames[8]);
            }
            last_mood = 0.0f;
            mood_tune_timer = 0.0f;
            return;
        }

        for (int i = 0; i < num_humans; i++) {
            mood += humans[i].freaked_out;
        }
        mood = 100.0 - mood / num_humans;
        if (mood_tune_timer > 0.0f) {
            mood_tune_timer -= app_timer.get_frametime_passed_in_seconds();
        }

        if (mood <= 10.0f) {
            if (strcmp(sound_mgr.get_music_stream_name(), level_music_fnames[0]) != 0) {
                printf("MED->LOW: mood: %2.2f last_mood: %2.2f\n", mood, last_mood);
                sound_mgr.fade_music_out(4.0f, level_music_fnames[0]);
                mood_tune_timer = 0.0f;
            }
        } else if (mood <= 60.0f) {
            if (strcmp(sound_mgr.get_music_stream_name(), level_music_fnames[5]) != 0) {
                if (last_mood > 60.0f) {
                    printf("HIGH->MED: mood: %2.2f last_mood: %2.2f\n", mood, last_mood);
                    sound_mgr.fade_music_out(4.0f, level_music_fnames[5]);
                    mood_tune_timer = 0.0f;
                } else {
                    printf("LOW->MED: mood: %2.2f last_mood: %2.2f\n", mood, last_mood);
                    sound_mgr.fade_music_out(0.0f, level_music_fnames[5]);
                    mood_tune_timer = 15.0f;
                }
            }
        } else {
            if (strcmp(sound_mgr.get_music_stream_name(), level_music_fnames[8]) != 0) {
                printf("MED->HIGH mood: %2.2f last_mood: %2.2f\n", mood, last_mood);
                sound_mgr.fade_music_out(0.0f, level_music_fnames[8]);
                mood_tune_timer = 15.0f;
            }
        }
    }
    last_mood = mood;
}

/*
================
EntityAnimator::update

Moves the entity, and then turns it. One that has only been moved and has bounced falls over as well. At the end the callback is
called and the entity let go
================
*/
void EntityAnimator::update()
{
    Entity *entity_p;
    bool pos_finished;
    bool rot_finished;

    if (has_finished()) {
        return;
    }

    entity_p = (Entity *) object_mgr.get_object_ptr(m_object_handle);
    pos_finished = true;
    if (m_flags & HUMAN_FOLLOWS_HUMAN) {
        m_pos.update();

        Vec3 pos = m_pos.get();

        entity_p->set_pos(pos);
        pos_finished = m_pos.has_finished();
        if (m_pos.has_bounced()) {
            if (!(m_flags & HUMAN_FOLLOWS_WAYPOINT)) {
                Vec3 rot(0.0f, 0.0f, 0.0f);
                Vec3 end_rot(-90.0f, 0.0f, 0.0f);

                set_rot(rot, end_rot, 2.0f);
            }
        }
    }

    rot_finished = true;
    if (m_flags & HUMAN_FOLLOWS_WAYPOINT) {
        m_rot.update();

        Vec3 rot = m_rot.get();
        Vec3 rot_axis;
        float rot_value;

        if (rot.x != 0.0f) {
            rot_axis.x = 0.0f;
            rot_axis.y = cosf(rot.x * geom3d::PI / 180.0f);
            rot_axis.z = sinf(rot.x * geom3d::PI / 180.0f);
            rot_value = rot.x;
        } else {
            rot_axis.x = cosf(rot.y * geom3d::PI / 180.0f);
            rot_axis.y = 0.0f;
            rot_axis.z = sinf(rot.y * geom3d::PI / 180.0f);
            rot_value = 0.0f;
        }

        Matrix &matrix = entity_p->get_matrix();              // our name
        Vec3 other = rot_axis.cross(geom3d::up);

        matrix.set_x_axis(other);
        matrix.set_y_axis(geom3d::up);
        matrix.set_z_axis(rot_axis);
        matrix.do_glRotatef(rot_value, rot_axis);
        matrix.to_bobspace();
        entity_p->set_matrix(matrix);
        rot_finished = m_rot.has_finished();
    }

    if (pos_finished && rot_finished) {
        m_flags &= ~(HUMAN_FOLLOWS_OBJECT | HUMAN_FOLLOWS_HUMAN | HUMAN_FOLLOWS_WAYPOINT);
        if (m_callback) {
            (*m_callback)(this, 0);
        }
        m_object_handle = 0;
    }
}

/*
================
EntityAnimator::make_freefall

The entity goes on with its speed to the sides and falls. With bounce it jumps up again from the ground
================
*/
void EntityAnimator::make_freefall(bool bounce)
{
    Vec3 velocity = m_pos.get_velocity();

    velocity.y = 0.0f;
    m_pos.set_velocity(velocity);
    m_pos.set_acceleration(0.0f, -60.0f, 0.0f);
    make_bounce(bounce);
}

/*
================
HumanData::init
================
*/
void HumanData::init()
{
    m_flags = 0;
    m_floor = -1;
    m_first_todos_done_flags = -1;
    m_object_handle = m_effect_handle = 0;
}

/*
================
HumanData::init_follow_target

Begins to follow somebody or something, and gives up the way that the person was on
================
*/
void HumanData::init_follow_target(obj_handle target_handle)
{
    m_target_handle = target_handle;
    m_time_target_last_sensed = app_timer.get_total_time();
    m_time_target_last_updated = m_time_target_last_sensed - 1.0f;
    calc_target_dist2();

    clear_current_waypoint_and_findpath();
}

/*
================
HumanData::follow_target

Follows an object
================
*/
void HumanData::follow_target(obj_handle target_handle)
{
    m_flags &= ~HUMAN_FOLLOWS_WAYPOINT;
    m_flags |= HUMAN_FOLLOWS_OBJECT;
    init_follow_target(target_handle);
}

/*
================
HumanData::follow_target

Follows another person, or heads for the place that the other one heads for
================
*/
void HumanData::follow_target(HumanData *target_data_p, bool track_target_waypoint)
{
    m_flags |= HUMAN_FOLLOWS_HUMAN | HUMAN_FOLLOWS_WAYPOINT;
    if (!track_target_waypoint) {
        m_flags &= ~HUMAN_FOLLOWS_WAYPOINT;
    }
    init_follow_target(target_data_p->m_object_handle);
    target_data_p->m_flags |= HUMAN_IS_FOLLOWED;
    target_data_p->m_follower_handle = m_object_handle;
}

/*
================
HumanData::stop_following_target
================
*/
void HumanData::stop_following_target()
{
    Actor *actor_target_p = (Actor *) object_mgr.get_object_ptr(m_target_handle);    // our name

    if (m_flags & HUMAN_FOLLOWS_HUMAN) {
        HumanData *target_data_p = (HumanData *) actor_target_p->get_user_data_p();    // our name

        target_data_p->m_flags &= ~HUMAN_IS_FOLLOWED;
        target_data_p->m_follower_handle = 0;
    }

    m_flags &= ~(HUMAN_FOLLOWS_OBJECT | HUMAN_FOLLOWS_HUMAN | HUMAN_FOLLOWS_WAYPOINT);
    m_target_handle = 0;

    clear_current_waypoint_and_findpath();
}

/*
================
HumanData::check_following_target

Whether this person follows somebody or something
================
*/
lbool HumanData::check_following_target()
{
    return (m_flags & (HUMAN_FOLLOWS_OBJECT | HUMAN_FOLLOWS_HUMAN)) != 0;
}

/*
================
HumanData::clear_current_waypoint_and_findpath

Stops the person, who then decides anew what to do
================
*/
void HumanData::clear_current_waypoint_and_findpath()
{
    AIHuman *human_ai_p = (AIHuman *) ((Actor *) object_mgr.get_object_ptr(m_object_handle))->get_ai_p();    // our name

    human_ai_p->actor_stop_findpath();
    human_ai_p->clear_waypoint_in_use();
    human_ai_p->m_waypoint_p = human_ai_p->m_decision_p = NULL;
    human_ai_p->m_state_fp = &AIHuman::init_ai_decision;
}

/*
================
HumanData::calc_target_dist2

Works out the square of the distance to the target, seen from above
================
*/
void HumanData::calc_target_dist2()
{
    Npc *human_p = (Npc *) object_mgr.get_object_ptr(m_object_handle);    // our name
    Entity *entity_target_p = (Entity *) object_mgr.get_object_ptr(m_target_handle);    // our name

    if (entity_target_p) {
        Vec3 target_pos = entity_target_p->get_pos();
        Vec3 pos = human_p->get_pos();

        m_target_dist2 = pos.distance_xz2(target_pos);
    }
}

/*
================
HumanData::calc_target_y_dist

How much higher or lower the target is, or 99999 without one
================
*/
float HumanData::calc_target_y_dist()
{
    Npc *human_p = (Npc *) object_mgr.get_object_ptr(m_object_handle);
    Entity *entity_target_p = (Entity *) object_mgr.get_object_ptr(m_target_handle);
    float dist_y = 99999.0f;

    if (entity_target_p) {
        // BUG: ABS has no brackets round its argument, so for a lower target this is -y - y instead of the distance
        dist_y = ABS(entity_target_p->get_pos().y - human_p->get_pos().y);
    }
    return dist_y;
}

/*
================
HumanData::get_actor

The actor of this person, or NULL when there is none any more. human_ai_pp, if it isn't NULL, gets the AI
================
*/
Actor *HumanData::get_actor(AIHuman **human_ai_pp) const
{
    Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_object_handle);

    if (human_ai_pp) {
        *human_ai_pp = actor_p ? (AIHuman *) actor_p->get_ai_p() : NULL;
    }
    return actor_p;
}

/*
================
HumanData::get_ai
================
*/
AIHuman *HumanData::get_ai() const
{
    AIHuman *human_ai_p;

    get_actor(&human_ai_p);
    return human_ai_p;
}

/*
================
HumanData::is_busted

Also true for a person who isn't in the level any more
================
*/
bool HumanData::is_busted() const
{
    Actor *actor_p = get_actor(NULL);

    return !actor_p || humans[actor_p->m_panel_index].busted;
}

/*
================
is_a_witch_doing_witchy_thing
================
*/
bool is_a_witch_doing_witchy_thing(Actor *actor_p)
{
    if (actor_p) {
        if (humans[actor_p->m_panel_index].witch) {
            if (humans[actor_p->m_panel_index].witch_defend_delay > 0.0001f
                    || humans[actor_p->m_panel_index].witch_detect_count > 0.0001f
                    || humans[actor_p->m_panel_index].witch_defend_count > 0.0001f
                    || humans[actor_p->m_panel_index].witch_attack_count > 0.0001f) {
                return true;
            }
        }
    }
    return false;
}

/*
================
HumanData::is_a_witch_doing_witchy_thing
================
*/
bool HumanData::is_a_witch_doing_witchy_thing() const
{
    return ::is_a_witch_doing_witchy_thing(get_actor(NULL));
}

/*
================
stop_current_cando

The person leaves everything, also a talk, and decides anew what to do
================
*/
void stop_current_cando(AIHuman *human_ai_p)
{
    human_ai_p->do_cando(cando_null);
    human_ai_p->actor_stop_findpath();
    human_ai_p->clear_waypoint_in_use();
    human_ai_p->m_waypoint_p = human_ai_p->m_decision_p = NULL;
    human_ai_p->m_cando_uninterruptable = 0;
    cando_reset_speech(human_ai_p->get_parent_actor(), 0);
    human_ai_p->m_state_fp = &AIHuman::init_ai_decision;
}

/*
================
start_new_cando

The person leaves everything and does this
================
*/
void start_new_cando(AIHuman *human_ai_p, can_dos_s *cando_p)
{
    stop_current_cando(human_ai_p);

    human_ai_p->m_state_fp = &AIHuman::init_cando;
    human_ai_p->do_cando(cando_p);
}

/*
================
HumanData::human_ai_callback_proxy

Called for every person of the kind that has a HumanData: notes the room, makes the ones who follow somebody go after them, and lets
an uninterruptable one decide anew who has nothing left to do
================
*/
void HumanData::human_ai_callback_proxy(BaseAI *base_ai_p, AICallbackData ai_callback_data)
{
    AIHuman *human_ai_p = (AIHuman *) base_ai_p;
    Actor *const actor_p = human_ai_p->get_parent_actor();    // our name
    HumanData *human_data_p = (HumanData *) actor_p->get_user_data_p();

    human_data_p->m_last_floor = human_data_p->m_floor;
    human_data_p->m_last_room = human_data_p->m_room;

    FindpathStatus *findpath_p = actor_p->get_findpath_p();   // our name

    if (findpath_p) {
        int floor = findpath_p->get_face_on_floor();
        int room = findpath_p->get_face_on_room();

        if (floor != human_data_p->m_floor || room != human_data_p->m_room) {
            human_data_p->m_floor = floor;
            human_data_p->m_room = room;
            if (human_data_p->m_last_floor == -1) {
                human_data_p->m_last_floor = floor;
                human_data_p->m_last_room = room;
            }
        }
    }

    if (human_data_p->is_a_witch_doing_witchy_thing() || humans[human_data_p->get_actor(NULL)->m_panel_index].busted) {
        if (human_data_p->m_flags & (HUMAN_FOLLOWS_OBJECT | HUMAN_FOLLOWS_HUMAN)) {
            human_ai_p->actor_stop_findpath();
        }
    } else if (human_data_p->m_flags & (HUMAN_FOLLOWS_OBJECT | HUMAN_FOLLOWS_HUMAN)) {
        Entity *entity_target_p = (Entity *) object_mgr.get_object_ptr(human_data_p->m_target_handle);
        Actor *actor_target_p;
        HumanData *target_data_p;

        if (human_data_p->m_flags & HUMAN_FOLLOWS_HUMAN) {
            actor_target_p = (Actor *) object_mgr.get_object_ptr(human_data_p->m_target_handle);
            target_data_p = (HumanData *) actor_target_p->get_user_data_p();
        }

        if (app_timer.get_total_time() - human_data_p->m_time_target_last_updated >= 1.0f) {
            Vec4 target_pos;
            ai_waypoint_s *target_ai_waypoint_p = NULL;

            if (human_data_p->m_flags & HUMAN_FOLLOWS_WAYPOINT) {
                if (human_data_p->m_flags & HUMAN_FOLLOWS_HUMAN) {
                    target_ai_waypoint_p = actor_target_p->get_ai_p()->m_waypoint_p;
                }
            }

            if (target_ai_waypoint_p) {
                target_pos.x = target_ai_waypoint_p->point_x;
                target_pos.y = target_ai_waypoint_p->point_y;
                target_pos.z = target_ai_waypoint_p->point_z;
            } else {
                target_pos.x = entity_target_p->get_pos().x;

                Vec3 ghost_pos = entity_target_p->get_pos();    // never read
                Vec4 pos1 = entity_target_p->get_pos();
                Vec4 pos2 = pos1;
                Vec4 intersection;

                pos1.y += 100.0f;
                pos2.y -= 100.0f;

                FindpathStatus *findpath_p = actor_p->get_findpath_p();    // our name

                if (findpath_p) {
                    FpFace *fp_face_p = findpath_p->find_findpath_face_below_points_i(pos1, pos2, &intersection);

                    if (fp_face_p) {
                        zone_polygon_s *zone_poly_p = fp_face_p->zone_poly_p;

                        if (zone_poly_p) {
                            target_pos.y = zone_poly_p->centroid.y;
                        }
                    }
                }
                target_pos.z = entity_target_p->get_pos().z;
            }
            target_pos.w = 1.0f;
            human_ai_p->actor_set_waypoint_target(target_pos, 25.0f);
            human_ai_p->m_state_fp = &AIHuman::init_move_to_target;
            human_data_p->m_time_target_last_updated = app_timer.get_total_time();
        }

        if (human_data_p->m_flags & HUMAN_FOLLOWS_HUMAN) {
            if (human_data_p->is_in_same_sector(target_data_p)) {
                human_data_p->m_time_target_last_sensed = app_timer.get_total_time();
            }
        }
        human_data_p->calc_target_dist2();
    }

    if (human_ai_p->m_cando_uninterruptable) {
        if (!human_ai_p->m_waypoint_p && !human_ai_p->m_cando_p && !human_ai_p->m_decision_p) {
            human_ai_p->m_cando_uninterruptable = 0;
            human_ai_p->actor_stop_findpath();
            human_ai_p->clear_waypoint_in_use();
            human_ai_p->m_state_fp = &AIHuman::init_ai_decision;
        }
    }
}

/*
================
__create_humans

Makes the people of an array of HumanData, or of a class derived from it: element_size is its size
================
*/
void __create_humans(HumanData *human_data_p, int num_elements, int element_size,
        void (*init_callback_p)(Npc *, HumanData *), void (*ai_callback_p)(BaseAI *, AICallbackData))
{
    for (int i = 0; i < num_elements; i++, human_data_p = (HumanData *) ((char *) human_data_p + element_size)) {
        create_human(human_data_p, init_callback_p, ai_callback_p);
    }
}

/*
================
create_human

Puts a person into the level and into the panel. init_callback_p, if any, is called at the end, and ai_callback_p in every frame
================
*/
void create_human(HumanData *human_data_p, void (*init_callback_p)(Npc *, HumanData *),
        void (*ai_callback_p)(BaseAI *, AICallbackData))
{
    human_s *human_s_p;
    Npc *human_p;

    human_data_p->init();
    load_char_anim_bank(human_data_p->m_model_name_p);

    human_s_p = &add_human_to_panel_array(human_data_p->m_human_s, true);
    human_s_p->health = human_data_p->m_health * 10.0f;
    human_s_p->resistance = human_data_p->m_resistance * 10.0f;
    human_s_p->bored = 2147483648.0f;
    human_s_p->bored_factor = 2147483648.0f;
    human_s_p->toilet = 1;
    human_s_p->hungry = 2147483648.0f;
    if (human_data_p->m_thought_bubble_id_p) {
        human_s_p->thought_bubble_id = *human_data_p->m_thought_bubble_id_p;
    }
    strcpy(human_s_p->thought_bubble_glow_item, human_data_p->m_thought_bubble_glow_item);

    human_p = new Npc;
    human_p->set_name(human_data_p->m_human_s.icon_name);
    object_mgr.add_object(human_p);
    human_p->init(human_data_p->m_model_name_p, human_data_p->m_pos, 1, human_data_p->m_width, "Human", 1, human_data_p->m_human_s.icon_name);
    human_s_p->npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_first_table(human_data_p->m_first_todos_p, human_data_p->m_num_first_todos);
    human_p->set_like_todo_table(human_data_p->m_like_todos_p, human_data_p->m_num_like_todos);
    if (ai_callback_p) {
        human_p->get_ai_p()->set_ai_callback(ai_callback_p);
    }
    human_p->set_user_data_p(human_data_p);
    human_data_p->m_object_handle = human_p->get_handle();
    if (init_callback_p) {
        (*init_callback_p)(human_p, human_data_p);
    }
}

/*
================
move_to_cando

Sends a person to the place of a task. With dont_interrupt nothing can hold them up
================
*/
void move_to_cando(Npc *human_p, ai_waypoint_s *cando_ai_waypoint_p, bool dont_interrupt)
{
    ai_waypoint_s *ai_waypoint_p = &humans[human_p->m_panel_index].ai_waypoint;
    AIHuman *ai_p;                                            // our name

    ai_waypoint_p->point_x = cando_ai_waypoint_p->point_x;
    ai_waypoint_p->point_y = cando_ai_waypoint_p->point_y;
    ai_waypoint_p->point_z = cando_ai_waypoint_p->point_z;
    ai_waypoint_p->point_w = 1.0f;

    ai_p = (AIHuman *) human_p->get_ai_p();
    ai_p->m_cando_uninterruptable = dont_interrupt;
    ai_p->set_waypoint_p(ai_waypoint_p);
    ai_p->m_decision_p = ai_waypoint_p;
}

/*
================
create_trapped_ghost

Makes a ghost that somebody holds prisoner. It belongs to ghosts[ghost_num], and glows
================
*/
Npc *create_trapped_ghost(int ghost_num, const Vec3 &pos)
{
    Npc *ghost_p;
    DynamicLight *light_p;

    ghost_p = new Npc;
    ghost_p->set_name(ghosts[ghost_num].name);
    object_mgr.add_object(ghost_p);
    ghost_p->init(ghosts[ghost_num].name, pos, 1, 8.0f, NULL, 1, NULL);
    ghosts[ghost_num].npc_handle = ghost_p->get_handle();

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
    ghost_p->set_fade(0.0f);
    ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);
    return ghost_p;
}

/*
================
release_trapped_ghost

The trapped ghost becomes one of the player's, at the same place
================
*/
void release_trapped_ghost(int ghost_num, bool jump)
{
    ghost_s *ghost_s_p = &ghosts[ghost_num];

    if (ghost_s_p->npc_handle) {
        Npc *ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[ghost_num].npc_handle);    // our name
        Vec4 ghost_pos = ghost_p->get_pos();
        Vec3 ghost_dir = ghost_p->get_dir();

        object_mgr.remove_object(ghost_s_p->npc_handle, __FILE__, 1976, 0);
        ghost_s_p->npc_handle = 0;

        ghost_pos.y += ghost_s_p->dangle_y_offset;
        add_ghost(ghost_pos, jump);

        ghost_p = (Npc *) object_mgr.get_object_ptr(ghost_s_p->npc_handle);
        ghost_p->set_dir(ghost_dir);
    }
}

/*
================
need_to_play_task_speech

Whether the speech about this task of the level has to be played now. True only once for each task
================
*/
bool need_to_play_task_speech(int task_flag, bool (*cond)())
{
    if (!cond || (*cond)()) {
        if ((level_task & task_flag) && !(played_level_task_speech & task_flag)) {
            played_level_task_speech |= task_flag;
            return true;
        }
    }
    return false;
}

/*
================
find_cando_in_room

A place in the room where this can be done, or NULL. With must_not_be_in_use only one that nobody uses
================
*/
ai_waypoint_s *find_cando_in_room(can_dos_e cando, Room *room_p, lbool must_not_be_in_use)
{
    ai_waypoint_s *ai_waypoint_p = room_p->ai_waypoint_p;

    for (int i = 0; i < room_p->num_things_todo; i++, ai_waypoint_p++) {
        if (ai_waypoint_p->anim_info == cando) {
            if (!must_not_be_in_use || !ai_waypoint_p->in_use_by) {
                return ai_waypoint_p;
            }
        }
    }
    return NULL;
}

/*
================
find_object_in_room

The object of this name, or NULL
================
*/
GeometryObject *find_object_in_room(const char *object_name_p, Room *room_p)
{
    GeometryObject *geom_obj_p = room_p->sector_p->m_objects_p;

    for (int i = 0; i < room_p->sector_p->m_num_objects; i++, geom_obj_p++) {
        if (strcmp(geom_obj_p->m_name, object_name_p) == 0) {
            return geom_obj_p;
        }
    }
    return NULL;
}

/*
================
find_cando_in_room
================
*/
ai_waypoint_s *find_cando_in_room(can_dos_e cando, int floor, int room, lbool must_not_be_in_use)
{
    return find_cando_in_room(cando, &current_scene_p->floors_p[floor].rooms_p[room], must_not_be_in_use);
}

/*
================
find_object_in_room
================
*/
GeometryObject *find_object_in_room(const char *object_name_p, int floor, int room)
{
    return find_object_in_room(object_name_p, &current_scene_p->floors_p[floor].rooms_p[room]);
}

/*
================
cut_camera_to_entity

Cuts to a camera that looks at somebody or something. Without a time it stays until it is taken away
================
*/
void cut_camera_to_entity(Entity *entity_p, int time_in_seconds, bool target_actors_head)
{
    if (camera_mgr.get_cut_scene_camera_p()) {
        camera_mgr.remove_cutscene_camera();
    }

    Target from;
    Target to;
    int flags = 0;
    float cut_time = 0.0f;

    if (time_in_seconds == 0) {
        if (g_cut_camera_skippable) {
            flags |= CSC_SKIPPABLE;
        }
    } else {
        flags |= CSC_TIMED;
        if (g_cut_camera_skippable) {
            flags |= CSC_SKIPPABLE;
        }
        cut_time = time_in_seconds * 60.0f;
    }

    if (target_actors_head) {
        Actor *actor_p = (Actor *) entity_p;                  // our name

        to.set(actor_p, actor_p->find_limb("MDL-jnt-HEADBONE"), 50.0f);
    } else {
        to.set(entity_p, NULL);
    }

    Vec4 from_pos = to.get_pos();

    from_pos += g_cut_camera_offset;
    from.set(from_pos, 50.0f);
    flags |= CSC_FADES;
    camera_mgr.create_cutscene_camera(from, to, -1, 0.5f, flags);
    if (flags & CSC_TIMED) {
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(cut_time);
    }
}

/*
================
start_cut_camera

Asks for a cut to somebody or something after start_delay. The camera stands at offset_p from it
================
*/
void start_cut_camera(obj_handle entity_handle, Vec4 *offset_p, float start_delay, float end_delay,
        bool target_actors_head)
{
    stop_cut_camera();
    camera_mgr.remove_cutscene_camera();
    g_cut_camera_stored_time = app_timer.get_total_time();
    game.objective()->m_entity_animator_waiting_for_cut_camera_to_begin = true;
    g_cut_camera_target_handle = entity_handle;
    if (offset_p) {
        g_cut_camera_offset = *offset_p;
    } else {
        g_cut_camera_offset.set(0.0f, 0.0f, 0.0f, 1.0f);
    }
    g_cut_camera_target_actors_head = target_actors_head;
    g_cut_camera_time = 0.0f;
    g_cut_camera_start_delay = start_delay;
    g_cut_camera_end_delay = end_delay;
    g_cut_camera_skippable = false;
}

/*
================
start_cut_camera

The same at once, for a time
================
*/
void start_cut_camera(obj_handle entity_handle, float time_in_seconds, Vec4 *offset_p, bool target_actors_head)
{
    start_cut_camera(entity_handle, offset_p, 0.0f, 0.0f, target_actors_head);
    g_cut_camera_time = time_in_seconds;
}

/*
================
stop_cut_camera

The cut camera ends after its end delay
================
*/
void stop_cut_camera()
{
    g_cut_camera_stored_time = app_timer.get_total_time();
    g_cut_camera_target_handle = 0;
    if (camera_mgr.get_cut_scene_camera_p()) {
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(g_cut_camera_end_delay * 60.0f);
    }
    game.objective()->m_entity_animator_waiting_for_cut_camera_to_begin = false;
}

/*
================
set_cut_camera_skippable
================
*/
void set_cut_camera_skippable(bool skippable)
{
    g_cut_camera_skippable = skippable;
}

/*
================
is_cut_camera_finished
================
*/
bool is_cut_camera_finished()
{
    if (!g_cut_camera_target_handle) {
        if (!camera_mgr.get_cut_scene_camera_p()) {
            return true;
        }
    }
    return false;
}

/*
================
is_cut_camera_in_end_pause
================
*/
bool is_cut_camera_in_end_pause()
{
    if (!g_cut_camera_target_handle) {
        if (camera_mgr.get_cut_scene_camera_p()) {
            return g_cut_camera_stored_time != 0.0f && g_cut_camera_end_delay != 0.0f;
        }
        return true;
    }
    return false;
}

/*
================
cutscene_camera_finished_early
================
*/
void cutscene_camera_finished_early()
{
    game.objective()->set_finished_early(true);
}
