// AIGroupObject.cpp -- up to eight people of a level that belong together, one of them the leader

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Object.h"
#include "MiniFindpath.h"
#include "AIGroupObject.h"
#include "logging.h"

Runtimeinfo AIGroupObject::m_classAIGroupObject = { "AIGroupObject", &Object::m_classObject };

/*
================
AIGroupObject::get_runtime_info
================
*/
Runtimeinfo *AIGroupObject::get_runtime_info() const
{
    return &m_classAIGroupObject;
}

/*
================
AIGroupObject::AIGroupObject
================
*/
AIGroupObject::AIGroupObject()
{
    m_execute_priority = OBJ_EX_PRIORITY_AI_GROUP;
    m_num_attacking = 0;
    reset_actor_list();
}

/*
================
AIGroupObject::~AIGroupObject
================
*/
AIGroupObject::~AIGroupObject()
{
}

/*
================
AIGroupObject::execute
================
*/
void AIGroupObject::execute()
{
    perform_group_calculations();
}

/*
================
AIGroupObject::shutdown
================
*/
void AIGroupObject::shutdown()
{
}

/*
================
AIGroupObject::display_debug_info

Shows the numbers of the group, and an arrow of two green triangles above its leader
================
*/
int AIGroupObject::display_debug_info()
{
    obj_handle handle;

    Object::display_debug_info();

    dbg_text_set_tab_pos(96.0f);
    dbg_printf("Group ID = %d\n", m_group_id);
    dbg_printf("Num in group = %d\n", m_num_actors_in_group);

    handle = group_leader_exists();
    if (handle) {
        Entity *entity_p = (Entity *) object_mgr.get_object_ptr(handle);    // our name

        if (entity_p) {
            Vec4 end = entity_p->get_pos();
            Vec4 e2 = entity_p->get_pos();

            end.y += 40.0f;
            e2.y += 70.0f;

            Vec4 p1 = e2;
            Vec4 p2 = e2;

            p1.x -= 10.0f;
            p2.x += 10.0f;
            draw_world_space_triangle(end, p1, p2, DBG_GREEN);

            p1 = e2;
            p2 = e2;
            p1.z -= 10.0f;
            p2.z += 10.0f;
            draw_world_space_triangle(end, p1, p2, DBG_GREEN);
        }
    }
    return 0;
}

/*
================
AIGroupObject::reset_actor_list
================
*/
void AIGroupObject::reset_actor_list()
{
    for (int i = 0; i < 8; i++) {
        m_actor_list[i] = 0;
    }
    m_num_actors_in_group = 0;
}

/*
================
AIGroupObject::add_actor_to_group

Returns 0 when there is no place left
================
*/
lbool AIGroupObject::add_actor_to_group(obj_handle actor_handle)
{
    if (m_num_actors_in_group >= 8) {
        SHUT_DOWN_WITH(176, "Trying to add an actor to full AI group '%d'!", m_group_id);
    }

    for (int i = 0; i < 8; i++) {
        if (m_actor_list[i] == 0) {
            m_actor_list[i] = actor_handle;
            m_num_actors_in_group++;
            return 1;
        }
    }
    return 0;
}

/*
================
AIGroupObject::remove_actor_from_group

A group without members removes itself, and one without a leader chooses a new one. Returns 0 when the actor isn't in the group
================
*/
lbool AIGroupObject::remove_actor_from_group(obj_handle actor_handle)
{
    if (m_num_actors_in_group == 0) {
        return 0;
    }

    for (int i = 0; i < 8; i++) {
        if (m_actor_list[i] == actor_handle) {
            m_actor_list[i] = 0;
            m_num_actors_in_group--;
            if (m_num_actors_in_group == 0) {
                object_mgr.remove_object(get_handle(), __FILE__, 226, 0);
                return 1;
            }
            if (!group_leader_exists()) {
                choose_new_group_leader();
            }
            return 1;
        }
    }
    return 0;
}

/*
================
AIGroupObject::perform_group_calculations

Gives each member the one that it has to keep a distance to
================
*/
void AIGroupObject::perform_group_calculations()
{
    m_num_attacking = 0;

    for (int i = 0; i < 8; i++) {
        if (m_actor_list[i]) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_actor_list[i]);    // our name

            if (actor_p) {
                set_nearest_in_group(actor_p);
            }
        }
    }
}

/*
================
AIGroupObject::choose_new_group_leader

The member that is nearest to its target
================
*/
void AIGroupObject::choose_new_group_leader()
{
    Actor *nearest_actor_p = NULL;
    float min_target_distance = 1.0e12f;

    for (int i = 0; i < 8; i++) {
        if (m_actor_list[i]) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_actor_list[i]);    // our name

            if (actor_p) {
                float distance = actor_p->get_ai_target_distance();

                if (distance < min_target_distance) {
                    nearest_actor_p = actor_p;
                    min_target_distance = distance;
                }
            }
        }
    }

    if (nearest_actor_p) {
        nearest_actor_p->set_ai_group_leader();
    } else {
        printf("AIGroupObject::choose_new_group_leader(): No nearest_actor_p!!\n");
    }
}

/*
================
AIGroupObject::group_leader_exists

The leader's handle, or 0
================
*/
obj_handle AIGroupObject::group_leader_exists()
{
    for (int i = 0; i < 8; i++) {
        if (m_actor_list[i]) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_actor_list[i]);    // our name

            if (actor_p) {
                if (actor_p->is_ai_group_leader()) {
                    return actor_p->get_handle();
                }
            }
        }
    }
    return 0;
}

/*
================
AIGroupObject::set_nearest_in_group

Gives the actor another member of the group to keep a distance to
================
*/
void AIGroupObject::set_nearest_in_group(Actor *actor_p)
{
    float min_target_distance = 1.0e12f;
    Actor *nearest_actor_p = NULL;

    for (int i = 0; i < 8; i++) {
        if (m_actor_list[i]) {
            if (m_actor_list[i] != actor_p->get_handle()) {
                Actor *other_p = (Actor *) object_mgr.get_object_ptr(m_actor_list[i]);    // our name

                if (other_p) {
                    // BUG: this is actor_p's own distance to its target and the same for all, so the first of the others is taken, not the nearest
                    float distance = actor_p->get_ai_target_distance();

                    if (distance < min_target_distance) {
                        nearest_actor_p = other_p;
                        min_target_distance = distance;
                    }
                }
            }
        }
    }

    if (nearest_actor_p) {
        actor_p->set_ai_nearest_buddy(nearest_actor_p->get_handle());
    }
}
