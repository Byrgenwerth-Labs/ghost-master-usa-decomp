// LevelSelect.h -- the town, where the player chooses a level, and the bats that circle its buildings.
#ifndef LEVELSELECT_H
#define LEVELSELECT_H

#include "types.h"
#include "Item.h"

// Where on its circle the bat is
inline void Bat::set_fly_angle(float angle)
{
    m_fly_angle = angle;
}

inline Menu *LevelSelect::get_level_select_menu() const
{
    return m_level_select_menu_p;
}

// Seconds until the buildings of the last group fall over
inline float LevelSelect::get_collapse_buildings_countdown()
{
    return m_g_collapse_buildings_countdown;
}

// The button that led here must not choose a building as well
inline void LevelSelect::activate(Item *item_p, bool exclusive)
{
    m_g_debounce_kludge = true;
    Item::activate(item_p, exclusive);
}

#endif
