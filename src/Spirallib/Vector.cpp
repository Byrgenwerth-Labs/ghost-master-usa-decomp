// Vector.cpp -- the longer functions of the vectors: products with a matrix, rotations, planes. The short ones are in Vector.h

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Matrix.h"
#include "Vector.h"

// ---------------------------------------------------------------- Vec4

/*
================
Vec4::operator=

A point: w becomes 1
================
*/
Vec4 &Vec4::operator=(const Vec3 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    w = 1.0f;
    return *this;
}

/*
================
Vec4::operator*

The point where the matrix moves this one: its first three rows and columns turn and scale, [3][0] to [3][2] are added. w isn't read,
and becomes 1
================
*/
Vec4 Vec4::operator*(const Matrix &mat) const
{
    Vec4 vec;

    vec.x = mat.m_elements.m_4x4[0][0] * x +
            mat.m_elements.m_4x4[0][1] * y +
            mat.m_elements.m_4x4[0][2] * z +
            mat.m_elements.m_4x4[3][0];

    vec.y = mat.m_elements.m_4x4[1][0] * x +
            mat.m_elements.m_4x4[1][1] * y +
            mat.m_elements.m_4x4[1][2] * z +
            mat.m_elements.m_4x4[3][1];

    vec.z = mat.m_elements.m_4x4[2][0] * x +
            mat.m_elements.m_4x4[2][1] * y +
            mat.m_elements.m_4x4[2][2] * z +
            mat.m_elements.m_4x4[3][2];

    vec.w = 1.0f;

    return vec;
}

/*
================
Vec4::rotated

This point, turned around an axis through the origin. axis can have any length but 0
================
*/
Vec4 Vec4::rotated(float degrees, const Vec4 &axis)
{
    Matrix matrix;
    float rads;
    float cos_val;
    float sin_val;
    float ab, bc, ca;
    float t;
    float av[4];
    float gaxis[4];
    float oolength;

    av[0] = axis.x;
    av[1] = axis.y;
    av[2] = axis.z;
    av[3] = 0.0f;

    oolength = 1.0f / sqrtf(av[0] * av[0] + av[1] * av[1] + av[2] * av[2]);
    gaxis[0] = av[0] * oolength;
    gaxis[1] = av[1] * oolength;
    gaxis[2] = av[2] * oolength;
    gaxis[3] = 0.0f;

    rads = degrees * (3.1415927f / 180.0f);

    sin_val = sinf(rads);
    cos_val = cosf(rads);

    ab = gaxis[0] * gaxis[1] * (1.0f - cos_val);
    bc = gaxis[1] * gaxis[2] * (1.0f - cos_val);
    ca = gaxis[2] * gaxis[0] * (1.0f - cos_val);

    matrix.m_elements.m_4x4[0][3] = 0.0f;
    matrix.m_elements.m_4x4[1][3] = 0.0f;
    matrix.m_elements.m_4x4[2][3] = 0.0f;
    matrix.m_elements.m_4x4[3][0] = 0.0f;
    matrix.m_elements.m_4x4[3][1] = 0.0f;
    matrix.m_elements.m_4x4[3][2] = 0.0f;
    matrix.m_elements.m_4x4[3][3] = 1.0f;

    t = gaxis[0] * gaxis[0];
    matrix.m_elements.m_4x4[0][0] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[2][1] = bc - gaxis[0] * sin_val;
    matrix.m_elements.m_4x4[1][2] = bc + gaxis[0] * sin_val;

    t = gaxis[1] * gaxis[1];
    matrix.m_elements.m_4x4[1][1] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[2][0] = ca + gaxis[1] * sin_val;
    matrix.m_elements.m_4x4[0][2] = ca - gaxis[1] * sin_val;

    t = gaxis[2] * gaxis[2];
    matrix.m_elements.m_4x4[2][2] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[1][0] = ab - gaxis[2] * sin_val;
    matrix.m_elements.m_4x4[0][1] = ab + gaxis[2] * sin_val;

    return *this * matrix;
}

/*
================
Vec4::rotate

Turns this point around an axis through the origin
================
*/
void Vec4::rotate(float degrees, const Vec4 &axis)
{
    *this = rotated(degrees, axis);
}

/*
================
Vec4::Vec4

A point: w becomes 1
================
*/
Vec4::Vec4(const Vec3 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    w = 1.0f;
}

/*
================
Vec4::make_plane

The plane through three points. Seen from its front they run anticlockwise
================
*/
void Vec4::make_plane(const Vec3 &point1, const Vec3 &point2, const Vec3 &point3)
{
    Vec4 v1;
    Vec4 v2;
    Vec4 normal;

    v1 = Vec4(point2 - point1);
    v2 = Vec4(point3 - point1);
    normal = v1.cross(v2);
    make_plane(normal, point1);
}

/*
================
Vec4::make_plane

The plane through a point. normal can have any length but 0
================
*/
void Vec4::make_plane(const Vec3 &normal, const Vec3 &point)
{
    *this = normal.unit();
    w = -dot3(point);
}

/*
================
Vec4::dot

For a plane this is the distance of the point, negative behind it
================
*/
float Vec4::dot(const Vec3 &v) const
{
    return x * v.x + y * v.y + z * v.z + w;
}

/*
================
Vec4::project_point

The place on this plane that is nearest to the point
================
*/
Vec3 Vec4::project_point(const Vec3 &point) const
{
    float distance = planedist(point);                    // our name

    return point - distance * Vec3(*this);
}

