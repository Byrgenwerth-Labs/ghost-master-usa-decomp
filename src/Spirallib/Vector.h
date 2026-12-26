// Vector.h -- vectors of two, three and four floats. The longer functions are in Vector.cpp
#ifndef VECTOR_H
#define VECTOR_H

#include "types.h"
#include "geom3d.h"
#include "library.h"

// ---------------------------------------------------------------- Vec4: a point, a direction, or a plane (x, y, z its normal, w its distance)

inline Vec4::Vec4()
{
}

inline Vec4::Vec4(const float &a, const float &b, const float &c, const float &d)
{
    x = a;
    y = b;
    z = c;
    w = d;
}

inline Vec4::Vec4(const float &a, const float &b, const float &c)
{
    x = a;
    y = b;
    z = c;
    w = 1.0f;
}

inline bool Vec4::operator==(const Vec4 &v) const
{
    return x == v.x && y == v.y && z == v.z && w == v.w;
}

inline bool Vec4::operator!=(const Vec4 &v) const
{
    return !(*this == v);
}

inline Vec4 Vec4::operator-() const
{
    return Vec4(-x, -y, -z, -w);
}

inline Vec4 &Vec4::operator=(const Vec4 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    w = v.w;
    return *this;
}

inline Vec4 &Vec4::operator+=(const Vec4 &v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    w += v.w;
    return *this;
}

inline Vec4 &Vec4::operator-=(const Vec4 &v)
{
    x -= v.x;
    y -= v.y;
    z -= v.z;
    w -= v.w;
    return *this;
}

// w stays as it is
inline Vec4 &Vec4::operator+=(float f)
{
    x += f;
    y += f;
    z += f;
    return *this;
}

inline Vec4 &Vec4::operator*=(const float &s)
{
    x *= s;
    y *= s;
    z *= s;
    w *= s;
    return *this;
}

inline Vec4 &Vec4::operator*=(const Vec4 &v)
{
    x *= v.x;
    y *= v.y;
    z *= v.z;
    w *= v.w;
    return *this;
}

inline Vec4 &Vec4::operator/=(const float &s)
{
    const float r = 1.0f / s;

    x *= r;
    y *= r;
    z *= r;
    w *= r;
    return *this;
}

inline Vec4 Vec4::operator+(const Vec4 &v) const
{
    return Vec4(x + v.x, y + v.y, z + v.z, w + v.w);
}

inline Vec4 Vec4::operator-(const Vec4 &v) const
{
    return Vec4(x - v.x, y - v.y, z - v.z, w - v.w);
}

inline Vec4 Vec4::operator*(const float &s) const
{
    return Vec4(x * s, y * s, z * s, w * s);
}

inline Vec4 operator*(const float &s, const Vec4 &v)
{
    return v * s;
}

inline Vec4 Vec4::operator/(float s) const
{
    s = 1.0f / s;

    return Vec4(s * x, s * y, s * z, s * w);
}

// The cross product of the first three; w is only the product of both
inline Vec4 Vec4::cross(const Vec4 &v) const
{
    return Vec4(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x, w * v.w);
}

inline float Vec4::dot(const Vec4 &v) const
{
    return x * v.x + y * v.y + z * v.z + w * v.w;
}

// The dot product without w
inline const float Vec4::dot3(const Vec4 &v) const
{
    return x * v.x + y * v.y + z * v.z;
}

inline float Vec4::length() const
{
    return sqrtf(dot3(*this));
}

inline float Vec4::length2() const
{
    return dot3(*this);
}

inline Vec4 Vec4::unit() const
{
    return *this / length();
}

// Returns the length it had. w is divided by the length, too
inline float Vec4::normalize()
{
    float len = length();

    *this /= len;
    return len;
}

// Returns what it was multiplied with. w becomes 1
inline float Vec4::normalize3()
{
    float l = 1.0f / length();

    x *= l;
    y *= l;
    z *= l;
    w = 1.0f;
    return l;
}

// The distance of a point from this plane, negative behind it
inline float Vec4::planedist(const Vec3 &point) const
{
    return dot3(point) + w;
}

inline float Vec4::planedist(const Vec4 &point) const
{
    return dot3(point) + w;
}

// Is the point on the plane or in front of it?
inline lbool Vec4::planetest(const Vec4 &point) const
{
    return planedist(point) >= 0.0f;
}

inline lbool Vec4::planetest(const Vec3 &point) const
{
    return planedist(point) >= 0.0f;
}

// Is each of x, y and z less than e away? w isn't compared
inline bool Vec4::nearlyEquals(const Vec4 &v, float e) const
{
    float neg_e = -e;

    return x - v.x < e && x - v.x > neg_e && y - v.y < e && y - v.y > neg_e && z - v.z < e && z - v.z > neg_e;
}

inline void Vec4::set(float nx, float ny, float nz, float nw)
{
    x = nx;
    y = ny;
    z = nz;
    w = nw;
}

