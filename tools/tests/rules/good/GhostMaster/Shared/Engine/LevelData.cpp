// LevelData.cpp -- example for tools/rules.c: a const local with a name of ours. That the records lack it is what shows the const. Nothing may be reported about it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
GeometryObject::remove_behaviour

Removes the things that move with the object, too
================
*/
void GeometryObject::remove_behaviour()
{
    if (m_behaviour_p != NULL) {
        if (m_behaviour_p->m_num_child_objects != 0) {
            GeomObjChild *child_p = m_behaviour_p->m_children;
            long i = m_behaviour_p->m_num_child_objects;

            while (i--) {
                Object *const obj_p = object_mgr.get_object_ptr(child_p->m_obj_handle);    // our name

                if (obj_p != NULL) {
                    object_mgr.remove_object(obj_p, __FILE__, 1702, 0);
                    child_p++;                                                          // BUG: only advances when the child exists
                    m_behaviour_p->m_num_child_objects--;
                }
            }
        }

        dbg_free(m_behaviour_p);
        m_behaviour_p = NULL;
    }
}
