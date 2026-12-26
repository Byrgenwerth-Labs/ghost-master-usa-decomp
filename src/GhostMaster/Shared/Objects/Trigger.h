// Trigger.h -- a place in the level that calls a script when somebody comes there
#ifndef TRIGGER_H
#define TRIGGER_H

#include "types.h"
#include "entity.h"

inline void Trigger::set_flags(ulong flags)
{
    m_flags |= flags;
}

inline void Trigger::clear_flags(ulong flags)
{
    m_flags &= ~flags;
}

inline void Trigger::set_type(trigger_type_e type)
{
    m_type = type;
}

// How long the trigger waits until it can be set off again, in frames
inline void Trigger::set_retrigger_time(float time)
{
    m_init_retrigger_time = time;
}

inline void Trigger::set_shape(trigger_shape_e shape)
{
    m_shape = shape;
}

inline void Trigger::set_state(trigger_state_e state)
{
    m_state = state;
}

#endif
