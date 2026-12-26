// BaseDisplayMgr.cpp -- the part of the display manager that is the same on every machine: only the size of the screen, all of it in the header

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "BaseDisplayMgr.h"

/*
================
BaseDisplayMgr::init

Nothing to do here. DisplayMgr has its own, which does the work
================
*/
bool BaseDisplayMgr::init(int width, int height)
{
    return true;
}
