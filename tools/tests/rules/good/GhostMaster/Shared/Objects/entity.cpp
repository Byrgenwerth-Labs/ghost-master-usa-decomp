// entity.cpp -- example for tools/rules.c: the records of an inlined method's `this`. Nothing may be reported about it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
Entity::Entity
================
*/
Entity::Entity()
{
    m_ent_flags = ENT_FLAG_NO_FLAGS;
    m_attribs = ENT_ATTRIB_NO_ATTRIBS;
    m_last_gameloop_visible = 0;
    m_max_draw_dist = 0.0f;
    m_tracker_p = NULL;
    set_collision_radius(10.0f);
    m_scale = 1.0f;
    m_matrix.do_glLoadIdentity();
    set_obj_flag(OBJ_FLAG_IS_ENTITY);
    m_parent_handle = NULL_OBJ_HANDLE;
    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        m_child_handle[i] = NULL_OBJ_HANDLE;
    }
    m_floor_normal.x = 0.0f;
    m_floor_normal.y = 0.0f;
    m_floor_normal.z = 0.0f;
    m_floor_normal.w = 1.0f;
    m_floor_plane.x = 0.0f;
    m_floor_plane.y = 1.0f;
    m_floor_plane.z = 0.0f;
    m_floor_plane.w = 1e9f;
    m_velocity_vector.x = m_velocity_vector.y = m_velocity_vector.z = 0.0f;
    m_velocity_vector.w = 1.0f;
    m_findpath_p = NULL;
}
