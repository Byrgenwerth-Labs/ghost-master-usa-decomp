// TrackCam.cpp -- a camera that follows somebody, can swing round behind them and keeps out of the walls

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "geom3d.h"
#include "entity.h"
#include "OrbitCam.h"
#include "BaseCamera.h"
#include "AppTimer.h"
#include "Object.h"
#include "TrackCam.h"

Runtimeinfo TrackCamera::m_classTrackCamera = { "TrackCamera", &Camera::m_classCamera };

/*
================
TrackCamera::get_runtime_info
================
*/
Runtimeinfo *TrackCamera::get_runtime_info() const
{
    return &m_classTrackCamera;
}

/*
================
TrackCamera::TrackCamera
================
*/
TrackCamera::TrackCamera()
{
    m_entity_handle = 0;
    m_entity_p = NULL;
    m_getting_behind_char = 0;
    m_blending_to_direction = 0;
    m_char_track_height = -10.0f;
    m_ledge_feeler_start = -10.0f;
    m_ledge_feeler_end = 30.0f;
    m_char_dist_to_ledge = 1.0f;

    m_inner_radius = 50.0f;
    m_outer_radius = 110.0f;
    m_current_height = 7;
    m_height_above_target = 25.0f;
    m_get_behind_char = 0;
    m_blend_rate = 0.005f;

    m_project_distance = 126.0f;
    m_project_io_distance = 90.0f;

    m_save_view_distance = 200.0f;
    m_view_distance = 200.0f;

    m_rotate_behind = 7.0f;

    if (user_id & 1) {
        set_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION);
    }
}

/*
================
TrackCamera::~TrackCamera
================
*/
TrackCamera::~TrackCamera()
{
}

/*
================
TrackCamera::execute

Follows the entity: the camera looks past a place in front of it, which is the further away the more the entity looks
sideways, and nearer while the player doesn't steer. Cross changes between two distances
================
*/
void TrackCamera::execute()
{
    float blend_rate;

    update_entity();

    if (is_active()) {
        m_behind_vec.x = m_behind_vec.y = m_behind_vec.z = 0.0f;

        if (m_getting_behind_char) {
            get_behind_entity();
        }
        if (m_blending_to_direction) {
            blend_direction();
        }
    }

    {
        Vec4 pos;
        Vec4 dir;
        Vec4 blend_pos;
        float angle;
        float lr_angle;
        float project_distance;
        Vec2 m_joy_pos;

        // How far is the entity turned from the camera's direction: 0 to 180, and folded so that 90 is the most
        angle = m_entity_p->get_dir().signed_xz_angle_between(get_dir()) * 180.0f / geom3d::PI;
        angle = angle > 0.0f ? angle : -angle;

        if (angle > 90.0f) {
            project_distance = angle - 180.0f;
            project_distance = project_distance > 0.0f ? project_distance : -project_distance;
        } else {
            project_distance = angle;
        }
        lr_angle = project_distance;

        pos = m_entity_p->get_pos();
        pos.y += 50.0f;
        dir = m_entity_p->get_dir();

        input_mgr.get_joy_pos_left(m_input_handle, m_joy_pos);

        if (m_joy_pos.nearlyEquals(Vec2(0.0f, 0.0f), 0.0001f)) {
            project_distance = project_distance * 0.1;
            blend_rate = 0.005f;
            m_project_distance += (project_distance - m_project_distance) * app_timer.get_frametime_passed_in_seconds();
        } else {
            blend_rate = 0.1f;
            m_project_distance += (project_distance - m_project_distance) * (app_timer.get_frametime_passed_in_seconds() * 2.0f);
        }

        pos.x += dir.x * m_project_distance;
        pos.y += dir.y * m_project_distance;
        pos.z += dir.z * m_project_distance;

        project_distance = angle - lr_angle + 30.0f;

        if (project_distance > 130.0f) {
            project_distance = 130.0f;
        }

        if (m_joy_pos.nearlyEquals(Vec2(0.0f, 0.0f), 0.0001f)) {
            project_distance *= 0.2f;

            if (project_distance < 80.0f) {
                project_distance = 80.0f;
            }
            m_project_io_distance += (project_distance - m_project_io_distance) * app_timer.get_frametime_passed_in_seconds();
        } else {
            m_project_io_distance += (project_distance - m_project_io_distance) * (app_timer.get_frametime_passed_in_seconds() * 2.0f);
        }

        dir = get_dir();
        dir.y = 0.0f;
        dir.normalize();

        pos.x += -dir.x * m_project_io_distance;
        pos.z += -dir.z * m_project_io_distance;

        m_blend_rate += (blend_rate - m_blend_rate) * app_timer.get_frametime_passed_in_seconds();

        m_blend_pos.x += (pos.x - m_blend_pos.x) * m_blend_rate;
        m_blend_pos.y += (pos.y - m_blend_pos.y) * m_blend_rate;
        m_blend_pos.z += (pos.z - m_blend_pos.z) * m_blend_rate;

        dir = get_dir();

        if (input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
            if (m_save_view_distance == 200.0f) {
                m_save_view_distance = 140.0f;
            } else {
                m_save_view_distance = 200.0f;
            }
        }

        m_view_distance += (m_save_view_distance - m_view_distance) * (app_timer.get_frametime_passed_in_seconds() * 5.0f);

        dir.x = dir.x * m_view_distance - dir.x * 80.0f;
        dir.y = dir.y * m_view_distance;
        dir.z = dir.z * m_view_distance - dir.z * 80.0f;

        blend_pos.x = m_blend_pos.x - dir.x;
        blend_pos.y = m_blend_pos.y - dir.y;
        blend_pos.z = m_blend_pos.z - dir.z;
        blend_pos.w = 1.0f;

        blend_pos += m_behind_vec;

        // A line ahead from the camera. Nothing uses it
        {
            Vec4 p1;
            Vec4 p2;

            p1 = get_pos();
            p2.x = p1.x + dir.x * 500.0f;
            p2.y = p1.y + dir.y * 500.0f;
            p2.z = p1.z + dir.z * 500.0f;
        }

        move_to(blend_pos);

        {
            Vec4 test_pos;

            test_pos = get_pos();
            if (test_pos != blend_pos) {
                // nothing under this test in the release
            }
        }
    }

    BaseCamera::execute();
}

