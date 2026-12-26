// ArcLayoutMgr.cpp -- places the items of a menu on an ellipse around the middle of the screen

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "LayoutMgr.h"
#include "geom3d.h"

/*
================
ArcLayoutMgr::ArcLayoutMgr
================
*/
ArcLayoutMgr::ArcLayoutMgr()
{
}

/*
================
ArcLayoutMgr::~ArcLayoutMgr
================
*/
ArcLayoutMgr::~ArcLayoutMgr()
{
}

/*
================
ArcLayoutMgr::get_next_pos

Returns the place for the next item. All of them together, m_count, share the whole ellipse; the first stands at the right
================
*/
Vec3 ArcLayoutMgr::get_next_pos()
{
    Vec3 curr_pos = get_pos();
    float a = geom3d::TWICE_PI / m_count * m_num;
    float rx = 250.0f;
    float ry = 170.0f;

    curr_pos.x = cosf(a) * rx + 320.0f;
    curr_pos.y = sinf(a) * ry + 200.0f;

    m_num++;
    return curr_pos;
}
