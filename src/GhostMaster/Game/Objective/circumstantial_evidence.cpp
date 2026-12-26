// circumstantial_evidence.cpp -- the objective of the level Circumstantial Evidence: a book, a witch and two tapes in the cellar of a cabin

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
#include "Target.h"
#include "BaseAI.h"
#include "MiniFindpath.h"
#include "LevelData.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "Animator.h"
#include "Objective.h"

lbool ce_bed_free = 0;
lbool ce_book_is_there = 0;
int ce_num_students_at_trap_door = 0;
int ce_radius = 100;
lbool ce_tape_playing = 0;
int ce_intro_cams = 0;
lbool ce_bgndsfx_flag = 0;

Vec4 boh_from(243.6f, -41.5f, 452.7f, 1.0f);
Vec4 boh_to(198.8f, -41.5f, 452.7f, 1.0f);
Vec4 boh_lookat(-493.4f, -55.4f, 285.3f, 1.0f);

Vec4 fr_from(177.6f, -159.5f, 127.4f, 1.0f);
Vec4 fr_to(225.2f, -159.5f, 26.6f, 1.0f);
Vec4 fr_lookat(-150.8f, -143.3f, 14.8f, 1.0f);

Vec4 ce_sfx_pos1(698.3f, -40.2f, -746.4f, 1.0f);
Vec4 ce_sfx_pos2(300.0f, 0.0f, 0.0f, 1.0f);
Vec4 ce_sfx_pos3(-300.0f, 0.0f, 0.0f, 1.0f);
Vec4 ce_sfx_pos4(-698.3f, -40.2f, -746.4f, 1.0f);

float ce_sleep_times[12];
int ce_students_at_trap_door[12];
float ce_students_wait_count[12];
float ce_students_wait[12];
obj_handle ce_obj_handle;
Actor *ce_actors[12];

/*
================
ObjectiveCircumstantialEvidence::ObjectiveCircumstantialEvidence
================
*/
ObjectiveCircumstantialEvidence::ObjectiveCircumstantialEvidence()
{
    ce_intro_cams = 0;
    set_game_cams(0);
    invulnerable_flags = 0;
    played_level_task_speech = 0;
    level_task = 1;
    ce_radius = 125;

    m_had_time_warning = 0;
    m_last_level_task = 1;
    m_current_task_idx = 0;
    m_tasks_complete = 0;
    m_num_runaway_students = 0;
    m_last_num_runaway_students = 0;

    ce_book_is_there = 0;
    ce_obj_handle = 0;

    m_obj.moving = 0;
    m_obj.moved = 0;
    m_obj.room = 5;
    m_obj.floor = 1;
    m_obj.landing_pos = Vec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_obj.handle = 0;
    m_obj.anim_info = CANDO_LAND_POINT;
    sprintf(m_obj.obj_name, "%s", "LOD0_12O_R5_BOOK10");
    sprintf(m_obj.name, "%s", "circumstantial_book");

    m_witch_asleep = 0;
    m_witch_fled = 0;
    m_all_students_slept = 0;
    m_num_students_had_sleep = 0;

    ce_bed_free = 1;
    set_trap_door_info();

    m_wake_witch = 0;
    m_wake_witch_timer = 0.0f;
    m_all_at_trap_door = 0;
    m_num_at_trap_door = 0;
    ce_num_students_at_trap_door = 0;

    m_doors_open = 0;
    m_movement_counter = 0;
    m_rotate = 0.0f;

    ce_tape_playing = 0;
    m_paper_moving = 0;

    set_door_angle(0);
    set_door_handle(0);

    m_left_tape = 0;
    m_right_tape = 0;

    ce_bgndsfx_flag = 0;
    StartBackgroundSFX();
}

/*
================
ObjectiveCircumstantialEvidence::~ObjectiveCircumstantialEvidence
================
*/
ObjectiveCircumstantialEvidence::~ObjectiveCircumstantialEvidence()
{
}

/*
================
ObjectiveCircumstantialEvidence::StartBackgroundSFX

The sounds of the night at two places outside, unless they are playing already
================
*/
void ObjectiveCircumstantialEvidence::StartBackgroundSFX()
{
    if (!ce_bgndsfx_flag) {
        sound_mgr.play_sfx(SFX_CE_NIGHT, 1.0f, true, ce_sfx_pos1);
        sound_mgr.play_sfx(SFX_CE_NIGHT, 1.0f, true, ce_sfx_pos4);
        ce_bgndsfx_flag = 1;
    }
}

