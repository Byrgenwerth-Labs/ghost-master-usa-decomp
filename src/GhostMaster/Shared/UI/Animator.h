// Animator.h -- values that move from one to another in a time
#ifndef ANIMATOR_H
#define ANIMATOR_H

#include "types.h"
#include "Vector.h"

inline Vec3Animator::Vec3Animator() : m_flags(1)
{
}

inline Vec3Animator::Vec3Animator(bool scaled) : m_flags(scaled)    // our name
{
}

// Keeps the scale of the values
inline void Vec3Animator::reset_flags()
{
    m_flags &= 1;
}

inline void Vec3Animator::set(float x, float y, float z)
{
    Vec3::set(x * get_value_scalar(), y * get_value_scalar(), z * get_value_scalar());
}

// Moves there in the given time, which must not be 0
inline void Vec3Animator::set_end(float x, float y, float z, float time)
{
    m_end.set(x * get_value_scalar(), y * get_value_scalar(), z * get_value_scalar());
    set_velocity(get_delta() / time);
    set_acceleration(0.0f, 0.0f, 0.0f);
}

inline void Vec3Animator::set_velocity(const Vec3 &velocity)
{
    m_velocity = velocity;
}

inline void Vec3Animator::set_acceleration(float x, float y, float z)
{
    m_acceleration.set(x, y, z);
}

inline Vec3 Vec3Animator::get() const
{
    return *this / get_value_scalar();
}

inline Vec3 Vec3Animator::get_end() const
{
    return m_end / get_value_scalar();
}

inline Vec3 Vec3Animator::get_delta() const
{
    return m_end - *this;
}

inline Vec3 Vec3Animator::get_velocity() const
{
    return m_velocity;
}

inline void Vec3Animator::set_x_to_end()
{
    x = m_end.x;
}

inline void Vec3Animator::set_y_to_end()
{
    y = m_end.y;
}

inline void Vec3Animator::set_z_to_end()
{
    z = m_end.z;
}

inline bool Vec3Animator::has_finished() const
{
    return at_end();
}

inline bool Vec3Animator::has_bounced() const
{
    return m_flags & 4;
}

inline void Vec3Animator::set_bounce(bool bounce)
{
    m_flags &= ~2;
    if (bounce) {
        m_flags |= 2;
    }
}

inline void Vec3Animator::set_jitter(bool jitter)
{
    m_flags &= ~8;
    if (jitter) {
        m_flags |= 8;
    }
}

// Small values are kept 10000 times as large
inline float Vec3Animator::get_value_scalar() const
{
    return m_flags & 1 ? 10000.0f : 1.0f;
}

inline void Vec3Animator::set_wobble(bool wobble)
{
    m_flags &= ~0x10;
    if (wobble) {
        m_flags |= 0x10;
    }
}

#endif
