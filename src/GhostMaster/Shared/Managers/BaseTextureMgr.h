// BaseTextureMgr.h -- the table of the textures, the same on every machine
#ifndef BASETEXTUREMGR_H
#define BASETEXTUREMGR_H

#include "types.h"

inline ulong BaseTextureMgr::get_sprite_caps(ulong sprite_caps)
{
    return m_sprite_caps_table[sprite_caps];
}

inline int BaseTextureMgr::get_error_texture()
{
    return m_error_tex_id;
}

inline lbool BaseTextureMgr::is_static_texture(int tex_id)
{
    return m_texture_table[tex_id].static_tex;
}

#endif
