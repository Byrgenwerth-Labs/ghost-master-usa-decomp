// GridLayoutMgr.cpp -- was to place the items of a menu in rows and columns. In the release it is a LayoutMgr with another alignment

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "LayoutMgr.h"

/*
================
GridLayoutMgr::GridLayoutMgr
================
*/
GridLayoutMgr::GridLayoutMgr()
{
    set_align_centre();
}

/*
================
GridLayoutMgr::GridLayoutMgr

The number of cells isn't kept
================
*/
GridLayoutMgr::GridLayoutMgr(int num_cells_x, int num_cells_y)
{
    set_align_centre();
}

/*
================
GridLayoutMgr::~GridLayoutMgr
================
*/
GridLayoutMgr::~GridLayoutMgr()
{
}
