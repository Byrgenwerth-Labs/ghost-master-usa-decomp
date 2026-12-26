// CalamityvilleHorror.cpp -- the objective of the level Calamityville Horror, and the walls and floors that the handyman takes apart there

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Matrix.h"
#include "List.h"
#include "Object.h"
#include "objectmgr.h"
#include "entity.h"
#include "Actor.h"
#include "Light.h"
#include "geomobj.h"
#include "Target.h"
#include "MiniFindpath.h"
#include "LevelData.h"
#include "AppTimer.h"
#include "CameraMgr.h"
#include "CutSceneCamera.h"
#include "logging.h"
#include "Objective.h"

lbool break_wall = 0;

Vec3 busted_from_basement_waypoint(281.0f, -197.0f, -563.0f);

// name_p, go_p, dir, rotation_axis; cv_init_secret_room sets all but the names
secret_brick_s secret_room1_bricks[18] = {
    { "LOD0_00O_R2_BRICK01", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK02", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK03", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK04", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK05", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK06", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK07", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK08", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK09", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK10", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK11", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK12", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK13", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK14", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK15", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK16", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_00O_R2_BRICK17", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { NULL, NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) }
};
secret_brick_s secret_room2_floorboards[11] = {
    { "LOD0_23O_R1_PLANK01", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK02", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK03", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK04", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK05", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK06", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK07", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK08", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK09", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_PLANK10", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { NULL, NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) }
};
secret_brick_s secret_room2_door_planks[4] = {
    { "LOD0_23O_R1_DOORPLANK01", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_DOORPLANK02", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { "LOD0_23O_R1_DOORPLANK03", NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) },
    { NULL, NULL, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f) }
};

static secret_brick_s *current_secret_data_p = NULL;
static int current_secret_data_type = -1;
int num_secret_geom_objects;
int current_secret_geom_object;
int num_secret_geom_objects_active;
static door_info_s *secret_room1_door_p = NULL;
static lbool failed_task = 0;
static lbool bring_on_the_priest = 0;

/*
================
ObjectiveCalamityvilleHorror::ObjectiveCalamityvilleHorror

A green light each shows the wall and the floor that can be broken, and the door of the secret room is locked
================
*/
ObjectiveCalamityvilleHorror::ObjectiveCalamityvilleHorror()
{
    had_time_warning = 0;
    m_task_complete_flags = 0;
    m_wall_hit_timer = 80.0f;

    current_secret_data_type = -1;
    current_secret_data_p = NULL;

    {
        DynamicLight *light_p;
        Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
        Vec4 pos(-331.0f, -270.0f, -187.0f, 1.0f);

        break_wall = 0;

        light_p = new DynamicLight;
        light_p->set_name("WallLight");
        object_mgr.add_object(light_p);
        light_p->init(1, pos, 150.0f, colour, 0);
        light_p->set_room_restriction(0, 3);
    }

    {
        DynamicLight *light_p;
        Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
        Vec4 pos(265.0f, -25.0f, 140.0f, 1.0f);

        light_p = new DynamicLight;
        light_p->set_name("FloorLight");
        object_mgr.add_object(light_p);
        light_p->init(1, pos, 50.0f, colour, 0);
        light_p->set_room_restriction(2, 1);
    }

    Vec3 door_vert(-287.0f, -324.0f, -182.0f);
    secret_room1_door_p = current_scene_p->add_locked_door(0, 3, 0, 2, door_vert);

    failed_task = 0;
    bring_on_the_priest = 0;

    played_level_task_speech = 0;
    play_speech("cv_intro", 0);
    intro_cams = 0;

    m_task_complete_flags = 1;
}

/*
================
ObjectiveCalamityvilleHorror::~ObjectiveCalamityvilleHorror
================
*/
ObjectiveCalamityvilleHorror::~ObjectiveCalamityvilleHorror()
{
}

/*
================
actor_in_secret_room1

Nothing calls this
================
*/
static lbool actor_in_secret_room1(Actor *actor_p)
{
    if (!actor_p) {
        return 0;
    }
    return actor_p->get_floor() == 0 && actor_p->get_room() == 3;
}

/*
================
actor_in_secret_gym

Nothing calls this
================
*/
static lbool actor_in_secret_gym(Actor *actor_p)
{
    if (!actor_p) {
        return 0;
    }
    return actor_p->get_floor() == 0 && actor_p->get_room() == 2;
}

/*
================
trigger_secret_room1_camera

Cuts to the wall that is being broken. With 0 the camera stays until somebody removes it
================
*/
static void trigger_secret_room1_camera(float time_0_is_inf)
{
    Target to_target;
    Target from_target;
    Vec4 to(-354.0f, -266.0f, -165.0f, 1.0f);
    to_target.set(to, 5.0f);

    Vec4 from(-191.0f, -304.0f, -256.0f, 1.0f);
    from_target.set(from, 100.0f);
    camera_mgr.create_cutscene_camera(from_target, to_target, 0, 0.0f, 0);
    camera_mgr.get_cut_scene_camera_p()->set_from_dest(to, 0.08f);

    if (time_0_is_inf != 0.0f) {
        camera_mgr.get_cut_scene_camera_p()->set_die_timer(time_0_is_inf);
    }
}

/*
================
ObjectiveCalamityvilleHorror::do_execute

Only what is said about the tasks is left in the release: the cameras at the beginning are worked out but never started, and
nothing sets a task but the first
================
*/
lbool ObjectiveCalamityvilleHorror::do_execute()
{
    check_humans_for_cleanup(1);

    // the release does nothing with the people that it looks up here
    get_human_by_name("Handyman");
    get_human_by_name("CarolAnne");
    get_human_by_name("Bobby");
    get_human_by_name("Steve");
    get_human_by_name("Russo");
    get_human_by_name("Franz");
    get_human_by_name("Priest");

    object_mgr.get_object_ptr(ghosts[2].npc_handle);
    object_mgr.get_object_ptr(ghosts[1].npc_handle);

    switch (intro_cams) {
    case 0: {
        Vec4 from(-855.0f, 90.0f, 8.0f, 1.0f);
        Vec4 to(-600.0f, 90.0f, 8.0f, 1.0f);
        Vec4 lookat(-344.0f, 200.0f, 8.0f, 1.0f);
        Target cam_pos;
        Target cam_target;

        cam_pos.set(from, 5.0f);
        cam_target.set(lookat, 100.0f);
        intro_cams++;
        break;
    }

    case 1:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(-378.0f, -10.0f, -313.0f, 1.0f);
            Vec4 lookat(473.0f, -74.0f, -302.0f, 1.0f);
            Target cam_pos;
            Target cam_target;

            cam_pos.set(from, 5.0f);
            cam_target.set(lookat, 100.0f);
            intro_cams++;
        }
        break;

    case 2:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            Vec4 from(20.0f, 178.0f, -219.0f, 1.0f);
            Vec4 lookat(0.0f, 130.0f, 134.0f, 1.0f);
            Vec4 to(258.0f, -74.0f, 14.0f, 1.0f);
            Target cam_pos;
            Target cam_target;

            cam_pos.set(from, 5.0f);
            cam_target.set(lookat, 100.0f);
            intro_cams++;
        }
        break;

    case 3:
        if (!camera_mgr.get_cut_scene_camera_p()) {
            level_task = 1;
            intro_cams++;
        }
        break;
    }

    if ((m_task_complete_flags & 1) && !(played_level_task_speech & 1)) {
        play_speech("cv_task_01", 0);
        played_level_task_speech |= 1;
    }

    if ((m_task_complete_flags & 2) && !(played_level_task_speech & 2)) {
        play_speech("cv_task_02", 0);
        played_level_task_speech |= 2;
    }

    if ((m_task_complete_flags & 4) && !(played_level_task_speech & 4)) {
        play_speech("cv_task_03", 0);
        played_level_task_speech |= 4;
    }

    if ((m_task_complete_flags & 8) && !(played_level_task_speech & 8)) {
        play_speech("cv_task_04", 0);
        played_level_task_speech |= 8;
    }

    if ((m_task_complete_flags & 0x10) && !(played_level_task_speech & 0x10)) {
        play_speech("cv_task_05", 0);
        played_level_task_speech |= 0x10;
    }

    if ((m_task_complete_flags & 0x20) && !(played_level_task_speech & 0x20)) {
        play_speech("cv_task_06", 0);
        played_level_task_speech |= 0x20;
    }

    if ((m_task_complete_flags & 0x40) && !(played_level_task_speech & 0x40)) {
        play_speech("cv_task_07", 0);
        played_level_task_speech |= 0x40;
    }

    return 1;
}

