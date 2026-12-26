// prop.cpp -- objects of a level that people can use, carry or break

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "List.h"
#include "entity.h"
#include "BaseBody.h"
#include "game.h"
#include "Object.h"
#include "MiniFindpath.h"
#include "prop.h"

Runtimeinfo Prop::m_classProp = { "Prop", &Body::m_classBody };

List<unsigned int> prop_list;

/*
================
Prop::get_runtime_info
================
*/
Runtimeinfo *Prop::get_runtime_info() const
{
    return &m_classProp;
}

/*
================
Prop::Prop
================
*/
Prop::Prop()
{
}

/*
================
Prop::~Prop

Takes the prop out of prop_list
================
*/
Prop::~Prop()
{
    m_list_node_p->Remove();
}

/*
================
Prop::init

Loads the model and puts the prop at pos. It collides with nothing until somebody sets the attributes
================
*/
void Prop::init(char *name_p, const Vec4 &pos, bool animates)
{
    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);

    Entity::init(name_p, pos);
    load_soft_body(name_p);

    m_gravity = 0.0f;
    set_hp(1);
    set_max_hp(1);
    set_collision_radius(10.0f);
    m_mass = 1.0f;

    m_attach_to_camera = 0;
    m_anim_state_id = game.get_unique_id();
    m_hit_state_id = 0;

    prop_list.AddToTail(get_handle());
    m_list_node_p = prop_list.Tail();
    set_flag(BODY_LIT);
}

/*
================
Prop::execute

A prop that somebody holds goes with its holder
================
*/
void Prop::execute()
{
    Body::execute();

    if (get_attached_to_handle()) {
        if (!object_mgr.get_object_ptr(get_attached_to_handle())) {
            object_mgr.remove_object(get_handle(), __FILE__, 214, 0);
        }
    }
}

/*
================
Prop::collide

Does an actor that moves by actor_delta_pos run into this prop? Both are spheres. result_normal points from the prop to the actor,
dist is how far the two surfaces are from each other, intersection where the actor's centre has to stay
================
*/
lbool Prop::collide(obj_handle entity_handle, float &dist, Vec3 &actor_delta_pos, Vec3 &result_normal, Vec3 &intersection)
{
    Entity *entity_p;

    if (!attrib_set(ENT_ATTRIB_DO_ENT_COLLISION)) {
        return 0;
    }

    entity_p = (Entity *) object_mgr.get_object_ptr(entity_handle);
    if (entity_p->is_kind_of(&Actor::m_classActor)) {
        if (!entity_p->attrib_set(ENT_ATTRIB_DO_ENT_COLLISION)) {
            return 0;
        }

        Actor *actor_p = (Actor *) entity_p;              // our name
        const float radius = get_collision_radius();      // our name
        const float actor_radius = actor_p->get_collision_radius();    // our name

        if (actor_radius > 0.1f && radius > 0.1f) {
            Vec3 actor_pos = actor_p->get_pos();
            Vec3 target_pos = get_pos();
            Vec3 actor_dest_pos;

            actor_dest_pos = actor_pos + actor_delta_pos;
            result_normal = actor_dest_pos - target_pos;
            dist = result_normal.length() - actor_radius - radius;
            if (dist < 0.0f) {
                result_normal.normalize();
                dist = (actor_pos - result_normal * actor_radius).distance(target_pos + result_normal * radius);
                intersection = target_pos + result_normal * radius + result_normal * actor_radius;
                return 1;
            }
        }
    }
    return 0;
}

/*
================
Prop::check_collision_with_list

Does nothing in the release
================
*/
lbool Prop::check_collision_with_list(List<unsigned int> *actor_list_p)
{
    return 1;
}

/*
================
Prop::check_sphere_to_bound_box

Is one of the box's eight corners in the sphere? A sphere that only touches a face or an edge isn't noticed
================
*/
slong Prop::check_sphere_to_bound_box(bounding_box_s *bound_box_p, Vec3 &sphere_pos, float radius)
{
    float radius2 = radius * radius;

    if (bound_box_p->top0.distance2(sphere_pos) < radius2) {
        return 1;
    }
    if (bound_box_p->top1.distance2(sphere_pos) < radius2) {
        return 1;
    }
    if (bound_box_p->top2.distance2(sphere_pos) < radius2) {
        return 1;
    }
    if (bound_box_p->top3.distance2(sphere_pos) < radius2) {
        return 1;
    }
    if (bound_box_p->btm0.distance2(sphere_pos) < radius2) {
        return 1;
    }
    if (bound_box_p->btm1.distance2(sphere_pos) < radius2) {
        return 1;
    }
    if (bound_box_p->btm2.distance2(sphere_pos) < radius2) {
        return 1;
    }
    if (bound_box_p->btm3.distance2(sphere_pos) < radius2) {
        return 1;
    }
    return 0;
}

/*
================
Prop::check_animation_finished

How often the animation has come to its end. With BLEND_INTO it is the new one that counts
================
*/
lbool Prop::check_animation_finished()
{
    switch (m_blend_style) {
    case NO_BLEND:
    case BLEND_BOTH:
        return m_anim_state_p->m_anim_has_looped;
    case BLEND_INTO:
        return m_anim_state_buffer_p->m_anim_has_looped;
    }
    return 0;
}
