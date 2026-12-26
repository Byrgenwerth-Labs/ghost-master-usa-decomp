// object.cpp -- example for tools/rules.c: a const local that points to `this` of a const method. Nothing may be reported about it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
Runtimeinfo::is_derived_from

Whether this is the given class or one that is derived from it
================
*/
lbool Runtimeinfo::is_derived_from(const Runtimeinfo *runtime_info_p) const
{
    const Runtimeinfo *current_info_p = this;

    while (current_info_p) {
        if (current_info_p == runtime_info_p) {
            return 1;
        }
        current_info_p = current_info_p->m_base_class_p;
    }
    return 0;
}
