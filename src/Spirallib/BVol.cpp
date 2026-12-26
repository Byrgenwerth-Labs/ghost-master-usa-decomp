// BVol.cpp -- volumes around things (a sphere, a box along the axes, an upright cylinder) and questions about them: does something touch them?

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"

// A box has its lowest corner in m_origin and its size in m_extents. A sphere has its centre in m_origin and its radius in m_extents.x;
// a cylinder stands on m_origin, with its height in m_extents.y

/*
================
BVol::init

The volume of something that stands on origin
================
*/
void BVol::init(bvol_type_e bvol_type, const Vec4 &origin, float radius, float height)
{
    m_type = bvol_type;

    switch (bvol_type) {
    case BVOL_AABB:
    case BVOL_POINTS:
        m_origin.x = origin.x - radius;
        m_origin.y = origin.y;
        m_origin.z = origin.z - radius;

        m_extents.x = radius * 2.0f;
        m_extents.y = height;
        m_extents.z = radius * 2.0f;
        break;

    case BVOL_SPHERE:
        m_origin = origin;
        m_extents.x = radius;
        break;

    case BVOL_CYLINDER:
        m_origin = origin;
        m_extents.x = radius;
        m_extents.y = height;
        break;
    }
}

/*
================
BVol::init_aabb

The box with these corners
================
*/
void BVol::init_aabb(const Vec4 &min, const Vec4 &max)
{
    m_type = BVOL_AABB;
    m_origin = min;
    m_extents = max - min;
}

/*
================
BVol::init_aabb

A box without size, for update_aabb_with_point
================
*/
void BVol::init_aabb(const Vec4 &origin)
{
    m_type = BVOL_AABB;
    m_origin = origin;
    m_extents.set(0.0f, 0.0f, 0.0f, 0.0f);
}

/*
================
BVol::draw_debug

Does nothing in the release
================
*/
void BVol::draw_debug(ulong user_id, const Vec3 &colour) const
{
}

/*
================
BVol::move_by
================
*/
void BVol::move_by(const Vec4 &delta_pos)
{
    if (m_type == BVOL_POINTS) {
        return;
    }
    m_origin += delta_pos;
}

/*
================
BVol::move_to
================
*/
void BVol::move_to(const Vec4 &pos)
{
    if (m_type == BVOL_POINTS) {
        return;
    }
    m_origin = pos;
}

/*
================
BVol::intersects

Do both volumes touch? Only two of the same type can
================
*/
lbool BVol::intersects(const BVol &vol) const
{
    switch (m_type) {
    case BVOL_SPHERE:
        return sphere_intersects(vol);

    case BVOL_AABB:
    case BVOL_POINTS:
        return aabb_intersects(vol);

    case BVOL_CYLINDER:
        return cylinder_intersects(vol);
    }
    return 0;
}

/*
================
BVol::line_intersects

Does a part of the line lie inside? Only for a box, otherwise 0
================
*/
lbool BVol::line_intersects(const Vec3 &v0, const Vec3 &v1) const
{
    switch (m_type) {
    case BVOL_AABB:
        return geom3d::line_aabb_intersect(v0, v1, get_min(), get_max());
    }
    return 0;
}

// On which side of a box the start of a ray lies, seen along one axis          // our names
const ulong RIGHT = 0;                                   // beyond max
const ulong LEFT = 1;                                    // before min
const ulong MIDDLE = 2;

