// Object.h -- what every object of a level has
#ifndef OBJECT_H
#define OBJECT_H

#include "types.h"

// Object::m_flags
static const ulong OBJ_FLAG_NO_FLAGS = 0;
static const ulong OBJ_FLAG_REMOVE_ME = 1;
static const ulong OBJ_FLAG_IS_ENTITY = 2;
static const ulong OBJ_FLAG_PERMINENT = 4;
static const ulong OBJ_FLAG_NOT_PAUSABLE = 8;

// Object::m_execute_priority: a lower one has its turn first
static const ulong OBJ_EX_PRIORITY_ACTOR = 100;
static const ulong OBJ_EX_PRIORITY_PROP = 200;
static const ulong OBJ_EX_PRIORITY_PSYS = 300;
static const ulong OBJ_EX_PRIORITY_SOUNDSCRIPT = 400;
static const ulong OBJ_EX_PRIORITY_AI_GROUP = 450;
static const ulong OBJ_EX_PRIORITY_CAMERA = 899;
static const ulong OBJ_EX_PRIORITY_CONSOLE = 900;
static const ulong OBJ_EX_PRIORITY_PANEL = 950;
static const ulong OBJ_EX_PRIORITY_LAST = 999;

static const ulong NULL_OBJ_HANDLE = 0;

inline void Object::infinite_execute()
{
}

inline void Object::infinite_render()
{
}

inline void Object::shutdown()
{
}

inline void Object::render()
{
}

inline char *Object::get_name()
{
    return m_name;
}

inline obj_handle Object::get_handle()
{
    return m_handle;
}

inline void Object::set_exec_freq(float new_freq)
{
    m_exec_freq = new_freq;
    m_last_exec_time = 0.0f;
}

inline void Object::set_last_exec_gameloop(ulong gameloop)
{
    m_last_exec_gameloop = gameloop;
}

inline ulong Object::get_last_exec_gameloop()
{
    return m_last_exec_gameloop;
}

inline void Object::set_obj_flag(ulong flag)
{
    m_flags |= flag;
}

inline void Object::clear_obj_flag(ulong flag)
{
    m_flags &= ~flag;
}

inline lbool Object::is_obj_flag_set(ulong flag)
{
    return m_flags & flag;
}

inline script_handle_t Object::get_script_handle()
{
    return m_script_handle;
}

inline int Object::get_object_table_slot()
{
    return m_object_table_slot;
}

#endif
