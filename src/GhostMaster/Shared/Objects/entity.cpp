// entity.cpp -- objects with a place in the level: moving and turning them, their children, and what they bump into

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Matrix.h"
#include "Vector.h"
#include "entity.h"
#include "Object.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "SceneGraph.h"
#include "List.h"
#include "MiniFindpath.h"

Runtimeinfo Entity::m_classEntity = { "Entity", &Object::m_classObject };

/*
================
Entity::get_runtime_info
================
*/
Runtimeinfo *Entity::get_runtime_info() const
{
    return &m_classEntity;
}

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

/*
================
Entity::~Entity

The children are removed with it
================
*/
Entity::~Entity()
{
    if (m_findpath_p) {
        delete m_findpath_p;
    }
    delete m_tracker_p;
    m_tracker_p = NULL;
    remove_all_children();
}

/*
================
Entity::infinite_render

Called in every frame, also when the camera doesn't see the entity
================
*/
void Entity::infinite_render()
{
    if (m_tracker_p) {
        m_tracker_p->update_pos_and_centre();
    }
    if (dbg_draw_rendered_radii) {
        draw_world_space_circle(m_rendered_centre, m_rendered_radius, X, NULL);
    }
}

/*
================
Entity::init

Has to be called before anything else: gives the entity its place, and from there its sector
================
*/
void Entity::init(const char *name_p, const Vec3 &pos)
{
    set_name(name_p);

    m_matrix.m_elements.m_4x4[3][0] = pos.x;
    m_matrix.m_elements.m_4x4[3][1] = pos.y;
    m_matrix.m_elements.m_4x4[3][2] = pos.z;

    m_rendered_radius = get_collision_radius();
    m_rendered_centre = get_pos();

    init_tracker(pos);
}

/*
================
Entity::init

The same with a direction as well
================
*/
void Entity::init(const char *name_p, const Matrix &matrix)
{
    set_name(name_p);

    m_matrix = matrix;

    m_rendered_radius = get_collision_radius();
    m_rendered_centre = get_pos();

    init_tracker(get_pos());
}

/*
================
Entity::teleport

Puts the entity and its children to this place at once, all to the same one, and looks for the sector anew
================
*/
void Entity::teleport(const Vec3 &pos)
{
    m_matrix.m_elements.m_4x4[3][0] = pos.x;
    m_matrix.m_elements.m_4x4[3][1] = pos.y;
    m_matrix.m_elements.m_4x4[3][2] = pos.z;

    m_tracker_p->remove_from_sector();
    init_tracker(pos);

    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        if (m_child_handle[i]) {
            Entity *child_p = (Entity *) object_mgr.get_object_ptr(m_child_handle[i]);    // our name

            if (child_p) {
                child_p->teleport(pos);
            } else {
                m_child_handle[i] = NULL_OBJ_HANDLE;
            }
        }
    }
}

/*
================
Entity::get_pos
================
*/
Vec3 Entity::get_pos() const
{
    return Vec3(m_matrix.m_elements.m_4x4[3][0], m_matrix.m_elements.m_4x4[3][1], m_matrix.m_elements.m_4x4[3][2]);
}

/*
================
Entity::set_dir

z_axis has to lie flat and have the length 1: the entity stands upright then
================
*/
void Entity::set_dir(const Vec3 &z_axis)
{
    m_matrix.m_elements.m_4x4[0][2] = z_axis.x;
    m_matrix.m_elements.m_4x4[1][2] = z_axis.y;
    m_matrix.m_elements.m_4x4[2][2] = z_axis.z;

    Vec3 x_axis = -z_axis.cross(geom3d::up);
    m_matrix.m_elements.m_4x4[0][0] = x_axis.x;
    m_matrix.m_elements.m_4x4[1][0] = x_axis.y;
    m_matrix.m_elements.m_4x4[2][0] = x_axis.z;

    Vec3 y_axis = -x_axis.cross(z_axis);
    m_matrix.m_elements.m_4x4[0][1] = y_axis.x;
    m_matrix.m_elements.m_4x4[1][1] = y_axis.y;
    m_matrix.m_elements.m_4x4[2][1] = y_axis.z;
}

