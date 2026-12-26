// ItemColour.cpp -- the colours of the menus: set from one number or four, mixed, and turned into the PlayStation's range

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "ItemColour.h"

/*
================
ItemColour::set_argb
================
*/
void ItemColour::set_argb(ubyte a, ubyte r, ubyte g, ubyte b)
{
    set_alpha(a);
    set_red(r);
    set_green(g);
    set_blue(b);
}

/*
================
ItemColour::set_argb

Takes the colour as one number, 0xAARRGGBB
================
*/
void ItemColour::set_argb(ulong argb)
{
    set_argb(argb >> 24, argb >> 16, argb >> 8, argb);
}

/*
================
ItemColour::get_platform_adjusted_argb

The colour as one number, each part halved: 0x80 is full brightness on the PlayStation 2, not 0xFF
================
*/
ulong ItemColour::get_platform_adjusted_argb() const
{
    return (get_argb() & 0xFEFEFEFE) >> 1;
}

/*
================
ItemColour::lerp

Mixes the two colours: 0 gives this one, 1 gives colour2
================
*/
ItemColour ItemColour::lerp(const ItemColour &colour2, float t) const
{
    return ItemColour((ubyte) (get_alpha() + (colour2.get_alpha() - get_alpha()) * t),
            (ubyte) (get_red() + (colour2.get_red() - get_red()) * t),
            (ubyte) (get_green() + (colour2.get_green() - get_green()) * t),
            (ubyte) (get_blue() + (colour2.get_blue() - get_blue()) * t));
}

