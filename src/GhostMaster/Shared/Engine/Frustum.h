// Frustum.h -- the six planes around what a camera sees
#ifndef FRUSTUM_H
#define FRUSTUM_H

#include "types.h"
#include "Vector.h"

inline Vec4 *Frustum::get_plane(long i)
{
    return &m_planes[i];
}

#endif