/*
================
BVol::ray_intersects

Where does the ray enter the box? coord is its origin when that lies inside. After Andrew Woo's "Fast Ray-Box Intersection"
================
*/
lbool BVol::ray_intersects(Vec3 &origin, Vec3 &dir, Vec3 &coord) const
{
    Vec3 min = get_min();
    Vec3 max = get_max();
    char inside = 1;
    char quadrant[3];
    int i;
    int whichPlane;
    float maxT[3];
    float candidatePlane[3];

    // The three planes that the ray can enter through
    for (i = 0; i < 3; i++) {
        if (origin[i] < min[i]) {
            quadrant[i] = LEFT;
            candidatePlane[i] = min[i];
            inside = 0;
        } else if (origin[i] > max[i]) {
            quadrant[i] = RIGHT;
            candidatePlane[i] = max[i];
            inside = 0;
        } else {
            quadrant[i] = MIDDLE;
        }

        // BUG: this belongs behind the loop. An origin that lies between min.x and max.x already counts as inside
        if (inside) {
            coord = origin;
            return 1;
        }
    }

    // How far away each of them is
    for (i = 0; i < 3; i++) {
        if (quadrant[i] != MIDDLE && dir[i] != 0.0) {
            maxT[i] = (candidatePlane[i] - origin[i]) / dir[i];
        } else {
            maxT[i] = -1.0f;
        }
    }

    // It can only be the farthest
    whichPlane = 0;
    for (i = 1; i < 3; i++) {
        if (maxT[whichPlane] < maxT[i]) {
            whichPlane = i;
        }
    }

    // Is the ray inside of the box there?
    if (maxT[whichPlane] < 0.0) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        if (whichPlane != i) {
            coord[i] = origin[i] + maxT[whichPlane] * dir[i];
            if (coord[i] < min[i] || coord[i] > max[i]) {
                return 0;
            }
        } else {
            coord[i] = candidatePlane[i];
        }
    }
    return 1;
}

/*
================
line_plane_clip

Shortens the line to the part in front of the plane. false when all of it lies behind. The same as geom3d::line_plane_clip with Vec4;
w takes part, too
================
*/
static bool line_plane_clip(Vec4 &linev0, Vec4 &linev1, Vec4 &plane)
{
    float dot1 = plane.dot(linev0);
    float dot2 = plane.dot(linev1);

    if (dot1 < 0.0f && dot2 < 0.0f) {
        return false;
    }
    if (dot1 >= 0.0f && dot2 >= 0.0f) {
        return true;
    }
    if (dot1 < 0.0f) {
        float t = dot1 / (dot1 - dot2);                   // our name

        linev0 = linev0 * (1.0f - t) + linev1 * t;
    } else {
        float t = dot2 / (dot2 - dot1);                   // our name

        linev1 = linev1 * (1.0f - t) + linev0 * t;
    }
    return true;
}

/*
================
face_plane_clip

Cuts a convex polygon at the plane and keeps the part in front of it (Sutherland and Hodgman). Returns its number of corners, which can
be one more than before
================
*/
static slong face_plane_clip(Vec4 &plane, Vec4 *verts_p, int num_verts, Vec4 *resultverts_p)
{
    Vec4 *curr_in_p = verts_p;
    Vec4 *prev_in_p = &verts_p[num_verts - 1];
    float curr_dot;
    float prev_dot;
    float curr_times_prev_dot;
    Vec4 *curr_out_p = resultverts_p;
    slong num_out = 0;

    prev_dot = plane.planedist(*prev_in_p);

    while (num_verts) {
        curr_dot = plane.planedist(*curr_in_p);

        curr_times_prev_dot = curr_dot * prev_dot;

        if (curr_times_prev_dot < 0.0f) {
            float t = curr_dot / (curr_dot - prev_dot);   // our name

            *curr_out_p = *prev_in_p * t + *curr_in_p * (1.0f - t);
            curr_out_p++;
            num_out++;
        }

        if (curr_dot >= 0.0f) {
            *curr_out_p = *curr_in_p;
            curr_out_p++;
            num_out++;
        }

        prev_in_p = curr_in_p;
        prev_dot = curr_dot;
        num_verts--;
        curr_in_p++;
    }
    return num_out;
}

/*
================
line_box_clip

Shortens the line to the part inside the box. false when nothing is left of it
================
*/
bool line_box_clip(Vec4 &linev0, Vec4 &linev1, BVol &box)
{
    Vec4 plane;

    plane.make_plane(Vec4(-1.0f, 0.0f, 0.0f), box.get_max());
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(1.0f, 0.0f, 0.0f), box.get_min());
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, -1.0f, 0.0f), box.get_max());
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, 1.0f, 0.0f), box.get_min());
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, -1.0f), box.get_max());
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, 1.0f), box.get_min());
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    return true;
}

