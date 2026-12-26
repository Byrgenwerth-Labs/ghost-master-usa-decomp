// geom3d.h -- the constants of geom3d, which every file that includes this has its own copy of
#ifndef GEOM3D_H
#define GEOM3D_H

#include "types.h"

namespace geom3d {
    const float TO_DEG = 57.29578f;              // an angle times this is in degrees
    const float PI = 3.1415927f;
    const float HALF_PI = 1.5707964f;
    const float TWICE_PI = 6.2831855f;
    const float ROOT_2 = 1.4142135f;
    const float ROOT_3 = 1.7320508f;
    const float BACK_SIDE = 0.0f;                // of a plane
    const float FRONT_SIDE = 1.0f;

    extern Vec3 up;
    extern Vec3 origin;
    extern Vec3 x_axis;
    extern Vec3 y_axis;
    extern Vec3 z_axis;
}

#endif
