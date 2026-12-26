// HandHeldCam.cpp -- a flying camera that shakes as if somebody held it

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Matrix.h"
#include "Vector.h"
#include "BaseCamera.h"
#include "HandHeldCam.h"
#include "NoiseMgr.h"

Runtimeinfo HandheldCamera::m_classHandheldCamera = { "HandheldCamera", &FlyCamera::m_classFlyCamera };

/*
================
HandheldCamera::get_runtime_info
================
*/
Runtimeinfo *HandheldCamera::get_runtime_info() const
{
    return &m_classHandheldCamera;
}

/*
================
HandheldCamera::update_direction

Works out the direction of view from the three angles, each of them up to five degrees off
================
*/
void HandheldCamera::update_direction()
{
    Matrix matrix;
    Vec4 dir;

    matrix.do_glLoadIdentity();
    matrix.do_glRotatef(m_yaw + m_yaw_noise.get_value() * 5.0f, 1.0f, 0.0f, 0.0f);
    matrix.do_glRotatef(m_pitch + m_pitch_noise.get_value() * 5.0f, 0.0f, 1.0f, 0.0f);
    matrix.do_glRotatef(m_roll + m_roll_noise.get_value() * 5.0f, 0.0f, 0.0f, 1.0f);

    dir.set(matrix.m_elements.m_4x4[0][2], matrix.m_elements.m_4x4[1][2], matrix.m_elements.m_4x4[2][2], 1.0f);
    dir.normalize();
    dir = -dir;
    set_dir(dir);
}
