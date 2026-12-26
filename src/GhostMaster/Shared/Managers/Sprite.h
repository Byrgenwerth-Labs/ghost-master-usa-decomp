// Sprite.h -- a picture that always faces the camera
#ifndef SPRITE_H
#define SPRITE_H

#include "types.h"

inline Matrix &Sprite::get_matrix()
{
    return m_rotation_matrix;
}

#endif
