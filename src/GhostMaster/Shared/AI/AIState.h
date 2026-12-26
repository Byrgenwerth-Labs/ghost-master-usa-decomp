// AIState.h -- one state of a thinking that has a state table (BaseAI::set_ai_state_table)
#ifndef AISTATE_H
#define AISTATE_H

#include "types.h"
#include "library.h"

// The name is for messages only
inline AIState::AIState(const char *name_p)
{
    strncpy(m_name, name_p, 32);
}

inline char *AIState::get_name()
{
    return m_name;
}

#endif
