// geom3d.cpp -- example for tools/rules.c: a variable and a function of a namespace. Nothing may be reported about them
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

Vec3 geom3d::up(0.0f, 1.0f, 0.0f);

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
