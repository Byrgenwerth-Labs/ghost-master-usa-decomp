// BaseCamera.cpp -- what all cameras share: direction, field of view, matrices, and the pad seen from the camera

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Matrix.h"
#include "BaseCamera.h"
#include "List.h"
#include "MiniFindpath.h"

Runtimeinfo BaseCamera::m_classBaseCamera = { "BaseCamera", &Entity::m_classEntity };

/*
================
BaseCamera::get_runtime_info
================
*/
Runtimeinfo *BaseCamera::get_runtime_info() const
{
    return &m_classBaseCamera;
}

/*
================
BaseCamera::BaseCamera
================
*/
BaseCamera::BaseCamera()
{
    m_dir.set(0.0f, 0.0f, 1.0f);
    m_fov = 60.0f;
    m_in_fog = 0;

    m_collision_radius = 20.0f;

    m_joy_reset = 0.0f;

    m_execute_priority = OBJ_EX_PRIORITY_CAMERA;
}

/*
================
BaseCamera::~BaseCamera
================
*/
BaseCamera::~BaseCamera()
{
}

/*
================
BaseCamera::init
================
*/
void BaseCamera::init(const Vec3 &pos)
{
    Entity::init(get_name(), pos);

    m_input_handle = -1;
}

/*
================
BaseCamera::execute
================
*/
void BaseCamera::execute()
{
}

/*
================
BaseCamera::add_to_matrix_stack

Keeps the matrix of this frame as the transformation
================
*/
void BaseCamera::add_to_matrix_stack()
{
    m_transform = m_modelview;
}

/*
================
BaseCamera::joystick_to_world

Turns the direction of a stick into one in the level, as the player sees it: right is right on the screen, up leads
from the camera to ref_pos. Between two calls of joy_reset the camera's place and direction of then are used, so that
a stick held still keeps its meaning while the camera swings round
================
*/
void BaseCamera::joystick_to_world(Vec2 &joy_dir, Vec3 &result, Vec3 &ref_pos)
{
    Vec4 up_vec(0.0f, 1.0f, 0.0f, 1.0f);
    Vec4 joy_x_axis;
    Vec4 joy_y_axis;

    m_joy_reset -= 1.0f;
    if (m_joy_reset < 0.0f) {
        joy_reset();
    }
    joy_x_axis = m_joy_dir.cross(up_vec);
    joy_x_axis.y = 0.0f;

    joy_y_axis = ref_pos - m_joy_pos;
    joy_y_axis.normalize3();

    joy_x_axis.w = 0.0f;
    joy_y_axis.w = 0.0f;
    if (joy_y_axis.length() == 0.0f) {
        joy_y_axis.x = 1.0f;
    }
    joy_x_axis.set_length(joy_dir.x, joy_x_axis);
    joy_y_axis.set_length(-joy_dir.y, joy_y_axis);
    result = joy_x_axis + joy_y_axis;
}

/*
================
BaseCamera::set_joy_reset

Sets how many frames the directions of the sticks stay as they are now
================
*/
void BaseCamera::set_joy_reset(float value)
{
    m_joy_reset = value;
    joy_reset();
}

/*
================
BaseCamera::joy_reset

Keeps the camera's place and direction of now for joystick_to_world
================
*/
void BaseCamera::joy_reset()
{
    m_joy_dir = get_dir();
    m_joy_pos = get_pos();
}

/*
================
BaseCamera::display_debug_info
================
*/
int BaseCamera::display_debug_info()
{
    Entity::display_debug_info();
    dbg_text_set_colour(DBG_WHITE);

    Vec3 pos = get_pos();

    dbg_printf("dir  = (%.2f, %.2f, %.2f)\n", m_dir.x, m_dir.y, m_dir.z);

    return 0;
}