/*
================
line_box_clip
================
*/
static bool line_box_clip(Vec4 &linev0, Vec4 &linev1, Vec4 &min, Vec4 &max)
{
    Vec4 plane;

    plane.make_plane(Vec4(-1.0f, 0.0f, 0.0f), max);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(1.0f, 0.0f, 0.0f), min);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, -1.0f, 0.0f), max);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, 1.0f, 0.0f), min);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, -1.0f), max);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    plane.make_plane(Vec4(0.0f, 0.0f, 1.0f), min);
    if (!line_plane_clip(linev0, linev1, plane)) {
        return false;
    }

    return true;
}

/*
================
tri_box_clip

Does a part of the triangle lie inside the box?
================
*/
static bool tri_box_clip(Vec4 &tv0, Vec4 &tv1, Vec4 &tv2, BVol &box)
{
    Vec4 verts[16];
    Vec4 tempverts[16];
    ulong num_verts;
    ulong num_results;

    Vec4 bmin = box.get_min();
    Vec4 bmax = box.get_max();
    Vec4 planes[6];

    planes[0].make_plane(Vec4(1.0f, 0.0f, 0.0f), bmin);
    planes[1].make_plane(Vec4(0.0f, 1.0f, 0.0f), bmin);
    planes[2].make_plane(Vec4(0.0f, 0.0f, 1.0f), bmin);
    planes[3].make_plane(Vec4(-1.0f, 0.0f, 0.0f), bmax);
    planes[4].make_plane(Vec4(0.0f, -1.0f, 0.0f), bmax);
    planes[5].make_plane(Vec4(0.0f, 0.0f, -1.0f), bmax);

    verts[0] = tv0;
    verts[1] = tv1;
    verts[2] = tv2;
    num_verts = 3;

    for (int p = 0; p < 6; p++) {
        num_results = face_plane_clip(planes[p], verts, num_verts, tempverts);
        if (num_results < 3) {
            return false;
        }
        memcpy(verts, tempverts, num_results * sizeof(Vec4));
        num_verts = num_results;
    }
    return true;
}

/*
================
tri_box_clip

The part of the triangle that lies inside the box, a polygon with up to nine corners. Returns their number, 0 when it lies outside
================
*/
static int tri_box_clip(Vec4 &tv0, Vec4 &tv1, Vec4 &tv2, BVol &box, Vec4 *results_p)
{
    Vec4 verts[16];
    Vec4 tempverts[16];
    ulong num_verts;
    ulong num_results;

    Vec4 bmin = box.get_min();
    Vec4 bmax = box.get_max();
    Vec4 planes[6];

    planes[0].make_plane(Vec4(1.0f, 0.0f, 0.0f), bmin);
    planes[1].make_plane(Vec4(0.0f, 1.0f, 0.0f), bmin);
    planes[2].make_plane(Vec4(0.0f, 0.0f, 1.0f), bmin);
    planes[3].make_plane(Vec4(-1.0f, 0.0f, 0.0f), bmax);
    planes[4].make_plane(Vec4(0.0f, -1.0f, 0.0f), bmax);
    planes[5].make_plane(Vec4(0.0f, 0.0f, -1.0f), bmax);

    verts[0] = tv0;
    verts[1] = tv1;
    verts[2] = tv2;
    num_verts = 3;

    for (int p = 0; p < 6; p++) {
        num_results = face_plane_clip(planes[p], verts, num_verts, tempverts);
        if (num_results < 3) {
            return 0;
        }
        memcpy(verts, tempverts, num_results * sizeof(Vec4));
        num_verts = num_results;
    }
    memcpy(results_p, tempverts, num_results * sizeof(Vec4));
    return num_results;
}