/*
================
ObjectiveCircumstantialEvidence::IntroCameras

Shows the level before the game begins, one camera after the other. Returns 0 when that is over
================
*/
lbool ObjectiveCircumstantialEvidence::IntroCameras()
{
    if (get_finished_early()) {
        if (ce_intro_cams < 3) {
            ce_intro_cams = 3;
        }
        set_finished_early(0);
    }

    switch (ce_intro_cams) {
    case 0: {
        play_speech("hc_ce_intro", 0);
        Vec4 from(698.3f, -40.2f, -746.4f, 1.0f);
        Vec4 to(698.3f, -41.594f, -580.837f, 1.0f);
        Vec4 lookat(24.7f, -10.88f, -67.4f, 1.0f);

        if (play_cut_cam(from, to, lookat, 2, 0.5f, 0.3f, 510.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
            camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
        }
        ce_intro_cams++;
        break;
    }

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            if (play_cut_cam(boh_from, boh_to, boh_lookat, 2, 0.5f, 0.08f, 510.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            ce_intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(156.0f, -161.0f, 124.6f, 1.0f);
            Vec4 lookat(183.8f, -182.0f, -111.0f, 1.0f);

            if (play_cut_cam(from, lookat, 0, 0.5f, 0.2f, 510.0f, CSC_TIMED | CSC_SKIPPABLE | CSC_FADES)) {
                camera_mgr.get_cut_scene_camera_p()->Finished_Early_Callback = cutscene_camera_finished_early;
            }
            ce_intro_cams++;
        }
        break;

    case 3:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            play_speech("hc_ce_task_01", 0);
            played_level_task_speech |= 1;
            Vec4 from(222.3f, 12.8f, 273.8f, 1.0f);
            Vec4 lookat(156.8f, -6.81f, 228.6f, 1.0f);

            play_cut_cam(from, lookat, 1, 0.5f, 0.08f, 510.0f, CSC_TIMED);
            ce_intro_cams++;
        }
        break;

    case 4:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            ScreenFadeObject *screen_fade_p = new ScreenFadeObject;
            screen_fade_p->set_name("ScreenFade");
            object_mgr.add_object(screen_fade_p);
            screen_fade_p->init(0.5f, 1.0f, 0.0f, 0, 0, 0, 1);
            level_task = 1;
            ce_intro_cams++;
        }
        break;

    default:
        return 0;
    }
    return 1;
}