/*
================
Entity::set_dir

The same for an entity that stands on a slope: up is its direction upwards
================
*/
void Entity::set_dir(const Vec3 &z_axis, const Vec3 &up)
{
    m_matrix.m_elements.m_4x4[0][2] = z_axis.x;
    m_matrix.m_elements.m_4x4[1][2] = z_axis.y;
    m_matrix.m_elements.m_4x4[2][2] = z_axis.z;

    Vec3 x_axis = -z_axis.cross(up);
    m_matrix.m_elements.m_4x4[0][0] = x_axis.x;
    m_matrix.m_elements.m_4x4[1][0] = x_axis.y;
    m_matrix.m_elements.m_4x4[2][0] = x_axis.z;

    Vec3 y_axis = -x_axis.cross(z_axis);
    m_matrix.m_elements.m_4x4[0][1] = y_axis.x;
    m_matrix.m_elements.m_4x4[1][1] = y_axis.y;
    m_matrix.m_elements.m_4x4[2][1] = y_axis.z;
}

/*
================
Entity::align_to_normal

Turns the entity so that its y axis points along up, the normal of the floor
================
*/
void Entity::align_to_normal(const Vec3 &up)
{
    Vec3 y_axis;

    m_matrix.get_y_axis(y_axis);

    Vec3 rot_axis = y_axis.cross(up);
    float angle = up.angle_between(y_axis);

    if (rot_axis.x != 0.0f || rot_axis.y != 0.0f || rot_axis.z != 0.0f) {
        rotate_by(rot_axis, -angle * geom3d::TO_DEG);
    }
}

/*
================
Entity::move_by

Moves the entity, and its children with it. Always returns 0
================
*/
lbool Entity::move_by(const Vec3 &move)
{
    Vec3 current_pos = get_pos();
    Vec3 move_end;
    Vec3 move_made;

    m_last_gameloop_moved = 0;
    m_last_pos = current_pos;

    if (!(m_attribs & ENT_ATTRIB_DO_WORLD_COLLISION)) {
        move_end = current_pos + move;
    }

    if (m_attribs & ENT_ATTRIB_DO_ENT_COLLISION) {
        do_entity_entity_collision();
    }

    set_pos(move_end);
    move_made = move_end - m_last_pos;
    update_object_tracker();

    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        if (m_child_handle[i]) {
            Entity *child_p = (Entity *) object_mgr.get_object_ptr(m_child_handle[i]);    // our name

            if (child_p) {
                child_p->move_by(move_made);
            } else {
                m_child_handle[i] = NULL_OBJ_HANDLE;
            }
        }
    }

    return 0;
}

/*
================
Entity::do_entity_entity_collision

Returns 1 when the entity touches another one. The other one's collide() does the rest
================
*/
lbool Entity::do_entity_entity_collision()
{
    lbool collided = 0;
    Entity *ent_p = (Entity *) object_mgr.get_first_object_of_class(&m_classEntity);

    while (ent_p) {
        if (ent_p != this) {
            float dist;
            Vec3 delta_pos;
            Vec3 result_normal;
            Vec3 intersection;

            if (ent_p->collide(get_handle(), dist, delta_pos, result_normal, intersection)) {
                collided = 1;
            }
        }
        ent_p = (Entity *) object_mgr.get_next_object_of_class(ent_p, &m_classEntity);
    }

    return collided;
}

/*
================
Entity::rotate_by

Turns the entity around an axis through its own place, and each child around its own. point isn't used
================
*/
void Entity::rotate_by(const Vec3 &axis, float degrees, const Vec3 &point)
{
    Vec3 x_axis;
    Vec3 y_axis;
    Vec3 z_axis;

    m_matrix.get_x_axis(x_axis);
    m_matrix.get_y_axis(y_axis);
    m_matrix.get_z_axis(z_axis);

    x_axis.rotate(degrees, axis);
    y_axis.rotate(degrees, axis);
    z_axis.rotate(degrees, axis);

    m_matrix.set_x_axis(x_axis);
    m_matrix.set_y_axis(y_axis);
    m_matrix.set_z_axis(z_axis);

    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        if (m_child_handle[i]) {
            Entity *child_p = (Entity *) object_mgr.get_object_ptr(m_child_handle[i]);    // our name

            if (child_p) {
                child_p->rotate_by(axis, degrees);
            } else {
                m_child_handle[i] = NULL_OBJ_HANDLE;
            }
        }
    }
}

/*
================
Entity::init_tracker

Finds out which sector the entity is in. init_pos isn't used: the tracker asks for the place
================
*/
void Entity::init_tracker(const Vec3 &init_pos)
{
    if (!m_tracker_p) {
        global_new_name_p = "Tracker";
        m_tracker_p = new Tracker(this);
        global_new_name_p = NULL;
    } else {
        update_object_tracker();
    }
}

