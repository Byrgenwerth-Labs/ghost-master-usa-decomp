// Objective.h -- what the game wants from the player in a level, and the people that take part
#ifndef OBJECTIVE_H
#define OBJECTIVE_H

#include "types.h"
#include "Object.h"
#include "Animator.h"
#include "AppTimer.h"

inline EntityAnimator::EntityAnimator() : m_flags(0), m_pos(false), m_rot(false), m_object_handle(0), m_callback(NULL)
{
}

// set_pos stands further down, so the compiler calls it here. The same with get_entity in the second set_entity
inline void EntityAnimator::reset_flags()
{
    m_flags = 0;
    m_pos.reset_flags();
    m_rot.reset_flags();
}

inline void EntityAnimator::set_entity(Entity *entity_p)
{
    m_object_handle = entity_p->get_handle();
    reset_flags();
    set_pos(entity_p->get_pos());
}

inline void EntityAnimator::set_entity(obj_handle object_handle)
{
    m_object_handle = object_handle;
    reset_flags();

    Entity *entity_p = get_entity();
    if (entity_p) {
        set_pos(entity_p->get_pos());
    }
}

inline Entity *EntityAnimator::get_entity() const
{
    return (Entity *) object_mgr.get_object_ptr(m_object_handle);
}

inline void EntityAnimator::set_pos(float x, float y, float z)
{
    set_start_pos(x, y, z);
    set_end_pos(x, y, z, 0.0f);
}

inline void EntityAnimator::set_pos(const Vec3 &pos)
{
    set_pos(pos.x, pos.y, pos.z);
}

// The two that it calls stand further down in the class, so the compiler calls them here
inline void EntityAnimator::set_pos(const Vec3 &pos, const Vec3 &end_pos, float time)
{
    set_start_pos(pos.x, pos.y, pos.z);
    set_end_pos(end_pos.x, end_pos.y, end_pos.z, time);
}

inline void EntityAnimator::set_start_pos(float x, float y, float z)
{
    m_pos.set(x, y, z);
}

inline void EntityAnimator::set_end_pos(float x, float y, float z, float time)
{
    m_pos.set_end(x, y, z, time);
    if (time != 0.0f) {
        m_flags |= 3;
    }
}

// The two that it calls stand further down in the class, so the compiler calls them here
inline void EntityAnimator::set_rot(const Vec3 &rot, const Vec3 &end_rot, float time)
{
    set_start_rot(rot.x, rot.y, rot.z);
    set_end_rot(end_rot.x, end_rot.y, end_rot.z, time);
}

inline void EntityAnimator::set_start_rot(float x, float y, float z)
{
    m_rot.set(x, y, z);
}

inline void EntityAnimator::set_end_rot(float x, float y, float z, float time)
{
    m_rot.set_end(x, y, z, time);
    if (time != 0.0f) {
        m_flags |= 5;
    }
}

inline void EntityAnimator::make_bounce(bool bounce)
{
    m_pos.set_bounce(bounce);
}

inline void EntityAnimator::make_jitter(bool jitter)
{
    m_pos.set_jitter(jitter);
}

inline bool EntityAnimator::has_finished() const
{
    return !(m_flags & 1);
}

inline void EntityAnimator::set_callback(void (*callback_p)(EntityAnimator *, int))
{
    m_callback = callback_p;
}

inline lbool BaseObjective::room_available(int floor, int room)
{
    return 1;
}

inline void BaseObjective::set_finished_early(lbool fin)
{
    finished_early = fin;
}

inline lbool BaseObjective::get_finished_early()
{
    return finished_early;
}

inline void BaseObjective::shutdown()
{
}

inline void BaseObjective::set_state(objective_state_e new_state)
{
    m_state = new_state;
}

inline lbool BaseObjective::complete()
{
    return m_is_complete;
}

inline void BaseObjective::set_toilet_door_opens(int flag)
{
    toilet_door_opens = flag;
}

inline void BaseObjective::set_todo_after_speech_and_cut_camera_finished(int todo)
{
    m_g_todo_after_speech_and_cut_camera_finished = todo;
}

inline int BaseObjective::get_todo_after_speech_and_cut_camera_finished()
{
    return m_g_todo_after_speech_and_cut_camera_finished;
}

inline float BaseObjective::get_blackout_time_level_adjust()
{
    return blackout_time_level_adjust;
}

inline void BaseObjective::set_blackout_time_level_adjust(float value)
{
    blackout_time_level_adjust = value;
}

inline void BaseObjective::set_game_cams(int camera_num)
{
    m_game_cams = camera_num;
    m_game_cams_level = 0;
}

inline int BaseObjective::get_game_cams()
{
    return m_game_cams;
}

inline void BaseObjective::set_game_cams_level(int game_cams_level)
{
    m_game_cams_level = game_cams_level;
}

inline int BaseObjective::get_game_cams_level()
{
    return m_game_cams_level;
}

