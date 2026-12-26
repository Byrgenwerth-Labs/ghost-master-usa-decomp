// Model3d.h -- a three-dimensional object in a menu
#ifndef MODEL3D_H
#define MODEL3D_H

#include "types.h"
#include "Item.h"

inline void Model3d::set_rot_pivot_offset_z(float offset)
{
    m_rot_pivot_offset_z = offset;
}

inline void Model3d::set_rot_axis_side_angle(float angle)
{
    m_rot_axis_side_angle = angle;
}

#endif
