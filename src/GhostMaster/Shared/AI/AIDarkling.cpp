// AIDarkling.cpp -- what the big darkling does when StayKold's ice hits it (level Cuckoo's Nest): it only stands there

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "BaseAI.h"

lbool doing_darkling_hit_animation;

/*
================
cando_set_doing_darkling_hit_animation

A step of cando_darkling_defend_anims
================
*/
lbool cando_set_doing_darkling_hit_animation(Actor *actor_p, int flag)
{
    doing_darkling_hit_animation = flag;
    return 1;
}

can_dos_s cando_darkling_anims[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_darkling_anims },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_darkling_defend_anims[] = {
    { CANDO_FUNCTION, (int) cando_set_doing_darkling_hit_animation, 1 },
    { CANDO_START_ANIM, ANIM_DO_POWER2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_doing_darkling_hit_animation, 0 },
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_SOUND, SFX_CN_HAUNTER_UNCOVERFEAR, 127 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

/*
================
AIDarkling::AIDarkling
================
*/
AIDarkling::AIDarkling()
{
    doing_darkling_hit_animation = 0;
    m_state_fp = &AIDarkling::init_stand_wait;
}

/*
================
AIDarkling::~AIDarkling
================
*/
AIDarkling::~AIDarkling()
{
}

/*
================
AIDarkling::display_debug_info
================
*/
void AIDarkling::display_debug_info()
{
    BaseAI::display_debug_info();
}

/*
================
AIDarkling::sub_process

Once each frame: does what the state at hand does
================
*/
void AIDarkling::sub_process()
{
    (this->*m_state_fp)();
}

/*
================
AIDarkling::check_scared

Defends itself when the ice has hit it. PowerStayKold sets the bit in hand_flags. A hit during the animation doesn't count.
Always returns 0
================
*/
lbool AIDarkling::check_scared()
{
    if (!doing_darkling_hit_animation) {
        if (ghosts[5].hand_flags & DARKLING_HIT) {
            do_cando(cando_darkling_defend_anims);
            ghosts[5].hand_flags &= ~DARKLING_HIT;
        }
    } else {
        ghosts[5].hand_flags &= ~DARKLING_HIT;
    }
    return 0;
}

/*
================
AIDarkling::init_stand_wait
================
*/
void AIDarkling::init_stand_wait()
{
    m_state_fp = &AIDarkling::stand_wait;
}

/*
================
AIDarkling::stand_wait

Begins to stand about
================
*/
void AIDarkling::stand_wait()
{
    do_cando(cando_darkling_anims);
    if (m_cando_p) {
        m_state_fp = &AIDarkling::init_cando_anim;
    }
}

/*
================
AIDarkling::init_wait
================
*/
void AIDarkling::init_wait()
{
    m_state_fp = &AIDarkling::wait;
}

/*
================
AIDarkling::wait

Until there is something to do or the timer has run out
================
*/
void AIDarkling::wait()
{
    if (m_cando_p) {
        m_state_fp = &AIDarkling::init_cando_anim;
        return;
    }
    if (timer_finished()) {
        m_state_fp = &AIDarkling::init_stand_wait;
    }
}

/*
================
AIDarkling::init_cando_anim

Begins the next step of the thing to do
================
*/
void AIDarkling::init_cando_anim()
{
    process_cando();
    m_state_fp = &AIDarkling::cando_anim;
}

/*
================
AIDarkling::cando_anim

Waits for the end of the step, then goes on to the next one
================
*/
void AIDarkling::cando_anim()
{
    check_scared();
    if (check_cando_end()) {
        if (m_cando_p->type != CANDO_TERMINATE) {
            m_state_fp = &AIDarkling::init_cando_anim;
            return;
        }
        m_cando_p = NULL;
        m_state_fp = &AIDarkling::init_stand_wait;
    }
}
