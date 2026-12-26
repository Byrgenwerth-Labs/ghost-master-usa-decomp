// GFXSystem.h -- what all effects share: how long they live, and how they fade
#ifndef GFXSYSTEM_H
#define GFXSYSTEM_H

#include "types.h"
#include "Object.h"

inline float GFXSystem::get_fade_alpha()
{
    return m_fade_alpha;
}

inline float GFXSystem::get_alpha_platform()
{
    return m_alpha * m_fade_alpha * 128.0f;
}

inline float GFXSystem::get_alpha()
{
    return m_alpha;
}

inline void GFXSystem::set_alpha(float a)
{
    m_alpha = a;
}

inline float GFXSystem::get_time_multiplier()
{
    return m_gfx_init_data.m_time_multiplier;
}

inline void GFXSystem::set_message_pointer(int parent_power_handle, int child_index)
{
    m_parent_power_handle = parent_power_handle;
    m_power_child_index = child_index;
}

inline void GFXSystem::set_life(int new_life)
{
    m_life_max = m_life = new_life;
}

inline void GFXSystem::dec_life(int delta)
{
    m_life -= delta;
    if (m_life < 0) {
        m_life = 0;
    }
}

inline int GFXSystem::get_life()
{
    return m_life;
}

inline void GFXSystem::set_fade_in_life(int new_life)
{
    m_fade_in_life = new_life;
}

inline void GFXSystem::set_fade_out_life(int new_life)
{
    m_fade_out_life = new_life;
}

#endif