/*
================
cv_end_secret_room

Goes back from the wall or floor to the player's camera when the last brick is gone. Returns 0 until then
================
*/
lbool cv_end_secret_room(Actor *actor_p, int not_used)
{
    if (num_secret_geom_objects_active) {
        return 0;
    }
    camera_mgr.remove_cutscene_camera();
    return 1;
}

/*
================
cando_cv_init_priest

Nothing reads bring_on_the_priest
================
*/
lbool cando_cv_init_priest(Actor *actor_p, int not_used)
{
    bring_on_the_priest = 1;
    return 1;
}

/*
================
cv_end_secret_room_ack

Unlocks the door of the secret room
================
*/
void cv_end_secret_room_ack()
{
    current_secret_geom_object = 0;
    num_secret_geom_objects = 0;
    current_secret_data_p = NULL;
    current_secret_data_type = -1;

    secret_room1_door_p->door_p->m_flags &= ~GEOM_LOCKED;
}

/*
================
cv_init_secret_room

Makes objects of the bricks of the wall (which_one is 0) or of the floorboards (1), and cuts to them. 2 stands for the planks of
a door
================
*/
lbool cv_init_secret_room(Actor *actor_p, int which_one)
{
    int i;    // our name

    current_secret_data_type = which_one;

    switch (which_one) {
    case 0: {
        current_secret_data_p = secret_room1_bricks;
        i = 0;
        while (current_secret_data_p[i].name_p) {
            Vec3 pos(0.0f, 0.0f, 0.0f);

            current_secret_data_p[i].go_p = NULL;
            current_secret_data_p[i].velocity = 0.0f;
            current_secret_data_p[i].bounce_count = 0;

            current_secret_data_p[i].go_p = new GeomObj;
            current_secret_data_p[i].go_p->set_name("Brick");
            object_mgr.add_object(current_secret_data_p[i].go_p);
            current_secret_data_p[i].go_p->init(pos, current_secret_data_p[i].name_p);
            current_secret_data_p[i].go_p->move_back_to_origin();

            current_secret_data_p[i].angular_velocity = get_frandom_number(8.0f, 16.0f);
            current_secret_data_p[i].rotation_axis.x = get_frandom_number(100.0f, 200.0f);
            current_secret_data_p[i].rotation_axis.y = get_frandom_number(100.0f, 200.0f);
            current_secret_data_p[i].rotation_axis.z = get_frandom_number(100.0f, 200.0f);
            current_secret_data_p[i].rotation_axis.normalize();

            current_secret_data_p[i].go_p->set_geom_obj_flag(GEOMOBJ_KEEPS_HIDDEN);

            num_secret_geom_objects++;
            num_secret_geom_objects_active++;
            i++;
        }

        trigger_secret_room1_camera(0.0f);
        break;
    }

    case 1: {
        current_secret_data_p = secret_room2_floorboards;
        i = 0;
        while (current_secret_data_p[i].name_p) {
            Vec3 pos(0.0f, 0.0f, 0.0f);

            current_secret_data_p[i].go_p = NULL;
            current_secret_data_p[i].velocity = 0.0f;
            current_secret_data_p[i].bounce_count = 0;

            current_secret_data_p[i].go_p = new GeomObj;
            current_secret_data_p[i].go_p->set_name("Floorboard");
            object_mgr.add_object(current_secret_data_p[i].go_p);
            current_secret_data_p[i].go_p->init(pos, current_secret_data_p[i].name_p);
            current_secret_data_p[i].go_p->move_back_to_origin();

            current_secret_data_p[i].angular_velocity = get_frandom_number(3.0f, 9.0f);
            current_secret_data_p[i].rotation_axis.x = get_frandom_number(8.0f, 16.0f);
            current_secret_data_p[i].rotation_axis.y = get_frandom_number(8.0f, 16.0f);
            current_secret_data_p[i].rotation_axis.z = get_frandom_number(8.0f, 16.0f);
            current_secret_data_p[i].rotation_axis.normalize();

            current_secret_data_p[i].go_p->set_geom_obj_flag(GEOMOBJ_KEEPS_HIDDEN);

            num_secret_geom_objects++;
            num_secret_geom_objects_active++;
            i++;
        }

        Target to_target;
        Target from_target;
        Vec4 to(265.0f, -25.0f, 140.0f, 1.0f);
        to_target.set(to, 5.0f);

        Vec4 from(344.0f, 130.0f, 300.0f, 1.0f);
        from_target.set(from, 100.0f);
        camera_mgr.create_cutscene_camera(from_target, to_target, 2, 0.0f, 0);
        camera_mgr.get_cut_scene_camera_p()->set_from_dest(to, 0.08f);
        break;
    }

    case 2:
        current_secret_data_p = secret_room2_door_planks;
        break;

    default:
        SHUT_DOWN("Illegal Type", 928);
        break;
    }

    current_secret_geom_object = 0;
    return 1;
}

