// Quat.h -- quaternions: rotations that can be mixed
#ifndef QUAT_H
#define QUAT_H

#include "types.h"
#include "Matrix.h"

inline Quat::Quat()
{
    x = 0.0f;
    y = 1.0f;
    z = 0.0f;
    w = 0.0f;
}

inline Quat::~Quat()
{
}

// The rotation by this angle, in radians, around the axis x, y, z of length 1
inline void Quat::angle_axis(float angle, float axis_x, float axis_y, float axis_z)
{
    float sin_angle;

    angle *= 0.5f;
    sin_angle = sin(angle);
    x = axis_x * sin_angle;
    y = axis_y * sin_angle;
    z = axis_z * sin_angle;
    w = -cos(angle);
}

inline void Quat::get_rotation_matrix(Matrix &matrix)
{
    float xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

    xs = x + x;
    ys = y + y;
    zs = z + z;

    wx = w * xs;
    wy = w * ys;
    wz = w * zs;

    xx = x * xs;
    xy = x * ys;
    xz = x * zs;

    yy = y * ys;
    yz = y * zs;
    zz = z * zs;

    matrix.m_elements.m_4x4[0][0] = 1.0f - (yy + zz);
    matrix.m_elements.m_4x4[1][0] = xy + wz;
    matrix.m_elements.m_4x4[2][0] = xz - wy;
    matrix.m_elements.m_4x4[3][0] = 0.0f;

    matrix.m_elements.m_4x4[0][1] = xy - wz;
    matrix.m_elements.m_4x4[1][1] = 1.0f - (xx + zz);
    matrix.m_elements.m_4x4[2][1] = yz + wx;
    matrix.m_elements.m_4x4[3][1] = 0.0f;

    matrix.m_elements.m_4x4[0][2] = xz + wy;
    matrix.m_elements.m_4x4[1][2] = yz - wx;
    matrix.m_elements.m_4x4[2][2] = 1.0f - (xx + yy);
    matrix.m_elements.m_4x4[3][2] = 0.0f;

    matrix.m_elements.m_4x4[0][3] = 0.0f;
    matrix.m_elements.m_4x4[1][3] = 0.0f;
    matrix.m_elements.m_4x4[2][3] = 0.0f;
    matrix.m_elements.m_4x4[3][3] = 1.0f;
}

inline Quat &Quat::operator=(const Quat &_q)
{
    x = _q.x;
    y = _q.y;
    z = _q.z;
    w = _q.w;
    return *this;
}

// The animations' files have each part as a whole number of 16 bits
inline Quat &Quat::operator=(const qquat_s &_qq)
{
    x = _qq.x / 32767.0f;
    y = _qq.y / 32767.0f;
    z = _qq.z / 32767.0f;
    w = _qq.w / 32767.0f;
    return *this;
}

// The rotation between this one, at time 0, and to_p, at time 1, on the shortest way. Outside of 0 to 1 it is to_p, also below 0
inline void Quat::quat_slerp(Quat *to_p, float time, Quat *res_p)
{
    float to1[4];
    float omega, cosom, sinom, scale0, scale1;

    if (time < 0.0f || time > 1.0f) {
        *res_p = *to_p;
        return;
    }

    cosom = x * to_p->x + y * to_p->y + z * to_p->z + w * to_p->w;
    if (cosom < 0.0f) {
        cosom = -cosom;
        to1[0] = -to_p->x;
        to1[1] = -to_p->y;
        to1[2] = -to_p->z;
        to1[3] = -to_p->w;
    } else {
        to1[0] = to_p->x;
        to1[1] = to_p->y;
        to1[2] = to_p->z;
        to1[3] = to_p->w;
    }

    if (1.0f - cosom > 0.00001f) {
        omega = acosf(cosom);
        sinom = sinf(omega);
        scale0 = sinf((1.0f - time) * omega) / sinom;
        scale1 = sinf(time * omega) / sinom;
    } else {
        // so close together that a straight line will do
        scale0 = 1.0f - time;
        scale1 = time;
    }

    res_p->x = scale0 * x + scale1 * to1[0];
    res_p->y = scale0 * y + scale1 * to1[1];
    res_p->z = scale0 * z + scale1 * to1[2];
    res_p->w = scale0 * w + scale1 * to1[3];
}

#endif
