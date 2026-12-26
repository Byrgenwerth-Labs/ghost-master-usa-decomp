// Trigger.cpp -- places in the level that call a script when somebody comes there: a sphere, a cylinder or a box

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Trigger.h"
#include "Object.h"
#include "AppTimer.h"
#include "Vector.h"
#include "List.h"
#include "MiniFindpath.h"
#include "ScriptObject.h"
#include "GameEntityData.h"
#include "logging.h"

static Trigger *create_trigger(const char *name_p, Vec4 pos, ScriptObject *script_p);

Runtimeinfo Trigger::m_classTrigger = { "Trigger", &Entity::m_classEntity };

/*
================
Trigger::get_runtime_info
================
*/
Runtimeinfo *Trigger::get_runtime_info() const
{
    return &m_classTrigger;
}

/*
================
Trigger::Trigger

A trigger that only the hero sets off, and only once, until somebody says otherwise
================
*/
Trigger::Trigger()
{
    set_flags(1);
    set_type(TTYPE_TRIGGER_ONCE);
    set_shape(TSHAPE_SPHERE);
    set_state(TSTATE_INIT);
    m_init_retrigger_time = 5.0f;
    m_time_to_retrigger = 0.0f;
}

/*
================
Trigger::~Trigger
================
*/
Trigger::~Trigger()
{
}

/*
================
Trigger::execute

When the trigger has been set off since the last frame, sends its script a message with the place.
After that it is removed, or counts down until it can be set off again
================
*/
void Trigger::execute()
{
    switch (m_state) {
    case TSTATE_INIT:
        set_state(TSTATE_TRIGGERABLE);
        break;
    case TSTATE_TRIGGERABLE:
        break;
    case TSTATE_TRIGGERED: {
        script_handle_t script_handle = get_script_handle();    // our name

        if (script_handle) {
            Vec4 pos = get_pos();

            script_mgr.send_immediate_message(MSG_GAME_Triggered, 0, script_handle, &pos);
        } else {
            printf("Trigger '%s' has no script attached and has been triggered!\n", get_name());
        }
        switch (m_type) {
        case TTYPE_TRIGGER_ONCE:
            printf("Removing trigger '%s'...\n", get_name());
            object_mgr.remove_object(get_handle(), __FILE__, 158, 0);
            break;
        case TTYPE_RETRIGGER_AFTER_TIME:
            m_time_to_retrigger = m_init_retrigger_time;
            set_state(TSTATE_WAIT_TO_RESET);
            break;
        default:
            SHUT_DOWN("Trigger::execute(). NYI: Trigger types other than trigger_once!", 165);
            break;
        }
        break;
    }
    case TSTATE_WAIT_TO_RESET:
        m_time_to_retrigger -= app_timer.get_frames_passed();
        if (m_time_to_retrigger <= 0.0f) {
            m_time_to_retrigger = 0.0f;
            set_state(TSTATE_TRIGGERABLE);
        }
        break;
    }
}

/*
================
Trigger::render

For debugging: draws the trigger's outline, orange when it can be set off, with the name of its script
================
*/
void Trigger::render()
{
    if (!dbg_draw_triggers) {
        return;
    }

    Vec3 pos = get_pos();
    u_int colour;

    if (m_state == TSTATE_TRIGGERABLE) {
        colour = DBG_ORANGE;
    } else {
        colour = DBG_BLACK;
    }
    switch (m_shape) {
    case TSHAPE_SPHERE:
        draw_world_space_sphere((Vec4 &) pos, m_shape_data.m_sphere.radius, &colour);
        break;
    case TSHAPE_CYLINDER:
        draw_world_space_cylinder(pos, m_shape_data.m_cylinder.radius, m_shape_data.m_cylinder.height, colour);
        break;
    case TSHAPE_AABB:
        draw_world_space_aabb(pos, m_shape_data.m_aabb.width, m_shape_data.m_aabb.height, m_shape_data.m_aabb.depth, colour);
        break;
    }

    script_handle_t script_handle = get_script_handle();  // our name

    if (script_handle) {
        char *name_p = script_mgr.get_script_name(script_handle);

        if (name_p) {
            dbg_printf(pos, "%s", name_p);
        } else {
            dbg_printf(pos, "INVALID SCRIPT!!");
        }
    } else {
        dbg_printf(pos, "NO SCRIPT!\n");
    }
}

