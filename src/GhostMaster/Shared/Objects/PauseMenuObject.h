// PauseMenuObject.h -- the menus over a level that is paused, lost or left
#ifndef PAUSEMENUOBJECT_H
#define PAUSEMENUOBJECT_H

#include "types.h"
#include "LayoutObject.h"

inline void PauseMenuObject::set_level_just_been_quit(int value)
{
    m_level_just_been_quit = value;
}

inline PauseMenuObject *PauseMenuObject::get_global_instance()
{
    return m_g_pause_menu_p;
}

#endif
