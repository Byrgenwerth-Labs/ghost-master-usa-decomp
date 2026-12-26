// BaseAI.cpp -- what the thinking of people and ghosts shares: states, targets, things to do, and what a power does to people

#include "library.h"
#include "functions.h"
#include "globals.h"
#include "Object.h"
#include "entity.h"
#include "FileMgr.h"
#include "AIState.h"
#include "Actor.h"
#include "ParticleSystem.h"
#include "SimCam.h"
#include "MiniFindpath.h"
#include "Findpath.h"
#include "AppTimer.h"
#include "BaseAI.h"
#include "game.h"
#include "List.h"
#include "geom3d.h"
#include "logging.h"

lbool g_pause_ai = 0;                                     // stops all of them, m_pause_ai only one

/*
================
BaseAI::BaseAI

Nothing to do, no target and no group. m_ai_state_table_p comes later, from set_ai_state_table.
================
*/
BaseAI::BaseAI()
{
    m_ai_flags = 0;
    m_current_state = 0;
    m_sub_state = (ai_substate_e) 0;

    m_parent_actor_p = NULL;

    m_target.reset();
    m_target_distance = 0.0f;

    m_misc_flags = 0;

    m_timer = 0.0f;
    m_sec_timer = 0.0f;
    set_sleep_timer_forever();
    m_pause_ai = 0;

    m_ai_state_table_p = NULL;
    m_num_states = 0;
    m_ai_entry_p = NULL;
    m_ai_state_p = NULL;
    m_state_changed_state = 0;

    m_ai_group_handle = NULL_OBJ_HANDLE;
    m_nearest_buddy = NULL_OBJ_HANDLE;

    m_waypoint = -1;

    m_bladder = 0;
    m_hunger = 0;

    m_affinity_table_p = NULL;
    m_num_affinities = 0;

    m_moving_to_floor = m_moving_to_room = m_last_floor = m_last_room = -1;

    m_decision_p = NULL;
    m_save_cando_p = m_last_cando_p = m_cando_p = NULL;
    m_start_ai_findpath = 0;
    m_cando_wait_flag = 0;

    m_cando_uninterruptable = 0;
    m_scarable = 1;
    m_sociable = 1;

    m_like_todo_p = NULL;
    m_num_like_todos = 0;
    m_like_todo_first_p = NULL;
    m_num_like_first_todos = 0;

    m_ai_callback_p = NULL;
    m_goto_sleep = 0;
    m_forced_action = 0;
    m_force_cando = CANDO_NULL;
    m_force_cando_dont_interrupt = 0;
    m_too_close = 0;
}

/*
================
BaseAI::~BaseAI
================
*/
BaseAI::~BaseAI()
{
}

/*
================
BaseAI::operator new
================
*/
void *BaseAI::operator new(size_t size)
{
    void *mem_p = dbg_malloc(0, size, 149, __FILE__, "BaseAI New");

    return mem_p;
}

/*
================
BaseAI::operator delete
================
*/
void BaseAI::operator delete(void *mem_p)
{
    dbg_free(mem_p);
}

/*
================
BaseAI::change_state

The number of a state is its place in the state table. The game stops when the table has no such place.
================
*/
void BaseAI::change_state(int state)
{
    if (state >= m_num_states) {
        SHUT_DOWN_WITH(178,
                "In AI '%s':\nTrying to call AI state %d from state %d (\"%s\")\nwhen only %d state(s) exist in state table!",
                get_name(), state, m_current_state, m_ai_state_p->get_name(), m_num_states);
    }

    m_current_state = state;

    m_ai_entry_p = &m_ai_state_table_p[m_current_state];

    m_ai_state_p = m_ai_entry_p->m_state_p;

    m_state_changed_state = 0;
}

/*
================
BaseAI::set_target_entity

Handle 0 takes the target away. Any other handle has to belong to an Entity, or the game stops.
================
*/
void BaseAI::set_target_entity(obj_handle handle)
{
    if (handle) {
        Object *object_p;

        object_p = object_mgr.get_object_ptr(handle);
        if (!object_p) {
            SHUT_DOWN("NULL object passed into set_target_entity()!", 212);
        }
        if (!object_p->is_obj_flag_set(OBJ_FLAG_IS_ENTITY)) {
            SHUT_DOWN_WITH(215, "Object '%s' is not an Entity!", object_p->get_name());
        }
    }

    Actor *object_p = (Actor *) object_mgr.get_object_ptr(handle);

    m_target.set(object_p, NULL);

    update_target_pos_and_distance();
}

/*
================
BaseAI::update_target_pos_and_distance
================
*/
void BaseAI::update_target_pos_and_distance()
{
    if (m_target.get_type()) {
        m_target_distance = m_target.get_pos().distance(m_parent_actor_p->get_pos());
    }
}

/*
================
BaseAI::actor_is_near_to_target

As of the last update_target_pos_and_distance.
================
*/
lbool BaseAI::actor_is_near_to_target(float radius)
{
    float radius2 = radius * radius;                      // never read

    if (m_target_distance <= radius) {
        return 1;
    }
    return 0;
}

/*
================
BaseAI::kill

Takes the actor out of its group.
================
*/
void BaseAI::kill()
{
    if (m_ai_group_handle) {
        AIGroupObject *group_obj_p;

        group_obj_p = (AIGroupObject *) object_mgr.get_object_ptr(m_ai_group_handle);

        group_obj_p->remove_actor_from_group(m_parent_actor_p->get_handle());
    }
}

/*
================
BaseAI::sub_process

The part of process that each kind of thinking has for itself: AIHuman, AIGhost, AIDarkling and AIStayKold.
================
*/
void BaseAI::sub_process()
{
}