/*
================
cv_remove_secret_brick

Lets the brick that is closest to somebody's hand fly out of the wall, towards this person's head
================
*/
lbool cv_remove_secret_brick(Actor *actor_p, int not_used)
{
    Vec4 limb_pos;
    secret_brick_s *closest_p;
    float min_dist;
    int i;                                              // our name

    if (!current_secret_data_p || current_secret_geom_object == num_secret_geom_objects) {
        return 1;
    }

    limb_pos = *(Vec4 *) actor_p->m_skeleton_matrix_p[actor_p->find_limb("MDL-jnt-R-wrist_rotX")].m_elements.m_4x4[3];

    closest_p = NULL;
    min_dist = 999999.0f;

    i = 0;
    while (current_secret_data_p[i].name_p) {
        if (current_secret_data_p[i].go_p && current_secret_data_p[i].velocity == 0.0f) {
            Vec4 brick_pos = current_secret_data_p[i].go_p->get_pos();
            float dist = brick_pos.distance(limb_pos);    // our name

            if (dist < min_dist) {
                min_dist = dist;
                closest_p = &current_secret_data_p[i];
            }
        }
        i++;
    }

    if (closest_p) {
        Vec4 brick_pos = closest_p->go_p->get_pos();

        run_effect("Dust", brick_pos, NULL);

        limb_pos = *(Vec4 *) actor_p->m_skeleton_matrix_p[actor_p->find_limb("MDL-jnt-HEADBONE")].m_elements.m_4x4[3];
        limb_pos.y = brick_pos.y + 5.0f;

        closest_p->dir = limb_pos - brick_pos;
        closest_p->dir.z = -closest_p->dir.z;
        closest_p->dir.normalize();
        closest_p->velocity = get_frandom_number(1.5f, 3.0f);

        current_secret_geom_object++;
    }
    return 1;
}

