// Menu.h -- a list of items, one of which has the focus
#ifndef MENU_H
#define MENU_H

#include "types.h"
#include "Item.h"

inline bool Menu::set_focus(int id)
{
    return ItemContainer::set_focus(id);
}

inline Item *Menu::add(Item *item_p)
{
    return Item::add(item_p);
}

inline void Menu::set_default_focus(Item *item_p)
{
    m_default_focus_item_p = item_p;
}

inline void Menu::set_default_focus(int item_id)
{
    set_default_focus(get(item_id)->Item);
}

inline void Menu::set_movement_type(int type)
{
    m_movement_type = type;
}

inline void Menu::set_repeat_rate(float rate, float delay)
{
    m_repeat_rate = rate;
    m_repeat_delay = delay;
}

inline void Menu::set_focus_sfx(int focus_sfx)
{
    m_focus_sfx = focus_sfx;
}

inline void Menu::set_select_sfx(int select_sfx)
{
    m_select_sfx = select_sfx;
}

inline void Menu::clear_focus_sfx()
{
    set_focus_sfx(-1);
}

inline void Menu::clear_select_sfx()
{
    set_select_sfx(-1);
}

#endif
