// TextureMgr.h -- the textures and their registers for the graphics chip.
#ifndef TEXTUREMGR_H
#define TEXTUREMGR_H

#include "types.h"
#include "names.h"
#include "BaseTextureMgr.h"

// With m_texture_table[tex_id] render_shadow_background_off works out the texture's address twice, the original once
inline u_long TextureMgr::get_tex0_registers(int tex_id)
{
    return (m_texture_table + tex_id)->handle.GsTex0;
}

inline u_long TextureMgr::get_tex1_registers(int tex_id)
{
    return (m_texture_table + tex_id)->handle.GsTex1;
}

inline u_long TextureMgr::get_miptbp1_register(int tex_id)
{
    return (m_texture_table + tex_id)->handle.GsMipTbp1;
}

inline int TextureMgr::get_last_texture_id()
{
    return m_last_texture_id;
}

inline Texture &TextureMgr::get_texture(int tex_id)
{
    return *(m_texture_table + tex_id)->handle.texture_p;
}

inline long TextureMgr::has_alpha_channel(int tex_id)
{
    return (m_texture_table[tex_id].flags & TEXTURE_WITH_ALPHA) != 0;
}

#endif