/*
================
ObjectiveCircumstantialEvidence::GameCameras

Shows what the player has just brought about; set_game_cams() chooses what. Returns 0 when there is nothing to show
================
*/
lbool ObjectiveCircumstantialEvidence::GameCameras()
{
    CutsceneCamera *camera_p = camera_mgr.get_cut_scene_camera_p();

    if (!camera_p) {
        invulnerable_flags = 0;
    }

    switch (get_game_cams()) {
    case 1:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 book_from(222.3f, 12.8f, 273.8f, 1.0f);
                Vec4 book_lookat = m_obj.landing_pos;

                play_cut_cam(book_from, book_lookat, 1, 0.5f, 0.1f, 240.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1: {
                Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[ce_actors[8]->m_panel_index].npc_handle);    // our name
                Target from;
                Target to;
                Vec4 pos = actor_p->get_pos();

                pos.y += 200.0f;
                from.set(pos, 800.0f);
                to.set(actor_p, actor_p->find_limb("MDL-jnt-HEADBONE"), 50.0f);
                camera_mgr.create_cutscene_camera(from, to, 0, 0.0f, CSC_TIMED);
                camera_mgr.get_cut_scene_camera_p()->set_die_timer(480.0f);
                set_game_cams_level(2);
                break;
            }

            case 2: {
                Vec4 from(-27.2f, 0.7f, -54.7f, 1.0f);
                Vec4 to(-91.6f, -0.7f, -54.7f, 1.0f);
                Vec4 lookat(-108.2f, 16.2f, -237.9f, 1.0f);

                play_cut_cam(from, to, lookat, 1, 0.5f, 0.1f, 480.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
            }
        }
        break;

    case 2:
        if (!camera_p) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[ce_actors[8]->m_panel_index].npc_handle);    // our name
            Target from;
            Target to;
            Vec4 pos = actor_p->get_pos();

            from.set(pos, 750.0f);
            to.set(actor_p, actor_p->find_limb("MDL-jnt-HEADBONE"), 50.0f);
            camera_mgr.create_cutscene_camera(from, to, 0, 0.0f, CSC_TIMED);
            camera_mgr.get_cut_scene_camera_p()->set_die_timer(360.0f);
            set_game_cams(0);
        }
        break;

    case 3:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0:
                set_game_cams_level(1);
                break;

            case 1:
                play_cut_cam(boh_from, boh_to, boh_lookat, 2, 0.5f, 0.08f, 510.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 4:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(192.8f, -40.9f, 586.7f, 1.0f);
                Vec4 to(19.7f, 0.0f, 587.2f, 1.0f);
                Vec4 lookat(-51.6f, -50.3f, 42.6f, 1.0f);

                play_cut_cam(from, to, lookat, 2, 0.5f, 0.1f, 480.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1: {
                Vec4 from(70.2f, -154.6f, 277.4f, 1.0f);
                Vec4 to(224.3f, -154.6f, 277.4f, 1.0f);
                Vec4 lookat(-134.3f, -139.2f, -178.7f, 1.0f);

                play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 480.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
            }
        }
        break;

    case 5:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(224.3f, -154.6f, 99.9f, 1.0f);
                Vec4 to(224.3f, -154.6f, -40.2f, 1.0f);
                Vec4 lookat(183.8f, -171.7f, -111.0f, 1.0f);

                play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 480.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1:
                play_cut_cam(fr_from, fr_to, fr_lookat, 0, 0.5f, 0.1f, 480.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 6:
        if (!camera_p) {
            switch (get_game_cams_level()) {
            case 0: {
                Vec4 from(54.9f, -52.1f, -5.6f, 1.0f);
                Vec4 to(54.9f, -52.1f, 62.6f, 1.0f);
                Vec4 lookat(-150.8f, -143.3f, 14.8f, 1.0f);

                play_cut_cam(from, to, lookat, 0, 0.5f, 0.1f, 480.0f, CSC_TIMED);
                set_game_cams_level(1);
                break;
            }

            case 1:
                play_cut_cam(fr_from, fr_to, fr_lookat, 0, 0.5f, 0.1f, 480.0f, CSC_TIMED);
                set_game_cams(0);
                break;
            }
        }
        break;

    case 7:
        if (!camera_p) {
            Vec4 from(-27.2f, 0.7f, -54.7f, 1.0f);
            Vec4 to(-91.6f, -0.7f, -54.7f, 1.0f);
            Vec4 lookat(-108.2f, 16.2f, -237.9f, 1.0f);

            play_cut_cam(from, to, lookat, 1, 0.5f, 0.1f, 480.0f, CSC_TIMED);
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
ObjectiveCircumstantialEvidence::set_trap_door_info

Makes objects that can be turned of the two halves of the trap door
================
*/
void ObjectiveCircumstantialEvidence::set_trap_door_info()
{
    int i;
    int j;

    m_left_top_td_handle = 0;
    m_right_top_td_handle = 0;

    for (i = 0; i < g_scene_graph.m_num_sectors; i++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[i];

        for (j = 0; j < sector_p->m_num_objects; j++) {
            GeometryObject &object = sector_p->m_objects_p[j];

            if (strcmp(object.m_name, "LOD0_12O_TRAPD01") == 0) {
                GeomObj *go_p;
                Vec3 pos = object.m_centre;

                pos.x -= 20.0f;

                go_p = new GeomObj;
                go_p->set_name("Left_Trap_door");
                object_mgr.add_object(go_p);
                go_p->init(pos, object.m_name);

                object.m_flags &= ~GEOM_HIDDEN;

                Vec4 pivot(0.0f, 0.0f, 0.0f, 0.0f);

                pivot += go_p->get_pos();
                go_p->set_pivot(pivot);

                m_left_top_td_handle = go_p->get_handle();
            } else if (strcmp(object.m_name, "LOD0_12O_TRAPD02") == 0) {
                GeomObj *go_p;
                Vec3 pos = object.m_centre;

                pos.x += 16.0f;

                go_p = new GeomObj;
                go_p->set_name("Right_Trap_door");
                object_mgr.add_object(go_p);
                go_p->init(pos, object.m_name);

                object.m_flags &= ~GEOM_HIDDEN;

                Vec4 pivot(0.0f, 0.0f, 0.0f, 0.0f);

                pivot += go_p->get_pos();
                go_p->set_pivot(pivot);

                m_right_top_td_handle = go_p->get_handle();
            }
        }
    }
}

/*
================
ObjectiveCircumstantialEvidence::check_kinesis

Waits until the player uses Kinesis in the room of an object. Then the object moves to the place that the level has for it.
Returns 1 once it is there
================
*/
lbool ObjectiveCircumstantialEvidence::check_kinesis(ObjectiveCircumstantialEvidence::ce_kobj_t *ko)
{
    if (!ko->moved) {
        if (ko->moving) {
            Entity *obj_entity_p = (Entity *) object_mgr.get_object_ptr(ko->handle);
            Vec3 obj_pos = obj_entity_p->get_pos();
            Vec3 dir = ko->landing_pos - Vec4(obj_pos);

            obj_pos += dir * 0.01f;
            obj_entity_p->set_pos(obj_pos);

            if (obj_entity_p->get_pos().distance(Vec3(ko->landing_pos)) < 1.0f) {
                Vec3 pos = ko->landing_pos;
                obj_entity_p->set_pos(pos);
                ko->moved = 1;
            }
        } else if (is_power_going_off_in_room(POWER_KINESIS, ko->floor, ko->room)) {
            Sector *sector_p;
            Room *room_p = &current_scene_p->floors_p[ko->floor].rooms_p[ko->room];

            for (int i = 0; i < room_p->num_things_todo; i++) {
                if (room_p->ai_waypoint_p[i].anim_info == ko->anim_info) {
                    sector_p = room_p->sector_p;
                    ko->landing_pos.x = room_p->ai_waypoint_p[i].point_x;
                    ko->landing_pos.y = room_p->ai_waypoint_p[i].point_y;
                    ko->landing_pos.z = room_p->ai_waypoint_p[i].point_z;
                    ko->landing_pos.w = room_p->ai_waypoint_p[i].point_w;
                    break;
                }
            }

            for (int i = 0; i < sector_p->m_num_objects; i++) {
                GeometryObject &object = sector_p->m_objects_p[i];    // our name

                if (strcmp(object.m_name, ko->obj_name) == 0) {
                    GeomObj *go_p;
                    Vec3 pos = object.m_centre;

                    go_p = new GeomObj;
                    go_p->set_name(ko->name);
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);

                    ko->handle = go_p->get_handle();
                    ce_obj_handle = ko->handle;
                    break;
                }
            }
            ko->moving = 1;
        }
    }
    return ko->moved;
}

/*
================
ObjectiveCircumstantialEvidence::wake_the_witch

Empty in the release
================
*/
void ObjectiveCircumstantialEvidence::wake_the_witch()
{
}

/*
================
ObjectiveCircumstantialEvidence::check_witch

The third task is done when the witch, Jennie, has fled
================
*/
void ObjectiveCircumstantialEvidence::check_witch()
{
    if (!m_witch_fled && !m_witch_asleep) {
        if (ce_actors[8]) {
            if (humans[ce_actors[8]->m_panel_index].busted) {
                m_witch_fled = 1;
                if (!(level_task & 8)) {
                    level_task |= 8;
                }
            }
        }
    }
}

/*
================
ObjectiveCircumstantialEvidence::init_sleeping_students
================
*/
void ObjectiveCircumstantialEvidence::init_sleeping_students()
{
    for (int cnt = 0; cnt < 8; cnt++) {
        ce_sleep_times[cnt] = 0.0f;
    }
}

/*
================
ObjectiveCircumstantialEvidence::check_sleeping_students

The second task is done when four students sleep. From then on they sleep on
================
*/
void ObjectiveCircumstantialEvidence::check_sleeping_students()
{
    int cnt;

    m_num_students_had_sleep = 0;

    for (cnt = 0; cnt < 8; cnt++) {
        if (ce_actors[cnt] && !humans[ce_actors[cnt]->m_panel_index].busted && humans[ce_actors[cnt]->m_panel_index].display_sleep > 0.00001f) {
            m_num_students_had_sleep++;
        }
    }

    if (!ce_bed_free) {
        char speech_name[32];

        sprintf(speech_name, "hc_ce_nobed");
        play_speech(speech_name, 0);
        ce_bed_free = 1;
    }

    if (m_num_students_had_sleep == 4) {
        for (cnt = 0; cnt < 8; cnt++) {
            if (ce_actors[cnt]) {
                if (!humans[ce_actors[cnt]->m_panel_index].busted && humans[ce_actors[cnt]->m_panel_index].display_sleep > 0.0f) {
                    ce_actors[cnt]->get_ai_p()->start_sleep_timer(99999.0f);
                }
            }
        }
        level_task |= 4;
    }
}

/*
================
ObjectiveCircumstantialEvidence::init_trap_door

Nobody stands at the trap door yet
================
*/
void ObjectiveCircumstantialEvidence::init_trap_door()
{
    for (int cnt = 0; cnt < 8; cnt++) {
        ce_students_at_trap_door[cnt] = 0;
        ce_students_wait_count[cnt] = -1.0f;
        ce_students_wait[cnt] = 300.0f;
    }

    ce_radius = 125;
}

/*
================
ObjectiveCircumstantialEvidence::get_tapes

Makes objects that can be turned of the two reels of the tape machine. Returns whether there is one
================
*/
lbool ObjectiveCircumstantialEvidence::get_tapes()
{
    for (int i = 0; i < g_scene_graph.m_num_sectors; i++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[i];

        for (int j = 0; j < sector_p->m_num_objects; j++) {
            GeometryObject &object = sector_p->m_objects_p[j];

            if (strcmp(object.m_name, "LOD0_00O_R1_TAPE1_ALP") == 0) {
                if (!m_left_tape) {
                    GeomObj *go_p;
                    Vec3 pos = object.m_centre;

                    go_p = new GeomObj;
                    go_p->set_name("Left_Tape");
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);
                    m_left_tape = go_p->get_handle();
                }
            } else if (strcmp(object.m_name, "LOD0_00O_R1_TAPE2_ALP") == 0) {
                if (!m_right_tape) {
                    GeomObj *go_p;
                    Vec3 pos = object.m_centre;

                    go_p = new GeomObj;
                    go_p->set_name("Right_Tape");
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);
                    m_right_tape = go_p->get_handle();
                }
            }
        }
    }
    if (!m_left_tape && !m_right_tape) {
        return 0;
    }
    return 1;
}