inline float Vec4::distance(const Vec4 &v) const
{
    Vec4 temp;

    temp = *this - v;
    return temp.length();
}

// The square of the distance
inline float Vec4::distance2(const Vec4 &v) const
{
    Vec4 temp;

    temp = *this - v;
    return temp.length2();
}

// The angle between both directions seen from above, in radians, with a sign for left and right
inline float Vec4::signed_xz_angle_between(const Vec4 &v) const
{
    Vec4 dir_vec;
    Vec4 walk_vec;
    float angle_sin, angle_cos, angle_f;

    dir_vec.x = x;
    dir_vec.y = 0.0f;
    dir_vec.z = z;

    walk_vec.x = v.x;
    walk_vec.y = 0.0f;
    walk_vec.z = v.z;

    dir_vec.normalize();
    walk_vec.normalize();

    angle_sin = dir_vec.z * walk_vec.x - dir_vec.x * walk_vec.z;
    if (angle_sin > 1.0f) {
        angle_sin = 1.0f;
    } else {
        if (angle_sin < -1.0f) {
            angle_sin = -1.0f;
        }
    }
    angle_cos = dir_vec.z * walk_vec.z + dir_vec.x * walk_vec.x;

    angle_f = asinf(angle_sin) * 57.29578f;             // in degrees
    if (angle_cos < 0.0f) {
        if (angle_f < 0.0f) {
            return (-180.0f - angle_f) / 57.29578f;
        } else {
            return (180.0f - angle_f) / 57.29578f;
        }
    } else {
        return angle_f / 57.29578f;
    }
}

// Stores in result what lies between this and v2: at 0 this, at 1 v2
inline void Vec4::lerp3(Vec4 *v2, float lerp, Vec4 *result) const
{
    float ilerp = 1.0f - lerp;

    result->x = x * ilerp + v2->x * lerp;
    result->y = y * ilerp + v2->y * lerp;
    result->z = z * ilerp + v2->z * lerp;
    result->w = 1.0f;
}

// Gives result this direction and the length new_length. Returns the old length; a vector of length 0 stays 0
inline float Vec4::set_length(float new_length, Vec4 &result)
{
    float len = length();

    if (len > 0.0f) {
        result = *this * (new_length / len);
        return len;
    } else {
        if (new_length > 0.0f) {
            // nothing under this test in the release
        }
        result.x = result.y = result.z = 0.0f;
        return 0.0f;
    }
}

inline float Vec4::set_length(float new_length)
{
    return set_length(new_length, *this);
}

// The square of the distance seen from above
inline float Vec4::distance_xz2(Vec4 &v0)
{
    float dx = v0.x - x;
    float dz = v0.z - z;

    if (dx != 0.0f || dz != 0.0f) {
        return dx * dx + dz * dz;
    } else {
        return 0.0f;
    }
}

inline float Vec4::distance_xz(Vec4 &v0)
{
    return sqrtf(distance_xz2(v0));
}

// The release writes and reads nothing here
inline void Vec4::serialise(FILE *fp)
{
}

inline void Vec4::deserialise(FILE *fp)
{
}

// ---------------------------------------------------------------- Vec3: a point or a direction. The fourth float, always 1, is there for the vector unit

inline Vec3::Vec3() : fuckwad(1.0f)
{
}

inline Vec3::Vec3(const float &a, const float &b, const float &c)
{
    x = a;
    y = b;
    z = c;
    fuckwad = 1.0f;
}

inline Vec3::Vec3(const Vec4 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    fuckwad = 1.0f;
}

inline float &Vec3::operator[](slong i)
{
    return (&x)[i];
}

inline bool Vec3::operator==(const Vec3 &v) const
{
    return v.x == x && v.y == y && v.z == z;
}

inline bool Vec3::operator!=(const Vec3 &v) const
{
    return !(*this == v);
}

inline Vec3 Vec3::operator-() const
{
    return Vec3(-x, -y, -z);
}

inline Vec3 &Vec3::operator=(const Vec3 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    return *this;
}

inline Vec3 &Vec3::operator=(const Vec4 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    return *this;
}

