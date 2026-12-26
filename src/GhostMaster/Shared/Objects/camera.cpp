// camera.cpp -- a camera's matrices

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Matrix.h"
#include "List.h"
#include "OrbitCam.h"
#include "MiniFindpath.h"

Runtimeinfo Camera::m_classCamera = { "Camera", &BaseCamera::m_classBaseCamera };

/*
================
Camera::get_runtime_info
================
*/
Runtimeinfo *Camera::get_runtime_info() const
{
    return &m_classCamera;
}

/*
================
Camera::update

Works out the matrices of this frame
================
*/
void Camera::update()
{
    generate_camera_matrices();

    add_to_matrix_stack();
}

/*
================
Camera::generate_camera_matrices
================
*/
void Camera::generate_camera_matrices()
{
    Vec3 cam_target;
    Vec3 up(0.0f, 1.0f, 0.0f);
    Vec3 pos;
    Vec3 dir;

    pos = get_pos();
    dir = m_dir;
    cam_target = pos + dir;

    m_modelview.do_glLoadIdentity();
    m_modelview.do_gluLookAt(pos, cam_target, up);
    m_modelview.r_gluInvertMatrixf(m_inverse_modelview);
}