/*
================
ObjectiveCircumstantialEvidence::rotate_tapes

Turns both reels a little further
================
*/
void ObjectiveCircumstantialEvidence::rotate_tapes()
{
    GeomObj *left_tape_p;                               // our name
    GeomObj *right_tape_p;

    left_tape_p = (GeomObj *) object_mgr.get_object_ptr(m_left_tape);
    right_tape_p = (GeomObj *) object_mgr.get_object_ptr(m_right_tape);

    if (left_tape_p) {
        Matrix temp_matrix = left_tape_p->get_matrix();

        temp_matrix.do_glRotatef(-2.0f, Vec3(1.0f, 0.0f, 0.0f));
        left_tape_p->set_matrix(temp_matrix);
    }

    if (right_tape_p) {
        Matrix temp_matrix = right_tape_p->get_matrix();

        temp_matrix.do_glRotatef(-2.0f, Vec3(1.0f, 0.0f, 0.0f));
        right_tape_p->set_matrix(temp_matrix);
    }
}

/*
================
ObjectiveCircumstantialEvidence::check_for_play_tapes

Sparks in the room of the tape machine start it. The first time a sheet of paper falls off it, too
================
*/
void ObjectiveCircumstantialEvidence::check_for_play_tapes()
{
    if (is_power_going_off_in_room(POWER_SPARKS, 0, 1)) {
        if (!m_paper_moving) {
            GeometryObject *object_p;

            m_paper_moving = 1;
            object_p = find_object_in_room("LOD0_00O_R0_PAPER", 0, 1);

            if (object_p) {
                GeomObj *go_p;
                Vec3 pos = object_p->m_centre;

                go_p = new GeomObj;
                go_p->set_name("Paper");
                object_mgr.add_object(go_p);

                if (go_p->init(pos, object_p->m_name)) {
                    ai_waypoint_s *ai_waypoint_p = find_cando_in_room(CANDO_KEY_FLOOR, 0, 1, 0);

                    if (ai_waypoint_p) {
                        m_entity_animator.set_entity(go_p->get_handle());
                        m_entity_animator.set_end_pos(ai_waypoint_p->point_x, ai_waypoint_p->point_y, ai_waypoint_p->point_z, 2.0f);
                        m_entity_animator.make_freefall(false);
                    }
                }
            }
        }

        if (!m_left_tape && !m_right_tape) {
            ce_tape_playing = get_tapes();
        }
    }
}

