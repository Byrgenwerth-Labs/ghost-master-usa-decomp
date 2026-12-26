// ScreenFadeObject.cpp -- lays a colour over the whole screen that becomes more or less transparent, and then removes itself

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "AppTimer.h"
#include "objectmgr.h"
#include "Vector.h"
#include "Object.h"

Runtimeinfo ScreenFadeObject::m_classScreenFadeObject = { "ScreenFadeObject", &Object::m_classObject };

/*
================
ScreenFadeObject::get_runtime_info
================
*/
Runtimeinfo *ScreenFadeObject::get_runtime_info() const
{
    return &m_classScreenFadeObject;
}

/*
================
ScreenFadeObject::ScreenFadeObject
================
*/
ScreenFadeObject::ScreenFadeObject()
{
}

/*
================
ScreenFadeObject::~ScreenFadeObject
================
*/
ScreenFadeObject::~ScreenFadeObject()
{
}

/*
================
ScreenFadeObject::shutdown
================
*/
void ScreenFadeObject::shutdown()
{
}

/*
================
ScreenFadeObject::execute

Removes the object from the game when its time is over
================
*/
void ScreenFadeObject::execute()
{
    float frametime;

    if (m_time_unit_is_seconds) {
        frametime = app_timer.get_frametime_passed_in_seconds();
    } else {
        frametime = app_timer.get_frames_passed();
    }
    m_fade_time -= frametime;
    if (m_fade_time <= 0.0f) {
        object_mgr.remove_object(this, __FILE__, 118, 0);
        return;
    }
    m_current_alpha += m_delta_alpha * frametime;
}

/*
================
ScreenFadeObject::render
================
*/
void ScreenFadeObject::render()
{
    Vec4 v1(0.0f, 0.0f, 0.0004f, 0.0f);
    ubyte alpha = (ubyte) (int) (m_current_alpha * 255.0f);     // our name

    render_mgr.add_blend_mode_to_dma_chain_with_tag(BLEND_MODE_ALPHA);
    draw_screen_space_rectangle(v1, 640.0f, 480.0f, m_colour_r, m_colour_g, m_colour_b, true, alpha);
}

/*
================
ScreenFadeObject::init

Fades from init_alpha to end_alpha, 0 transparent and 1 opaque. The time is in seconds or in frames
================
*/
void ScreenFadeObject::init(float time, float init_alpha, float end_alpha, ubyte r, ubyte g, ubyte b, bool time_unit_is_seconds)
{
    m_init_time = time;
    m_fade_time = time;
    m_init_alpha = init_alpha;
    m_current_alpha = init_alpha;
    m_delta_alpha = (end_alpha - init_alpha) / time;
    m_colour_r = r;
    m_colour_g = g;
    m_colour_b = b;
    m_time_unit_is_seconds = time_unit_is_seconds;
}
