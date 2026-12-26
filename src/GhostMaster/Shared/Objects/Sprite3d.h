// Sprite3d.h -- pictures in the level that always face the camera
#ifndef SPRITE3D_H
#define SPRITE3D_H

#include "types.h"
#include "entity.h"
#include "Target.h"
#include "Vector.h"

inline void Sprite3d::set_offset(float x, float y, float z)
{
    m_base_offset.set(x, y, z);
}

#endif
