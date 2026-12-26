// Image.h -- a picture in a menu, put together from one texture or several
#ifndef IMAGE_H
#define IMAGE_H

#include "types.h"
#include "names.h"
#include "Item.h"

inline ImageTextures::~ImageTextures()
{
    free();
}

inline char *ImageTextures::get_name() const
{
    return m_name_p;
}

inline int ImageTextures::get_texture_width(int index) const
{
    return texture_mgr.get_texture_width(m_texture_ids_p[index]);
}

inline int ImageTextures::get_texture_height(int index) const
{
    return texture_mgr.get_texture_height(m_texture_ids_p[index]);
}

inline int ImageTextures::get_num_columns() const
{
    return m_columns;
}

inline int ImageTextures::get_num_rows() const
{
    return m_rows;
}

// The first texture is drawn with these corners when the image has IMAGE_OVERRIDE_UVS
inline void ImageTextures::set_override_uvs(float u1, float v1, float u2, float v2)
{
    m_uv1.x = u1;
    m_uv1.y = v1;
    m_uv2.x = u2;
    m_uv2.y = v2;
}

inline const ImageTextures &Image::get_image_textures() const
{
    return m_image_textures;
}

inline void Image::remove_image()
{
    set_image(NULL, 1, -1);
}

// Shows only this part of the texture
inline void Image::set_image_override_uvs(float u1, float v1, float u2, float v2)
{
    set_flag(IMAGE_OVERRIDE_UVS);
    m_image_textures.set_override_uvs(u1, v1, u2, v2);
}

#endif
