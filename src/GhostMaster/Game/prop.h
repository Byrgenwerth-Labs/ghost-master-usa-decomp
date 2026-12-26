// prop.h -- objects of a level that people can use, carry or break
#ifndef PROP_H
#define PROP_H

#include "types.h"
#include "entity.h"
#include "game.h"

inline void Prop::set_mass(float mass)
{
    m_mass = mass;
}

inline void Prop::set_smash()
{
    clear_attrib(ENT_ATTRIB_DO_ENT_COLLISION);
    m_anim_state_id = game.get_unique_id();
}

inline void Prop::clear_smash()
{
    m_anim_state_id = 0;
    set_attrib(ENT_ATTRIB_DO_ENT_COLLISION);
}

#endif
