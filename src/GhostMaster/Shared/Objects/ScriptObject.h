// ScriptObject.h -- a script of a level: a state machine that gets messages
#ifndef SCRIPTOBJECT_H
#define SCRIPTOBJECT_H

#include "types.h"

inline ulong ScriptObject::get_state()
{
    return m_state;
}

inline bool ScriptObject::is_active()
{
    return m_active;
}

inline script_handle_t ScriptObject::get_handle()
{
    return m_handle;
}

#endif
