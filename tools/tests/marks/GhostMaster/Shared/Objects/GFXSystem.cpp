// GFXSystem.cpp -- example for match and compare.py: a static in a function whose constructor runs once. The compiler's mark for that, _$tmp_0.N, has no record. It must match
#include "library.h"
#include "functions.h"
#include "globals.h"
#include "Vector.h"

/*
================
GFXSystem::get_rand_plus_minus
================
*/
Vec3 &GFXSystem::get_rand_plus_minus(Vec3 &base, float rx, float ry, float rz)
{
    static Vec3 pos;
    Vec3 delta(get_frandom_number(-rx, rx), get_frandom_number(-ry, ry), get_frandom_number(-rz, rz));

    pos = base + delta;
    return pos;
}
