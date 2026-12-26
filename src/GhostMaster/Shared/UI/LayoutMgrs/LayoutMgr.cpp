// LayoutMgr.cpp -- places the items of a menu in a row

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "LayoutMgr.h"
#include "Vector.h"

/*
================
LayoutMgr::LayoutMgr

A row that goes down from the top left corner of the screen
================
*/
LayoutMgr::LayoutMgr()
{
    m_pos.x = m_pos.y = m_pos.z = 0.0f;
    m_dir.x = m_dir.z = 0.0f;
    m_dir.y = 1.0f;
    set_align_left();
}

/*
================
LayoutMgr::~LayoutMgr
================
*/
LayoutMgr::~LayoutMgr()
{
}

/*
================
LayoutMgr::get_next_pos

Returns the place for the next item and moves on by 30 in the row's direction
================
*/
Vec3 LayoutMgr::get_next_pos()
{
    Vec3 curr_pos = get_pos();

    set_pos(curr_pos + get_dir() * 30.0f);
    return curr_pos;
}