/*
================
Entity::update_object_tracker

To be called after each move: the entity may have gone through a portal
================
*/
void Entity::update_object_tracker()
{
    if (m_tracker_p) {
        m_tracker_p->do_move();
    }
}

/*
================
bob_sphere_to_line

Does the sphere touch the line from p1 to p2? intersection is the point halfway between the places where the line goes in
and out, or the end that lies in the sphere
================
*/
bool bob_sphere_to_line(Vec3 sphere, float radius, Vec3 p1, Vec3 p2, Vec3 &intersection)
{
    float p2x_p1x;
    float p2y_p1y;
    float p2z_p1z;
    float u;
    float top_u;
    float btm_u;
    float res1;
    float res2;
    float res3;
    float b;
    float c;
    float result;
    float radius_squared = radius * radius;

    p2x_p1x = p2.x - p1.x;
    p2y_p1y = p2.y - p1.y;
    p2z_p1z = p2.z - p1.z;

    // u: where the point next to the sphere's centre lies, 0 at p1 and 1 at p2
    res1 = sphere.x - p1.x;
    res2 = sphere.y - p1.y;
    res3 = sphere.z - p1.z;
    res1 *= p2x_p1x;
    res2 *= p2y_p1y;
    res3 *= p2z_p1z;
    top_u = res1 + res2 + res3;
    btm_u = p2x_p1x * p2x_p1x + p2y_p1y * p2y_p1y + p2z_p1z * p2z_p1z;
    u = top_u / btm_u;

    // The places where the line cuts the sphere: btm_u * u * u + b * u + c = 0
    b = 2.0f * (p2x_p1x * (p1.x - sphere.x) + p2y_p1y * (p1.y - sphere.y) + p2z_p1z * (p1.z - sphere.z));
    c = sphere.x * sphere.x + sphere.y * sphere.y + sphere.z * sphere.z;
    c += p1.x * p1.x + p1.y * p1.y + p1.z * p1.z;
    c -= 2.0f * (sphere.x * p1.x + sphere.y * p1.y + sphere.z * p1.z);
    c -= radius_squared;
    result = b * b - 4.0f * btm_u * c;

    if (result > 0.0f) {
        if (u >= 0.0f && u <= 1.0f) {
            Vec3 p1_intersect;
            Vec3 p2_intersect;
            float p1_u;
            float p2_u;
            float twoa = 1.0f / (2.0f * btm_u);

            p1_u = (-b - sqrtf(result)) * twoa;
            p2_u = (-b + sqrtf(result)) * twoa;
            p1_intersect.x = p1.x + p1_u * p2x_p1x;
            p1_intersect.y = p1.y + p1_u * p2y_p1y;
            p1_intersect.z = p1.z + p1_u * p2z_p1z;
            p2_intersect.x = p1.x + p2_u * p2x_p1x;
            p2_intersect.y = p1.y + p2_u * p2y_p1y;
            p2_intersect.z = p1.z + p2_u * p2z_p1z;
            intersection = p1_intersect + (p2_intersect - p1_intersect) * 0.5f;
            return true;
        } else {
            if (sphere.distance2(p1) < radius_squared) {
                intersection = p1;
                return true;
            }
            if (sphere.distance2(p2) < radius_squared) {
                intersection = p2;
                return true;
            }
        }
    }
    return false;
}

/*
================
radius_in_poly

Does a sphere around hit_point, a point on the triangle's plane, touch the triangle? A side counts as the plane that stands on
it, so near a corner the sphere counts a little too early
================
*/
bool radius_in_poly(Vec3 &hit_point, Vec3 &p1, Vec3 &p2, Vec3 &p3, Vec3 &normal, float radius)
{
    Vec3 point;
    Vec4 plane;

    if (hit_point.distance(p1) <= radius) {
        return true;
    }
    if (hit_point.distance(p2) <= radius) {
        return true;
    }
    if (hit_point.distance(p3) <= radius) {
        return true;
    }

    point = p1 + normal;
    plane.make_plane(p1, p2, point);
    if (plane.planedist(hit_point) > radius) {
        return false;
    }
    point = p2 + normal;
    plane.make_plane(p2, p3, point);
    if (plane.planedist(hit_point) > radius) {
        return false;
    }
    point = p3 + normal;
    plane.make_plane(p3, p1, point);
    if (plane.planedist(hit_point) > radius) {
        return false;
    }
    return true;
}

