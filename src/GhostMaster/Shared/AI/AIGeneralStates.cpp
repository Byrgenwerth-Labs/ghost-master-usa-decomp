// AIGeneralStates.cpp -- states that any thinking with a state table can use: look for a target, or wait for a while

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "MiniFindpath.h"
#include "BaseAI.h"
#include "AIState.h"
#include "AIGeneralStates.h"

AIGenFindTarget ai_gen_find_target("ai_gen_find_target");
AIGenRandomDelay ai_gen_random_delay("ai_gen_random_delay");
AIGenFixedDelay ai_gen_fixed_delay("ai_gen_fixed_delay");
AIGenFindHeroTarget ai_gen_find_hero_target("ai_gen_find_hero_target");

/*
================
AIGenFindTarget::can_do
================
*/
lbool AIGenFindTarget::can_do(BaseAI *base_ai_p)
{
    return 1;
}

/*
================
AIGenFindTarget::init

The search is over at once, whether it found somebody or not
================
*/
lbool AIGenFindTarget::init(BaseAI *base_ai_p)
{
    base_ai_p->actor_find_nearest_target();
    return 1;
}

/*
================
AIGenFindTarget::execute
================
*/
lbool AIGenFindTarget::execute(BaseAI *base_ai_p)
{
    return 1;
}

/*
================
AIGenFindTarget::finished
================
*/
ai_state_finished_type_e AIGenFindTarget::finished(BaseAI *base_ai_p)
{
    return AI_STATE_FINISHED;
}

/*
================
AIGenFindHeroTarget::can_do
================
*/
lbool AIGenFindHeroTarget::can_do(BaseAI *base_ai_p)
{
    return 1;
}

/*
================
AIGenFindHeroTarget::init

The search is over at once, whether it found somebody or not
================
*/
lbool AIGenFindHeroTarget::init(BaseAI *base_ai_p)
{
    base_ai_p->actor_find_hero_target();
    return 1;
}

/*
================
AIGenFindHeroTarget::execute
================
*/
lbool AIGenFindHeroTarget::execute(BaseAI *base_ai_p)
{
    return 1;
}

/*
================
AIGenFindHeroTarget::finished
================
*/
ai_state_finished_type_e AIGenFindHeroTarget::finished(BaseAI *base_ai_p)
{
    return AI_STATE_FINISHED;
}

/*
================
AIGenRandomDelay::can_do

Only somebody who stands still can wait
================
*/
lbool AIGenRandomDelay::can_do(BaseAI *base_ai_p)
{
    if (base_ai_p->actor_is_standing()) {
        return 1;
    }
    return 0;
}

/*
================
AIGenRandomDelay::init

Waits for 50 to 100 frames
================
*/
lbool AIGenRandomDelay::init(BaseAI *base_ai_p)
{
    base_ai_p->start_timer(get_random_number(50, 100));
    return 1;
}

/*
================
AIGenRandomDelay::execute
================
*/
lbool AIGenRandomDelay::execute(BaseAI *base_ai_p)
{
    return 1;
}

/*
================
AIGenRandomDelay::finished
================
*/
ai_state_finished_type_e AIGenRandomDelay::finished(BaseAI *base_ai_p)
{
    if (base_ai_p->timer_finished()) {
        return AI_STATE_FINISHED;
    }
    return AI_STATE_UNFINISHED;
}

/*
================
AIGenFixedDelay::can_do

Only somebody who stands still can wait
================
*/
lbool AIGenFixedDelay::can_do(BaseAI *base_ai_p)
{
    if (base_ai_p->actor_is_standing()) {
        return 1;
    }
    return 0;
}

/*
================
AIGenFixedDelay::init

Sets no time: the timer has to run already
================
*/
lbool AIGenFixedDelay::init(BaseAI *base_ai_p)
{
    return 1;
}

/*
================
AIGenFixedDelay::execute
================
*/
lbool AIGenFixedDelay::execute(BaseAI *base_ai_p)
{
    return 1;
}

/*
================
AIGenFixedDelay::finished
================
*/
ai_state_finished_type_e AIGenFixedDelay::finished(BaseAI *base_ai_p)
{
    if (base_ai_p->timer_finished()) {
        return AI_STATE_FINISHED;
    }
    return AI_STATE_UNFINISHED;
}