/*
================
BVol::intersects_tri

Does the triangle touch the box?
================
*/
lbool BVol::intersects_tri(const Vec4 *points_p) const
{
    Vec4 vmin = get_min();
    Vec4 vmax = get_max();
    unsigned int tri_vert_flag[3];
    int i;

    // One bit for each side of the box that a corner lies on the inner side of
    for (i = 0; i < 3; i++) {
        tri_vert_flag[i] = 0;

        if (points_p[i].x > vmin.x) {
            tri_vert_flag[i] |= 0x1;
        }
        if (points_p[i].x < vmax.x) {
            tri_vert_flag[i] |= 0x2;
        }
        if (points_p[i].y > vmin.y) {
            tri_vert_flag[i] |= 0x4;
        }
        if (points_p[i].y < vmax.y) {
            tri_vert_flag[i] |= 0x8;
        }
        if (points_p[i].z > vmin.z) {
            tri_vert_flag[i] |= 0x10;
        }
        if (points_p[i].z < vmax.z) {
            tri_vert_flag[i] |= 0x20;
        }

        // A corner inside of all six
        if (tri_vert_flag[i] == 0x3F) {
            return 1;
        }
    }

    // All three outside of the same side
    if ((tri_vert_flag[0] | tri_vert_flag[1] | tri_vert_flag[2]) != 0x3F) {
        return 0;
    }

    // Do the corners of the box lie on both sides of the triangle's plane?
    Vec4 plane;
    Vec4 aabb_vert[8];
    float vertdist;
    float min_dist = 99999.0f;
    float max_dist = -99999.0f;

    plane.make_plane(points_p[0], points_p[1], points_p[2]);

    for (i = 0; i < 8; i++) {
        aabb_vert[i] = get_aabb_vert(i);

        if (plane.planetest(aabb_vert[i])) {
            // nothing under this test in the release
        }

        vertdist = plane.planedist(aabb_vert[i]);

        max_dist = max_dist > vertdist ? max_dist : vertdist;
        min_dist = min_dist < vertdist ? min_dist : vertdist;
    }

    if (min_dist >= -0.01 || max_dist <= 0.01) {
        return 0;
    }

    // Is all of the box outside of one edge?
    Vec4 tri_plane;

    for (i = 0; i < 3; i++) {
        ulong num_aabb_verts_behind = 0;

        tri_plane.make_plane(points_p[i], points_p[(i + 1) % 3], points_p[i] + plane);

        for (int j = 0; j < 8; j++) {
            if (!tri_plane.planetest(aabb_vert[j])) {
                num_aabb_verts_behind++;
            }
        }

        if (num_aabb_verts_behind == 0) {
            return 0;
        }
    }
    return 1;
}

/*
================
BVol::sphere_intersects

Do two spheres touch? 0 when the other volume is no sphere
================
*/
inline lbool BVol::sphere_intersects(const BVol &vol) const
{
    switch (vol.m_type) {
    case BVOL_SPHERE: {
        float combined_radius2;
        Vec4 to_target_origin = m_origin - vol.m_origin;

        combined_radius2 = m_extents.x + vol.m_extents.x;
        combined_radius2 *= combined_radius2;

        float distance2 = to_target_origin.length2();     // our name

        if (distance2 - combined_radius2 < 0.0f) {
            return 1;
        }
        break;
    }
    }
    return 0;
}

/*
================
BVol::aabb_intersects

Do two boxes touch? 0 when the other volume is no box
================
*/
inline lbool BVol::aabb_intersects(const BVol &vol) const
{
    Vec4 mmin = get_min(), mmax = get_max();
    Vec4 vmin = vol.get_min(), vmax = vol.get_max();

    switch (vol.m_type) {
    case BVOL_AABB:
        if (mmax.x < vmin.x) {
            return 0;
        }
        if (mmin.x > vmax.x) {
            return 0;
        }

        if (mmax.y < vmin.y) {
            return 0;
        }
        if (mmin.y > vmax.y) {
            return 0;
        }

        if (mmax.z < vmin.z) {
            return 0;
        }
        if (mmin.z > vmax.z) {
            return 0;
        }

        return 1;
    }
    return 0;
}

/*
================
BVol::cylinder_intersects

Isn't written: always 0
================
*/
inline lbool BVol::cylinder_intersects(const BVol &vol) const
{
    return 0;
}

