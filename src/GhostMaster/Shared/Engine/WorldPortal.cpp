// WorldPortal.cpp -- the openings between two sectors that one can see through, and what is visible through them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "BaseCamera.h"
#include "CameraMgr.h"
#include "List.h"
#include "geom3d.h"
#include "logging.h"

/*
================
WorldPortal::line_intersects

Does the line from linev0 to linev1 go through the opening, from its front to its back?
================
*/
bool WorldPortal::line_intersects(Vec4 &linev0, Vec4 &linev1)
{
    float dot1;
    float dot2;
    float ratio;
    Vec3 intersection;
    Vec4 temp_intersection;
    Vec4 *curr_vert_p;
    Vec4 edge_vector;                                     // never used
    Vec4 edge_plane_normal;                               // never used

    dot1 = linev0.dot3(m_normal) + m_normal.w;
    dot2 = linev1.dot3(m_normal) + m_normal.w;

    if (dot1 >= 0.0f && dot2 < 0.0f) {
        ratio = dot1 / (dot1 - dot2);

        intersection.set((1.0f - ratio) * linev0.x + ratio * linev1.x,
                (1.0f - ratio) * linev0.y + ratio * linev1.y,
                (1.0f - ratio) * linev0.z + ratio * linev1.z);

        curr_vert_p = m_verts;

        for (long i = 0; i < m_num_verts; i++) {
            temp_intersection = intersection - *curr_vert_p;

            if (temp_intersection.dot3(m_edge_normals[i]) >= 0.0f) {
                return false;
            }

            curr_vert_p++;
        }

        return true;
    }

    return false;
}

/*
================
WorldPortal::get_worldspace_screen

Makes this portal the screen itself: the rectangle in front of the camera that everything is seen through
================
*/
void WorldPortal::get_worldspace_screen(Camera &camera)
{
    const float x_fov = camera.get_fov();                 // our name
    float y_fov = x_fov / (4.0f / 3.0f);
    Matrix screen_to_world;
    Vec3 verts[4];
    slong n;

    screen_to_world = camera.get_inverse_modelview();

    verts[0].z = verts[1].z = verts[2].z = verts[3].z = -camera_mgr.get_near_clip();

    verts[0].x = verts[3].x = tanf(x_fov * geom3d::PI / 180.0f * 0.5f) * verts[0].z;
    verts[1].x = verts[2].x = -verts[0].x;
    verts[0].y = verts[1].y = tanf(y_fov * geom3d::PI / 180.0f * 0.5f) * verts[0].z;
    verts[2].y = verts[3].y = -verts[0].y;

    for (n = 0; n < 4; n++) {
        m_verts[n].x = verts[n].x * screen_to_world.m_elements.m_4x4[0][0]
                + verts[n].y * screen_to_world.m_elements.m_4x4[1][0]
                + verts[n].z * screen_to_world.m_elements.m_4x4[2][0]
                + screen_to_world.m_elements.m_4x4[3][0];

        m_verts[n].y = verts[n].x * screen_to_world.m_elements.m_4x4[0][1]
                + verts[n].y * screen_to_world.m_elements.m_4x4[1][1]
                + verts[n].z * screen_to_world.m_elements.m_4x4[2][1]
                + screen_to_world.m_elements.m_4x4[3][1];

        m_verts[n].z = verts[n].x * screen_to_world.m_elements.m_4x4[0][2]
                + verts[n].y * screen_to_world.m_elements.m_4x4[1][2]
                + verts[n].z * screen_to_world.m_elements.m_4x4[2][2]
                + screen_to_world.m_elements.m_4x4[3][2];

        m_verts[n].w = 1.0f;
    }

    m_num_verts = 4;

    convert_verts_to_planes(m_verts, 4, (Vec4 &) camera.get_pos());

    m_flipside_portal_p = NULL;

    m_normal = -camera.get_dir();
}

/*
================
WorldPortal::convert_verts_to_planes

A plane through each edge and the camera. What can be seen through the opening lies in front of all of them
================
*/
void WorldPortal::convert_verts_to_planes(Vec4 *verts_p, long num_verts, Vec4 &cam_pos)
{
    Vec4 *prev_vert_p = verts_p + num_verts - 1;
    Vec4 *curr_plane_p = m_planes;
    Vec4 vec1;                                            // never used
    Vec4 vec2;                                            // never used

    m_num_planes = num_verts;

    while (num_verts) {
        curr_plane_p->make_plane(*verts_p, *prev_vert_p, cam_pos);

        curr_plane_p++;
        prev_vert_p = verts_p;
        verts_p++;
        num_verts--;
    }
}

/*
================
WorldPortal::debug_draw_ex

The number of each corner and the normal of each edge
================
*/
void WorldPortal::debug_draw_ex()
{
    Vec4 *curr_vert_p = m_verts;
    Vec4 *prev_vert_p = curr_vert_p + m_num_verts - 1;
    long i;

    for (i = 0; i < m_num_verts; i++) {
        dbg_printf(*curr_vert_p, "%d", i);

        Vec4 edge_centre = (*curr_vert_p + *prev_vert_p) * 0.5f;
        Vec4 end = edge_centre + m_edge_normals[i] * 0.25f;

        draw_world_space_line(edge_centre, end, 0x808080, 0x808080);

        prev_vert_p = curr_vert_p;
        curr_vert_p++;
    }
}

