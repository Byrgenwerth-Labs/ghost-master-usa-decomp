// Target.cpp -- where somebody goes or looks: a place, an object, a limb of a person, or a step of a path

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Object.h"
#include "Vector.h"
#include "MiniFindpath.h"
#include "Target.h"
#include "BaseBody.h"
#include "List.h"
#include "logging.h"

/*
================
Target::set

offset_p, which may be NULL, is added to the entity's place
================
*/
void Target::set(Entity *entity_p, Vec4 *offset_p)
{
    m_type = TARGET_ENTITY;
    m_object_handle = entity_p->get_handle();
    if (offset_p) {
        m_position = *offset_p;
    } else {
        m_position.x = m_position.y = m_position.z = 0.0f;
    }
}

/*
================
Target::set

offset_p, which may be NULL, is added to the person's place
================
*/
void Target::set(Actor *actor_p, Vec4 *offset_p)
{
    m_type = TARGET_ACTOR;
    m_object_handle = actor_p->get_handle();
    if (offset_p) {
        m_position = *offset_p;
    } else {
        m_position.x = m_position.y = m_position.z = 0.0f;
    }
}

/*
================
Target::set
================
*/
void Target::set(Actor *actor_p, int limb_index, float radius)
{
    m_type = TARGET_ACTOR_LIMB;
    m_object_handle = actor_p->get_handle();
    m_misc = limb_index;
    m_radius = radius;
}

/*
================
Target::set

Begins with the first step of the path. The path has to stay where it is
================
*/
void Target::set(MiniFindpath &mini_fp, float rad)
{
    m_type = TARGET_MINI_FINDPATH;
    m_mini_fp_p = &mini_fp;
    m_misc = 0;
    m_radius = rad;
}

/*
================
Target::get_pos

BUG: for a limb, an entity or a person the result is a local variable of this function: the caller has to copy it at once.
The same with an object that is gone: there is no test for NULL
================
*/
Vec4 &Target::get_pos()
{
    switch (m_type) {
    case TARGET_POSITION:
        return m_position;
    case TARGET_ACTOR_LIMB: {
        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_object_handle);    // our name
        Vec4 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[m_misc].m_elements.m_4x4[3];

        return pos;
    }
    case TARGET_ENTITY:
    case TARGET_ACTOR: {
        Entity *entity_p = (Entity *) object_mgr.get_object_ptr(m_object_handle);    // our name
        Vec4 pos = entity_p->get_pos() + m_position;

        return pos;
    }
    case TARGET_MINI_FINDPATH:
        if (m_misc >= m_mini_fp_p->get_num_positions()) {
            m_misc = m_mini_fp_p->get_num_positions() - 1;
        }
        return (Vec4 &) m_mini_fp_p->get_position(m_misc);
    default:
        SHUT_DOWN("Illegal Target Type In 'Target::get_pos'", 176);
        break;
    }
}

/*
================
Target::get_radius

How near is near enough
================
*/
float Target::get_radius()
{
    switch (m_type) {
    case TARGET_POSITION:
    case TARGET_ACTOR_LIMB:
    case TARGET_MINI_FINDPATH:
        return m_radius;
    case TARGET_ENTITY:
    case TARGET_ACTOR: {
        Entity *entity_p = (Entity *) object_mgr.get_object_ptr(m_object_handle);    // our name

        return entity_p->get_collision_radius();
    }
    default:
        SHUT_DOWN("Illegal Target Type In 'Target::get_radius'", 208);
        break;
    }
}

/*
================
Target::display_debug_info
================
*/
void Target::display_debug_info()
{
    static char *mode[13] = {
        "TARGET_NULL    ", "TARGET_POSITION", "TARGET_ENTITY  ", "TARGET_ACTOR   ", "***", "***", "***", "***",
        "***", "***", "***", "***", "***"
    };

    switch (m_type) {
    case TARGET_POSITION:
        dbg_printf("%s  %0.2f,%0.2f,%0.2f", mode[m_type], m_position.x, m_position.y, m_position.z);
        break;
    case TARGET_ENTITY:
    case TARGET_ACTOR: {
        Entity *entity_p = get_entity();

        if (entity_p) {
            dbg_printf("%s  %s", mode[m_type], entity_p->get_name());
        } else {
            dbg_printf("%s  NULL Entity", mode[m_type]);
        }
        break;
    }
    default:
        dbg_printf("%s", mode[m_type]);
        break;
    }
    dbg_printf("\n");
}
