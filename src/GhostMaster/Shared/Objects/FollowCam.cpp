// FollowCam.cpp -- a camera that follows somebody at a distance

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "entity.h"
#include "Vector.h"
#include "OrbitCam.h"
#include "BaseCamera.h"
#include "AppTimer.h"
#include "Object.h"
#include "List.h"
#include "FollowCam.h"
#include "MiniFindpath.h"

float FollowCamera::m_height_list[9] = { 75.0f, 100.0f, 125.0f, 150.0f, 175.0f, 300.0f, 0.0f, 25.0f, 50.0f };
float old_y_move = 0.0f;
Runtimeinfo FollowCamera::m_classFollowCamera = { "FollowCamera", &Camera::m_classCamera };

/*
================
FollowCamera::get_runtime_info
================
*/
Runtimeinfo *FollowCamera::get_runtime_info() const
{
    return &m_classFollowCamera;
}

/*
================
FollowCamera::FollowCamera
================
*/
FollowCamera::FollowCamera()
{
    m_entity_handle = 0;
    m_entity_p = NULL;
    m_getting_behind_char = 0;
    m_char_track_height = -30.0f;
    m_ledge_feeler_start = -10.0f;
    m_ledge_feeler_end = 30.0f;
    m_char_dist_to_ledge = 1.0f;
    m_inner_radius = 130.0f;
    m_outer_radius = 220.0f;
    m_current_height = 1;
    m_height_above_target = 60.0f;
    m_get_behind_char = 0;
    m_blend_rate = 0.2f;
    m_dolly = 0.0f;
    m_y_pos = 0.0f;

    set_collision_radius(30.0f);
    set_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);
}

/*
================
FollowCamera::~FollowCamera
================
*/
FollowCamera::~FollowCamera()
{
}

/*
================
FollowCamera::execute

R1 swings the camera round behind the one it follows
================
*/
void FollowCamera::execute()
{
    update_entity();

    if (is_active()) {
        if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
            init_get_behind_entity();
        }

        if (m_getting_behind_char) {
            get_behind_entity();
        }

        move_xz();
        move_y();
        aim();

        BaseCamera::execute();
    }
}

/*
================
FollowCamera::update_entity
================
*/
void FollowCamera::update_entity()
{
    m_entity_p = (Entity *) object_mgr.get_object_ptr(m_entity_handle);
}

/*
================
FollowCamera::init_get_behind_entity

Begins to swing the camera round until it looks where the entity looks now
================
*/
void FollowCamera::init_get_behind_entity()
{
    m_getting_behind_char = 1;
    {
        Vec3 dir = m_entity_p->get_dir();

        m_seek_direction.set(dir);
    }
}

/*
================
FollowCamera::get_behind_entity

Turns the camera around the entity for one frame, the faster the more is left of the way. Within five degrees it is done
================
*/
void FollowCamera::get_behind_entity()
{
    float angle;
    float cos_angle;
    float sin_angle;
    const Vec4 &my_pos = get_pos();
    const Vec4 &my_dir = get_dir();                       // our name
    const Vec4 &target_pos = m_entity_p->get_pos();       // our name
    Vec4 pos;
    Vec4 dir;
    Vec4 temp_vec;

    angle = get_dir().signed_xz_angle_between(m_seek_direction);
    if (angle * 180.0f / geom3d::PI < 5.0f && angle * 180.0f / geom3d::PI > -5.0f) {
        m_getting_behind_char = 0;
    }
    angle *= app_timer.get_frametime_passed_in_seconds() * 7.0f;

    pos = my_pos;
    dir = my_dir;

    pos.x -= target_pos.x;
    pos.z -= target_pos.z;

    cos_angle = cosf(angle);
    sin_angle = sinf(angle);

    temp_vec.x = cos_angle * pos.x + sin_angle * pos.z;
    temp_vec.z = -sin_angle * pos.x + cos_angle * pos.z;

    pos.x = temp_vec.x + target_pos.x;
    pos.z = temp_vec.z + target_pos.z;

    temp_vec.x = cos_angle * dir.x + sin_angle * dir.z;
    temp_vec.z = -sin_angle * dir.x + cos_angle * dir.z;

    dir.x = temp_vec.x;
    dir.z = temp_vec.z;

    dir.normalize();
    set_dir(dir);

    Vec3 delta = pos - get_pos();

    move_by(delta);
}

/*
================
FollowCamera::set_entity_to_lookat
================
*/
void FollowCamera::set_entity_to_lookat(Entity &entity)
{
    m_entity_handle = entity.get_handle();
}

/*
================
FollowCamera::set_entity_to_lookat
================
*/
void FollowCamera::set_entity_to_lookat(slong entity_id)
{
    m_entity_handle = entity_id;
}

