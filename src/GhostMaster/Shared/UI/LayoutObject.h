// LayoutObject.h -- the root of the menus on the screen: their state, and the fading of the screen
#ifndef LAYOUTOBJECT_H
#define LAYOUTOBJECT_H

#include "types.h"

inline void LayoutObject::set_state(int state)
{
    m_state = state;
}

inline int LayoutObject::get_state() const
{
    return m_state;
}

inline bool LayoutObject::screen_is_fading()
{
    return m_g_screen_fade_object_id != 0;
}

inline int LayoutObject::get_input_handle()
{
    return m_g_input_handle;
}

inline bool LayoutObject::get_paused()
{
    return game_paused != 0;
}

inline LayoutObject *LayoutObject::get_global_instance()
{
    return m_g_root;
}

#endif