/*
================
BaseAI::process

Once each frame: the target's distance, the timers, then sub_process. The actor stands unless something tells it otherwise in the
same frame.
================
*/
void BaseAI::process()
{
    update_target_pos_and_distance();

    m_parent_actor_p->tell_actor_to_stand();

    if (g_pause_ai) {
        return;
    }

    if (m_pause_ai) {
        return;
    }

    if (m_timer > 0.0f) {
        m_timer -= app_timer.get_frames_passed();
    }

    if (m_sec_timer > 0.0f) {
        m_sec_timer -= app_timer.get_frametime_passed_in_seconds();
    }

    sub_process();
}

/*
================
BaseAI::execute_current_state

For actors that have a state table: a state that is finished hands over to the next one, which is the one that
state_change_state asked for or else the one in the table.
================
*/
void BaseAI::execute_current_state()
{
    ai_state_finished_type_e finished_state;

    m_ai_state_p->execute(this);

    finished_state = m_ai_state_p->finished(this);

    switch (finished_state) {
    case AI_STATE_FINISHED:
        if (m_state_changed_state) {
            change_state(m_next_state);
        } else {
            change_state(m_ai_entry_p->m_next_state);
        }
        m_sub_state = (ai_substate_e) 0;                  // Init
        break;
    case AI_STATE_INTERRUPTED:
        change_state(m_ai_entry_p->m_interrupt_state);
        m_sub_state = (ai_substate_e) 0;                  // Init
        break;
    default:
        break;
    }
}

/*
================
BaseAI::set_name
================
*/
void BaseAI::set_name(const char *name_p)
{
    strncpy(m_name, name_p, 32);
}

/*
================
BaseAI::set_parent_actor

The actor that this object thinks for.
================
*/
void BaseAI::set_parent_actor(Actor *actor_p)
{
    m_parent_actor_p = actor_p;
}

/*
================
BaseAI::display_debug_info
================
*/
void BaseAI::display_debug_info()
{
    dbg_text_set_tab_pos(96.0f);
    dbg_printf("AI flags = 0x%08x %s\n", m_ai_flags, is_ai_flag_set(1) ? "(LEADER)" : "");

    if (m_ai_state_p) {
        dbg_printf("AI state( %2d ) = %s\n", m_current_state, m_ai_state_p->get_name());
    }
    dbg_printf("AI sub_state = %s\n", m_sub_state == 0 ? "Init" : "Execute");
    dbg_printf("AI target = ");

    m_target.display_debug_info();

    if (m_target.get_type()) {
        dbg_printf("AI target pos = (%.2f, %.2f, %.2f)\n", m_target.get_pos().x, m_target.get_pos().y, m_target.get_pos().z);
    }
}

/*
================
BaseAI::actor_find_nearest_target

Takes the closest enemy all around, up to 1000 units away.
================
*/
lbool BaseAI::actor_find_nearest_target()
{
    float distance = 1000.0f;
    float angle;
    obj_handle target_handle;

    target_handle =
            m_parent_actor_p->get_distance_to_closest_enemy_within_viewcone_in_list(180.0f, -180.0f, distance, angle);

    if (target_handle) {
        Actor *actor_p;

        actor_p = (Actor *) object_mgr.get_object_ptr(target_handle);
        m_target.set(actor_p, NULL);

        m_target_distance = distance;
        return 1;
    }

    return 0;
}

/*
================
BaseAI::actor_set_waypoint_target
================
*/
void BaseAI::actor_set_waypoint_target(Vec4 &point, float radius)
{
    m_target.set(point, radius);
}

/*
================
BaseAI::actor_set_waypoint_target
================
*/
void BaseAI::actor_set_waypoint_target(ai_waypoint_s *waypoint, float radius)
{
    Vec4 point(waypoint->point_x, waypoint->point_y, waypoint->point_z, waypoint->point_w);

    m_target.set(point, radius);
}

/*
================
BaseAI::set_ai_state_table

The table ends with an entry that has no state. The actor starts in the first one.
================
*/
void BaseAI::set_ai_state_table(ai_state_table_entry_s *ai_table_p)
{
    int num_states;
    ai_state_table_entry_s *state_entry_p;

    m_ai_state_table_p = ai_table_p;

    num_states = 0;
    state_entry_p = m_ai_state_table_p;
    while (state_entry_p->m_state_p) {
        num_states++;
        state_entry_p++;
    }

    m_num_states = num_states;

    change_state(0);
}

/*
================
BaseAI::actor_to_stand
================
*/
void BaseAI::actor_to_stand()
{
    m_parent_actor_p->tell_actor_to_stand();
}

/*
================
BaseAI::force_actor_to_stand
================
*/
void BaseAI::force_actor_to_stand()
{
    m_parent_actor_p->force_actor_to_stand();
}

/*
================
BaseAI::force_actor_busted

Somebody has had enough: AIHuman::check_scared sees m_forced_action and sends the actor out of the level, running.
================
*/
void BaseAI::force_actor_busted(Vec3 &waypoint)
{
    m_forced_action = 1;
    m_forced_waypoint = waypoint;

    m_parent_actor_p->force_actor_to_stand();
}

/*
================
BaseAI::force_actor_busted_walk

The same, walking and without a fright.
================
*/
void BaseAI::force_actor_busted_walk(Vec3 &waypoint)
{
    m_forced_action = 2;
    m_forced_waypoint = waypoint;

    m_parent_actor_p->force_actor_to_stand();
}

/*
================
BaseAI::actor_to_bored
================
*/
void BaseAI::actor_to_bored()
{
    m_parent_actor_p->m_bored_on = 1;
    m_parent_actor_p->tell_actor_to_bored();
}

