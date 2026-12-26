// LightRay.h -- an effect of rays of light around a point
#ifndef LIGHTRAY_H
#define LIGHTRAY_H

#include "types.h"
#include "GFXSystem.h"

// The colours of this class are halved: 128 is full brightness. The fourth number is not used
inline void LightRay::set_colour_inner(int r, int g, int b, ulong a)
{
    m_in_colour.r = r >> 1;
    m_in_colour.g = g >> 1;
    m_in_colour.b = b >> 1;
}

inline void LightRay::set_colour_outer(int r, int g, int b, ulong a)
{
    m_out_colour.r = r >> 1;
    m_out_colour.g = g >> 1;
    m_out_colour.b = b >> 1;
}

inline void LightRay::set_width_inner(float width)
{
    m_in_width = width;
}

inline void LightRay::set_width_outer(float width)
{
    m_out_width = width;
}

inline void LightRay::set_width_outer_max(float width)
{
    m_out_width_max = width;
}

inline void LightRay::set_behaviour(lightray_behaviour_e b)
{
    m_behaviour = b;
}

inline lbool LightRay::create()
{
    return 1;
}

#endif