/*
================
Vec4::line_intersects

Does the line from linev0 to linev1 go through this plane? intersection is set only if it does
================
*/
lbool Vec4::line_intersects(const Vec3 &linev0, const Vec3 &linev1, Vec3 &intersection)
{
    float dot1 = dot(linev0);
    float dot2 = dot(linev1);

    if (dot1 < 0.0f && dot2 < 0.0f) {
        return 0;
    }
    if (dot1 >= 0.0f && dot2 >= 0.0f) {
        return 0;
    }
    float ratio = dot1 / (dot1 - dot2);                   // our name

    intersection = linev0 * (1.0f - ratio) + linev1 * ratio;
    return 1;
}

/*
================
Vec4::inf_line_intersects

Where the line through both points meets this plane, also beyond them. The place half way when the line is nearly parallel to the plane
================
*/
void Vec4::inf_line_intersects(const Vec3 &linev0, const Vec3 &linev1, Vec3 &intersection)
{
    float ratio;
    float dot1 = dot(linev0);
    float dot2 = dot(linev1);

    // BUG: the second arm should be -(dot1 - dot2)
    if (ABS(dot1 - dot2) < 0.001f) {
        ratio = 0.5f;
    } else {
        ratio = dot1 / (dot1 - dot2);
    }
    intersection = linev0 * (1.0f - ratio) + linev1 * ratio;
}

/*
================
Vec4::ray_intersects

Does the ray go through this plane? intersection is set only if it does
================
*/
lbool Vec4::ray_intersects(const Vec3 &origin, const Vec3 &direction, Vec3 &intersection)
{
    Vec3 pt = origin + direction;
    float dot1 = planedist(origin);                       // our name
    float dot2 = planedist(pt);                           // our name
    float ratio = dot1 / (dot1 - dot2);                   // our name

    if (ratio < 0.0f) {
        return 0;
    } else {
        intersection = origin + ratio * direction;
        return 1;
    }
}

// ---------------------------------------------------------------- Vec3

/*
================
Vec3::operator*

The point where the matrix moves this one
================
*/
Vec3 Vec3::operator*(const Matrix &mat) const
{
    Vec3 vec;

    vec.x = mat.m_elements.m_4x4[0][0] * x +
            mat.m_elements.m_4x4[0][1] * y +
            mat.m_elements.m_4x4[0][2] * z +
            mat.m_elements.m_4x4[3][0];

    vec.y = mat.m_elements.m_4x4[1][0] * x +
            mat.m_elements.m_4x4[1][1] * y +
            mat.m_elements.m_4x4[1][2] * z +
            mat.m_elements.m_4x4[3][1];

    vec.z = mat.m_elements.m_4x4[2][0] * x +
            mat.m_elements.m_4x4[2][1] * y +
            mat.m_elements.m_4x4[2][2] * z +
            mat.m_elements.m_4x4[3][2];

    return vec;
}

/*
================
Vec3::rotated

This point, turned around an axis through the origin. axis can have any length but 0
================
*/
Vec3 Vec3::rotated(float degrees, const Vec3 &axis)
{
    Matrix matrix;
    float rads;
    float cos_val;
    float sin_val;
    float ab, bc, ca;
    float t;
    float av[4];
    float gaxis[4];
    float oolength;

    av[0] = axis.x;
    av[1] = axis.y;
    av[2] = axis.z;
    av[3] = 0.0f;

    oolength = 1.0f / sqrtf(av[0] * av[0] + av[1] * av[1] + av[2] * av[2]);
    gaxis[0] = av[0] * oolength;
    gaxis[1] = av[1] * oolength;
    gaxis[2] = av[2] * oolength;
    gaxis[3] = 0.0f;

    rads = degrees * 3.1415927f / 180.0f;

    sin_val = sinf(rads);
    cos_val = cosf(rads);

    ab = gaxis[0] * gaxis[1] * (1.0f - cos_val);
    bc = gaxis[1] * gaxis[2] * (1.0f - cos_val);
    ca = gaxis[2] * gaxis[0] * (1.0f - cos_val);

    matrix.m_elements.m_4x4[0][3] = 0.0f;
    matrix.m_elements.m_4x4[1][3] = 0.0f;
    matrix.m_elements.m_4x4[2][3] = 0.0f;
    matrix.m_elements.m_4x4[3][0] = 0.0f;
    matrix.m_elements.m_4x4[3][1] = 0.0f;
    matrix.m_elements.m_4x4[3][2] = 0.0f;
    matrix.m_elements.m_4x4[3][3] = 1.0f;

    t = gaxis[0] * gaxis[0];
    matrix.m_elements.m_4x4[0][0] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[2][1] = bc - gaxis[0] * sin_val;
    matrix.m_elements.m_4x4[1][2] = bc + gaxis[0] * sin_val;

    t = gaxis[1] * gaxis[1];
    matrix.m_elements.m_4x4[1][1] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[2][0] = ca + gaxis[1] * sin_val;
    matrix.m_elements.m_4x4[0][2] = ca - gaxis[1] * sin_val;

    t = gaxis[2] * gaxis[2];
    matrix.m_elements.m_4x4[2][2] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[1][0] = ab - gaxis[2] * sin_val;
    matrix.m_elements.m_4x4[0][1] = ab + gaxis[2] * sin_val;

    return *this * matrix;
}

/*
================
Vec3::rotate

Turns this point around an axis through the origin
================
*/
void Vec3::rotate(float degrees, const Vec3 &axis)
{
    *this = rotated(degrees, axis);
}

/*
================
Vec4::cross3

The cross product without w
================
*/
Vec3 Vec4::cross3(const Vec4 &v) const
{
    return Vec3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
}
