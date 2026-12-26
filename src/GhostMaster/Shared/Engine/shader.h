// shader.h -- how the texture of a mesh lies on it: moved, turned and stretched
#ifndef SHADER_H
#define SHADER_H

#include "types.h"

inline void LayerInfo::make_id()
{
    m_matrix[1] = m_matrix[2] = m_tx = m_ty = 0.0f;
    m_matrix[0] = m_matrix[3] = 1.0f;
}

inline void LayerInfo::translate(float x, float y)
{
    m_tx += x;
    m_ty += y;
}

inline void LayerInfo::rotate(float degrees)
{
    float c = cosf(degrees * 3.14159265f / 180.0f);
    float s = sinf(degrees * 3.14159265f / 180.0f);

    m_matrix[0] *= c;
    m_matrix[1] *= -s;
    m_matrix[2] *= s;
    m_matrix[3] *= c;
}

inline void LayerInfo::scale(float x, float y)
{
    m_matrix[0] *= x;
    m_matrix[3] *= y;
}

inline void LayerInfo::set_alpha(float alpha)
{
    m_alpha = alpha;
}

inline void LayerInfo::set_intensity(float intensity)
{
    m_intensity = intensity;
}

#endif