/*
================
cv_remove_secret_floorboard

Lets the floorboard that is closest to somebody fall down
================
*/
lbool cv_remove_secret_floorboard(Actor *actor_p, int not_used)
{
    Vec4 limb_pos;                                      // never used
    secret_brick_s *closest_p;
    float min_dist;
    int i;                                              // our name

    if (!current_secret_data_p || current_secret_geom_object == num_secret_geom_objects) {
        return 1;
    }

    closest_p = NULL;
    min_dist = 999999.0f;

    i = 0;
    while (current_secret_data_p[i].name_p) {
        if (current_secret_data_p[i].go_p && current_secret_data_p[i].velocity == 0.0f) {
            Vec4 board_pos = current_secret_data_p[i].go_p->get_pos();
            float dist = board_pos.distance(actor_p->get_pos());    // our name

            if (dist < min_dist) {
                min_dist = dist;
                closest_p = &current_secret_data_p[i];
            }
        }
        i++;
    }

    if (closest_p) {
        Vec4 board_pos = closest_p->go_p->get_pos();

        run_effect("Dust", board_pos, NULL);

        closest_p->dir.y = -1.0f;
        closest_p->dir.x = closest_p->dir.z = 0.0f;
        closest_p->velocity = get_frandom_number(1.5f, 3.0f);

        current_secret_geom_object++;
    }
    return 1;
}

