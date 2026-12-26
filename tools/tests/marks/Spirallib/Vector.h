// Vector.h -- what the example in GFXSystem.cpp needs of it
#ifndef VECTOR_H
#define VECTOR_H

#include "types.h"

inline Vec3::Vec3()
{
    fuckwad = 1.0f;
}

inline Vec3::Vec3(const float &a, const float &b, const float &c)
{
    x = a;
    y = b;
    z = c;
    fuckwad = 1.0f;
}

inline Vec3 &Vec3::operator=(const Vec3 &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    return *this;
}

inline Vec3 Vec3::operator+(const Vec3 &v) const
{
    return Vec3(x + v.x, y + v.y, z + v.z);
}

#endif
