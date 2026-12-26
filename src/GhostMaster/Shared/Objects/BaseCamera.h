// BaseCamera.h -- what all cameras share
#ifndef BASECAMERA_H
#define BASECAMERA_H

#include "types.h"
#include "Object.h"
#include "Vector.h"

inline void BaseCamera::render()
{
}

inline void BaseCamera::set_dir(float x, float y, float z)
{
    set_dir(Vec3(x, y, z));
}

inline void BaseCamera::set_dir(const Vec3 &vec)
{
    m_dir = vec;
}

inline const Vec3 &BaseCamera::get_dir() const
{
    return m_dir;
}

inline float BaseCamera::get_fov() const
{
    return m_fov;
}

inline void BaseCamera::set_fov(float fov)
{
    m_fov = fov;
}

inline const Matrix &BaseCamera::get_modelview() const
{
    return m_modelview;
}

inline const Matrix &BaseCamera::get_inverse_modelview() const
{
    return m_inverse_modelview;
}

inline const Matrix &BaseCamera::get_projection() const
{
    return m_projection;
}

inline void BaseCamera::set_active(lbool active)
{
    m_active = active;
}

inline lbool BaseCamera::is_active()
{
    return m_active;
}

inline float BaseCamera::get_collision_radius()
{
    return m_collision_radius;
}

inline lbool BaseCamera::is_in_fog()
{
    return m_in_fog;
}

#endif
