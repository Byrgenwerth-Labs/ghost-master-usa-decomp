// Texture.h -- a picture with the registers that tell the graphics chip how to read it
#ifndef TEXTURE_H
#define TEXTURE_H

#include "types.h"
#include "BaseTexture.h"

inline u_long Texture::get_tex0()
{
    return *(u_long *) &m_tex0;
}

inline u_long Texture::get_tex1()
{
    return *(u_long *) &m_tex1;
}

inline int Texture::get_clut_size()
{
    return m_clut_size;
}

inline int Texture::get_page_offset()
{
    return m_page_offset;
}

inline int Texture::get_pages_used()
{
    return m_pages_used;
}

inline ulong Texture::get_dest_buffer_width()
{
    return m_dest_buffer_width;
}

inline void Texture::set_tex0_tbp0(ulong addr)
{
    m_tex0.tbp0 = addr;
}

inline void Texture::set_tex0_cbp(ulong val)
{
    m_tex0.cbp = val;
}

inline ulong Texture::get_tex0_cpsm()
{
    return m_tex0.cpsm;
}

inline ulong Texture::get_tex0_tbw()
{
    return m_tex0.tbw;
}

inline ulong Texture::get_tex0_psm()
{
    return m_tex0.psm;
}

inline ubyte *Texture::get_mip_texture_data_p()
{
    return m_mip_data_p;
}

inline int Texture::get_num_levels()
{
    return m_num_levels;
}

inline int Texture::get_texture_memory_size_in_bytes()
{
    return m_texture_memory_size_in_bytes;
}

#endif
