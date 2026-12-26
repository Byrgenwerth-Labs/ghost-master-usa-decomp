// Target.h -- where somebody goes or looks: a place, or an object
#ifndef TARGET_H
#define TARGET_H

#include "types.h"
#include "Vector.h"

inline int Target::get_misc()
{
    return m_misc;
}

inline void Target::set_misc(int new_misc)
{
    m_misc = new_misc;
}

inline target_type_e Target::get_type()
{
    return m_type;
}

inline Target::Target()
{
    m_type = TARGET_NULL;
    m_radius = 0.0f;
}

inline void Target::reset()
{
    m_type = TARGET_NULL;
}

inline void Target::set(Vec4 &pos, float rad)
{
    m_type = TARGET_POSITION;
    m_position = pos;
    m_radius = rad;
}

// False when the object of this target is gone
inline bool Target::is_valid() const
{
    if (m_type == TARGET_ENTITY || m_type == TARGET_ACTOR || m_type == TARGET_ACTOR_LIMB) {
        return object_mgr.get_object_ptr(m_object_handle) != NULL;
    } else {
        return true;
    }
}

// NULL when the target is a place or a path
inline Entity *Target::get_entity()
{
    if (m_type == TARGET_ENTITY || m_type == TARGET_ACTOR || m_type == TARGET_ACTOR_LIMB) {
        return (Entity *) object_mgr.get_object_ptr(m_object_handle);
    } else {
        return NULL;
    }
}

// Is it an actor who is still there?
inline lbool Target::is_actor()
{
    return (m_type == TARGET_ACTOR || m_type == TARGET_ACTOR_LIMB) && get_actor() != NULL;
}

// NULL when the target isn't an actor. Over void *, because the original's file knows Actor only behind this header
inline Actor *Target::get_actor()
{
    if (m_type == TARGET_ACTOR || m_type == TARGET_ACTOR_LIMB) {
        return (Actor *) (void *) object_mgr.get_object_ptr(m_object_handle);
    } else {
        return NULL;
    }
}

inline MiniFindpath *Target::get_mini_fp_p()
{
    return m_mini_fp_p;
}

// The type stays as it is
inline void Target::set_position(Vec4 &pos)
{
    m_position = pos;
}

#endif
