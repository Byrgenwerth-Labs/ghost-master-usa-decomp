// geom3d.cpp -- questions about rays, lines, triangles, boxes (their sides along the axes), spheres and planes

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "geom3d.h"

Vec3 geom3d::up(0.0f, 1.0f, 0.0f);
Vec3 geom3d::origin(0.0f, 0.0f, 0.0f);
Vec3 geom3d::x_axis(1.0f, 0.0f, 0.0f);
Vec3 geom3d::y_axis(0.0f, 1.0f, 0.0f);
Vec3 geom3d::z_axis(0.0f, 0.0f, 1.0f);

/*
================
geom3d::test_ray_aabb_intersect

Does the ray meet the box? Magic Software's test for a box in any direction, with the box's own axes set to those of the world
================
*/
lbool geom3d::test_ray_aabb_intersect(const Vec3 &ray_origin, const Vec3 &ray_direction, const Vec3 &min, const Vec3 &max)
{
    float fWdU[3];
    float fAWdU[3];
    float fDdU[3];
    float fADdU[3];
    float fAWxDdU[3];
    float fRhs;

    Vec3 extent = (max - min) * 0.5f;
    Vec3 kDiff = ray_origin - (min + extent);

    // Is the box beside the ray or behind its start, seen along each axis of the box?
    fWdU[0] = ray_direction.dot(x_axis);
    fAWdU[0] = ABS(fWdU[0]);
    fDdU[0] = kDiff.dot(x_axis);
    fADdU[0] = ABS(fDdU[0]);
    if (fADdU[0] > extent.x && fDdU[0] * fWdU[0] >= 0.0f) {
        return 0;
    }

    fWdU[1] = ray_direction.dot(y_axis);
    fAWdU[1] = ABS(fWdU[1]);
    fDdU[1] = kDiff.dot(y_axis);
    fADdU[1] = ABS(fDdU[1]);
    if (fADdU[1] > extent.y && fDdU[1] * fWdU[1] >= 0.0f) {
        return 0;
    }

    fWdU[2] = ray_direction.dot(z_axis);
    fAWdU[2] = ABS(fWdU[2]);
    fDdU[2] = kDiff.dot(z_axis);
    fADdU[2] = ABS(fDdU[2]);
    if (fADdU[2] > extent.z && fDdU[2] * fWdU[2] >= 0.0f) {
        return 0;
    }

    // The same along the directions that are perpendicular to the ray and to an axis of the box
    Vec3 kWxD = ray_direction.cross(kDiff);

    fAWxDdU[0] = ABS(kWxD.dot(x_axis));
    fRhs = extent.y * fAWdU[2] + extent.z * fAWdU[1];
    if (fAWxDdU[0] > fRhs) {
        return 0;
    }

    fAWxDdU[1] = ABS(kWxD.dot(y_axis));
    fRhs = extent.x * fAWdU[2] + extent.z * fAWdU[0];
    if (fAWxDdU[1] > fRhs) {
        return 0;
    }

    fAWxDdU[2] = ABS(kWxD.dot(z_axis));
    fRhs = extent.x * fAWdU[1] + extent.y * fAWdU[0];
    if (fAWxDdU[2] > fRhs) {
        return 0;
    }

    return 1;
}

/*
================
geom3d::make_min_max

The corners with the smallest and the largest numbers of the box that has both points as corners. w isn't set
================
*/
void geom3d::make_min_max(const Vec4 &pt1, const Vec4 &pt2, Vec4 &min, Vec4 &max)
{
    min.x = pt1.x < pt2.x ? pt1.x : pt2.x;
    min.y = pt1.y < pt2.y ? pt1.y : pt2.y;
    min.z = pt1.z < pt2.z ? pt1.z : pt2.z;
    max.x = pt1.x > pt2.x ? pt1.x : pt2.x;
    max.y = pt1.y > pt2.y ? pt1.y : pt2.y;
    max.z = pt1.z > pt2.z ? pt1.z : pt2.z;
}