/*
================
BVol::update_aabb_with_point

Makes the box larger so that it contains the point
================
*/
void BVol::update_aabb_with_point(const Vec4 &point)
{
    Vec4 mx = get_max();
    Vec4 mn = get_min();

    if (point.x > mx.x) {
        mx.x = point.x;
    } else if (point.x < mn.x) {
        mn.x = point.x;
    }

    if (point.y > mx.y) {
        mx.y = point.y;
    } else if (point.y < mn.y) {
        mn.y = point.y;
    }

    if (point.z > mx.z) {
        mx.z = point.z;
    } else if (point.z < mn.z) {
        mn.z = point.z;
    }

    set_aabb(mn, mx);
}

/*
================
BVol::set_aabb

m_type stays as it is
================
*/
void BVol::set_aabb(const Vec4 &min, const Vec4 &max)
{
    m_origin = min;
    m_extents = max - min;
}

/*
================
BVol::get_aabb

The box around the volume. Only for boxes and spheres; otherwise min and max stay as they are
================
*/
void BVol::get_aabb(Vec3 &min, Vec3 &max) const
{
    switch (m_type) {
    case BVOL_AABB:
        min = m_origin;
        max = m_origin + m_extents;
        break;

    case BVOL_SPHERE: {
        Vec4 extents(m_extents.x, m_extents.x, m_extents.x);

        min = m_origin - extents;
        max = m_origin + extents;
        break;
    }

    case BVOL_CYLINDER:
        break;
    }
}

/*
================
BVol::get_min

The lowest corner of a box. The origin of the world for every other volume
================
*/
Vec3 BVol::get_min() const
{
    switch (m_type) {
    case BVOL_AABB:
        return Vec3(m_origin.x, m_origin.y, m_origin.z);

    default:
        return Vec3(0.0f, 0.0f, 0.0f);
    }
}

/*
================
BVol::get_max

The highest corner of a box. The origin of the world for every other volume
================
*/
Vec3 BVol::get_max() const
{
    switch (m_type) {
    case BVOL_AABB:
        return Vec3(m_origin.x + m_extents.x, m_origin.y + m_extents.y, m_origin.z + m_extents.z);

    default:
        return Vec3(0.0f, 0.0f, 0.0f);
    }
    // never reached
    return m_origin + m_extents;
}

/*
================
BVol::get_aabb_vert

One of the eight corners of a box. Each bit of the number chooses the higher side: 1 for x, 2 for y, 4 for z
================
*/
Vec3 BVol::get_aabb_vert(ulong vert_index) const
{
    Vec3 result;

    if (vert_index & 1) {
        result.x = m_origin.x + m_extents.x;
    } else {
        result.x = m_origin.x;
    }
    if (vert_index & 2) {
        result.y = m_origin.y + m_extents.y;
    } else {
        result.y = m_origin.y;
    }
    if (vert_index & 4) {
        result.z = m_origin.z + m_extents.z;
    } else {
        result.z = m_origin.z;
    }

    return result;
}

/*
================
BVol::serialise

Writes the volume to a file. The release writes only the type: Vec4::serialise does nothing there
================
*/
void BVol::serialise(FILE *fp)
{
    fprintf(fp, "BVol %d\n", m_type);
    m_origin.serialise(fp);
    m_extents.serialise(fp);
    m_swept_min.serialise(fp);
    m_swept_max.serialise(fp);
}

/*
================
BVol::deserialise
================
*/
void BVol::deserialise(FILE *fp)
{
    fscanf(fp, "BVol %d\n", (int *) &m_type);
    m_origin.deserialise(fp);
    m_extents.deserialise(fp);
    m_swept_min.deserialise(fp);
    m_swept_max.deserialise(fp);
}

