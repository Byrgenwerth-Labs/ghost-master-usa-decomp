// AIGroupObject.h -- people of a level that belong together, with a leader (BaseAI::create_ai_group)
#ifndef AIGROUPOBJECT_H
#define AIGROUPOBJECT_H

#include "types.h"
#include "Object.h"

inline void AIGroupObject::set_group_id(int group_id)
{
    m_group_id = group_id;
}

inline int AIGroupObject::get_group_id()
{
    return m_group_id;
}

inline int AIGroupObject::get_num_attacking()
{
    return m_num_attacking;
}

#endif
