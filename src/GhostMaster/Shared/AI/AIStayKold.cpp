// AIStayKold.cpp -- what StayKold does in the level Cuckoo's Nest: he throws ice until the three beams of the Ghostbreakers hit him

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "BaseAI.h"

lbool doing_hit_animation;

/*
================
AIStayKold::AIStayKold
================
*/
AIStayKold::AIStayKold()
{
    doing_hit_animation = 0;
    m_state_fp = &AIStayKold::init_stand_wait;
}

/*
================
AIStayKold::~AIStayKold
================
*/
AIStayKold::~AIStayKold()
{
}

/*
================
AIStayKold::display_debug_info
================
*/
void AIStayKold::display_debug_info()
{
    BaseAI::display_debug_info();
}

/*
================
AIStayKold::sub_process

Once each frame: does what the state at hand does. stand_wait finds out again whether somebody is near
================
*/
void AIStayKold::sub_process()
{
    ghosts[get_parent_actor()->m_panel_index].near_human = 0;
    (this->*m_state_fp)();
}

/*
================
AIStayKold::init_stand_wait
================
*/
void AIStayKold::init_stand_wait()
{
    m_state_fp = &AIStayKold::stand_wait;
}

/*
================
cando_set_doing_hit_animation

A step of cando_staykold_hit_anims
================
*/
lbool cando_set_doing_hit_animation(Actor *actor_p, int flag)
{
    doing_hit_animation = flag;
    return 1;
}

can_dos_s cando_staykold_anims[] = {
    { CANDO_START_ANIM, ANIM_DO_POWER2, 0 },
    { CANDO_FUNCTION, (int) cando_wait_for_camera, 0 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STAYKOLD },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_staykold_anims },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_staykold_hit_anims[] = {
    { CANDO_FUNCTION, (int) cando_set_doing_hit_animation, 1 },
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_doing_hit_animation, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

/*
================
AIStayKold::check_scared

Takes the hit when at least two of the Ghostbreakers' beams are on it. PowerWitch::ghost_breaker_staykold sets a bit in
hand_flags for each of them. Always returns 0
================
*/
lbool AIStayKold::check_scared()
{
    if (!doing_hit_animation) {
        int num_hit = 0;

        if (ghosts[6].hand_flags & STAYKOLD_HIT_1) {
            num_hit++;
        }
        if (ghosts[6].hand_flags & STAYKOLD_HIT_2) {
            num_hit++;
        }
        if (ghosts[6].hand_flags & STAYKOLD_HIT_3) {
            num_hit++;
        }
        if (num_hit >= 2) {
            do_cando(cando_staykold_hit_anims);
            ghosts[6].hand_flags &= ~STAYKOLD_HIT_1;
            ghosts[6].hand_flags &= ~STAYKOLD_HIT_2;
            ghosts[6].hand_flags &= ~STAYKOLD_HIT_3;
        }
    }
    return 0;
}

/*
================
AIStayKold::stand_wait

Begins the round of throwing ice
================
*/
void AIStayKold::stand_wait()
{
    near_human(10000.0f);
    do_cando(cando_staykold_anims);
    if (m_cando_p) {
        m_state_fp = &AIStayKold::init_cando_anim;
    }
}

/*
================
AIStayKold::init_wait
================
*/
void AIStayKold::init_wait()
{
    m_state_fp = &AIStayKold::wait;
}

/*
================
AIStayKold::wait

Turns to the people until there is something to do or the timer has run out
================
*/
void AIStayKold::wait()
{
    actor_turn_to_human(0.04f);
    if (m_cando_p) {
        m_state_fp = &AIStayKold::init_cando_anim;
        return;
    }
    if (timer_finished()) {
        m_state_fp = &AIStayKold::init_stand_wait;
    }
}

/*
================
AIStayKold::init_cando_anim

Begins the next step of the thing to do
================
*/
void AIStayKold::init_cando_anim()
{
    process_cando();
    m_state_fp = &AIStayKold::cando_anim;
}

/*
================
AIStayKold::cando_anim

Waits for the end of the step, then goes on to the next one
================
*/
void AIStayKold::cando_anim()
{
    check_scared();
    if (check_cando_end()) {
        if (m_cando_p->type != CANDO_TERMINATE) {
            m_state_fp = &AIStayKold::init_cando_anim;
            return;
        }
        force_actor_to_stand();
        m_cando_p = NULL;
        m_state_fp = &AIStayKold::init_stand_wait;
    }
}
