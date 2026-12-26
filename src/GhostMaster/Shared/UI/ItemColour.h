// ItemColour.h -- a colour of the menus, or two mixed
#ifndef ITEMCOLOUR_H
#define ITEMCOLOUR_H

#include "types.h"

inline ItemColour::ItemColour()
{
}

inline ItemColour::ItemColour(unsigned int argb)
{
    set_argb(argb);
}

inline ItemColour::ItemColour(unsigned char a, unsigned char r, unsigned char g, unsigned char b)
{
    set_argb(a, r, g, b);
}

inline void ItemColour::set_alpha(unsigned char alpha)
{
    m_alpha = alpha;
}

inline void ItemColour::set_red(unsigned char red)
{
    m_red = red;
}

inline void ItemColour::set_green(unsigned char green)
{
    m_green = green;
}

inline void ItemColour::set_blue(unsigned char blue)
{
    m_blue = blue;
}

inline ubyte ItemColour::get_alpha() const
{
    return m_alpha;
}

inline ubyte ItemColour::get_red() const
{
    return m_red;
}

inline ubyte ItemColour::get_green() const
{
    return m_green;
}

inline ubyte ItemColour::get_blue() const
{
    return m_blue;
}

inline ulong ItemColour::get_argb() const
{
    return m_alpha << 24 | m_red << 16 | m_green << 8 | m_blue;
}

inline void ItemColour::operator=(unsigned int argb)
{
    set_argb(argb);
}

#endif
