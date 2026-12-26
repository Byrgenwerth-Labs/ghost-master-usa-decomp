// BaseTexture.h -- a picture and its palette, the same on every machine
#ifndef BASETEXTURE_H
#define BASETEXTURE_H

#include "types.h"

inline BaseTexture::BaseTexture()
{
    m_pixel_mode = TEXTURE_PIXEL_MODE_NULL;
    m_flags = m_width = m_height = m_texture_size_in_bytes = 0;
    m_texture_data_p = m_palette_data_p = NULL;
}

inline tex_pixel_mode_e BaseTexture::get_pixel_mode()
{
    return m_pixel_mode;
}

inline ulong BaseTexture::get_width()
{
    return m_width;
}

inline ulong BaseTexture::get_height()
{
    return m_height;
}

inline ulong BaseTexture::get_flag()
{
    return m_flags;
}

inline ulong BaseTexture::get_size_in_bytes()
{
    return m_texture_size_in_bytes;
}

inline bool BaseTexture::test_flag(unsigned int flag)
{
    return (m_flags & flag) != 0;
}

inline ubyte *BaseTexture::get_texture_data_p()
{
    return m_texture_data_p;
}

inline ubyte *BaseTexture::get_palette_data_p()
{
    return m_palette_data_p;
}

#endif
