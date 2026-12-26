// swish.h -- the trail that a weapon leaves in the air
#ifndef SWISH_H
#define SWISH_H

#include "types.h"
#include "Vector.h"

// From the hand to the point of the sword
inline Vec3 SwordSwishNode::get_dir() const
{
    return (m_sword.m_pos - m_hand.m_pos).unit();
}

inline void SwordSwish::enable(float duration, const Vec4 &colour)
{
    m_enabled = true;
    m_duration = duration;
    m_colour = colour;
}

inline void SwordSwish::disable()
{
    m_enabled = false;
}

#endif
