// Actor.h -- the people of a level
#ifndef ACTOR_H
#define ACTOR_H

#include "types.h"
#include "Object.h"
#include "entity.h"
#include "Target.h"

// What an actor was told to do
static const ulong ACTOR_STAND_INPUT = 1;
static const ulong ACTOR_WALK_INPUT = 2;
static const ulong ACTOR_RUN_INPUT = 4;
static const ulong ACTOR_BORED_INPUT = 8;
static const ulong ACTOR_TURN_INPUT = 0x10;
static const ulong ACTOR_FORCE_STAND_INPUT = 0x20;
static const ulong ACTOR_TRIGGERED_DUST = 0x10000000;

inline Actor::~Actor()
{
}

inline void Actor::set_additional_move_vec(Vec4 vec)
{
    m_additional_move_vec = vec;
}

inline void Actor::set_turn_rate(float rate)
{
    m_turn_rate = rate;
}

inline BaseAI *Actor::get_ai_p()
{
    return m_ai_p;
}

inline void Actor::set_user_data_p(void *user_data_p)
{
    m_user_data_p = user_data_p;
}

inline void Actor::set_user_data(int user_data)
{
    m_user_data_p = (void *) user_data;
}

inline void *Actor::get_user_data_p() const
{
    return m_user_data_p;
}

inline int Actor::get_user_data() const
{
    return (int) m_user_data_p;
}

inline int Actor::get_anim_playing()
{
    return m_playing_anim;
}

inline void Actor::attach_weapon(obj_handle weapon_handle)
{
    m_weapon_handle = weapon_handle;
}

inline obj_handle Actor::get_attached_weapon_handle()
{
    return m_weapon_handle;
}

inline BaseBody *Actor::get_attached_weapon_p()
{
    return (BaseBody *) object_mgr.get_object_ptr(m_weapon_handle);
}

inline void Actor::remove_attached_weapon()
{
    m_weapon_handle = 0;
}

inline void Actor::combat_collision_on()
{
    m_combat_collision = 1;
}

inline void Actor::combat_collision_off()
{
    m_combat_collision = 0;
}

inline lbool Actor::get_combat_collision()
{
    return m_combat_collision;
}

inline void Actor::tell_actor_to_stand()
{
    m_input_control_flags = (m_input_control_flags & (ACTOR_BORED_INPUT | ACTOR_TURN_INPUT)) | ACTOR_STAND_INPUT;
}

inline void Actor::force_actor_to_stand()
{
    m_input_control_flags = (m_input_control_flags & (ACTOR_BORED_INPUT | ACTOR_TURN_INPUT)) | ACTOR_FORCE_STAND_INPUT;
}

inline void Actor::tell_actor_to_walk()
{
    m_input_control_flags = (m_input_control_flags & ACTOR_TURN_INPUT) | ACTOR_WALK_INPUT;
}

inline void Actor::tell_actor_to_run()
{
    m_input_control_flags = (m_input_control_flags & ACTOR_TURN_INPUT) | ACTOR_RUN_INPUT;
}

inline void Actor::tell_actor_to_bored()
{
    m_input_control_flags |= ACTOR_BORED_INPUT;
}

inline void Actor::tell_actor_to_turn()
{
    m_input_control_flags |= ACTOR_TURN_INPUT;
}

inline void Actor::set_play_anim(int anim)
{
    m_play_anim = anim;
    m_playing_anim = 0;
}

inline lbool Actor::check_actor_is_standing()
{
    if (m_general_state == STANDING) {
        return 1;
    } else {
        return 0;
    }
}

inline lbool Actor::check_actor_is_moving()
{
    if (m_general_state == RUNNING) {
        return 1;
    } else {
        return 0;
    }
}

inline void Actor::set_movement_direction(Vec4 move_dir)
{
    m_world_dir = move_dir;
}

inline int Actor::get_current_floor()
{
    return m_current_floor;
}

inline void Actor::set_bubble_type(bubble_type_e bubble_type)
{
    m_bubble_type = bubble_type;
}

inline bubble_type_e Actor::get_bubble_type()
{
    return m_bubble_type;
}

inline void Actor::set_bubble_tex_id(int tex_id)
{
    m_bubble_tex_id = tex_id;
}

inline int Actor::get_bubble_tex_id()
{
    return m_bubble_tex_id;
}

inline int Actor::am_i_human()
{
    return m_ghost_or_human;
}

inline void Actor::set_max_y_offset(float max)
{
    m_max_y_offset = max;
}

inline void Actor::set_y_offset_state(int state)
{
    m_y_offset_state = state;
}

inline void Actor::reset_y_offsets()
{
    m_max_y_offset = 0.0f;
    m_current_y_offset = 0.0f;
    m_y_offset_state = -1;
}

inline void Actor::turn_collision_off()
{
    m_collision_on = 0;
}

inline void Actor::turn_collision_on()
{
    m_collision_on = 1;
}

inline lbool Actor::get_collision_off_on()
{
    return m_collision_on;
}

#endif
