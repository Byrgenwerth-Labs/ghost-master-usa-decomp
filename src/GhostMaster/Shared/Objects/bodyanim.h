// bodyanim.h -- what a body is told when it starts an animation (AnimData), and how far it has got (AnimState)
#ifndef BODYANIM_H
#define BODYANIM_H

#include "types.h"

inline AnimData::AnimData()
{
    m_joint_name_p = NULL;
    m_blend_weight = 0.0f;
    m_blend_rate = 0.3f;
    m_start_frame = 0;
    m_blend_style = NO_BLEND;
}

inline AnimData::~AnimData()
{
}

// No record names it, but BaseBody's constructor has a block for its body, and one for each of the eleven Vec4
inline AnimState::AnimState()
{
}

inline AnimState::~AnimState()
{
}

#endif
