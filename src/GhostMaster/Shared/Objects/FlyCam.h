// FlyCam.h -- a camera that the pad flies freely through the level
#ifndef FLYCAM_H
#define FLYCAM_H

#include "types.h"
#include "BaseCamera.h"

inline void FlyCamera::render()
{
}

inline void FlyCamera::reset_orientation()
{
    m_pitch = 0.0f;
    m_yaw = 0.0f;
    m_roll = 0.0f;
}

inline void FlyCamera::set_yaw(float yaw)
{
    m_yaw = yaw;
}

inline void FlyCamera::set_pitch(float pitch)
{
    m_pitch = pitch;
}

inline void FlyCamera::set_roll(float roll)
{
    m_roll = roll;
}

inline float FlyCamera::get_yaw() const
{
    return m_yaw;
}

inline float FlyCamera::get_pitch() const
{
    return m_pitch;
}

inline float FlyCamera::get_roll() const
{
    return m_roll;
}

#endif
