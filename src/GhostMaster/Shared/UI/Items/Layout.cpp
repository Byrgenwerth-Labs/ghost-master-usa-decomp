// Layout.cpp -- an item that only holds other items

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Item.h"

/*
================
Layout::Layout
================
*/
Layout::Layout(LayoutMgr *layout_mgr_p) : Item(layout_mgr_p)
{
    set_flag(ITEM_BEHIND);
}

/*
================
Layout::~Layout
================
*/
Layout::~Layout()
{
}

/*
================
Layout::process
================
*/
bool Layout::process()
{
    if (!Item::process()) {
        return false;
    }
    return post_process();
}