/*
================
TrackCamera::update_entity

Looks up the entity that is followed. It is NULL when it has gone
================
*/
void TrackCamera::update_entity()
{
    m_entity_p = (Entity *) object_mgr.get_object_ptr(m_entity_handle);
}

/*
================
TrackCamera::init_get_behind_entity

Begins to swing the camera round until it is behind the entity. Behind goes in steps of ten degrees, so the camera
doesn't follow each small turn of it
================
*/
void TrackCamera::init_get_behind_entity()
{
    m_getting_behind_char = 1;
    {
        Vec3 dir;
        Vec3 nd;
        float angle;

        dir = m_entity_p->get_dir();
        dir.y = 0.0f;
        dir.normalize();

        nd.x = 0.0f;
        nd.y = 0.0f;
        nd.z = 1.0f;

        angle = nd.signed_xz_angle_between(dir) * 180.0f / geom3d::PI;

        if (angle > 0.0f) {
            angle += 5.0f;
        } else {
            angle -= 5.0f;
        }
        angle = (int) (angle / 10.0f) * 10.0f;

        dir = nd;
        nd.y = -1.0f;
        nd.z = 0.0f;
        dir.rotate(angle, nd);

        m_seek_direction.set(dir);
    }
}

/*
================
TrackCamera::init_blend_direction

Begins to swing the camera round until it looks along dir
================
*/
void TrackCamera::init_blend_direction(Vec3 dir)
{
    m_blending_to_direction = 1;
    m_seek_direction.set(dir);
}

/*
================
TrackCamera::blend_direction

Turns the camera around the entity for one frame, until it looks along m_seek_direction
================
*/
void TrackCamera::blend_direction()
{
    float angle;
    float cos_angle;
    float sin_angle;
    const Vec3 &my_pos = get_pos();
    const Vec3 &my_dir = get_dir();                       // our name
    const Vec3 &target_pos = m_entity_p->get_pos();       // our name
    Vec3 pos;
    Vec3 dir;
    Vec3 temp_vec;
    float rotate_behind;

    m_rotate_behind += (7.0f - m_rotate_behind) * (app_timer.get_frametime_passed_in_seconds() * 2.0f);

    angle = my_dir.signed_xz_angle_between(m_seek_direction);
    angle *= app_timer.get_frametime_passed_in_seconds() * m_rotate_behind;
    rotate_behind = angle * 180.0f / geom3d::PI;

    if (rotate_behind < 0.1f && rotate_behind > 0.1f) {     // BUG: the second number should be negative. It is never so
        m_blending_to_direction = 0;
        angle = get_dir().signed_xz_angle_between(m_seek_direction);
    }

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
    teleport(pos);
}