/*
================
ObjectiveCalamityvilleHorror::maintain_secret_geom_objects

Moves the bricks or floorboards that have come loose. They turn and fall, and are gone once they have hit the floor. Every so
often the next one is taken out. Nothing calls this
================
*/
void ObjectiveCalamityvilleHorror::maintain_secret_geom_objects(Actor *actor_p)
{
    if (!current_secret_data_p) {
        return;
    }

    switch (current_secret_data_type) {
    case 0: {
        Vec4 actor_hand_pos = *(Vec4 *) actor_p->m_skeleton_matrix_p[actor_p->find_limb("MDL-jnt-R-wrist_rotX")].m_elements.m_4x4[3];
        actor_p->find_limb("MDL-jnt-R-wrist_rotX");                   // the release does nothing with it
        const float frames_passed = app_timer.get_frames_passed();    // our name

        if (m_wall_hit_timer <= 0.0f) {
            cv_remove_secret_brick(actor_p, 0);
            m_wall_hit_timer = 10.0f;
        } else {
            m_wall_hit_timer -= frames_passed;
        }
        m_last_hand_pos = actor_hand_pos;

        for (int i = 0; i < num_secret_geom_objects; i++) {
            if (current_secret_data_p[i].go_p && current_secret_data_p[i].velocity != 0.0f) {
                Vec3 delta = current_secret_data_p[i].dir * current_secret_data_p[i].velocity * frames_passed;
                Vec3 pos = current_secret_data_p[i].go_p->get_pos() + delta;

                // bounces once on the floor
                if (current_secret_data_p[i].dir.y < 0.0f && pos.y < -319.0f) {
                    delta.y += -319.0f - pos.y;
                    current_secret_data_p[i].dir.y = -current_secret_data_p[i].dir.y;
                    current_secret_data_p[i].velocity *= 0.3f;
                    current_secret_data_p[i].bounce_count++;

                    Vec3 fx_pos = current_secret_data_p[i].go_p->get_pos() + delta;
                    run_effect("Dust", fx_pos, NULL);
                }

                current_secret_data_p[i].go_p->move_by(delta);
                current_secret_data_p[i].go_p->get_matrix().do_glRotatef(current_secret_data_p[i].angular_velocity,
                        current_secret_data_p[i].rotation_axis);

                current_secret_data_p[i].dir.y += frames_passed * -0.07f;
                current_secret_data_p[i].dir.normalize();

                if (current_secret_data_p[i].bounce_count > 0) {
                    object_mgr.remove_object(current_secret_data_p[i].go_p, __FILE__, 1144, 0);
                    num_secret_geom_objects_active--;
                    current_secret_data_p[i].go_p = NULL;
                }
            }
        }
        break;
    }

    case 1: {
        Vec4 actor_hand_pos = *(Vec4 *) actor_p->m_skeleton_matrix_p[actor_p->find_limb("MDL-jnt-R-wrist_rotX")].m_elements.m_4x4[3];
        actor_p->find_limb("MDL-jnt-R-wrist_rotX");                   // the release does nothing with it
        const float frames_passed = app_timer.get_frames_passed();    // our name

        if (m_wall_hit_timer <= 0.0f) {
            cv_remove_secret_floorboard(actor_p, 0);
            m_wall_hit_timer = 10.0f;
        } else {
            m_wall_hit_timer -= frames_passed;
        }
        m_last_hand_pos = actor_hand_pos;

        for (int i = 0; i < num_secret_geom_objects; i++) {
            if (current_secret_data_p[i].go_p && current_secret_data_p[i].velocity != 0.0f) {
                Vec3 delta = current_secret_data_p[i].dir * current_secret_data_p[i].velocity * frames_passed;
                Vec3 pos = current_secret_data_p[i].go_p->get_pos() + delta;

                // bounces once on the floor
                if (current_secret_data_p[i].dir.y < 0.0f && pos.y < -50.0f) {
                    delta.y += -50.0f - pos.y;
                    current_secret_data_p[i].dir.y = -current_secret_data_p[i].dir.y;
                    current_secret_data_p[i].velocity *= 0.3f;
                    current_secret_data_p[i].bounce_count++;

                    Vec3 fx_pos = current_secret_data_p[i].go_p->get_pos() + delta;
                    run_effect("Dust", fx_pos, NULL);
                }

                current_secret_data_p[i].go_p->move_by(delta);
                current_secret_data_p[i].go_p->get_matrix().do_glRotatef(current_secret_data_p[i].angular_velocity,
                        current_secret_data_p[i].rotation_axis);

                current_secret_data_p[i].dir.y += frames_passed * -0.07f;
                current_secret_data_p[i].dir.normalize();

                if (current_secret_data_p[i].bounce_count > 0) {
                    object_mgr.remove_object(current_secret_data_p[i].go_p, __FILE__, 1213, 0);
                    num_secret_geom_objects_active--;
                    current_secret_data_p[i].go_p = NULL;
                }
            }
        }
        break;
    }

    case 2:                                             // the planks don't move
        break;
    }
}

/*
================
cando_can_handyman_break_wall

Whether the handyman may break the wall. Nothing ever sets break_wall
================
*/
lbool cando_can_handyman_break_wall(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return break_wall;
}

lbool break_floor = 0;

/*
================
cando_can_handyman_break_floor

Whether the handyman may break the floor. Nothing ever sets break_floor
================
*/
lbool cando_can_handyman_break_floor(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return break_floor;
}

lbool open_chest = 0;

/*
================
cv_cando_is_steve_within_radius_and_kids_in_room

Whether Steve may open the chest. Nothing ever sets open_chest
================
*/
lbool cv_cando_is_steve_within_radius_and_kids_in_room(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return open_chest;
}