/*
================
BaseAI::actor_clear_bored
================
*/
void BaseAI::actor_clear_bored()
{
    m_parent_actor_p->m_bored_on = 0;
}

/*
================
BaseAI::actor_finished_last_anim

Only for animations that don't start over.
================
*/
lbool BaseAI::actor_finished_last_anim()
{
    return m_parent_actor_p->check_non_looped_anim_finished();
}

/*
================
BaseAI::actor_is_standing
================
*/
lbool BaseAI::actor_is_standing()
{
    return m_parent_actor_p->check_actor_is_standing();
}

/*
================
BaseAI::actor_is_moving
================
*/
lbool BaseAI::actor_is_moving()
{
    return m_parent_actor_p->check_actor_is_moving();
}

/*
================
BaseAI::actor_set_fade_data

The actor fades by step in each frame, until it reaches min or max.
================
*/
void BaseAI::actor_set_fade_data(float step, float min, float max)
{
    m_parent_actor_p->set_fade_data(step, min, max);
}

/*
================
BaseAI::actor_set_fade
================
*/
void BaseAI::actor_set_fade(float fade)
{
    m_parent_actor_p->set_fade(fade);
}

/*
================
BaseAI::actor_init_move_to_target

Starts to search for a path. The search goes on in the background, and the actor can't walk before it is done.
================
*/
void BaseAI::actor_init_move_to_target()
{
    m_parent_actor_p->get_findpath_p()->findpath_to_background(&m_target.get_pos());
}

/*
================
BaseAI::actor_walk_to_target

Once each frame, on the path that actor_init_move_to_target has asked for.
================
*/
void BaseAI::actor_walk_to_target()
{
    if (m_parent_actor_p->get_findpath_p()->get_navigation_state() == NAVIGATING) {
        Vec3 result;                                      // never read

        result = m_parent_actor_p->get_pos();

        m_parent_actor_p->tell_actor_to_walk();

        set_actor_avoidance();
    }
}

/*
================
BaseAI::actor_run_to_target
================
*/
void BaseAI::actor_run_to_target()
{
    if (m_parent_actor_p->get_findpath_p()->get_navigation_state() == NAVIGATING) {
        Vec3 result;                                      // never read

        result = m_parent_actor_p->get_pos();

        m_parent_actor_p->tell_actor_to_run();

        set_actor_avoidance();
    }
}

/*
================
BaseAI::actor_findpath_complete
================
*/
lbool BaseAI::actor_findpath_complete()
{
    return m_parent_actor_p->get_findpath_p()->finished_findpath();
}

/*
================
BaseAI::actor_stop_findpath
================
*/
void BaseAI::actor_stop_findpath()
{
    m_parent_actor_p->tell_actor_to_stand();
    m_parent_actor_p->get_findpath_p()->finish_current_findpath();
}

/*
================
BaseAI::actor_walk_to_target_pos

Straight towards the target, without a path.
================
*/
void BaseAI::actor_walk_to_target_pos()
{
    m_parent_actor_p->tell_actor_to_walk();

    actor_set_movement_direction();

    set_actor_avoidance();
}

/*
================
BaseAI::actor_set_movement_direction
================
*/
void BaseAI::actor_set_movement_direction()
{
    Vec4 me_pos = m_parent_actor_p->get_pos();

    m_parent_actor_p->set_movement_direction(m_target.get_pos() - me_pos);
}

/*
================
BaseAI::set_actor_movement_dir

The same as actor_set_movement_direction.
================
*/
void BaseAI::set_actor_movement_dir()
{
    Vec4 me_pos = m_parent_actor_p->get_pos();

    m_parent_actor_p->set_movement_direction(m_target.get_pos() - me_pos);
}

/*
================
BaseAI::set_actor_turn_to_dir
================
*/
void BaseAI::set_actor_turn_to_dir(Vec4 &dir)
{
    m_parent_actor_p->set_movement_direction(dir);
    m_parent_actor_p->tell_actor_to_turn();
}

/*
================
BaseAI::actor_combat_collision_off
================
*/
void BaseAI::actor_combat_collision_off()
{
    m_parent_actor_p->combat_collision_off();
}

/*
================
BaseAI::actor_combat_collision_on
================
*/
void BaseAI::actor_combat_collision_on()
{
    m_parent_actor_p->combat_collision_on();
}

/*
================
BaseAI::state_change_state

For a state: when it is finished, this state comes next, not the one in the table.
================
*/
void BaseAI::state_change_state(int state)
{
    m_state_changed_state = 1;
    m_next_state = state;
}

/*
================
BaseAI::actor_fade_over_time

Has no effect: nothing is done with the difference.
================
*/
void BaseAI::actor_fade_over_time(float time, float from_fade, float to_fade)
{
    float diff = to_fade - from_fade;                     // never read
}

/*
================
BaseAI::actor_get_fade
================
*/
float BaseAI::actor_get_fade()
{
    return m_parent_actor_p->get_fade();
}

/*
================
BaseAI::create_ai_group

Makes a group with this number. The actor is its first member and its leader.
================
*/
lbool BaseAI::create_ai_group(int id)
{
    char text[64];
    AIGroupObject *ai_group_object_p = NULL;

    sprintf(text, "AI Group ID %d", id);
    ai_group_object_p = new AIGroupObject;
    ai_group_object_p->set_name(text);
    object_mgr.add_object(ai_group_object_p);

    add_to_existing_group(ai_group_object_p->get_handle(), id);

    set_group_leader();

    return 1;
}

/*
================
BaseAI::add_to_existing_group
================
*/
lbool BaseAI::add_to_existing_group(obj_handle ai_group_list_handle, int id)
{
    AIGroupObject *ai_group_object_p = (AIGroupObject *) object_mgr.get_object_ptr(ai_group_list_handle);

    m_ai_group_handle = ai_group_list_handle;

    ai_group_object_p->add_actor_to_group(m_parent_actor_p->get_handle());

    ai_group_object_p->set_group_id(id);

    return 1;
}