/*
================
ObjectiveCircumstantialEvidence::check_play_tapes_task_done

The sixth task is done when four students stand at the tape machine
================
*/
void ObjectiveCircumstantialEvidence::check_play_tapes_task_done()
{
    int m_num_at_tape_machine = 0;

    for (int cnt = 0; cnt < 8; cnt++) {
        if (ce_actors[cnt] && ce_actors[cnt]->m_at_target) {
            m_num_at_tape_machine++;
        }
    }

    if (m_num_at_tape_machine == 4) {
        for (int cnt = 0; cnt < 8; cnt++) {
            if (ce_actors[cnt]) {
                ce_actors[cnt]->m_at_target = 0;
            }
        }
        level_task |= 0x40;
    }
}

/*
================
ObjectiveCircumstantialEvidence::trap_door_open

Turns the two halves of the trap door by one degree, until they are open: then the cellar is open for the ghosts and the
fourth task is done. Returns 0 when they were open already
================
*/
lbool ObjectiveCircumstantialEvidence::trap_door_open()
{
    GeomObj *left_obj_p;
    GeomObj *right_obj_p;

    if (m_doors_open) {
        return 0;
    }

    left_obj_p = (GeomObj *) object_mgr.get_object_ptr(m_left_top_td_handle);
    right_obj_p = (GeomObj *) object_mgr.get_object_ptr(m_right_top_td_handle);

    if (m_movement_counter < 90) {
        m_movement_counter++;
        m_rotate = 1.0f;
    } else {
        m_rotate = 0.0f;
        m_doors_open = 1;
        floor_access[0] = 1;
        level_task |= 0x10;
    }

    if (left_obj_p) {
        Matrix temp_matrix = left_obj_p->get_matrix();

        temp_matrix.do_glRotatef(m_rotate, Vec3(0.0f, 0.0f, 1.0f));
        left_obj_p->set_matrix(temp_matrix);
    }

    if (right_obj_p) {
        Matrix temp_matrix = right_obj_p->get_matrix();

        temp_matrix.do_glRotatef(-m_rotate, Vec3(0.0f, 0.0f, 1.0f));
        right_obj_p->set_matrix(temp_matrix);
    }
    return 1;
}

