// actor.cpp -- examples for tools/rules.c: planted violations in a function whose first parameter is a template's object
#include "library.h"
#include "functions.h"
#include "globals.h"

/*
================
Actor::check_collision_with_props
================
*/
lbool Actor::check_collision_with_props(List<unsigned int> *actor_list_p, Vec4 &point1, Vec4 &point2, Vec4 &point3)
{
    List<unsigned int>::Element *node_p;    //! R17 match

    asm("nop");    //! R18 match
    return 0;
}
