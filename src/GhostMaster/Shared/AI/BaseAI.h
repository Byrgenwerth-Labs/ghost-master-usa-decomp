// BaseAI.h -- what the thinking of all people shares
#ifndef BASEAI_H
#define BASEAI_H

#include "types.h"
#include "Object.h"
#include "Target.h"
#include "AppTimer.h"

inline AICallbackData::AICallbackData(int reason, int n)
{
    this->reason = reason;
    this->n = 0;
}

inline char *BaseAI::get_name()
{
    return m_name;
}

inline Actor *BaseAI::get_parent_actor()
{
    return m_parent_actor_p;
}

inline void BaseAI::set_ai_callback(void (*callback_p)(BaseAI *, AICallbackData))
{
    m_ai_callback_p = callback_p;
}

inline void BaseAI::remove_ai_callback()
{
    m_ai_callback_p = NULL;
}

inline void (*BaseAI::get_ai_callback() const)(BaseAI *, AICallbackData)
{
    return m_ai_callback_p;
}

inline obj_handle BaseAI::get_group_object_handle()
{
    return m_ai_group_handle;
}

inline void BaseAI::start_timer(int time)
{
    m_timer = time;
}

inline lbool BaseAI::timer_finished()
{
    return m_timer <= 0.0f;
}

inline void BaseAI::start_sec_timer(int time)
{
    m_sec_timer = time / 65535.0f;
}

inline lbool BaseAI::sec_timer_finished()
{
    return m_sec_timer <= 0.0f;
}

inline void BaseAI::start_sleep_timer(float duration)
{
    m_sleep_timer = duration;
}

inline lbool BaseAI::sleep_timer_finished()
{
    return m_sleep_timer <= 0.0f;
}

inline void BaseAI::set_sleep_timer_forever()
{
    start_sleep_timer(99999.0f);
}

inline void BaseAI::update_sleep_timer()
{
    m_sleep_timer -= app_timer.get_frametime_passed_in_seconds();
}

inline void BaseAI::stop_timers()
{
    m_timer = m_sec_timer = m_sleep_timer = 0.0f;
}

inline void BaseAI::set_hunger(int hunger)
{
    m_hunger = hunger;
}

inline int BaseAI::get_hunger()
{
    return m_hunger;
}

inline void BaseAI::set_bladder(int bladder)
{
    m_bladder = bladder;
}

inline int BaseAI::get_bladder()
{
    return m_bladder;
}

inline void BaseAI::Pause_AI(bool pause)
{
    m_pause_ai = pause;
}

inline lbool BaseAI::get_Pause_AI()
{
    return m_pause_ai;
}

inline void BaseAI::force_cando(can_dos_e new_cando, lbool dont_interrupt)
{
    m_force_cando = new_cando;
    m_force_cando_dont_interrupt = dont_interrupt;
}

inline int BaseAI::get_state()
{
    return m_current_state;
}

inline lbool BaseAI::is_ai_flag_set(int flag)
{
    return m_ai_flags & flag;
}

inline void BaseAI::set_ai_flag(int flag)
{
    m_ai_flags |= flag;
}

#endif
