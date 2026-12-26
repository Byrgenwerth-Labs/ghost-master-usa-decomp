// AIGeneralStates.h -- states that any thinking with a state table can use (AIGeneralStates.cpp has one object of each)
#ifndef AIGENERALSTATES_H
#define AIGENERALSTATES_H

#include "types.h"
#include "AIState.h"

inline AIGenFindTarget::AIGenFindTarget(const char *name_p) : AIState(name_p)
{
}

inline AIGenRandomDelay::AIGenRandomDelay(const char *name_p) : AIState(name_p)
{
}

inline AIGenFixedDelay::AIGenFixedDelay(const char *name_p) : AIState(name_p)
{
}

inline AIGenFindHeroTarget::AIGenFindHeroTarget(const char *name_p) : AIState(name_p)
{
}

#endif