/*
================
BaseAI::get_group_id

-1 when the actor is in no group.
================
*/
int BaseAI::get_group_id()
{
    if (m_ai_group_handle) {
        AIGroupObject *group_obj_p;

        group_obj_p = (AIGroupObject *) object_mgr.get_object_ptr(m_ai_group_handle);

        return group_obj_p->get_group_id();
    }

    return -1;
}

/*
================
BaseAI::group_get_num_attacking

How many of the group attack at the moment.
================
*/
int BaseAI::group_get_num_attacking()
{
    AIGroupObject *group_obj_p;

    if (m_ai_group_handle == 0) {
        return 0;
    }

    group_obj_p = (AIGroupObject *) object_mgr.get_object_ptr(m_ai_group_handle);

    return group_obj_p->get_num_attacking();
}

/*
================
BaseAI::actor_get_target_behind_target

Moves the target's place to a point behind the actor that is the target.
================
*/
void BaseAI::actor_get_target_behind_target(float distance_behind)
{
    Actor *target_p;

    if (!m_target.get_type()) {
        return;
    }

    target_p = m_target.get_actor();
    if (!target_p) {
        return;
    }

    Vec4 pos = target_p->get_pos();
    Vec4 dir = target_p->get_dir();

    m_target.get_pos() = pos - dir * distance_behind;
}

/*
================
BaseAI::is_group_leader
================
*/
lbool BaseAI::is_group_leader()
{
    return is_ai_flag_set(1);
}

/*
================
BaseAI::set_group_leader
================
*/
void BaseAI::set_group_leader()
{
    if (m_ai_group_handle == 0) {
        printf("BaseAI::set_group_leader(): No group exists for AI '%s'!\n", get_name());
        return;
    }

    set_ai_flag(1);
}

/*
================
BaseAI::get_target_distance

As of the last update. Without a target it is farther than anything.
================
*/
float BaseAI::get_target_distance()
{
    if (m_target.get_type()) {
        return m_target_distance;
    }
    return 1.0e12f;
}

/*
================
BaseAI::set_nearest_buddy

The member of the group that set_actor_avoidance keeps a distance to.
================
*/
void BaseAI::set_nearest_buddy(obj_handle buddy_handle)
{
    if (m_ai_group_handle == 0) {
        printf("BaseAI::set_nearest_buddy(): No group exists for AI '%s'!\n", get_name());
        m_nearest_buddy = 0;
        return;
    }

    m_nearest_buddy = buddy_handle;
}

/*
================
BaseAI::set_actor_avoidance

Keeps 200 units between the actor and its nearest buddy: a small push away from the buddy when it is closer, and towards it when
it is farther off.
================
*/
void BaseAI::set_actor_avoidance()
{
    Actor *buddy_p;

    if (m_ai_group_handle == 0) {
        return;
    }

    if (m_nearest_buddy == 0) {
        return;
    }

    buddy_p = (Actor *) object_mgr.get_object_ptr(m_nearest_buddy);
    if (!buddy_p) {
        m_nearest_buddy = 0;
        return;
    }

    Vec4 diff = buddy_p->get_pos() - m_parent_actor_p->get_pos();
    float dist = m_parent_actor_p->get_pos().distance(buddy_p->get_pos());
    float ratio = dist / 200.0f;

    if (ratio < 0.05f) {
        ratio = 0.05f;
    }
    if (ratio > 0.2f) {
        ratio = 0.2f;
    }
    if (dist < 200.0f) {
        diff.set_length(-ratio);
    } else {
        if (dist > 200.0f) {
            diff.set_length(ratio);
        } else {
            diff.set_length(0.0f);
        }
    }

    m_parent_actor_p->set_additional_move_vec(diff);
}

/*
================
BaseAI::actor_find_hero_target

Takes the first hero that is in the level.
================
*/
lbool BaseAI::actor_find_hero_target()
{
    List<obj_handle>::Element *actor_node_p;
    Actor *target_p = NULL;

    m_target.reset();

    actor_node_p = hero_list.Head();
    while (!hero_list.IsEnd(actor_node_p)) {
        target_p = (Actor *) object_mgr.get_object_ptr(actor_node_p->Item);

        if (target_p) {
            m_target.set(target_p, NULL);

            break;
        }

        actor_node_p = actor_node_p->Next;
    }

    if (m_target.get_type()) {
        update_target_pos_and_distance();
        return 1;
    }

    return 0;
}

/*
================
BaseAI::actor_set_entity_attribs

ENT_ATTRIB_ values.
================
*/
void BaseAI::actor_set_entity_attribs(ulong att)
{
    m_parent_actor_p->set_attrib(att);
}

/*
================
BaseAI::actor_clear_entity_attribs

ENT_ATTRIB_ values.
================
*/
void BaseAI::actor_clear_entity_attribs(ulong att)
{
    m_parent_actor_p->clear_attrib(att);
}

/*
================
BaseAI::is_actor_at_end_of_findpath
================
*/
lbool BaseAI::is_actor_at_end_of_findpath()
{
    FindpathStatus *fp_p = m_parent_actor_p->get_findpath_p();
    navigate_status_e nav_state;
    findpath_status_e fp_state;

    nav_state = fp_p->get_navigation_state();
    fp_state = fp_p->get_findpath_state();

    if (nav_state == REACHED_TARGET) {
        return 1;
    }

    return 0;
}

/*
================
BaseAI::actor_play_anim

One of general_anim_e.
================
*/
void BaseAI::actor_play_anim(int anim)
{
    m_parent_actor_p->set_play_anim(anim);
}

