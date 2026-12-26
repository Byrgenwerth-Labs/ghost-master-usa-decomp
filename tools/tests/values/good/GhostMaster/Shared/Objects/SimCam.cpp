// SimCam.cpp -- example for match: a table whose values have constructors. It lies in .bss, where a static constructor fills it, so its record says "without a value", as
// the original's does: no VALUE line
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

inline Vec3::Vec3(const float &a, const float &b, const float &c)
{
    x = a;
    y = b;
    z = c;
    fuckwad = 1.0f;
}

cam_setup_s camera_setup_101 = { Vec3(0.0f, -30.0f, -200.0f), Vec3(0.0f, 60.0f, -300.0f), Vec3(0.0f, 700.0f, -600.0f), 10.0f };

/*
================
BobCamera::aim

Turns the camera. What m_aim_pos holds is a direction here, not a place
================
*/
float BobCamera::aim()
{
    Vec3 dir;                                             // never used

    set_dir(m_aim_pos);

    return 0.0f;
}
