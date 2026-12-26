// SplineEffect.h -- an effect along a curve: sparks, vines, a twister
#ifndef SPLINEEFFECT_H
#define SPLINEEFFECT_H

#include "types.h"
#include "GFXSystem.h"

// Halves the colour: 128 is full brightness. The fourth number is not used
inline void SplineEffect::set_colour(int r, int g, int b, ulong a)
{
    m_colour.r = r >> 1;
    m_colour.g = g >> 1;
    m_colour.b = b >> 1;
}

inline void SplineEffect::set_behaviour(spline_behaviour_e b)
{
    m_behaviour = b;
}

inline void SplineEffect::set_min_max_width(float min, float max)
{
    m_width_min = min;
    m_width_max = max;
}

inline void SplineEffect::set_uv_scale(float u_scale, float v_scale)
{
    m_uv_scale.u = u_scale;
    m_uv_scale.v = v_scale;
}

inline void SplineEffect::set_uv_delta(float u_delta, float v_delta)
{
    m_uv_delta.u = u_delta;
    m_uv_delta.v = v_delta;
}

inline void SplineEffect::set_num_segments(int segments)
{
    m_num_segments = segments;
}

inline void SplineEffect::set_flag(ulong flag)
{
    m_spline_flags |= flag;
}

inline void SplineEffect::clear_flag(ulong flag)
{
    m_spline_flags &= ~flag;
}

inline lbool SplineEffect::is_flag_set(ulong flag)
{
    return m_spline_flags & flag;
}

inline void SplineEffect::set_state(spline_state_e state)
{
    m_state = state;
}

inline spline_state_e SplineEffect::get_state()
{
    return m_state;
}

inline lbool SplineEffect::create()
{
    return 1;
}

#endif