/*
================
point_in_poly

Does hit_point, a point on the triangle's plane, lie in the triangle?
================
*/
bool point_in_poly(Vec3 &hit_point, CollisionTri *tri_p)
{
    Vec3 point;                                           // never used
    Vec4 plane;                                           // never used

    if (tri_p->m_tri_plane.m_planes[1].planedist(hit_point) > 0.0f) {
        return false;
    }
    if (tri_p->m_tri_plane.m_planes[2].planedist(hit_point) > 0.0f) {
        return false;
    }
    if (tri_p->m_tri_plane.m_planes[3].planedist(hit_point) > 0.0f) {
        return false;
    }
    return true;
}

/*
================
Entity::shutdown
================
*/
void Entity::shutdown()
{
}

/*
================
Entity::add_child_entity

A child is removed with its parent. 0 when there are eight children already
================
*/
lbool Entity::add_child_entity(Entity &child_ent)
{
    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        if (!m_child_handle[i]) {
            m_child_handle[i] = child_ent.get_handle();
            child_ent.m_parent_handle = get_handle();
            return 1;
        }
    }
    return 0;
}

/*
================
Entity::remove_child_entity

BUG: the child keeps its m_parent_handle. 0 when it isn't a child of this entity
================
*/
lbool Entity::remove_child_entity(Entity &child_ent)
{
    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        if (m_child_handle[i] == child_ent.get_handle()) {
            m_child_handle[i] = NULL_OBJ_HANDLE;
            return 1;
        }
    }
    return 0;
}

/*
================
Entity::unlink_all_children

The children stay in the level
================
*/
void Entity::unlink_all_children()
{
    Entity *child_p;                                      // our name

    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        child_p = (Entity *) object_mgr.get_object_ptr(m_child_handle[i]);
        if (child_p) {
            child_p->m_parent_handle = NULL_OBJ_HANDLE;
        }
        m_child_handle[i] = NULL_OBJ_HANDLE;
    }
}

/*
================
Entity::remove_all_children

The children are taken out of the level, too
================
*/
void Entity::remove_all_children()
{
    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        Entity *child_p = (Entity *) object_mgr.get_object_ptr(m_child_handle[i]);    // our name

        if (child_p) {
            child_p->m_parent_handle = NULL_OBJ_HANDLE;
            object_mgr.remove_object(child_p, __FILE__, 1276, 0);
        }
        m_child_handle[i] = NULL_OBJ_HANDLE;
    }
}

/*
================
Entity::serialise

Nothing is saved
================
*/
void Entity::serialise(FILE *fh_p)
{
}

/*
================
Entity::deserialise

Nothing is read
================
*/
void Entity::deserialise(FILE *fh_p)
{
    char temp_string[32];                                 // never used
}

/*
================
Entity::get_matrix
================
*/
Matrix &Entity::get_matrix()
{
    return m_matrix;
}

/*
================
Entity::set_matrix
================
*/
void Entity::set_matrix(const Matrix &matrix)
{
    m_matrix = matrix;
}

/*
================
Entity::enable_world_collision

Attribute 2: the entity bumps into the level
================
*/
void Entity::enable_world_collision(lbool enable)
{
    if (enable) {
        set_attrib(ENT_ATTRIB_DO_WORLD_COLLISION);
    } else {
        clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION);
    }
}

/*
================
Entity::display_debug_info

Always returns 0
================
*/
int Entity::display_debug_info()
{
    Object::display_debug_info();

    dbg_text_set_colour(DBG_WHITE);
    Vec3 pos = get_pos();
    dbg_printf("pos = (%.2f, %.2f, %.2f)\n", pos.x, pos.y, pos.z);

    if (m_tracker_p) {
        m_tracker_p->display_debug_info();
    }

    if (get_last_gameloop_visible() == app_timer.get_num_gameloops()) {
        dbg_printf("Visible!\n");
    } else {
        dbg_printf("** NOT VISIBLE **\n");
    }

    return 0;
}

/*
================
Entity::in_focus

Is the entity on the floor that the player looks at?
================
*/
lbool Entity::in_focus()
{
    Sector *sector_p = get_tracker().get_current_sector();    // our name

    if (sector_p && sector_p->m_floor == current_floor) {
        return 1;
    }
    return 0;
}
