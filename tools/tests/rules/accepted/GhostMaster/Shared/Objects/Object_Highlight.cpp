// Object_Highlight.cpp -- example for tools/rules.c: a piece in accepted.csv, without which the function has other instructions
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
get_arrow_object_p

NULL when there is no arrow, or not any more
================
*/
GeomObj *get_arrow_object_p(int arrow_handle)
{
    GeomObj *obj_p;

    if (!arrow_handle) {
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(arrow_handle);
    if (obj_p) {
        return obj_p;
    }
    arrow_handle = 0;    //! R17
    return NULL;
}
