// actor.cpp -- example for tools/rules.c: a local whose type stands inside a template. Nothing may be reported about it
#include "library.h"
#include "functions.h"
#include "globals.h"

/*
================
Actor::ai_group_already_exists

Looks among the enemies for the group with this number. Returns its handle, 0 when there is none.
================
*/
obj_handle Actor::ai_group_already_exists(int id)
{
    List<unsigned int>::Element *actor_node_p;

    actor_node_p = enemy_list.Head();

    while (!enemy_list.IsEnd(actor_node_p)) {
        Actor *enemy_p = (Actor *) object_mgr.get_object_ptr(actor_node_p->Item);
        obj_handle ai_group_handle;

        ai_group_handle = enemy_p->get_ai_group_handle();
        if (ai_group_handle) {
            AIGroupObject *group_object_p;

            group_object_p = (AIGroupObject *) object_mgr.get_object_ptr(ai_group_handle);

            if (group_object_p->get_group_id() == id) {
                return ai_group_handle;
            }
        }

        actor_node_p = actor_node_p->Next;
    }

    return 0;
}