/*
================
line_line_dist

The distance between two lines with ends, and where on them the closest points lie (s and t, 0 to 1). After Magic Software's
MinLineSegmentLineSegment: the squared distance is A*s*s + 2*B*s*t + C*t*t + 2*D*s + 2*E*t + F, and the point (s, t) where it is smallest
lies in the unit square (region 0) or beyond one of its sides or corners (1 to 8)
================
*/
static float line_line_dist(const Vec4 &line0v0, const Vec4 &line0v1, const Vec4 &line1v0, const Vec4 &line1v1, float &s, float &t)
{
    Vec4 line0_dir = line0v1 - line0v0;
    Vec4 line1_dir = line1v1 - line1v0;
    Vec4 diff = line0v0 - line1v0;
    float A;
    float B;
    float C;
    float D;
    float E;
    float F;
    float det;
    float tmp;

    A = line0_dir.dot3(line0_dir);
    B = -line0_dir.dot3(line1_dir);
    C = line1_dir.dot3(line1_dir);
    D = line0_dir.dot3(diff);
    F = diff.dot3(diff);
    // BUG: a negative value only changes the sign of its first term, here and in all the distances below
    det = ABS(A * C - B * B);

    if (det >= 0.00001f) {
        // The lines aren't parallel
        E = -line1_dir.dot3(diff);
        s = B * E - C * D;
        t = B * D - A * E;

        if (s >= 0.0f) {
            if (s <= det) {
                if (t >= 0.0f) {
                    if (t <= det) {
                        // Region 0: both points lie within the lines
                        float invDet = 1.0f / det;

                        s *= invDet;
                        t *= invDet;
                        return sqrtf(ABS((s * (A * s + B * t + 2.0f * D) + t * (B * s + C * t + 2.0f * E) + F)));
                    } else {
                        // Region 3
                        t = 1.0f;
                        tmp = B + D;
                        if (tmp >= 0.0f) {
                            s = 0.0f;
                            return sqrtf(ABS(C + 2.0f * E + F));
                        } else if (-tmp >= A) {
                            s = 1.0f;
                            return sqrtf(ABS(A + C + F + 2.0f * (E + tmp)));
                        } else {
                            s = -tmp / A;
                            return sqrtf(ABS(tmp * s + C + 2.0f * E + F));
                        }
                    }
                } else {
                    // Region 7
                    t = 0.0f;
                    if (D >= 0.0f) {
                        s = 0.0f;
                        return sqrtf(ABS(F));
                    } else if (-D >= A) {
                        s = 1.0f;
                        return sqrtf(ABS(A + 2.0f * D + F));
                    } else {
                        s = -D / A;
                        return sqrtf(ABS(D * s + F));
                    }
                }
            } else {
                if (t >= 0.0f) {
                    if (t <= det) {
                        // Region 1
                        s = 1.0f;
                        tmp = B + E;
                        if (tmp >= 0.0f) {
                            t = 0.0f;
                            return sqrtf(ABS(A + 2.0f * D + F));
                        } else if (-tmp >= C) {
                            t = 1.0f;
                            return sqrtf(ABS(A + C + F + 2.0f * (D + tmp)));
                        } else {
                            t = -tmp / C;
                            return sqrtf(ABS(tmp * t + A + 2.0f * D + F));
                        }
                    } else {
                        // Region 2
                        tmp = B + D;
                        if (-tmp <= A) {
                            t = 1.0f;
                            if (tmp >= 0.0f) {
                                s = 0.0f;
                                return sqrtf(ABS(C + 2.0f * E + F));
                            } else {
                                s = -tmp / A;
                                return sqrtf(ABS(tmp * s + C + 2.0f * E + F));
                            }
                        } else {
                            s = 1.0f;
                            tmp = B + E;
                            if (tmp >= 0.0f) {
                                t = 0.0f;
                                return sqrtf(ABS(A + 2.0f * D + F));
                            } else if (-tmp >= C) {
                                t = 1.0f;
                                return sqrtf(ABS(A + C + F + 2.0f * (D + tmp)));
                            } else {
                                t = -tmp / C;
                                return sqrtf(ABS(tmp * t + A + 2.0f * D + F));
                            }
                        }
                    }
                } else {
                    // Region 8
                    if (-D < A) {
                        t = 0.0f;
                        if (D >= 0.0f) {
                            s = 0.0f;
                            return sqrtf(ABS(F));
                        } else {
                            s = -D / A;
                            return sqrtf(ABS(D * s + F));
                        }
                    } else {
                        s = 1.0f;
                        tmp = B + E;
                        if (tmp >= 0.0f) {
                            t = 0.0f;
                            return sqrtf(ABS(A + 2.0f * D + F));
                        } else if (-tmp >= C) {
                            t = 1.0f;
                            return sqrtf(ABS(A + C + F + 2.0f * (D + tmp)));
                        } else {
                            t = -tmp / C;
                            return sqrtf(ABS(tmp * t + A + 2.0f * D + F));
                        }
                    }
                }
            }
        } else {
            if (t >= 0.0f) {
                if (t <= det) {
                    // Region 5
                    s = 0.0f;
                    if (E >= 0.0f) {
                        t = 0.0f;
                        return sqrtf(ABS(F));
                    } else if (-E >= C) {
                        t = 1.0f;
                        return sqrtf(ABS(C + 2.0f * E + F));
                    } else {
                        t = -E / C;
                        return sqrtf(ABS(E * t + F));
                    }
                } else {
                    // Region 4
                    tmp = B + D;
                    if (tmp < 0.0f) {
                        t = 1.0f;
                        if (-tmp >= A) {
                            s = 1.0f;
                            return sqrtf(ABS(A + C + F + 2.0f * (E + tmp)));
                        } else {
                            s = -tmp / A;
                            return sqrtf(ABS(tmp * s + C + 2.0f * E + F));
                        }
                    } else {
                        s = 0.0f;
                        if (E >= 0.0f) {
                            t = 0.0f;
                            return sqrtf(ABS(F));
                        } else if (-E >= C) {
                            t = 1.0f;
                            return sqrtf(ABS(C + 2.0f * E + F));
                        } else {
                            t = -E / C;
                            return sqrtf(ABS(E * t + F));
                        }
                    }
                }
            } else {
                // Region 6
                if (D < 0.0f) {
                    t = 0.0f;
                    if (-D >= A) {
                        s = 1.0f;
                        return sqrtf(ABS(A + 2.0f * D + F));
                    } else {
                        s = -D / A;
                        return sqrtf(ABS(D * s + F));
                    }
                } else {
                    s = 0.0f;
                    if (E >= 0.0f) {
                        t = 0.0f;
                        return sqrtf(ABS(F));
                    } else if (-E >= C) {
                        t = 1.0f;
                        return sqrtf(ABS(C + 2.0f * E + F));
                    } else {
                        t = -E / C;
                        return sqrtf(ABS(E * t + F));
                    }
                }
            }
        }
    } else {
        // The lines are parallel
        if (B > 0.0f) {
            // They run in opposite directions
            if (D >= 0.0f) {
                s = 0.0f;
                t = 0.0f;
                return sqrtf(ABS(F));
            } else if (-D <= A) {
                s = -D / A;
                t = 0.0f;
                return sqrtf(ABS(D * s + F));
            } else {
                E = -line1_dir.dot3(diff);
                s = 1.0f;
                tmp = A + D;
                if (-tmp >= B) {
                    t = 1.0f;
                    return sqrtf(ABS(A + C + F + 2.0f * (B + D + E)));
                } else {
                    t = -tmp / B;
                    return sqrtf(ABS(A + 2.0f * D + F + t * (C * t + 2.0f * (B + E))));
                }
            }
        } else {
            // They run in the same direction
            if (-D >= A) {
                s = 1.0f;
                t = 0.0f;
                return sqrtf(ABS(A + 2.0f * D + F));
            } else if (D <= 0.0f) {
                s = -D / A;
                t = 0.0f;
                return sqrtf(ABS(D * s + F));
            } else {
                E = -line1_dir.dot3(diff);
                s = 0.0f;
                if (D >= -B) {
                    t = 1.0f;
                    return sqrtf(ABS(C + 2.0f * E + F));
                } else {
                    t = -D / B;
                    return sqrtf(ABS(F + t * (2.0f * E + C * t)));
                }
            }
        }
    }
}

/*
================
line_plane_intersect

Where the line through both points meets the plane, also beyond them
================
*/
Vec4 line_plane_intersect(const Vec4 &linev0, const Vec4 &linev1, Vec4 &plane)
{
    float dot1 = plane.planedist(linev0);                 // our name
    float dot2 = plane.planedist(linev1);                 // our name
    float t = dot1 / (dot1 - dot2);                       // our name
    Vec4 result = linev0 * (1.0f - t) + linev1 * t;

    return result;
}