/*
================
WorldPortal::debug_draw

Its edges, its normal and what its flags say
================
*/
void WorldPortal::debug_draw()
{
    debug_draw_ex();

    if (m_num_verts) {
        Vec4 centre(0.0f, 0.0f, 0.0f, 1.0f);
        long i;

        for (i = 0; i < m_num_verts - 1; i++) {
            draw_world_space_line(m_verts[i], m_verts[i + 1], 0x8000, 0x8000);
            centre += m_verts[i];
        }

        draw_world_space_line(m_verts[i], m_verts[0], 0x8000, 0x8000);
        centre += m_verts[i];

        centre /= (float) m_num_verts;
        centre.w = 1.0f;

        Vec4 pos = m_verts[0] + m_normal * 100.0f;
        draw_world_space_line(m_verts[0], pos, 0xFF, 0xFF);

        char text[256];
        sprintf(text, "%s %d Verts %d Planes\n", m_name, m_num_verts, m_num_planes);

        if (m_flags & 2) {
            strcat(text, "Occluded\n");
        }
        if (m_flags & 8) {
            strcat(text, "No Flipside\n");
        }
        if (!(m_flags & 1)) {
            strcat(text, "Has XFORM\n");
        }

        dbg_printf(centre, text);
    }
}

/*
================
WorldPortal::clip_portal

Cuts the other portal off at the planes of this one, so that it covers only what can be seen through both, and gives it new planes.
Returns false when nothing is left of it
================
*/
bool WorldPortal::clip_portal(WorldPortal &portal_to_clip)
{
    if (!m_parent_sector_p) {
        // This one is the screen. A portal that it stands in is taken as it is
        if (portal_to_clip.m_normal.planedist((Vec3 &) m_verts[0]) < 5.0f) {
            // BUG: it needs the number of the other one's corners
            portal_to_clip.convert_verts_to_planes(portal_to_clip.m_verts, m_num_verts,
                    (Vec4 &) camera_mgr.get_current_camera().get_pos());
            return true;
        }
    }

    static Vec4 workspace1[64];
    static Vec4 workspace2[64];
    Vec4 *verts_p = portal_to_clip.m_verts;
    Vec4 *results_p = workspace1;
    Vec4 *curr_vert_p;
    Vec4 *prev_vert_p;
    Vec4 *curr_result_p;
    ulong num_verts;
    ulong num_new_verts;
    ulong num_planes = m_num_verts;
    Vec4 *curr_plane_p = m_planes;
    float dot;
    float prev_dot;
    float dot_times_prev;

    num_verts = portal_to_clip.m_num_verts;

    // Sutherland and Hodgman: each plane makes a new polygon out of the last one, in the other workspace
    while (num_planes && num_verts >= 3) {
        curr_vert_p = verts_p;
        prev_vert_p = curr_vert_p + num_verts - 1;

        curr_result_p = results_p;
        num_new_verts = 0;

        prev_dot = curr_plane_p->planedist(*prev_vert_p);

        while (num_verts) {
            dot = curr_plane_p->planedist(*curr_vert_p);

            dot_times_prev = dot * prev_dot;

            if (dot_times_prev < 0.0f) {
                float ratio = dot / (dot - prev_dot);     // our name

                *curr_result_p = *prev_vert_p * ratio + *curr_vert_p * (1.0f - ratio);
                num_new_verts++;
                curr_result_p++;
                if (num_new_verts > 64) {
                    SHUT_DOWN("Too many verts in 'WorldPortal::clip_portal'", 398);
                }
            }

            if (dot >= 0.0f) {
                *curr_result_p = *curr_vert_p;
                num_new_verts++;
                curr_result_p++;
                if (num_new_verts > 64) {
                    SHUT_DOWN("Too many verts in 'WorldPortal::clip_portal'", 409);
                }
            }

            prev_dot = dot;
            prev_vert_p = curr_vert_p;
            num_verts--;
            curr_vert_p++;
        }

        if (results_p == workspace1) {
            verts_p = workspace1;
            results_p = workspace2;
        } else {
            verts_p = workspace2;
            results_p = workspace1;
        }

        num_verts = num_new_verts;
        num_planes--;
        curr_plane_p++;
    }

    if (num_verts < 3) {
        return false;
    }

    // BUG: a portal has room for 16
    if (num_verts > 32) {
        SHUT_DOWN("Too many verts in 'WorldPortal::clip_portal'", 442);
    }

    portal_to_clip.convert_verts_to_planes(verts_p, num_verts, (Vec4 &) camera_mgr.get_current_camera().get_pos());

    return true;
}

/*
================
WorldPortal::is_visible

Does the camera stand in front of it? Up to 10 units behind it count, too
================
*/
bool WorldPortal::is_visible(Camera &camera)
{
    Vec4 cam_pos = camera.get_pos();
    Vec4 local_portal_vert = m_verts[0] - cam_pos;
    bool on_visible_side = local_portal_vert.dot3(m_normal) < 10.0f;

    return on_visible_side;
}

/*
================
WorldPortal::test_sphere_intersection

Can the sphere be seen through the opening?
================
*/
intersect_code_e WorldPortal::test_sphere_intersection(Vec4 &centre, float rad)
{
    long inter = 0;

    for (long p = 0; p < m_num_planes; p++) {
        float dist = -m_planes[p].planedist((Vec3) centre);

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
WorldPortal::create_edge_normals

They lie in the plane of the opening and point out of it
================
*/
void WorldPortal::create_edge_normals()
{
    Vec4 *curr_vert_p = m_verts;
    Vec4 *prev_vert_p = curr_vert_p + m_num_verts - 1;

    for (int i = 0; i < m_num_verts; i++) {
        Vec4 edge_vector = *curr_vert_p - *prev_vert_p;

        m_edge_normals[i] = edge_vector.cross(m_normal);

        prev_vert_p = curr_vert_p;
        curr_vert_p++;
    }
}
