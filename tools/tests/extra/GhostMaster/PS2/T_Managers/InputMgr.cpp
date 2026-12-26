// InputMgr.cpp -- example for compare.py and match: a header's function that the original's file has no code of. The linker keeps every copy, so the file calls something else than the original
#include "library.h"
#include "globals.h"
#include "AppTimer.h"

float AppTimer_probe()
{
    return app_timer.get_total_time() + app_timer.get_frames_passed();
}
//! EXTRA get_total_time__8AppTimer
