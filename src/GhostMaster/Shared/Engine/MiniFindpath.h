// MiniFindpath.h -- a path around the obstacles of one place
#ifndef MINIFINDPATH_H
#define MINIFINDPATH_H

#include "types.h"
#include "Vector.h"
#include "List.h"

// Its lists begin empty. No file has a copy of its own
inline MiniFindpath::MiniFindpath()
{
    set_offset(0.0f, 0.0f, 0.0f);
}

inline int MiniFindpath::get_num_positions()
{
    return m_num_positions;
}

inline Vec3 &MiniFindpath::get_position(int index)
{
    return m_positions[index]->entry_point;
}

inline int MiniFindpath::get_dest_floor()
{
    return m_dest_floor;
}

inline int MiniFindpath::get_dest_room()
{
    return m_dest_room;
}

inline a_node_s &MiniFindpath::get_position_node(int index)
{
    return *m_positions[index];
}

inline void MiniFindpath::set_offset(float x, float y, float z)
{
    m_offset.set(x, y, z);
}

#endif