/*
================
line_intersects_plane

Does the line go through the plane? point is set only if it does
================
*/
static inline lbool line_intersects_plane(const Vec3 &linev0, const Vec3 &linev1, const Vec4 &plane, Vec3 &point)    // our name
{
    float dot1 = plane.dot(linev0);
    float dot2 = plane.dot(linev1);

    if (dot1 < 0.0f && dot2 < 0.0f) {
        return 0;
    }
    if (dot1 >= 0.0f && dot2 >= 0.0f) {
        return 0;
    }
    if (dot1 < 0.0f) {
        float t = dot1 / (dot1 - dot2);                   // our name
        point = linev0 * (1.0f - t) + linev1 * t;
    } else {
        float t = dot2 / (dot2 - dot1);                   // our name
        point = linev1 * (1.0f - t) + linev0 * t;
    }
    return 1;
}

/*
================
geom3d::clip_tri_to_plane

The line in which a triangle meets a plane. The result says which edges the plane goes through: 1 from corner 0 to 1, 2 from 1 to 2,
4 from 2 to 0. It is 0 when the triangle doesn't meet the plane; linev0 and linev1 then stay as they are
================
*/
ulong geom3d::clip_tri_to_plane(const Vec3 *const *tri, const Vec4 &plane, Vec3 &linev0, Vec3 &linev1)
{
    Vec3 point0;
    Vec3 point1;
    Vec3 point2;
    ulong clip_flag = 0;

    if (line_intersects_plane(*tri[1], *tri[0], plane, point0)) {
        clip_flag += 1;
    }
    if (line_intersects_plane(*tri[2], *tri[1], plane, point1)) {
        clip_flag += 2;
    }
    if (line_intersects_plane(*tri[0], *tri[2], plane, point2)) {
        clip_flag += 4;
    }

    switch (clip_flag) {
    case 0:
        return 0;

    case 3:
        linev0 = point0;
        linev1 = point1;
        break;

    case 5:
        linev0 = point0;
        linev1 = point2;
        break;

    case 6:
        linev0 = point1;
        linev1 = point2;
        break;
    }

    return clip_flag;
}

/*
================
geom3d::point_inside_tri_halfspace

Does the point lie above, below or in the triangle, that is, inside of all its edges?
================
*/
lbool geom3d::point_inside_tri_halfspace(const Vec3 &point, const Vec3 *const *tri, const Vec4 &tri_plane)
{
    Vec4 hspace[3];
    Vec4 tri_edge[3];
    Vec4 tri_edge_normal[3];

    tri_edge[0] = *tri[1] - *tri[0];
    tri_edge[1] = *tri[2] - *tri[1];
    tri_edge[2] = *tri[0] - *tri[2];

    tri_edge[0].normalize3();
    tri_edge[1].normalize3();
    tri_edge[2].normalize3();

    tri_edge_normal[0] = tri_plane.cross(tri_edge[0]);
    tri_edge_normal[1] = tri_plane.cross(tri_edge[1]);
    tri_edge_normal[2] = tri_plane.cross(tri_edge[2]);

    // The planes through the edges, upright on the triangle, with their front to its inside
    hspace[0].make_plane(tri_edge_normal[0], *tri[0]);
    hspace[1].make_plane(tri_edge_normal[1], *tri[1]);
    hspace[2].make_plane(tri_edge_normal[2], *tri[2]);

    if (hspace[0].planetest(point) && hspace[1].planetest(point) && hspace[2].planetest(point)) {
        return 1;
    }
    return 0;
}

/*
================
geom3d::line_intersects_tri_halfspace

Does one end of the line lie above, below or in the triangle? A line that only passes over it with both ends outside doesn't count
================
*/
lbool geom3d::line_intersects_tri_halfspace(const Vec3 &linev0, const Vec3 &linev1, const Vec3 *const *tri, const Vec4 &tri_plane)
{
    if (point_inside_tri_halfspace(linev0, tri, tri_plane)) {
        return 1;
    }
    if (point_inside_tri_halfspace(linev1, tri, tri_plane)) {
        return 1;
    }
    return 0;
}