/*
================
BaseAI::actor_get_distance_to_closest_enemy_within_viewcone_in_list

The angles are degrees from straight ahead. 0 when there is no enemy between them.
================
*/
obj_handle BaseAI::actor_get_distance_to_closest_enemy_within_viewcone_in_list(float left_viewcone,
        float right_viewcone, float &distance, float &angle)
{
    return m_parent_actor_p->get_distance_to_closest_enemy_within_viewcone_in_list(left_viewcone, right_viewcone,
            distance, angle);
}

/*
================
BaseAI::actor_is_navigating
================
*/
lbool BaseAI::actor_is_navigating()
{
    if (m_parent_actor_p->get_findpath_p()->get_navigation_state() == NAVIGATING) {
        return 1;
    }

    return 0;
}

/*
================
BaseAI::do_cando

Starts to do something: the steps of the table, one after the other. process_cando and check_cando_end work on it.
================
*/
void BaseAI::do_cando(can_dos_s *cando_p)
{
    m_cando_p = m_save_cando_p = m_present_cando_p = cando_p;
}

/*
================
BaseAI::process_cando

Does the steps of the table until there is one that takes time. check_cando_end tells when that one is over.
================
*/
void BaseAI::process_cando()
{
    lbool do_again = 0;

    do {
        switch (m_cando_p->type) {
        case CANDO_START_ANIM:
            actor_play_anim(m_cando_p->data);
            actor_clear_bored();
            m_cando_p++;
            do_again = 1;
            break;
        case CANDO_WAIT_COUNT:
            start_timer(m_cando_p->data);
            do_again = 0;
            break;
        case CANDO_WAIT_COUNT_SEC:
            if (m_cando_p->data2) {
                ((lbool (*)(Actor *, int)) m_cando_p->data2)(get_parent_actor(), 0);
            }
            start_sec_timer(m_cando_p->data);
            do_again = 0;
            break;
        case CANDO_FUNCTION:
            do_again = ((lbool (*)(Actor *, int)) m_cando_p->data)(get_parent_actor(), m_cando_p->data2);
            if (do_again) {
                m_cando_p++;
            }
            break;
        case CANDO_SOUND:
            {
                Actor *actor_p;

                actor_p = get_parent_actor();
                Vec4 pos = actor_p->get_pos();

                if (m_cando_p->data >= SFX_VALLEYGIRL_TERRIFIED_STATEMENT_3
                        && m_cando_p->data <= SFX_MORTAL_MALE_CRY_1) {            // the voices of people
                    actor_p->play_human_sfx(m_cando_p->data, m_cando_p->data2 / 255.0f, 0);
                } else {
                    sound_mgr.play_sfx(m_cando_p->data, m_cando_p->data2 / 255.0f, false, pos);
                }
            }
            m_cando_p++;
            do_again = 1;
            break;
        default:
            do_again = 0;
            break;
        }
    } while (do_again);

    m_last_cando_p = m_save_cando_p;
}

/*
================
BaseAI::check_cando_end

Is the step over that process_cando has stopped at? Then process_cando can go on with the next one. At the end of the table
m_cando_p stays where it is.
================
*/
lbool BaseAI::check_cando_end()
{
    lbool process_end = 0;

    switch (m_cando_p->type) {
    case CANDO_TERMINATE:
        process_end = 1;
        break;
    case CANDO_LOOP:
        m_cando_p = m_present_cando_p;
        process_end = 1;
        break;
    case CANDO_START_ANIM:
        actor_play_anim(m_cando_p->data);
        actor_clear_bored();
        m_cando_p++;
        break;
    case CANDO_WAIT_COUNT:
        process_end = timer_finished();
        if (process_end) {
            m_cando_p++;
        }
        break;
    case CANDO_WAIT_COUNT_SEC:
        if (m_cando_p->data2) {
            ((lbool (*)(Actor *, int)) m_cando_p->data2)(get_parent_actor(), 0);
        }
        process_end = sec_timer_finished();
        if (process_end) {
            m_cando_p++;
        }
        break;
    case CANDO_WAIT_END_ANIM:
        process_end = actor_finished_last_anim();
        if (process_end) {
            m_cando_p++;
        }
        break;
    case CANDO_FUNCTION:
        process_end = ((lbool (*)(Actor *, int)) m_cando_p->data)(get_parent_actor(), m_cando_p->data2);
        if (process_end) {
            m_cando_p++;
        }
        break;
    case CANDO_JUMP_IF_TRUE:
        if (((lbool (*)(Actor *, int)) m_cando_p->data)(get_parent_actor(), 0)) {
            do_cando((can_dos_s *) m_cando_p->data2);
        } else {
            m_cando_p++;
        }
        process_end = 1;
        break;
    }
    return process_end;
}

/*
================
BaseAI::actor_get_human_scared
================
*/
lbool BaseAI::actor_get_human_scared()
{
    return humans[m_parent_actor_p->m_panel_index].scared;
}

/*
================
BaseAI::actor_get_human_scared_react

Does the fright show, or does the person only leave the room?
================
*/
lbool BaseAI::actor_get_human_scared_react()
{
    return humans[m_parent_actor_p->m_panel_index].scared_react;
}

/*
================
BaseAI::actor_set_human_scared_NO_react
================
*/
void BaseAI::actor_set_human_scared_NO_react(lbool set_to)
{
    humans[m_parent_actor_p->m_panel_index].scared = set_to;
    humans[m_parent_actor_p->m_panel_index].scared_react = 0;
}

/*
================
BaseAI::actor_set_human_scared
================
*/
void BaseAI::actor_set_human_scared(lbool set_to)
{
    humans[m_parent_actor_p->m_panel_index].scared = set_to;
    humans[m_parent_actor_p->m_panel_index].scared_react = set_to;
}

