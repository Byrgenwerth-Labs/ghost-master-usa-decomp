// Vector.cpp -- example for tools/rules.c: a function whose records begin in Vector.h, with an inline function, though it stands here. Nothing may be reported about it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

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
