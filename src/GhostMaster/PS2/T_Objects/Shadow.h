// Shadow.h -- the shadow under a body: a disc, or the body's outline as a texture
#ifndef SHADOW_H
#define SHADOW_H

#include "types.h"
#include "BaseShadow.h"

// The class declares both with Matrix * and the members as sceVu0FMATRIX. That they are called is in the records of
// render_shadow_background_on and render_shadow_texture_on
inline Matrix *Shadow::get_world_to_texture_p()
{
    return (Matrix *) &m_world_to_texture;
}

inline Matrix *Shadow::get_world_to_uv_p()
{
    return (Matrix *) &m_world_to_uv;
}

inline shadow_source_s &Shadow::get_light_params()
{
    return m_light_params;
}

#endif
