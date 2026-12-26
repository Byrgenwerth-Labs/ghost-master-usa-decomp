// Hand.cpp -- examples for tools/rules.c: a piece in accepted.csv that changes nothing, and a guess that no comment calls one: both are findings
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

int hand_handle = 0;
int column_light_handle = 0;

/*
================
get_hand_object_p

NULL when there is no hand, or not any more
================
*/
GeomObj *get_hand_object_p()
{
    GeomObj *obj_p;

    if (!hand_handle) {
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(hand_handle);
    if (obj_p != NULL) {    //! R17 match
        return obj_p;
    }
    hand_handle = 0;
    return NULL;
}

/*
================
get_column_light_object_p

NULL when there is no column of light, or not any more
================
*/
GeomObj *get_column_light_object_p()
{
    GeomObj *obj_p;

    if (!column_light_handle) {    //! R17 match
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(column_light_handle);
    if (obj_p) {
        return obj_p;
    }
    column_light_handle = 0;
    return NULL;
}