/*
================
ObjectiveCircumstantialEvidence::check_trapdoor

The trap door opens when four students stand there who don't wait any more
================
*/
void ObjectiveCircumstantialEvidence::check_trapdoor()
{
    int cnt;
    float seconds_passed = app_timer.get_frametime_passed_in_seconds();

    for (cnt = 0; cnt < 8; cnt++) {
        if (ce_students_wait_count[cnt] > -1.0f) {
            ce_students_wait_count[cnt] += seconds_passed;
        }
    }

    if (!m_all_at_trap_door) {
        m_num_at_trap_door = 0;

        for (cnt = 0; cnt < 8; cnt++) {
            if (ce_actors[cnt] && !humans[ce_actors[cnt]->m_panel_index].busted && ce_students_at_trap_door[cnt]) {
                m_num_at_trap_door++;
            }
        }

        if (m_num_at_trap_door == 4) {
            int num_freed_studs = 0;

            for (cnt = 0; cnt < 8; cnt++) {
                if (ce_students_at_trap_door[cnt] && ce_students_wait_count[cnt] < 0.0f) {
                    num_freed_studs++;
                }
            }

            if (num_freed_studs == 4) {
                m_all_at_trap_door = 1;
            }
        }
    }
}

/*
================
ObjectiveCircumstantialEvidence::init_enemies

The students leave the cellar, and the last three people come to life: they have to flee, too
================
*/
void ObjectiveCircumstantialEvidence::init_enemies()
{
    Vec3 point(-510.0f, -60.0f, -980.0f);

    for (int cnt = 0; cnt < 8; cnt++) {
        if (ce_actors[cnt] && !humans[ce_actors[cnt]->m_panel_index].busted) {
            ((AIHuman *) ce_actors[cnt]->get_ai_p())->force_actor_busted_walk(point);
        }
    }

    init_circumstantial_evidence_students_leave(ce_actors[9], ce_actors[10], ce_actors[11]);
}

/*
================
ObjectiveCircumstantialEvidence::check_enemies

Whether all three have fled
================
*/
lbool ObjectiveCircumstantialEvidence::check_enemies()
{
    int num_runaway_enemies = 0;

    if (!ce_actors[9] || humans[ce_actors[9]->m_panel_index].busted) {
        num_runaway_enemies++;
    }
    if (!ce_actors[10] || humans[ce_actors[10]->m_panel_index].busted) {
        num_runaway_enemies++;
    }
    if (!ce_actors[11] || humans[ce_actors[11]->m_panel_index].busted) {
        num_runaway_enemies++;
    }

    return num_runaway_enemies == 3;
}