/*
================
geom3d::line_tri_halfspace_clip

Shortens the line to the part above, below or in the triangle. 0 when nothing is left of it
================
*/
lbool geom3d::line_tri_halfspace_clip(Vec3 &linev0, Vec3 &linev1, const Vec3 *const *tri, const Vec4 &tri_plane)
{
    Vec4 hspace[3];
    Vec4 tri_edge[3];
    Vec4 tri_edge_normal[3];

    tri_edge[0] = *tri[1] - *tri[0];
    tri_edge[1] = *tri[2] - *tri[1];
    tri_edge[2] = *tri[0] - *tri[2];

    tri_edge[0].normalize3();
    tri_edge[1].normalize3();
    tri_edge[2].normalize3();

    tri_edge_normal[0] = tri_plane.cross(tri_edge[0]);
    tri_edge_normal[1] = tri_plane.cross(tri_edge[1]);
    tri_edge_normal[2] = tri_plane.cross(tri_edge[2]);

    // The planes through the edges, upright on the triangle, with their front to its inside
    hspace[0].make_plane(tri_edge_normal[0], *tri[0]);
    hspace[1].make_plane(tri_edge_normal[1], *tri[1]);
    hspace[2].make_plane(tri_edge_normal[2], *tri[2]);

    if (line_plane_clip(linev0, linev1, hspace[0])) {
        if (line_plane_clip(linev0, linev1, hspace[1])) {
            if (line_plane_clip(linev0, linev1, hspace[2])) {
                return 1;
            } else {
                return 0;
            }
        }
    }
    return 0;
}

/*
================
geom3d::line_plane_clip

Shortens the line to the part in front of the plane. 0 when all of it lies behind
================
*/
lbool geom3d::line_plane_clip(Vec3 &linev0, Vec3 &linev1, const Vec4 &plane)
{
    float dot1 = plane.dot(linev0);
    float dot2 = plane.dot(linev1);

    if (dot1 < 0.0f && dot2 < 0.0f) {
        return 0;
    }
    if (dot1 >= 0.0f && dot2 >= 0.0f) {
        return 1;
    }
    if (dot1 < 0.0f) {
        float t = dot1 / (dot1 - dot2);                   // our name
        linev0 = linev0 * (1.0f - t) + linev1 * t;
    } else {
        float t = dot2 / (dot2 - dot1);                   // our name
        linev1 = linev1 * (1.0f - t) + linev0 * t;
    }
    return 1;
}

/*
================
geom3d::line_aabb_clip

Shortens the line to the part inside the box. 0 when nothing is left of it
================
*/
lbool geom3d::line_aabb_clip(Vec3 &linev0, Vec3 &linev1, const Vec3 &min, const Vec3 &max)
{
    Vec4 plane;

    plane.make_plane(Vec4(-1.0f, 0.0f, 0.0f), max);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(1.0f, 0.0f, 0.0f), min);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, -1.0f, 0.0f), max);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, 1.0f, 0.0f), min);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, -1.0f), max);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, 1.0f), min);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return 0;
    }

    return 1;
}

/*
================
geom3d::line_aabb_intersect

Does a part of the line lie inside the box? The same as line_aabb_clip, but the line stays as it is
================
*/
lbool geom3d::line_aabb_intersect(const Vec4 &linev0, const Vec4 &linev1, const Vec4 &min, const Vec4 &max)
{
    Vec4 plane;
    Vec3 v0 = linev0;
    Vec3 v1 = linev1;

    plane.make_plane(Vec4(-1.0f, 0.0f, 0.0f), max);
    if (!line_plane_clip(v0, v1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(1.0f, 0.0f, 0.0f), min);
    if (!line_plane_clip(v0, v1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, -1.0f, 0.0f), max);
    if (!line_plane_clip(v0, v1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, 1.0f, 0.0f), min);
    if (!line_plane_clip(v0, v1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, -1.0f), max);
    if (!line_plane_clip(v0, v1, plane)) {
        return 0;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, 1.0f), min);
    if (!line_plane_clip(v0, v1, plane)) {
        return 0;
    }

    return 1;
}

/*
================
geom3d::nearest_point_on_line

The place nearest to the point on the line through start and end, also beyond them
================
*/
Vec3 geom3d::nearest_point_on_line(const Vec3 &start, const Vec3 &end, const Vec3 &point)
{
    Vec4 plane;
    Vec3 dir = (end - start).unit();

    plane.make_plane(dir, start);

    float distance = plane.planedist(point);              // our name
    Vec3 result = start + distance * dir;

    return result;
}