/*
================
BaseAI::actor_get_human_attracted
================
*/
lbool BaseAI::actor_get_human_attracted()
{
    return humans[m_parent_actor_p->m_panel_index].attracted;
}

/*
================
BaseAI::actor_set_human_attracted

With a place, somebody goes there. Without one it only sets or clears the mark.
================
*/
void BaseAI::actor_set_human_attracted(lbool setto, Vec4 *point_p)
{
    humans[m_parent_actor_p->m_panel_index].attracted = setto;

    if (point_p) {
        humans[m_parent_actor_p->m_panel_index].attract_pos.x = point_p->x;
        humans[m_parent_actor_p->m_panel_index].attract_pos.y = point_p->y;
        humans[m_parent_actor_p->m_panel_index].attract_pos.z = point_p->z;
        humans[m_parent_actor_p->m_panel_index].attract_pos.w = 1.0f;
    }
}

/*
================
BaseAI::actor_get_witch_defend
================
*/
lbool BaseAI::actor_get_witch_defend()
{
    return humans[m_parent_actor_p->m_panel_index].defend;
}

/*
================
BaseAI::actor_set_witch_defend

The place is where the attack on the witch comes from.
================
*/
void BaseAI::actor_set_witch_defend(lbool setto, Vec4 *point_p)
{
    humans[m_parent_actor_p->m_panel_index].defend = setto;

    if (point_p && setto) {
        humans[m_parent_actor_p->m_panel_index].attract_pos.x = point_p->x;
        humans[m_parent_actor_p->m_panel_index].attract_pos.y = point_p->y;
        humans[m_parent_actor_p->m_panel_index].attract_pos.z = point_p->z;
        humans[m_parent_actor_p->m_panel_index].attract_pos.w = 1.0f;
    }
}

/*
================
BaseAI::actor_get_human_busted
================
*/
lbool BaseAI::actor_get_human_busted()
{
    return humans[m_parent_actor_p->m_panel_index].busted;
}

float busted_count = 999999.0f;

/*
================
BaseAI::actor_set_human_busted

Somebody gives up and leaves the level. Their picture starts right of those that are leaving the panel already.
================
*/
void BaseAI::actor_set_human_busted(lbool set_to)
{
    humans[m_parent_actor_p->m_panel_index].busted = set_to;

    if (set_to) {
        float wx;

        humans[m_parent_actor_p->m_panel_index].busted_count = busted_count;

        wx = busted_x + busted_x_width;

        for (int i = 0; i < num_humans; i++) {
            if (humans[i].busted_count > 0.0001f) {
                wx -= busted_x_width;
            }
        }

        humans[m_parent_actor_p->m_panel_index].offscreen_x_pos = wx;
    }
}

/*
================
BaseAI::actor_clear_human_busted_count
================
*/
void BaseAI::actor_clear_human_busted_count()
{
    humans[m_parent_actor_p->m_panel_index].busted_count = 0.0f;
}

/*
================
BaseAI::actor_set_move_rate
================
*/
void BaseAI::actor_set_move_rate(float rate)
{
    m_parent_actor_p->m_move_rate = rate;
}

/*
================
BaseAI::actor_get_ghost_index
================
*/
int BaseAI::actor_get_ghost_index()
{
    return m_parent_actor_p->m_panel_index;
}

/*
================
BaseAI::actor_move_turn_to_point

Walks, and turns towards the point by turn_rate in each frame.
================
*/
void BaseAI::actor_move_turn_to_point(Vec4 &point, float turn_rate)
{
    Vec4 turn_vector;

    turn_vector = point - m_parent_actor_p->get_pos();
    turn_vector.y = 0.0f;
    turn_vector.w = 0.0f;
    turn_vector.normalize();

    m_parent_actor_p->tell_actor_to_walk();

    Vec4 current_dir = m_parent_actor_p->get_dir();
    float angle;
    float fangle;

    angle = turn_vector.signed_xz_angle_between(current_dir) * geom3d::TO_DEG;
    fangle = fabsf(angle);                                // never read

    Vec4 h = turn_vector * (turn_rate * app_timer.get_frames_passed());
    current_dir += h;
    current_dir.w = 0.0f;
    current_dir.normalize();
    m_parent_actor_p->set_dir(current_dir);
}

/*
================
BaseAI::actor_turn_to_point

At once.
================
*/
void BaseAI::actor_turn_to_point(Vec4 &point)
{
    Vec4 turn_vector;

    turn_vector = point - m_parent_actor_p->get_pos();
    turn_vector.y = 0.0f;
    turn_vector.w = 0.0f;
    turn_vector.normalize();

    m_parent_actor_p->set_dir(turn_vector);
}

/*
================
BaseAI::actor_get_distance_to_point

Without the difference in height.
================
*/
float BaseAI::actor_get_distance_to_point(Vec4 &point)
{
    Vec4 pos = m_parent_actor_p->get_pos();

    return pos.distance_xz(point);
}

/*
================
BaseAI::actor_turn_to_human

For a ghost: turns towards the closest person in its room by turn_rate in each frame.
================
*/
void BaseAI::actor_turn_to_human(float turn_rate)
{
    Actor *close_actor_p;

    if (current_scene_p->floors_p[ghosts[m_parent_actor_p->m_panel_index].floor].rooms_p[ghosts[m_parent_actor_p->m_panel_index].room]
                    .num_people_in_room <= 0) {
        return;
    }

    close_actor_p = near_human(10000.0f);

    if (!close_actor_p) {
        return;
    }

    Vec4 point = close_actor_p->get_rendered_centre();
    Vec4 turn_vector;

    turn_vector = point - m_parent_actor_p->get_pos();
    turn_vector.y = 0.0f;
    turn_vector.w = 0.0f;
    turn_vector.normalize();

    Vec4 current_dir = m_parent_actor_p->get_dir();
    float angle;
    float fangle;

    angle = turn_vector.signed_xz_angle_between(current_dir) * geom3d::TO_DEG;
    fangle = fabsf(angle);                                // never read

    Vec4 h = turn_vector * (turn_rate * app_timer.get_frames_passed());
    current_dir += h;
    current_dir.w = 0.0f;
    current_dir.normalize();
    m_parent_actor_p->set_dir(current_dir);
}

