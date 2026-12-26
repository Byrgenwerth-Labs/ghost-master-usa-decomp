// Animator.cpp -- moves a value, such as the place of a menu's item, to its end in the time that it was given

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "AppTimer.h"
#include "Vector.h"
#include "Animator.h"

/*
================
Vec3Animator::update

Moves on by one frame. Each of x, y and z stops at its end. With flag 2 the value falls instead and bounces at the end's
height (flag 4 tells that it just did), with flag 8 it jumps up and down while it moves
================
*/
void Vec3Animator::update()
{
    Vec3 old_delta = get_delta();
    const float dt = app_timer.get_frametime_passed_in_seconds();        // our name. A constant: the records don't have it

    *this += m_velocity * dt;
    m_velocity += m_acceleration * dt;

    Vec3 new_delta = get_delta();

    m_flags &= ~4;
    if (m_flags & 2) {
        if (y < get_end().y) {
            set_y_to_end();
            m_velocity.y = -m_velocity.y * 0.5f;
            if (m_velocity.y > 5.0f) {
                m_flags |= 4;
            } else {
                m_velocity.y = m_acceleration.y = 0.0f;
            }
        }
    } else {
        // further away than before: it went past the end
        if ((new_delta.x > 0.0f ? new_delta.x : -new_delta.x) > (old_delta.x > 0.0f ? old_delta.x : -old_delta.x)) {
            set_x_to_end();
        }
        if ((new_delta.y > 0.0f ? new_delta.y : -new_delta.y) > (old_delta.y > 0.0f ? old_delta.y : -old_delta.y)) {
            set_y_to_end();
        }
        if ((new_delta.z > 0.0f ? new_delta.z : -new_delta.z) > (old_delta.z > 0.0f ? old_delta.z : -old_delta.z)) {
            set_z_to_end();
        }
    }
    if (m_flags & 8) {
        if (!at_xz_end()) {
            float n = m_velocity.z < m_velocity.x ? m_velocity.x : m_velocity.z;
            float sinewave = sinf(app_timer.get_total_time() * 6.283f * 3.0f) > 0.0f
                    ? sinf(app_timer.get_total_time() * 6.283f * 3.0f) : -sinf(app_timer.get_total_time() * 6.283f * 3.0f);
            float sinewave2 = sinf(app_timer.get_total_time() * 6.283f * 20.0f) > 0.0f
                    ? sinf(app_timer.get_total_time() * 6.283f * 20.0f) : -sinf(app_timer.get_total_time() * 6.283f * 20.0f);

            y = m_end.y + sinewave * sinewave2 * n * -2.0f;
        } else {
            set_y_to_end();
        }
    }
}

/*
================
Vec3Animator::at_end

Has it arrived? A bouncing one has when it lies still
================
*/
bool Vec3Animator::at_end() const
{
    if (m_flags & 2) {
        return m_acceleration.y == 0.0f;
    } else {
        return nearlyEquals(m_end, 0.1f);
    }
}

/*
================
Vec3Animator::at_xz_end

BUG: for a value below its end, -x - m_end.x stands where m_end.x - x was meant
================
*/
bool Vec3Animator::at_xz_end() const
{
    return (x - m_end.x > 0.0f ? x - m_end.x : -x - m_end.x) < 0.1f
            && (z - m_end.z > 0.0f ? z - m_end.z : -z - m_end.z) < 0.1f;
}
