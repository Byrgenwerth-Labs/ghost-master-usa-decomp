// Ribbon.h -- an effect of ribbons that fly to a target
#ifndef RIBBON_H
#define RIBBON_H

#include "types.h"
#include "GFXSystem.h"
#include "Target.h"
#include "MiniFindpath.h"

// Halves the colour: 128 is full brightness. The fourth number is not used
inline void RibbonEffect::set_colour(int r, int g, int b, ulong a)
{
    m_colour.r = r >> 1;
    m_colour.g = g >> 1;
    m_colour.b = b >> 1;
}

inline void RibbonEffect::set_behaviour(ribbon_behaviour_e b)
{
    m_behaviour = b;
}

inline void RibbonEffect::set_num_ribbons(int ribbons)
{
    m_num_ribbons = ribbons;
}

inline void RibbonEffect::set_width(float width)
{
    m_width = width;
}

// The original has all of it on one line: on more of them the instructions stand in another order
inline void RibbonEffect::set_velocity(float vel) { m_terminal_velocity = vel; m_terminal_velocity_var = vel / 3.0f; }

inline int RibbonEffect::get_flags()
{
    return m_ribbon_flags;
}

// Adds the flags to those that are set
inline void RibbonEffect::set_flags(int flags)
{
    m_ribbon_flags |= flags;
}

inline void RibbonEffect::set_message(gfx_message_e message)
{
    m_message = message;
}

inline gfx_message_e RibbonEffect::get_message()
{
    return m_message;
}

inline lbool RibbonEffect::create()
{
    return 1;
}

#endif