/*
================
FollowCamera::move_xz

Seen from above, keeps the camera between the inner and the outer radius around the entity.
It moves at most half its collision radius per frame. Should it stand right on the entity, it steps aside and tries again
================
*/
void FollowCamera::move_xz()
{
    Vec4 target_2d;
    Vec4 camera_2d;
    Vec4 cam_to_char;
    Vec4 cam_move;
    const Vec4 &cam_pos = get_pos();                      // our name
    Vec4 temp_cam_pos;
    float inner_rad;
    float outer_rad;

    inner_rad = m_inner_radius * m_char_dist_to_ledge;
    outer_rad = m_outer_radius * m_char_dist_to_ledge;

    if (inner_rad < 5.0f) {
        inner_rad = 5.0f;
    }
    if (outer_rad < 5.0f) {
        outer_rad = 5.0f;
    }

    temp_cam_pos = cam_pos;

    target_2d = m_entity_p->get_pos();
    target_2d.y = 0.0f;
    camera_2d = temp_cam_pos;
    camera_2d.y = 0.0f;
    cam_to_char = target_2d - camera_2d;

    float dist = cam_to_char.length();                    // our name

    if (dist < 0.0001f) {
        temp_cam_pos.x += 1.0f;
        teleport(Vec4(temp_cam_pos.x, temp_cam_pos.y, temp_cam_pos.z, temp_cam_pos.w));
        move_xz();
        return;
    }

    if (dist < inner_rad) {
        if (inner_rad - dist > get_collision_radius() * 0.5f) {
            cam_to_char.set_length(get_collision_radius() * 0.5f, cam_move);
        } else {
            cam_to_char.set_length(inner_rad - dist, cam_move);
        }
        temp_cam_pos -= cam_move;
    } else if (dist > outer_rad) {
        if (dist - outer_rad > get_collision_radius() * 0.5f) {
            cam_to_char.set_length(get_collision_radius() * 0.5f, cam_move);
        } else {
            cam_to_char.set_length(dist - outer_rad, cam_move);
        }
        temp_cam_pos += cam_move;
    }

    Vec3 delta = temp_cam_pos - get_pos();

    move_by(delta);
}

float min_y = -80.0f;

float max_y = 200.0f;

float rate = 16.0f;

/*
================
FollowCamera::move_y

Raises or lowers the camera: the farther away it is the higher, and the right stick adds up to max_y or takes away
down to min_y
================
*/
void FollowCamera::move_y()
{
    Vec4 cam_dir;
    Vec2 joy_pos;
    float y_adder;

    cam_dir = get_dir();
    cam_dir.y = 0.0f;
    cam_dir.normalize();

    input_mgr.get_joy_pos_right(m_input_handle, joy_pos);

    if (joy_pos.y > 0.5f) {
        m_y_pos += rate * -(joy_pos.y - 0.5f);
        if (m_y_pos > max_y) {
            m_y_pos = max_y;
        }
    }

    if (joy_pos.y < -0.5f) {
        m_y_pos -= rate * (joy_pos.y + 0.5f);
        if (m_y_pos < min_y) {
            m_y_pos = min_y;
        }
    }

    {
        float dist_to_char;
        Vec4 temp_cam_pos = get_pos();
        Vec4 target_2d;
        Vec4 camera_2d;
        Vec4 cam_to_char;

        target_2d = m_entity_p->get_pos();
        target_2d.y = 0.0f;
        camera_2d = temp_cam_pos;
        camera_2d.y = 0.0f;
        cam_to_char = target_2d - camera_2d;

        dist_to_char = cam_to_char.length();
        dist_to_char -= m_inner_radius;
        dist_to_char /= m_outer_radius - m_inner_radius;
        y_adder = dist_to_char * 50.0f;
    }

    y_adder += m_y_pos;

    if (y_adder > max_y) {
        y_adder = max_y;
    }
    if (y_adder < min_y) {
        y_adder = min_y;
    }

    float y_move = m_entity_p->get_pos().y + m_char_track_height + y_adder + m_height_above_target - get_pos().y;    // our name

    move_by(Vec4(0.0f, y_move, 0.0f, 1.0f));
}

/*
================
FollowCamera::aim

Looks at the entity and returns the distance to it
================
*/
float FollowCamera::aim()
{
    Vec4 dir;
    Vec4 old_dir = get_dir();                               // nothing reads it
    Vec4 new_dir;

    dir = m_entity_p->get_pos();
    dir -= get_pos();

    float dist = dir.length();                            // our name

    dir.normalize();
    new_dir = dir;
    set_dir(new_dir);

    return dist;
}