/*
================
TrackCamera::get_behind_entity

Turns the camera around the entity for one frame, the faster the more is left of the way. R1 starts it afresh.
The camera itself stays: m_behind_vec gets the way from the new place back to it, and execute makes use of that
================
*/
void TrackCamera::get_behind_entity()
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
    float rotate_behind;

    if (input_mgr.button_hit(m_input_handle, BUTTON_R1)) {
        init_get_behind_entity();
        {
            // The absolute value: it is worked out three times
            float angle = m_entity_p->get_dir().signed_xz_angle_between(get_dir()) * 180.0f / geom3d::PI > 0.0f
                ? m_entity_p->get_dir().signed_xz_angle_between(get_dir()) * 180.0f / geom3d::PI
                : -(m_entity_p->get_dir().signed_xz_angle_between(get_dir()) * 180.0f / geom3d::PI);

            if (angle > 90.0f) {
                rotate_behind = 0.4f;
            } else {
                rotate_behind = 2.0f;
            }
        }
    } else {
        rotate_behind = 7.0f;
    }

    m_rotate_behind += (rotate_behind - m_rotate_behind) * (app_timer.get_frametime_passed_in_seconds() * 2.0f);

    angle = get_dir().signed_xz_angle_between(m_seek_direction);
    angle *= app_timer.get_frametime_passed_in_seconds() * m_rotate_behind;
    rotate_behind = angle * 180.0f / geom3d::PI;

    if (rotate_behind < 5.0f && rotate_behind > 5.0f) {     // BUG: the second number should be negative. It is never so
        m_getting_behind_char = 0;
        angle = get_dir().signed_xz_angle_between(m_seek_direction);
    }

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
    m_behind_vec = get_pos() - pos;
}

/*
================
TrackCamera::set_entity_to_lookat

From now on the camera follows this entity
================
*/
void TrackCamera::set_entity_to_lookat(Entity &entity)
{
    m_entity_handle = entity.get_handle();
    update_entity();
    aim();

    m_blend_pos = get_pos();
}

/*
================
TrackCamera::set_entity_to_lookat

From now on the camera follows this entity
================
*/
void TrackCamera::set_entity_to_lookat(slong entity_id)
{
    m_entity_handle = entity_id;
    update_entity();
    aim();

    m_blend_pos = get_pos();
}

/*
================
TrackCamera::move_xz

Seen from above, keeps the camera between the inner and the outer radius around the entity.
It moves at most half its collision radius per frame. Should it stand right on the entity, it steps aside and tries again
================
*/
void TrackCamera::move_xz()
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

    teleport(temp_cam_pos);
}

/*
================
TrackCamera::move_y

Keeps the camera at its height above the entity
================
*/
void TrackCamera::move_y()
{
    Vec4 cam_dir;
    float delta_y;                                        // our name

    cam_dir = get_dir();
    cam_dir.y = 0.0f;
    cam_dir.normalize();

    delta_y = m_entity_p->get_pos().y + m_char_track_height + m_height_above_target - get_pos().y;

    move_by(Vec4(0.0f, delta_y, 0.0f, 1.0f));
}

/*
================
TrackCamera::aim

Looks at the entity from the side of the negative x axis, whichever way the entity faces, turned by 20 degrees around z
================
*/
void TrackCamera::aim()
{
    Vec4 dir;
    Vec4 entity_pos;
    Vec4 pos;

    entity_pos = m_entity_p->get_pos();
    pos = entity_pos;
    pos.x -= 250.0f;
    dir = entity_pos - pos;
    dir.normalize();

    {
        Vec4 nd;

        nd.x = 0.0f;
        nd.y = 0.0f;
        nd.z = 1.0f;
        nd.w = 0.0f;

        dir.rotate(20.0f, nd);
    }

    set_dir(dir);
}
