// Axe.cpp -- example for tools/rules.c: a guess in accepted.csv, with its comment
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

int axe_handle = 0;

/*
================
get_axe_object_p

NULL when there is no axe, or not any more
================
*/
GeomObj *get_axe_object_p()
{
    GeomObj *obj_p;

    // guess: how the test was written
    if (!axe_handle) {    //! R17
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(axe_handle);
    if (obj_p) {
        return obj_p;
    }
    axe_handle = 0;
    return NULL;
}