/*
================
Trigger::collide

Sets the trigger off when the entity is of a kind that may do so and stands in it.
Always returns 0, because nobody is held up by a trigger; the last four parameters aren't used
================
*/
lbool Trigger::collide(obj_handle entity_handle, float &dist, Vec3 &delta_pos, Vec3 &normal, Vec3 &intersection)
{
    bool can_be_triggered = false;
    Entity *entity_p;

    if (m_state != TSTATE_TRIGGERABLE) {
        return 0;
    }
    entity_p = (Entity *) object_mgr.get_object_ptr(entity_handle);
    if (m_flags & 1) {
        if (entity_p->is_kind_of(&Hero::m_classHero)) {
            can_be_triggered = true;
        }
    }
    if (m_flags & 2) {
        if (entity_p->is_kind_of(&Enemy::m_classEnemy)) {
            can_be_triggered = true;
        }
    }
    if (m_flags & 8) {
        if (entity_p->is_kind_of(&Camera::m_classCamera)) {
            can_be_triggered = true;
        }
    }
    if (m_flags & 0x10) {
        if (entity_p->is_kind_of(&ParticleSystem::m_classParticleSystem)) {
            can_be_triggered = true;
        }
    }
    if (can_be_triggered) {
        if (collision_check(entity_p)) {
            set_state(TSTATE_TRIGGERED);
        }
    }
    return 0;
}

/*
================
Trigger::collision_check

Whether the entity's sphere touches the trigger's shape. A box begins at the trigger's place and isn't turned
================
*/
bool Trigger::collision_check(Entity *entity_p)
{
    switch (m_shape) {
    case TSHAPE_SPHERE:
        return geom3d::sphere_sphere_collision(get_pos(), m_shape_data.m_sphere.radius, entity_p->get_pos(), entity_p->get_collision_radius());
    case TSHAPE_AABB: {
        Vec4 max;

        max = get_pos();
        max.x += m_shape_data.m_aabb.width;
        max.y += m_shape_data.m_aabb.height;
        max.z += m_shape_data.m_aabb.depth;
        return geom3d::aabb_sphere_collision(get_pos(), max, entity_p->get_pos(), entity_p->get_collision_radius());
    }
    case TSHAPE_CYLINDER:
        return geom3d::cylinder_sphere_collision(get_pos(), m_shape_data.m_cylinder.radius, m_shape_data.m_cylinder.height, entity_p->get_pos(),
                entity_p->get_collision_radius());
    default:
        printf("Unknown trigger shape in Trigger::collision_check()!\n");
        break;
    }
    return false;
}

/*
================
Trigger::set_sphere_data
================
*/
void Trigger::set_sphere_data(float radius)
{
    m_shape_data.m_sphere.radius = radius;
    set_shape(TSHAPE_SPHERE);
}

/*
================
Trigger::set_cylinder_data
================
*/
void Trigger::set_cylinder_data(float radius, float height)
{
    m_shape_data.m_cylinder.radius = radius;
    m_shape_data.m_cylinder.height = height;
    set_shape(TSHAPE_CYLINDER);
}

/*
================
Trigger::set_aabb_data
================
*/
void Trigger::set_aabb_data(float width, float height, float depth)
{
    m_shape_data.m_aabb.height = height;
    m_shape_data.m_aabb.width = width;
    m_shape_data.m_aabb.depth = depth;
    set_shape(TSHAPE_AABB);
}

/*
================
create_sphere_trigger

Puts a new trigger into the level and gives its handle. script_p may be NULL
================
*/
obj_handle create_sphere_trigger(const char *name_p, Vec4 pos, float radius, ScriptObject *script_p)
{
    Trigger *trigger_p = create_trigger(name_p, pos, script_p);

    trigger_p->set_sphere_data(radius);
    return trigger_p->get_handle();
}