/*
================
ObjectiveCircumstantialEvidence::check_tasks_time

Warns the player at one hour, and ends the level at another. Returns 1 then
================
*/
lbool ObjectiveCircumstantialEvidence::check_tasks_time(int warn, int finish)
{
    if (!m_g_unlimited_time_cheat_enabled) {
        if (!m_had_time_warning && g_panel_p->its_past_the_hour(warn, 1)) {
            play_speech("hc_gen_01", 0);
            m_had_time_warning = 1;
        }

        if (g_panel_p->its_past_the_hour(finish, 1)) {
            play_speech("hc_gen_02", 0);
            set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED_OUT_OF_TIME);
            return 1;
        }
    }
    return 0;
}

/*
================
ObjectiveCircumstantialEvidence::get_num_runaway_students

How many students have fled. Until the first task is done there is one place less to count, and of the four who come later only
those count who have come
================
*/
int ObjectiveCircumstantialEvidence::get_num_runaway_students()
{
    m_num_runaway_students = 0;

    for (int cnt = 0; cnt < 8; cnt++) {
        if (!ce_actors[cnt] || humans[ce_actors[cnt]->m_panel_index].busted) {
            m_num_runaway_students++;
        }
    }

    if (!(level_task & 2)) {
        m_num_runaway_students--;
    }

    m_num_runaway_students += replacement_student_idx - 4;
    return m_num_runaway_students;
}

/*
================
ObjectiveCircumstantialEvidence::check_runaway_students

With five students gone the level is lost
================
*/
lbool ObjectiveCircumstantialEvidence::check_runaway_students()
{
    if (get_num_runaway_students() > 4) {
        play_speech("hc_ce_failed3", 0);
        set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED);
        return 1;
    }
    return 0;
}

/*
================
ObjectiveCircumstantialEvidence::check_banished_ghosts

Tests nothing in the release
================
*/
lbool ObjectiveCircumstantialEvidence::check_banished_ghosts()
{
    return 0;
}

/*
================
ObjectiveCircumstantialEvidence::check_witch_run_too_early

The witch must not flee before the students sleep
================
*/
lbool ObjectiveCircumstantialEvidence::check_witch_run_too_early()
{
    if (ce_actors[8]) {
        if (humans[ce_actors[8]->m_panel_index].busted) {
            if (!(level_task & 4)) {
                play_speech("hc_ce_failed4", 0);
                set_todo_after_speech_and_cut_camera_finished(OBJECTIVE_FAILED);
                return 1;
            }
        }
    }
    return 0;
}

/*
================
ObjectiveCircumstantialEvidence::check_failed
================
*/
lbool ObjectiveCircumstantialEvidence::check_failed()
{
    if (check_tasks_time(3, 6) || check_runaway_students() || check_banished_ghosts() || check_witch_run_too_early()) {
        return 1;
    }
    return 0;
}

/*
================
ObjectiveCircumstantialEvidence::all_tasks_complete

Nothing sets the bit 0x80, and nothing calls this
================
*/
lbool ObjectiveCircumstantialEvidence::all_tasks_complete()
{
    return level_task & 0x80;
}

/*
================
ObjectiveCircumstantialEvidence::do_speech_and_text

Tells the player about a new task, which is a bit of level_task. A number below 0 means that a task was taken back
================
*/
void ObjectiveCircumstantialEvidence::do_speech_and_text(int task_idx)
{
    if (task_idx < 0) {
        play_speech("hc_ce_woken", 0);
        return;
    }

    if (task_idx & level_task) {
        if (!(task_idx & played_level_task_speech)) {
            int task_number;
            char speech_name[32];

            switch (task_idx) {
            case 1:
                task_number = 1;
                break;
            case 2:
                task_number = 2;
                break;
            case 4:
                task_number = 3;
                break;
            case 8:
                task_number = 4;
                break;
            case 0x10:
                task_number = 5;
                break;
            case 0x20:
                task_number = 6;
                break;
            case 0x40:
                task_number = 7;
                break;
            }

            sprintf(speech_name, "hc_ce_task_0%d", task_number);
            play_speech(speech_name, 0);
            played_level_task_speech |= task_idx;
        } else {
            play_speech("hc_ce_task_3b", 0);
        }
    }
}

