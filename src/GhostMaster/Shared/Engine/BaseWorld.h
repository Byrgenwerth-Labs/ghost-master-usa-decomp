// BaseWorld.h -- the level that is loaded, and its data
#ifndef BASEWORLD_H
#define BASEWORLD_H

#include "types.h"

inline Level &BaseWorld::get_level() const
{
    return *m_level_p;
}

#endif