/*
================
BaseAI::near_human

For a ghost: the closest person in its room who hasn't given up, NULL when nobody is near enough.
================
*/
Actor *BaseAI::near_human(float distance_to_check)
{
    float closest;
    Actor *close_actor_p;

    if (ghosts[m_parent_actor_p->m_panel_index].floor < 0) {
        return NULL;
    }
    if (current_scene_p->floors_p[ghosts[m_parent_actor_p->m_panel_index].floor].rooms_p[ghosts[m_parent_actor_p->m_panel_index].room]
                    .num_people_in_room <= 0) {
        return NULL;
    }

    closest = distance_to_check * distance_to_check;
    close_actor_p = NULL;
    Vec3 pos = m_parent_actor_p->get_pos();

    for (int i = 0; i < num_humans; i++) {
        if (humans[i].busted == 0) {
            Actor *actor_p;

            actor_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);

            if (actor_p) {
                int floor;
                int room;

                floor = actor_p->get_floor();
                room = actor_p->get_room();

                if (ghosts[m_parent_actor_p->m_panel_index].floor == floor
                        && ghosts[m_parent_actor_p->m_panel_index].room == room) {
                    Vec3 pos2 = (Vec3 &) actor_p->get_rendered_centre();
                    float distance = pos2.distance_xz2(pos);

                    if (distance < closest) {
                        closest = distance;
                        close_actor_p = actor_p;
                    }
                }
            }
        }
    }

    if (!close_actor_p) {
        ghosts[m_parent_actor_p->m_panel_index].near_human = 0;
    } else {
        ghosts[m_parent_actor_p->m_panel_index].near_human = 1;
    }

    return close_actor_p;
}

/*
================
BaseAI::power_hit_humans_in_room
================
*/
void BaseAI::power_hit_humans_in_room(int floor, int room, int power)
{
    List<obj_handle>::Element *actor_node_p = npc_list.Head();

    while (!npc_list.IsEnd(actor_node_p)) {
        Npc *human_p = (Npc *) object_mgr.get_object_ptr(actor_node_p->Item);

        if (human_p) {
            power_hit_human(human_p, floor, room, power);
        }

        actor_node_p = actor_node_p->Next;
    }
}

/*
================
BaseAI::power_hit_human
================
*/
void BaseAI::power_hit_human(Npc *human_p, int floor, int room, int power)
{
    power_hit_human(human_p, floor, room, power, NULL);
}

