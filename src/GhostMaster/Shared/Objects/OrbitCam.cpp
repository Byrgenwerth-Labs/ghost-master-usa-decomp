// OrbitCam.cpp -- a camera that circles around a point

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "entity.h"
#include "BaseCamera.h"
#include "OrbitCam.h"
#include "geom3d.h"

Runtimeinfo OrbitCamera::m_classOrbitCamera = { "OrbitCamera", &Camera::m_classCamera };

/*
================
OrbitCamera::get_runtime_info
================
*/
Runtimeinfo *OrbitCamera::get_runtime_info() const
{
    return &m_classOrbitCamera;
}

/*
================
OrbitCamera::recalculate

Puts the camera at its distance from the focal point, in the direction of both angles, and lets it look there
================
*/
void OrbitCamera::recalculate()
{
    Vec4 cam_pos;
    Vec4 cam_dir(0.0f, 0.0f, 0.0f);

    cam_pos.x = sinf(-m_yrot * geom3d::PI / 180.0f);
    cam_pos.z = cosf(-m_yrot * geom3d::PI / 180.0f);
    cam_pos.y = sinf(m_xrot * geom3d::PI / 180.0f);
    cam_pos.x *= cosf(m_xrot * geom3d::PI / 180.0f);
    cam_pos.z *= cosf(m_xrot * geom3d::PI / 180.0f);
    cam_pos.w = 1.0f;

    cam_pos *= m_distance;
    cam_dir = -cam_pos;
    cam_dir.normalize();

    cam_pos += m_focal_point;

    move_to(cam_pos);
    set_dir(cam_dir);
}
