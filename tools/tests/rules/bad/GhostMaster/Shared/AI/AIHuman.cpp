// AIHuman.cpp -- examples for tools/rules.c: planted violations in an unoptimised file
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
    switch (m_waypoint_p->anim_info) {    //! R17 match, R17 match
    case CANDO_SIT_WATCH_TV:
        break;
    default:
        break;
    }
}