/*
================
geom3d::ray_tri_intersect

Does the ray go through the front of the triangle? t is then the distance, in lengths of dir (the method of Moller and Trumbore)
================
*/
lbool geom3d::ray_tri_intersect(const Vec3 &orig, const Vec3 &dir, const Vec3 &vert0, const Vec3 &vert1, const Vec3 &vert2, float &t)
{
    float u;
    float v;
    Vec3 edge1;
    Vec3 edge2;
    Vec3 tvec;
    Vec3 pvec;
    Vec3 qvec;
    double det;
    double inv_det;                                       // our name

    edge1 = vert1 - vert0;
    edge2 = vert2 - vert0;

    // Nearly 0 when the ray runs along the triangle, negative when it comes from behind
    pvec = dir.cross(edge2);
    det = edge1.dot(pvec);
    if (det < 0.000001f) {
        return 0;
    }

    // u and v are the place in the triangle, both multiplied with det
    tvec = orig - vert0;
    u = tvec.dot(pvec);
    if (u < 0.0f || u > det) {
        return 0;
    }

    qvec = tvec.cross(edge1);
    v = dir.dot(qvec);
    if (v < 0.0f || u + v > det) {
        return 0;
    }

    // Nobody reads u and v any more
    t = edge2.dot(qvec);
    inv_det = 1.0 / det;
    t *= inv_det;
    u *= inv_det;
    v *= inv_det;

    return 1;
}

/*
================
geom3d::sphere_sphere_collision
================
*/
bool geom3d::sphere_sphere_collision(Vec4 pos1, float radius1, Vec4 pos2, float radius2)
{
    float combined_radius2 = radius1 + radius2;

    combined_radius2 *= combined_radius2;

    Vec4 to_target_origin = pos1 - pos2;
    float distance2 = to_target_origin.length2();         // our name

    if (distance2 - combined_radius2 < 0.0f) {
        return true;
    }
    return false;
}

/*
================
geom3d::aabb_sphere_collision

min_distance is the square of the distance from the centre of the sphere to the box
================
*/
bool geom3d::aabb_sphere_collision(Vec4 aabb_min, Vec4 aabb_max, Vec4 sphere_pos, float sphere_radius)
{
    float min_distance = 0.0f;

    if (sphere_pos.x < aabb_min.x) {
        min_distance += (sphere_pos.x - aabb_min.x) * (sphere_pos.x - aabb_min.x);
    } else if (sphere_pos.x > aabb_max.x) {
        min_distance += (sphere_pos.x - aabb_max.x) * (sphere_pos.x - aabb_max.x);
    }

    if (sphere_pos.y < aabb_min.y) {
        min_distance += (sphere_pos.y - aabb_min.y) * (sphere_pos.y - aabb_min.y);
    } else if (sphere_pos.y > aabb_max.y) {
        min_distance += (sphere_pos.y - aabb_max.y) * (sphere_pos.y - aabb_max.y);
    }

    if (sphere_pos.z < aabb_min.z) {
        min_distance += (sphere_pos.z - aabb_min.z) * (sphere_pos.z - aabb_min.z);
    } else if (sphere_pos.z > aabb_max.z) {
        min_distance += (sphere_pos.z - aabb_max.z) * (sphere_pos.z - aabb_max.z);
    }

    if (min_distance <= sphere_radius * sphere_radius) {
        return true;
    }
    return false;
}

/*
================
geom3d::cylinder_sphere_collision

The cylinder stands upright on cylinder_pos. The centre of the sphere has to lie between its top and its bottom
================
*/
bool geom3d::cylinder_sphere_collision(Vec4 cylinder_pos, float cylinder_radius, float cylinder_height, Vec4 sphere_pos, float sphere_radius)
{
    float combined_radius2 = sphere_radius + cylinder_radius;
    float xz_dist2;

    combined_radius2 *= combined_radius2;

    xz_dist2 = cylinder_pos.distance_xz2(sphere_pos);

    if (xz_dist2 - combined_radius2 < 0.0f) {
        if (sphere_pos.y >= cylinder_pos.y && sphere_pos.y <= cylinder_pos.y + cylinder_height) {
            return true;
        }
        return false;
    }
    return false;
}