/*
================
BaseAI::power_hit_human

What a power does to one person. Only somebody in this room (floor -1: anywhere) who hasn't given up feels it, and only once for
each use of the power: m_hit_by_frame is its number, and each person remembers the last eight.
Sleepers lose or gain sleep, a witch puts up a defence, and for all others it depends on the kind of power: less health, less
resistance, or a place that attracts them. ghost_pos_p is where it comes from, NULL for the actor's own place.
================
*/
void BaseAI::power_hit_human(Npc *human_p, int floor, int room, int power, Vec4 *ghost_pos_p)
{
    if (m_hit_by_frame != human_p->m_hit_by_frame[0] && m_hit_by_frame != human_p->m_hit_by_frame[1]
            && m_hit_by_frame != human_p->m_hit_by_frame[2] && m_hit_by_frame != human_p->m_hit_by_frame[3]
            && m_hit_by_frame != human_p->m_hit_by_frame[4] && m_hit_by_frame != human_p->m_hit_by_frame[5]
            && m_hit_by_frame != human_p->m_hit_by_frame[6] && m_hit_by_frame != human_p->m_hit_by_frame[7]) {
        if (human_p->get_ai_p()) {
            if (human_p->get_ai_p()->get_Pause_AI()) {
                return;
            }
            if (!strcasecmp(human_p->get_ai_p()->get_name(), "Human")) {
                FindpathStatus *fp_p;
                int human_floor;
                int human_room;

                if (humans[human_p->m_panel_index].busted) {
                    return;
                }
                fp_p = human_p->get_findpath_p();
                if (fp_p) {
                    human_floor = fp_p->get_face_on_floor();
                    human_room = fp_p->get_face_on_room();

                    if (floor == -1 || (human_floor == floor && human_room == room)) {
                        float terror_add;

                        human_p->m_hit_by_frame[human_p->m_hit_which_frame] = m_hit_by_frame;

                        human_p->m_hit_which_frame++;

                        if (human_p->m_hit_which_frame >= 8) {
                            human_p->m_hit_which_frame = 0;
                        }

                        if (humans[human_p->m_panel_index].sleep > 0.0f) {
                            humans[human_p->m_panel_index].last_hit_power = m_hit_by_frame;

                            terror_add = ghost_power_table[power].power * 10.0f;

                            switch (power) {
                            case POWER_SPARKS:
                            case POWER_HOWL:
                            case POWER_THUNDERCLAP:
                            case POWER_TREMOR:
                            case POWER_WAKE:
                            case POWER_SCARE:
                                humans[human_p->m_panel_index].sleep -= terror_add;

                                if (humans[human_p->m_panel_index].sleep < 0.0f) {
                                    humans[human_p->m_panel_index].sleep = 0.0f;
                                }
                                sprintf(panel_text, "%s takes a %d sleep hit!", humans[human_p->m_panel_index].name,
                                        (int) terror_add);
                                break;
                            case POWER_CHILLOUT:
                            case POWER_CHARM:
                                humans[human_p->m_panel_index].sleep += terror_add;

                                if (humans[human_p->m_panel_index].sleep > 100.0f) {
                                    humans[human_p->m_panel_index].sleep = 100.0f;
                                }
                                sprintf(panel_text, "%s has %d added to their sleep count!",
                                        humans[human_p->m_panel_index].name, (int) terror_add);
                                break;
                            default:
                                break;
                            }
                        } else {
                            lbool immune;

                            immune = 0;

                            if (humans[human_p->m_panel_index].witch) {
                                if (humans[human_p->m_panel_index].witch_detect_count > 0.00001f) {
                                    immune = 1;
                                }

                                if (humans[human_p->m_panel_index].witch_attack_count < 0.00001f) {
                                    Vec4 pos;

                                    if (ghost_pos_p) {
                                        pos = *ghost_pos_p;
                                    } else {
                                        pos = m_parent_actor_p->get_pos();
                                    }
                                    human_p->get_ai_p()->actor_set_witch_defend(1, &pos);

                                    immune = 1;
                                }
                            }

                            if (immune == 0) {
                                humans[human_p->m_panel_index].last_hit_power = m_hit_by_frame;

                                humans[human_p->m_panel_index].m_power_hit_callback_fp = ghost_power_table[power].callback_fp;

                                human_p->get_ai_p()->actor_stop_findpath();

                                if (ghost_power_table[power].type == POWER_TYPE_CHASE
                                        || ghost_power_table[power].type == POWER_TYPE_TAMPER) {
                                    terror_add = ghost_power_table[ghosts[ghost_panel_slot]
                                                    .power_p[ghosts[ghost_panel_slot].power_place].power_type].power * 10.0f
                                            * (1.0f - humans[human_p->m_panel_index].resistance / 100.0f);

                                    if (game.get_level_number() != LEVEL_GHOULROOM) {
                                        humans[human_p->m_panel_index].health -= terror_add;
                                    }
                                    humans[human_p->m_panel_index].plasm_add = 1;

                                    if (humans[human_p->m_panel_index].health < 0.0f) {
                                        humans[human_p->m_panel_index].health = 0.0f;
                                    }
                                    if (game.get_level_number() != LEVEL_GHOULROOM) {
                                        sprintf(panel_text, "%s takes a %d terror hit!",
                                                humans[human_p->m_panel_index].name, (int) terror_add);
                                    } else {
                                        if (tutorial_stage == TUTORIAL_STAGE_9) {
                                            update_tutorial_guy();
                                            tutorial_stage = TUTORIAL_STAGE_11;
                                        } else if (tutorial_stage == TUTORIAL_STAGE_10) {
                                            update_tutorial_guy();
                                            tutorial_stage = TUTORIAL_STAGE_11;
                                        }
                                    }
                                    human_p->get_ai_p()->actor_set_human_scared(1);

                                    if (!(humans[human_p->m_panel_index].scare_reaction_flags & 1)) {
                                        if (ghost_power_table[power].type == POWER_TYPE_CHASE) {
                                            humans[human_p->m_panel_index].run_from_room = 1;
                                        }
                                    }
                                } else {
                                    if (ghost_power_table[power].type == POWER_TYPE_RESIST) {
                                        terror_add = ghost_power_table[ghosts[ghost_panel_slot]
                                                        .power_p[ghosts[ghost_panel_slot].power_place].power_type].power * 10.0f;

                                        humans[human_p->m_panel_index].resistance -= terror_add;

                                        if (humans[human_p->m_panel_index].resistance < 0.0f) {
                                            humans[human_p->m_panel_index].resistance = 0.0f;
                                        }

                                        human_p->get_ai_p()->actor_set_human_scared(1);
                                    } else {
                                        Vec4 pos;

                                        if (ghost_pos_p) {
                                            pos = *ghost_pos_p;
                                        } else {
                                            pos = m_parent_actor_p->get_pos();
                                        }
                                        if (ghost_power_table[power].type == POWER_TYPE_ATTRACT) {
                                            if (!(humans[human_p->m_panel_index].scare_reaction_flags & 1)) {
                                                if (strcasecmp(ghost_power_table[power].name_p, "SwapPlaces")) {
                                                    human_p->get_ai_p()->actor_set_human_attracted(1, &pos);
                                                }
                                            }

                                            if (humans[human_p->m_panel_index].m_power_hit_callback_fp) {
                                                human_p->get_ai_p()->actor_set_human_scared(1);
                                            }
                                        } else {
                                            human_p->get_ai_p()->actor_set_human_scared(1);
                                        }
                                    }
                                }
                            }
                        }

                        Vec4 human_pos = human_p->get_pos();
                        Vec4 pos;

                        if (ghost_pos_p) {
                            pos = *ghost_pos_p;
                        } else {
                            pos = m_parent_actor_p->get_pos();
                        }
                        human_pos.y += 40.0f;
                        Vec3 dir = human_pos - pos;
                        dir.normalize();

                        human_p->m_hit_dir = dir;

                        global_who_scared = human_p->m_panel_index;
                        global_scared = 10;
                        global_ghost_scared = m_parent_actor_p->m_panel_index;
                    }
                }
            }
        }
    }
}

/*
================
BaseAI::reset_like_todo_table

Back to the first thing that the actor likes to do.
================
*/
void BaseAI::reset_like_todo_table()
{
    m_like_todo_p = m_like_todo_table_p;
}
