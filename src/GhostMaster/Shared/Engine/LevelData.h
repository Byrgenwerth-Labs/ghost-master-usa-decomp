// LevelData.h -- the data of a level as they come from the disc
#ifndef LEVELDATA_H
#define LEVELDATA_H

#include "types.h"

inline Vec4 *GeometryObject::get_centre_ptr()
{
    return &m_centre;
}

inline vu1_light_matrix_t *GeometryObject::get_light_matrix_p()
{
    return m_light_matrix_p;
}

// SceneGraph::create puts the floor and the room into the flags
inline int GeometryObject::get_room()
{
    return m_flags >> 24 & 0xF;
}

inline int GeometryObject::get_floor()
{
    return m_flags >> 28;
}

inline void TriMesh::set_matrix_p(Matrix *matrix_p)
{
    m_matrix_p = matrix_p;
}

inline int Sector::get_num_lights()
{
    return m_num_lights;
}

inline StaticLight *Sector::get_light_p(int i)
{
    return &m_lights_p[i];
}

inline char *Sector::get_name()
{
    return m_name;
}

#endif