/*
================
ObjectiveCircumstantialEvidence::set_next_task

What happens when level_task has changed: cameras, new people and a speech. Always returns 0
================
*/
lbool ObjectiveCircumstantialEvidence::set_next_task()
{
    int diff = level_task - m_last_level_task;

    if (diff > 0) {
        switch (diff) {
        case 1:
            break;
        case 2:                                         // the book is there
            init_circumstantial_evidence_task1_done();
            init_sleeping_students();
            break;
        case 4:                                         // four students sleep
            set_game_cams(7);
            break;
        case 8:                                         // the witch has fled
            set_game_cams(3);
            init_trap_door();
            break;
        case 0x10:                                      // the trap door is open
            init_circumstantial_evidence_task4_done();
            set_game_cams(4);
            ce_radius = 100;
            break;
        case 0x20:                                      // the fifth ghost is free
            set_game_cams(5);
            break;
        case 0x40:                                      // four students have listened to the tapes
            set_game_cams(6);
            init_enemies();
            break;
        }
    }

    do_speech_and_text(diff);
    m_last_level_task = level_task;
    return 0;
}

/*
================
ObjectiveCircumstantialEvidence::check_students_still_sleeping

Takes the second task back when one of the four students has woken up. Returns 0 then
================
*/
lbool ObjectiveCircumstantialEvidence::check_students_still_sleeping()
{
    int cnt;

    m_num_students_had_sleep = 0;

    for (cnt = 0; cnt < 8; cnt++) {
        if (ce_actors[cnt] && !humans[ce_actors[cnt]->m_panel_index].busted && humans[ce_actors[cnt]->m_panel_index].display_sleep > 0.0f) {
            m_num_students_had_sleep++;
        }
    }

    if (m_num_students_had_sleep != 4) {
        level_task &= ~4;
        return 0;
    }
    return 1;
}

lbool final_speech = 0;

/*
================
ObjectiveCircumstantialEvidence::do_execute

ce_actors[0] to [3] are the four students at the beginning, [4] to [7] those who come for the ones that have fled, [8] is Jennie
the witch, [9] to [11] come at the end. The highest bit of level_task is the task that is being done
================
*/
lbool ObjectiveCircumstantialEvidence::do_execute()
{
    if (IntroCameras()) {
        return 1;
    }

    update_music();
    check_humans_for_cleanup(1);

    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    ce_actors[0] = get_human_by_name("Bobby");
    ce_actors[1] = get_human_by_name("Kevin");
    ce_actors[2] = get_human_by_name("Vince");
    ce_actors[3] = get_human_by_name("Mandy");
    ce_actors[8] = get_human_by_name("Jennie");
    ce_actors[9] = get_human_by_name("Norman");
    ce_actors[10] = get_human_by_name("Harold");
    ce_actors[11] = get_human_by_name("Belinda");
    ce_actors[4] = get_human_by_name("Robby");
    ce_actors[5] = get_human_by_name("Iain");
    ce_actors[6] = get_human_by_name("Randy");
    ce_actors[7] = get_human_by_name("Kay");

    GameCameras();

    if (level_task & 0x40) {
        if (check_enemies()) {
            if (!final_speech) {
                char speech_name[32];

                sprintf(speech_name, "hc_ce_success");
                play_speech(speech_name, 0);
                final_speech = 1;
            } else if (sound_mgr.has_speech_finished()) {
                set_complete();
                return 1;
            }
        }
    } else if (level_task & 0x20) {
        check_for_play_tapes();
        rotate_tapes();
        check_play_tapes_task_done();
    } else if (level_task & 0x10) {
        if (num_ghosts == 5) {
            invulnerable_flags |= 0x10;
            level_task |= 0x20;
        }
    } else if (level_task & 8) {
        if (!m_all_at_trap_door) {
            check_trapdoor();
        } else {
            trap_door_open();
        }
    } else if (level_task & 4) {
        check_students_still_sleeping();
        check_witch();
    } else if (level_task & 2) {
        check_sleeping_students();
    } else if (level_task & 1) {
        ce_book_is_there = check_kinesis(&m_obj);
    }

    if (level_task != m_last_level_task) {
        if (set_next_task()) {
            final_speech = 0;
            return 1;
        }
    } else {
        if (check_failed()) {
            return 1;
        }

        // somebody else comes for a student who has fled
        if (!(level_task & 0x40) && m_num_runaway_students > m_last_num_runaway_students && replacement_student_idx < 4) {
            char speech_name[32];

            sprintf(speech_name, "hc_ce_flee");
            play_speech(speech_name, 0);

            if (level_task & 0x10) {
                init_circumstantial_evidence_replacement_student(1);
            } else {
                init_circumstantial_evidence_replacement_student(0);
            }
            m_last_num_runaway_students = m_num_runaway_students;
        }
    }

    Check_Toilet_Door();
    return 1;
}
