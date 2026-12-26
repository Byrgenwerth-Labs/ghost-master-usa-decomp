// CollisionMesh.h -- the triangles of an object that others can bump into
#ifndef COLLISIONMESH_H
#define COLLISIONMESH_H

#include "types.h"

// Turns the offset of the triangles in the loaded file into a pointer
inline void CollisionMesh::relocate_tris_ptr(ubyte *start_of_data_p)
{
    if (m_collision_tris_p) {
        m_collision_tris_p = (CollisionTri *) &start_of_data_p[(int) m_collision_tris_p];
    }
}

inline ulong CollisionMesh::get_num_tris()
{
    return m_num_tris;
}

inline CollisionTri *CollisionMesh::get_collision_tri_p(ulong index)
{
    return &m_collision_tris_p[index];
}

#endif
