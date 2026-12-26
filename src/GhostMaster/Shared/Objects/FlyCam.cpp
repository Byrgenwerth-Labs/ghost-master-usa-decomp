// FlyCam.cpp -- a camera that the pad flies freely through the level

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "List.h"
#include "FlyCam.h"
#include "OrbitCam.h"
#include "BaseCamera.h"
#include "Vector.h"
#include "AppTimer.h"

float FlyCamera::m_flycam_speed_list[7] = { 0.025f, 0.25f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f };
Runtimeinfo FlyCamera::m_classFlyCamera = { "FlyCamera", &Camera::m_classCamera };

/*
================
FlyCamera::get_runtime_info
================
*/
Runtimeinfo *FlyCamera::get_runtime_info() const
{
    return &m_classFlyCamera;
}

/*
================
FlyCamera::FlyCamera
================
*/
FlyCamera::FlyCamera()
{
    reset_orientation();
    m_entry_point_num = -1.0f;
    m_flycam_speed = 0;
}

/*
================
FlyCamera::~FlyCamera
================
*/
FlyCamera::~FlyCamera()
{
}

/*
================
FlyCamera::execute
================
*/
void FlyCamera::execute()
{
    if (is_active()) {
        user_control();
        update_direction();
    }
}

/*
================
FlyCamera::user_control

Moves the camera with the triangle, the cross and the buttons L1 to R2, and turns it with the left stick.
Up and down on the pad choose one of seven speeds. Start leaves the game
================
*/
void FlyCamera::user_control()
{
    Vec4 dir;
    Vec4 perp;
    Vec4 move(0.0f, 0.0f, 0.0f);
    Vec4 up(0.0f, 1.0f, 0.0f, 0.0f);
    float joy_x;
    float joy_y;
    Vec2 joy_pos;

    dir = get_dir();
    perp.set(-dir.z, 0.0f, dir.x, 1.0f);

    input_mgr.get_joy_pos_left(m_input_handle, joy_pos);
    joy_x = joy_pos.x;
    joy_y = joy_pos.y;

    if (input_mgr.button_hit(m_input_handle, BUTTON_UP)) {
        m_flycam_speed++;
        if (m_flycam_speed >= sizeof(m_flycam_speed_list) / sizeof(m_flycam_speed_list[0])) {
            m_flycam_speed = sizeof(m_flycam_speed_list) / sizeof(m_flycam_speed_list[0]) - 1;
        }
    }
    if (input_mgr.button_hit(m_input_handle, BUTTON_DOWN)) {
        m_flycam_speed--;
        if (m_flycam_speed < 0) {
            m_flycam_speed = 0;
        }
    }

    float speed = m_flycam_speed_list[m_flycam_speed];    // our name

    speed *= app_timer.get_frames_passed();

    dir *= speed;
    perp *= speed;
    up *= speed;

    if (input_mgr.button_down(m_input_handle, BUTTON_TRIANGLE)) {
        move += dir;
    }
    if (input_mgr.button_down(m_input_handle, BUTTON_CROSS)) {
        move -= dir;
    }
    if (input_mgr.button_down(m_input_handle, BUTTON_L2)) {
        move -= perp;
    }
    if (input_mgr.button_down(m_input_handle, BUTTON_R2)) {
        move += perp;
    }
    if (input_mgr.button_down(m_input_handle, BUTTON_R1)) {
        move += up;
    }
    if (input_mgr.button_down(m_input_handle, BUTTON_L1)) {
        move -= up;
    }
    if (input_mgr.button_down(m_input_handle, BUTTON_START)) {
        game.quit();
    }

    if (move.x + move.y + move.z != 0.0f) {
        move_by(move);
    }

    if (joy_y != 0.0f) {
        m_yaw -= joy_y;
        if (m_yaw <= -85.0f) {
            m_yaw = -85.0f;
        }
        if (m_yaw >= 85.0f) {
            m_yaw = 85.0f;
        }
    }

    if (joy_x != 0.0f) {
        m_pitch += joy_x;
        if (m_pitch >= 360.0f) {
            m_pitch -= 360.0f;
        }
        if (m_pitch < 0.0f) {
            m_pitch += 360.0f;
        }
    }
}

/*
================
FlyCamera::update_direction

Works out the direction of view from the three angles
================
*/
void FlyCamera::update_direction()
{
    Matrix matrix;
    Vec4 dir;

    matrix.do_glLoadIdentity();
    matrix.do_glRotatef(m_yaw, 1.0f, 0.0f, 0.0f);
    matrix.do_glRotatef(m_pitch, 0.0f, 1.0f, 0.0f);
    matrix.do_glRotatef(m_roll, 0.0f, 0.0f, 1.0f);

    dir.set(matrix.m_elements.m_4x4[0][2], matrix.m_elements.m_4x4[1][2], matrix.m_elements.m_4x4[2][2], 1.0f);
    dir.normalize();
    dir = -dir;
    set_dir(dir);
}
