// AIHuman.cpp -- example for tools/rules.c: a switch whose cases only break, which the original shows and accepted.csv lists. Nothing may be reported about it
#include "library.h"
#include "functions.h"
#include "globals.h"

/*
================
AIHuman::ai_decision
================
*/
void AIHuman::ai_decision()
{
    switch (m_waypoint_p->anim_info) {                    // nothing under these cases in the release
    case CANDO_SIT_WATCH_TV:
        break;
    default:
        break;
    }
}