inline void BaseObjective::set_cutscene(int cutscene, float start_delay)
{
    m_g_current_cutscene = cutscene;
    m_g_cutscene_start_delay = start_delay;
}

inline int BaseObjective::get_cutscene()
{
    return m_g_current_cutscene;
}

// False when the time is over
inline bool BaseObjective::decrement_cutscene_start_delay()
{
    bool ret = (m_g_cutscene_start_delay -= app_timer.get_frametime_passed_in_seconds()) <= 0.0f;

    if (ret) {
        m_g_cutscene_start_delay = 0.0f;
    }
    return !ret;
}

inline lbool BaseObjective::screen_fading()
{
    return object_mgr.get_object_ptr(m_fade_object_id) != NULL;
}

inline void ObjectiveCircumstantialEvidence::set_task_complete(unsigned int task_mask)
{
    m_tasks_complete |= task_mask;
}

inline void ObjectiveCircumstantialEvidence::set_task_idx(unsigned int task_idx)
{
    m_current_task_idx = task_idx;
}

inline unsigned int ObjectiveCircumstantialEvidence::get_tasks_complete()
{
    return m_tasks_complete;
}

inline unsigned int ObjectiveCircumstantialEvidence::get_task_idx()
{
    return m_current_task_idx;
}

inline lbool ObjectiveCircumstantialEvidence::is_task_complete(unsigned int task_mask)
{
    return m_tasks_complete & task_mask;
}

// BUG: copies nothing and returns nothing. m_human_s is a reference, so the compiler can't make this operator
inline HumanData &HumanData::operator=(const HumanData &rhs)
{
}

inline HumanData::HumanData(const human_s &human_struc, const char *model_name_p, float health, float resistance, float width,
        const Vec3 &pos, can_dos_first_s *first_todos_p, int num_first_todos, can_dos_e *like_todos_p, int num_like_todos, int *thought_bubble_id_p,
        char *thought_bubble_glow_item)
    : m_human_s((human_s &) human_struc), m_model_name_p((char *) model_name_p), m_health(health), m_resistance(resistance), m_width(width),
      m_pos(pos), m_first_todos_p(first_todos_p), m_num_first_todos(num_first_todos), m_like_todos_p(like_todos_p), m_num_like_todos(num_like_todos),
      m_thought_bubble_id_p(thought_bubble_id_p), m_thought_bubble_glow_item(thought_bubble_glow_item)
{
}

inline PrisonerData::PrisonerData(const human_t &human_struc, const char *model_name_p, float health, float resistance, float width,
        const Vec3 &pos, can_dos_first_s *first_todos_p, int num_first_todos, can_dos_e *like_todos_p, int num_like_todos, int *thought_bubble_id_p,
        char *thought_bubble_glow_item)
    : HumanData(human_struc, model_name_p, health, resistance, width, pos, first_todos_p, num_first_todos, like_todos_p, num_like_todos,
            thought_bubble_id_p, thought_bubble_glow_item)
{
}

inline OfficerData::OfficerData(const human_t &human_struc, const char *model_name_p, float health, float resistance, float width,
        const Vec3 &pos, can_dos_first_s *first_todos_p, int num_first_todos, can_dos_e *like_todos_p, int num_like_todos, int *thought_bubble_id_p,
        char *thought_bubble_glow_item)
    : HumanData(human_struc, model_name_p, health, resistance, width, pos, first_todos_p, num_first_todos, like_todos_p, num_like_todos,
            thought_bubble_id_p, thought_bubble_glow_item)
{
}

inline SergeantData::SergeantData(const human_t &human_struc, const char *model_name_p, float health, float resistance, float width,
        const Vec3 &pos, can_dos_first_s *first_todos_p, int num_first_todos, can_dos_e *like_todos_p, int num_like_todos, int *thought_bubble_id_p,
        char *thought_bubble_glow_item)
    : OfficerData(human_struc, model_name_p, health, resistance, width, pos, first_todos_p, num_first_todos, like_todos_p, num_like_todos,
            thought_bubble_id_p, thought_bubble_glow_item)
{
}

inline void HumanData::stop_current_cando()
{
    ::stop_current_cando(get_ai());
}

inline void HumanData::start_new_cando(can_dos_s *cando_p)
{
    ::start_new_cando(get_ai(), cando_p);
}

inline bool HumanData::is_in_same_sector(HumanData *human_data_p) const
{
    return m_room == human_data_p->m_room && m_floor == human_data_p->m_floor;
}

inline bool HumanData::has_changed_sector() const
{
    return (m_floor != m_last_floor || m_room != m_last_room) && m_last_floor != -1;
}

inline bool HumanData::is_in_sector(int floor, int room) const
{
    return m_floor == floor && m_room == room;
}

inline void PrisonerData::init()
{
    HumanData::init();
    m_hide_delay = 0.0f;
}

#endif
