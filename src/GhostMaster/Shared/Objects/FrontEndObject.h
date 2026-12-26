// FrontEndObject.h -- the menus in front of the game
#ifndef FRONTENDOBJECT_H
#define FRONTENDOBJECT_H

#include "types.h"
#include "LayoutObject.h"
#include "Item.h"

// Does nothing in the release
inline void FrontEndObject::start_team_select()
{
}

inline void FrontEndObject::set_just_loaded_game(lbool state)
{
    m_just_loaded_game = state;
}

inline lbool FrontEndObject::get_just_loaded_game()
{
    return m_just_loaded_game;
}

inline FrontEndObject *FrontEndObject::get_global_instance()
{
    return g_frontend_p;
}

inline void FrontEndObject::remove_start_label()
{
    if (m_start_label_p) {
        remove(m_start_label_p);
        m_start_label_p = NULL;
    }
}

inline int FrontEndObject::get_mem_card_menu_selection() const
{
    return m_mem_card_menu_selection;
}

#endif
