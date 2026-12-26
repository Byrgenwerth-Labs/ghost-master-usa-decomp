// FlowLayoutMgr.cpp -- places the items of a menu from left to right

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "LayoutMgr.h"
#include "Vector.h"

/*
================
FlowLayoutMgr::FlowLayoutMgr

Takes the alignment (0 left, 1 right, 2 centre). The spacing isn't kept
================
*/
FlowLayoutMgr::FlowLayoutMgr(int alignment, int horzontal_spacing, int vertical_spacing)
{
    set_alignment(alignment);
}

/*
================
FlowLayoutMgr::~FlowLayoutMgr
================
*/
FlowLayoutMgr::~FlowLayoutMgr()
{
}

/*
================
FlowLayoutMgr::get_next_pos

Returns the place for the next item and moves on by 30 to the right
================
*/
Vec3 FlowLayoutMgr::get_next_pos()
{
    Vec3 curr_pos = get_pos();

    set_pos(curr_pos.x + 30.0f, curr_pos.y, curr_pos.z);
    return curr_pos;
}
