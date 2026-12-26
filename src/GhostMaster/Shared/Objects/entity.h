// entity.h -- an object with a place in the level: its matrix, its floor, its parent
#ifndef ENTITY_H
#define ENTITY_H

#include "types.h"
#include "Object.h"
#include "Vector.h"

static const ulong MAX_CHILD_ENTITIES = 8;

// Entity::m_attribs
static const ulong ENT_ATTRIB_NO_ATTRIBS = 0;
static const ulong ENT_ATTRIB_DO_WORLD_COLLISION = 2;
static const ulong ENT_ATTRIB_DO_ENT_COLLISION = 4;
static const ulong ENT_ATTRIB_NO_BVOL_TRANSLATION = 8;
static const ulong ENT_ATTRIB_NO_STEP_UP = 0x10;
static const ulong ENT_ATTRIB_PRESERVE_SLIDEMOVE_LENGTH = 0x20;
static const ulong ENT_ATTRIB_LOG_MOVEMENT = 0x40;
static const ulong ENT_ATTRIB_DO_SLIDE_COLLISION = 0x80;

// Entity::m_ent_flags
static const ulong ENT_FLAG_NO_FLAGS = 0;
static const ulong ENT_FLAG_HAS_BVOL = 1;
static const ulong ENT_FLAG_IS_LOST = 2;
static const ulong ENT_FLAG_HIT_ENT = 4;
static const ulong ENT_FLAG_STANDING_ON_ENT = 8;
static const ulong ENT_FLAG_ENT_STANDING_ON_ME = 0x10;
static const ulong ENT_FLAG_ENT_HIDDEN = 0x20;

inline lbool Entity::collide(obj_handle handle, float &dist, Vec3 &delta_pos, Vec3 &normal, Vec3 &intersection)
{
    return 0;
}

inline Vec3 Entity::get_last_pos() const
{
    return m_last_pos;
}

inline void Entity::set_pos(Vec3 &pos)
{
    m_matrix.m_elements.m_4x4[3][0] = pos.x;
    m_matrix.m_elements.m_4x4[3][1] = pos.y;
    m_matrix.m_elements.m_4x4[3][2] = pos.z;
}

inline Vec3 Entity::get_dir()
{
    return Vec3(m_matrix.m_elements.m_4x4[0][2], m_matrix.m_elements.m_4x4[1][2], m_matrix.m_elements.m_4x4[2][2]);
}

inline lbool Entity::move_to(const Vec3 &pos)
{
    return move_by(pos - get_pos());
}

inline Tracker &Entity::get_tracker()
{
    return *m_tracker_p;
}

inline lbool Entity::attrib_set(ulong attrib)
{
    return m_attribs & attrib;
}

inline void Entity::set_attrib(ulong attrib)
{
    m_attribs |= attrib;
}

inline void Entity::clear_attrib(ulong attrib)
{
    m_attribs &= ~attrib;
}

inline lbool Entity::flag_set(ulong flag)
{
    return m_ent_flags & flag;
}

inline void Entity::set_last_gameloop_visible(ulong gameloop)
{
    m_last_gameloop_visible = gameloop;
}

inline ulong Entity::get_last_gameloop_visible()
{
    return m_last_gameloop_visible;
}

inline void Entity::set_max_draw_dist(float dist)
{
    m_max_draw_dist = dist;
}

inline float Entity::get_max_draw_dist()
{
    return m_max_draw_dist;
}

inline float Entity::get_dist_to_cam()
{
    return m_dist_to_cam;
}

inline void Entity::set_dist_to_cam(float dist)
{
    m_dist_to_cam = dist;
}

inline lbool Entity::is_root_parent()
{
    return !m_parent_handle;
}

inline lbool Entity::is_child()
{
    return m_parent_handle != 0;
}

inline obj_handle Entity::get_parent_handle()
{
    return m_parent_handle;
}

inline float Entity::get_collision_radius()
{
    return m_collision_radius;
}

inline void Entity::set_collision_radius(float radius)
{
    m_collision_radius = radius;
}

inline void Entity::set_floor_normal(Vec4 &normal)
{
    m_floor_normal = normal;
}

inline Vec4 Entity::get_floor_normal() const
{
    return m_floor_normal;
}

inline Vec4 Entity::get_floor_plane() const
{
    return m_floor_plane;
}

inline Vec4 &Entity::get_rendered_centre()
{
    return m_rendered_centre;
}

inline float Entity::get_rendered_radius()
{
    return m_rendered_radius;
}

inline void Entity::set_rendered_centre_and_radius(Vec4 &centre, float radius)
{
    m_rendered_centre = centre;
    m_rendered_radius = radius;
}

inline void Entity::set_scale(float scale)
{
    m_scale = scale;
}

inline float Entity::get_scale()
{
    return m_scale;
}

inline void Entity::set_velocity_vector(const Vec4 &vel)
{
    m_velocity_vector = vel;
}

inline Vec4 &Entity::get_velocity_vector()
{
    return m_velocity_vector;
}

inline void Entity::set_pivot(Vec4 &pivot)
{
    m_pivot = pivot;
}

inline Vec4 &Entity::get_pivot()
{
    return m_pivot;
}

inline void Entity::set_flag(ulong flag)
{
    m_ent_flags |= flag;
}

inline void Entity::clear_flag(ulong flag)
{
    m_ent_flags &= ~flag;
}

inline lbool Entity::test_flag(ulong flag)
{
    return (m_ent_flags & flag) != 0;
}

inline int Entity::get_child_entity_handle(int child_index)
{
    return m_child_handle[child_index];
}

inline FindpathStatus *Entity::get_findpath_p()
{
    return m_findpath_p;
}

inline void Entity::set_findpath_radius(float radius)
{
    m_findpath_radius = radius;
}

inline float Entity::get_findpath_radius()
{
    return m_findpath_radius;
}

#endif
