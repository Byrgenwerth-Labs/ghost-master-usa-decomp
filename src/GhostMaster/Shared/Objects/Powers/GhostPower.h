// GhostPower.h -- what all powers of the ghosts share
#ifndef GHOSTPOWER_H
#define GHOSTPOWER_H

#include "types.h"
#include "Object.h"

inline void GhostPower::execute()
{
}

inline lbool GhostPower::init(power_e type)
{
    m_type = type;
    return 1;
}

inline int GhostPower::get_state()
{
    return m_state;
}

inline void GhostPower::set_state(int new_state)
{
    m_state = new_state;
}

inline void GhostPower::set_room_power_handle(power_e *handle_p)
{
    m_room_power_handle_p = handle_p;
}

inline void GhostPower::set_power(int power)
{
    m_power = power;
}

inline int GhostPower::get_parent_handle() const
{
    return m_parent_handle;
}

#endif
