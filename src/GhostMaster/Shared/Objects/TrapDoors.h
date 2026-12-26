// TrapDoors.h -- the trap doors in the cellar of the level Summoners
#ifndef TRAPDOORS_H
#define TRAPDOORS_H

#include "types.h"

inline void Trap_Doors::set_open_doors()
{
    open_trap_doors = 1;
}

inline void Trap_Doors::clear_open_doors()
{
    open_trap_doors = 0;
}

inline lbool Trap_Doors::get_doors_open()
{
    return doors_open;
}

#endif