/*
================
create_cylinder_trigger

Puts a new trigger into the level and gives its handle. script_p may be NULL
================
*/
obj_handle create_cylinder_trigger(const char *name_p, Vec4 pos, float radius, float height, ScriptObject *script_p)
{
    Trigger *trigger_p = create_trigger(name_p, pos, script_p);

    trigger_p->set_cylinder_data(radius, height);
    return trigger_p->get_handle();
}

/*
================
create_aabb_trigger

Puts a new trigger into the level and gives its handle. pos is the box's corner. script_p may be NULL
================
*/
obj_handle create_aabb_trigger(const char *name_p, Vec4 pos, float width, float height, float depth, ScriptObject *script_p)
{
    Trigger *trigger_p = create_trigger(name_p, pos, script_p);

    trigger_p->set_aabb_data(width, height, depth);
    return trigger_p->get_handle();
}

/*
================
create_trigger

What the three functions above have in common: a trigger without a shape, in the list of objects, with its script
================
*/
static Trigger *create_trigger(const char *name_p, Vec4 pos, ScriptObject *script_p)
{
    Trigger *trigger_p = new Trigger;

    trigger_p->set_name(name_p);
    object_mgr.add_object(trigger_p);
    trigger_p->init(name_p, (Vec3 &) pos);
    if (script_p) {
        trigger_p->attach_script(script_p->get_handle());
    }
    return trigger_p;
}

/*
================
Trigger::display_debug_info
================
*/
int Trigger::display_debug_info()
{
    Entity::display_debug_info();
    dbg_text_set_colour(DBG_WHITE);
    dbg_printf("m_type              = 0x%x\n", m_type);
    dbg_printf("m_state             = 0x%x\n", m_state);
    dbg_printf("m_time_to_retrigger = %.2f\n", m_time_to_retrigger);
    return 0;
}

/*
================
create_trigger_from_trigger_def

Makes a trigger as the level's file describes it, without a script, and gives its handle
================
*/
obj_handle create_trigger_from_trigger_def(TriggerDef *trigger_def_p)
{
    obj_handle trigger_handle;
    trigger_def_shape_e shape = trigger_def_p->get_shape();
    char *name_p = trigger_def_p->get_name();
    Matrix *matrix_p = trigger_def_p->get_world_matrix();    // our name
    trigger_def_type_e type = trigger_def_p->get_type();
    float width, height, depth;                           // our names

    trigger_def_p->get_size(width, height, depth);

    Vec4 pos(matrix_p->m_elements.m_4x4[3][0], matrix_p->m_elements.m_4x4[3][1], matrix_p->m_elements.m_4x4[3][2], 1.0f);
    Trigger *trigger_p;

    switch (shape) {
    case TRIGGER_DEF_SHAPE_SPHERE:
        trigger_handle = create_sphere_trigger(name_p, pos, width, NULL);
        break;
    case TRIGGER_DEF_SHAPE_CYLINDER:
        trigger_handle = create_cylinder_trigger(name_p, pos, width, height, NULL);
        break;
    case TRIGGER_DEF_SHAPE_BOX:
        trigger_handle = create_aabb_trigger(name_p, pos, width, height, depth, NULL);
        break;
    default:
        SHUT_DOWN_WITH(585, "Unknown trigger shape '%d'!", shape);
        break;
    }
    trigger_p = (Trigger *) object_mgr.get_object_ptr(trigger_handle);
    switch (type) {
    case TRIGGER_DEF_ONCE:
        trigger_p->set_type(TTYPE_TRIGGER_ONCE);
        break;
    case TRIGGER_DEF_MULTIPLE:
        trigger_p->set_type(TTYPE_RETRIGGER_AFTER_TIME);
        trigger_p->set_retrigger_time(trigger_def_p->get_retrigger_time());
        break;
    default:
        SHUT_DOWN_WITH(602, "Unknown trigger type '%d'!", type);
        break;
    }
    return trigger_handle;
}
