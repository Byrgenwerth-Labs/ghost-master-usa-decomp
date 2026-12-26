// Frustum.cpp -- the six planes around what a camera sees, and tests of points and spheres against them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "CameraMgr.h"
#include "List.h"
#include "MiniFindpath.h"

/*
================
Frustum::generate

Works out the six planes for a camera at pos: near, far, and the four sides. The planes look outwards: a point in front of one
isn't seen. fov is the angle from left to right in degrees, and y_aspect times that the one from top to bottom
================
*/
void Frustum::generate(Vec4 pos, Matrix &matrix, float fov, float y_aspect, float nearf, float farf)
{
    Vec4 x_axis(matrix.m_elements.m_4x4[0][0], matrix.m_elements.m_4x4[1][0], matrix.m_elements.m_4x4[2][0]);
    Vec4 y_axis(matrix.m_elements.m_4x4[0][1], matrix.m_elements.m_4x4[1][1], matrix.m_elements.m_4x4[2][1]);
    Vec4 z_axis(matrix.m_elements.m_4x4[0][2], matrix.m_elements.m_4x4[1][2], matrix.m_elements.m_4x4[2][2]);
    Vec4 minus_x_axis = -x_axis;
    Vec4 minus_y_axis = -y_axis;
    Vec4 minus_z_axis = -z_axis;
    float x_half_fov;
    float y_half_fov;

    x_half_fov = fov * 0.5f;
    y_half_fov = x_half_fov * y_aspect;

    m_planes[2] = x_axis.rotated(x_half_fov, y_axis);
    m_planes[3] = minus_x_axis.rotated(-x_half_fov, y_axis);
    m_planes[4] = y_axis.rotated(-y_half_fov, x_axis);
    m_planes[5] = minus_y_axis.rotated(y_half_fov, x_axis);

    m_planes[2].make_plane(m_planes[2], pos);
    m_planes[3].make_plane(m_planes[3], pos);
    m_planes[4].make_plane(m_planes[4], pos);
    m_planes[5].make_plane(m_planes[5], pos);

    m_planes[0].make_plane(z_axis, pos);
    m_planes[1] = m_planes[0];
    m_planes[0].w += nearf;
    m_planes[1].w += farf;
    m_planes[1] = -m_planes[1];
}

/*
================
Frustum::generate

The same for a matrix of Sony's, which has rows where the other one has columns
================
*/
void Frustum::generate(Vec4 pos, sceVu0FMATRIX &matrix, float fov, float y_aspect, float nearf, float farf)
{
    Vec4 x_axis(matrix[0][0], matrix[0][1], matrix[0][2]);
    Vec4 y_axis(matrix[1][0], matrix[1][1], matrix[1][2]);
    Vec4 z_axis(matrix[2][0], matrix[2][1], matrix[2][2]);
    Vec4 minus_x_axis = -x_axis;
    Vec4 minus_y_axis = -y_axis;
    Vec4 minus_z_axis = -z_axis;
    float x_half_fov;
    float y_half_fov;

    x_half_fov = fov * 0.5f;
    y_half_fov = x_half_fov * y_aspect;

    m_planes[2] = x_axis.rotated(x_half_fov, y_axis);
    m_planes[3] = minus_x_axis.rotated(-x_half_fov, y_axis);
    m_planes[4] = y_axis.rotated(-y_half_fov, x_axis);
    m_planes[5] = minus_y_axis.rotated(y_half_fov, x_axis);

    m_planes[2].make_plane(m_planes[2], pos);
    m_planes[3].make_plane(m_planes[3], pos);
    m_planes[4].make_plane(m_planes[4], pos);
    m_planes[5].make_plane(m_planes[5], pos);

    m_planes[0].make_plane(z_axis, pos);
    m_planes[0].w += nearf;
    m_planes[1] = -m_planes[0];
    m_planes[1].w -= nearf + farf;
}

/*
================
Frustum::point_inside

Is the point between the four sides and beyond the near plane? The far plane isn't tested
================
*/
lbool Frustum::point_inside(const Vec4 &point)
{
    if (m_planes[2].planetest(point)) {
        return 0;
    }
    if (m_planes[3].planetest(point)) {
        return 0;
    }
    if (m_planes[4].planetest(point)) {
        return 0;
    }
    if (m_planes[5].planetest(point)) {
        return 0;
    }
    if (m_planes[0].planetest(point)) {
        return 0;
    }
    return 1;
}

/*
================
Frustum::sphere_intersects

Does the sphere lie outside, inside, or on the edge?
================
*/
intersect_code_e Frustum::sphere_intersects(Vec4 &centre, float rad)
{
    long inter = 0;

    for (long plane = 0; plane < 6; plane++) {
        float dist = m_planes[plane].planedist((Vec3) centre);

        if (dist > rad) {
            return INTER_OUTSIDE;
        }
        if (dist >= -rad) {
            inter++;
        }
    }
    if (inter) {
        return INTER_INTERSECT;
    }
    return INTER_INSIDE;
}

/*
================
Frustum::debug_draw

Draws a line from the middle of the frustum's near end to each of the planes, and a ball where they begin
================
*/
void Frustum::debug_draw(Vec4 &pos)
{
    Vec4 intersection;
    Vec4 centre = pos - m_planes[0] * 200.0f;

    centre.w = 1.0f;

    for (int plane = 0; plane < 6; plane++) {
        float centre_dist;                                // our name
        float end_dist;                                   // our name
        float t;                                          // our name

        intersection = centre + m_planes[plane] * 100000.0f;
        intersection.w = 1.0f;

        centre_dist = m_planes[plane].planedist(centre);
        end_dist = m_planes[plane].planedist(intersection);
        t = centre_dist / (centre_dist - end_dist);

        intersection = intersection * t + centre * (1.0f - t);

        draw_world_space_line(centre, intersection, DBG_GREEN, DBG_GREEN);
    }

    draw_world_space_sphere(centre, 20.0f, NULL);
}

/*
================
Frustum::point_inside

Is the point between the four sides and between the two distances? They take the place of the camera's own near and
far plane. min_dist is the distance to the nearest of the sides, up to the one that the point lies beyond
================
*/
lbool Frustum::point_inside(const Vec4 &point, float near_clip, float far_clip, float &min_dist)
{
    Vec4 near_clip_plane;
    Vec4 far_clip_plane;
    float dist;

    min_dist = 100000.0f;

    near_clip_plane = m_planes[0];
    far_clip_plane = m_planes[1];

    near_clip_plane.w = near_clip_plane.w - camera_mgr.get_near_clip() + near_clip;
    far_clip_plane.w = far_clip_plane.w + camera_mgr.get_far_clip() - far_clip;

    dist = -m_planes[2].planedist(point);
    if (dist < 0.0f) {
        return 0;
    }
    if (dist < min_dist) {
        min_dist = dist;
    }

    dist = -m_planes[3].planedist(point);
    if (dist < 0.0f) {
        return 0;
    }
    if (dist < min_dist) {
        min_dist = dist;
    }

    dist = -m_planes[4].planedist(point);
    if (dist < 0.0f) {
        return 0;
    }
    if (dist < min_dist) {
        min_dist = dist;
    }

    dist = -m_planes[5].planedist(point);
    if (dist < 0.0f) {
        return 0;
    }
    if (dist < min_dist) {
        min_dist = dist;
    }

    dist = -near_clip_plane.planedist(point);
    if (dist < 0.0f) {
        return 0;
    }

    dist = -far_clip_plane.planedist(point);
    if (dist < 0.0f) {
        return 0;
    }
    return 1;
}
