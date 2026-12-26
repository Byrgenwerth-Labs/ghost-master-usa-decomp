// Font.h -- writes texts on the screen.
#ifndef FONT_H
#define FONT_H

#include "types.h"

inline int Font::get_tex_id()
{
    return m_tex_id;
}

inline int Font::get_line_offset()
{
    return (int) (m_line_offset * m_scale_y);
}

inline float Font::get_space_size()
{
    return m_space_pixel_size * m_scale_x;
}

inline void Font::set_space_size(float size)
{
    m_space_pixel_size = size;
}

inline void Font::set_tab(float x)
{
    m_tab_x = x;
}

inline void Font::set_pos(float x, float y)
{
    m_pos.x = x;
    m_pos.y = y;
    m_pos.z = 0.0f;
}

inline void Font::reset_pos()
{
    m_pos.x = m_pos.y = 0.0f;
}

// Down to the next line
inline void Font::lf()
{
    m_pos.y += get_line_offset();
}

// Back to the left edge
inline void Font::cr()
{
    m_pos.x = m_tab_x;
}

inline void Font::cr_lf()
{
    cr();
    lf();
}

inline void Font::reset_scale()
{
    m_scale_x = m_scale_y = 1.0f;
}

inline void Font::set_scale(float xs, float ys)
{
    m_scale_x = xs;
    m_scale_y = ys;
}

inline void Font::set_mode(font_mode_e mode)
{
    m_format_mode = mode;
}

inline void Font::reset_mode()
{
    m_format_mode = FONT_FORMAT_LEFT;
}

// The upper and the lower edge of each letter get this part of the alpha value
inline void Font::set_vertical_alpha_modifiers(float top, float bottom)
{
    m_alpha_top_modifier = top;
    m_alpha_bottom_modifier = bottom;
}

#endif