inline Vec3 &Vec3::operator+=(const Vec3 &v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

inline Vec3 &Vec3::operator-=(const Vec3 &v)
{
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
}

inline Vec3 &Vec3::operator*=(const float &s)
{
    x *= s;
    y *= s;
    z *= s;
    return *this;
}

inline Vec3 &Vec3::operator/=(const float &s)
{
    const float r = 1.0f / s;

    x *= r;
    y *= r;
    z *= r;
    return *this;
}

inline Vec3 Vec3::operator*(const Vec3 &v) const
{
    return Vec3(x * v.x, y * v.y, z * v.z);
}

inline Vec3 Vec3::operator+(const Vec3 &v) const
{
    return Vec3(x + v.x, y + v.y, z + v.z);
}

inline Vec3 Vec3::operator-(const Vec3 &v) const
{
    return Vec3(x - v.x, y - v.y, z - v.z);
}

inline Vec3 Vec3::operator*(const float &s) const
{
    return Vec3(x * s, y * s, z * s);
}

inline Vec3 operator*(const float &s, const Vec3 &v)
{
    return v * s;
}

inline Vec3 Vec3::operator/(float s) const
{
    s = 1.0f / s;

    return Vec3(s * x, s * y, s * z);
}

inline Vec3 Vec3::cross(const Vec3 &v) const
{
    return Vec3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
}

inline float Vec3::dot(const Vec3 &v) const
{
    return x * v.x + y * v.y + z * v.z;
}

inline float Vec3::length() const
{
    return sqrtf(dot(*this));
}

inline float Vec3::length2() const
{
    return dot(*this);
}

// The same direction with the length 1
inline Vec3 Vec3::unit() const
{
    return *this / length();
}

// Returns the length it had
inline float Vec3::normalize()
{
    float len = length();

    *this /= len;
    return len;
}

inline bool Vec3::nearlyEquals(const Vec3 &v, float e) const
{
    float neg_e = -e;

    return x - v.x < e && x - v.x > neg_e && y - v.y < e && y - v.y > neg_e && z - v.z < e && z - v.z > neg_e;
}

inline void Vec3::set(float nx, float ny, float nz)
{
    x = nx;
    y = ny;
    z = nz;
}

inline float Vec3::distance(const Vec3 &v) const
{
    Vec3 temp;

    temp = *this - v;
    return temp.length();
}

// The square of the distance
inline float Vec3::distance2(const Vec3 &v) const
{
    Vec3 temp;

    temp = *this - v;
    return temp.length2();
}

inline void Vec3::set(const Vec3 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
}

// In radians
inline float Vec3::angle_between(const Vec3 &v) const
{
    float cos_angle = unit().dot(v.unit());

    if (cos_angle <= -1.0f) {
        return geom3d::PI;
    }
    if (cos_angle >= 1.0f) {
        return 0.0f;
    }
    return acosf(unit().dot(v.unit()));
}

inline float Vec3::distance_xz2(Vec3 &v0)
{
    float dx = v0.x - x;
    float dz = v0.z - z;

    if (dx != 0.0f || dz != 0.0f) {
        return dx * dx + dz * dz;
    } else {
        return 0.0f;
    }
}

inline float Vec3::distance_xz(Vec3 &v0)
{
    return sqrtf(distance_xz2(v0));
}

// The angle between both directions seen from above, in radians, with a sign for left and right
inline float Vec3::signed_xz_angle_between(const Vec3 &v) const
{
    Vec3 dir_vec;
    Vec3 walk_vec;
    float angle_sin, angle_cos, angle_f;

    dir_vec.x = x;
    dir_vec.y = 0.0f;
    dir_vec.z = z;

    walk_vec.x = v.x;
    walk_vec.y = 0.0f;
    walk_vec.z = v.z;

    dir_vec.normalize();
    walk_vec.normalize();

    angle_sin = dir_vec.z * walk_vec.x - dir_vec.x * walk_vec.z;
    if (angle_sin > 1.0f) {
        angle_sin = 1.0f;
    } else {
        if (angle_sin < -1.0f) {
            angle_sin = -1.0f;
        }
    }
    angle_cos = dir_vec.z * walk_vec.z + dir_vec.x * walk_vec.x;

    angle_f = asinf(angle_sin) * 57.29578f;             // in degrees
    if (angle_cos < 0.0f) {
        if (angle_f < 0.0f) {
            return (-180.0f - angle_f) / 57.29578f;
        } else {
            return (180.0f - angle_f) / 57.29578f;
        }
    } else {
        return angle_f / 57.29578f;
    }
}

// ---------------------------------------------------------------- Vec2

inline Vec2::Vec2()
{
    x = 0.0f;
    y = 0.0f;
}

inline Vec2::Vec2(const float &a, const float &b)
{
    x = a;
    y = b;
}

inline Vec2 &Vec2::operator=(const Vec2 &v)
{
    x = v.x;
    y = v.y;
    return *this;
}

inline Vec2 Vec2::operator+(const Vec2 &v) const
{
    return Vec2(x + v.x, y + v.y);
}

inline Vec2 Vec2::operator*(const float &s) const
{
    return Vec2(x * s, y * s);
}

inline Vec2 operator*(const float &s, const Vec2 &v)
{
    return v * s;
}

inline void Vec2::set(float nx, float ny)
{
    x = nx;
    y = ny;
}

inline float Vec2::dot(const Vec2 &v) const
{
    return x * v.x + y * v.y;
}

inline float Vec2::length() const
{
    return sqrtf(dot(*this));
}

inline bool Vec2::nearlyEquals(const Vec2 &v, float e) const
{
    float neg_e = -e;

    return x - v.x < e && x - v.x > neg_e && y - v.y < e && y - v.y > neg_e;
}

#endif
