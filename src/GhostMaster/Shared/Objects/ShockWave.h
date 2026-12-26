// ShockWave.h -- a ring that grows, stands and shrinks
#ifndef SHOCKWAVE_H
#define SHOCKWAVE_H

#include "types.h"
#include "GFXSystem.h"

inline void Shockwave::set_start_inner_radius(float val)
{
    m_start_in_radius = val;
}

inline void Shockwave::set_end_inner_radius(float val)
{
    m_end_in_radius = val;
}

inline void Shockwave::set_start_outer_radius(float val)
{
    m_start_out_radius = val;
}

inline void Shockwave::set_end_outer_radius(float val)
{
    m_end_out_radius = val;
}

inline void Shockwave::set_start_inner_height(float val)
{
    m_start_in_height = val;
}

inline void Shockwave::set_end_inner_height(float val)
{
    m_end_in_height = val;
}

inline void Shockwave::set_start_outer_height(float val)
{
    m_start_out_height = val;
}

inline void Shockwave::set_end_outer_height(float val)
{
    m_end_out_height = val;
}

inline void Shockwave::set_inner_move_rate(float val)
{
    m_inner_move_rate = val;
}

inline void Shockwave::set_inner_move_decel(float val)
{
    m_inner_move_decel = val;
}

inline void Shockwave::set_outer_move_rate(float val)
{
    m_outer_move_rate = val;
}

inline void Shockwave::set_outer_move_decel(float val)
{
    m_outer_move_decel = val;
}

inline void Shockwave::set_num_segments(int val)
{
    m_num_segments = val;
}

inline void Shockwave::set_grow_life(int val)
{
    m_grow_life = val;
}

inline void Shockwave::set_stable_life(int val)
{
    m_stable_life = val;
}

inline void Shockwave::set_shrink_life(int val)
{
    m_shrink_life = val;
}

inline void Shockwave::set_delta_rotation(float val)
{
    m_delta_rotation = val;
}

// Halves the colour: 128 is full brightness
inline void Shockwave::set_colour(int r, int g, int b)
{
    m_colour.r = r >> 1;
    m_colour.g = g >> 1;
    m_colour.b = b >> 1;
}

inline void Shockwave::set_shockwave_flag(ulong flags)
{
    m_shockwave_flags |= flags;
}

inline void Shockwave::clear_shockwave_flag(ulong flags)
{
    m_shockwave_flags &= ~flags;
}

inline lbool Shockwave::test_shockwave_flag(ulong flags)
{
    return (m_shockwave_flags & flags) != 0;
}

inline lbool Shockwave::create()
{
    return 1;
}

#endif
