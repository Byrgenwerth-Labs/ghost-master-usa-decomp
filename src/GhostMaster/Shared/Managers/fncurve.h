// fncurve.h -- a curve through up to 16 nodes: how a value of a particle system changes over a time
#ifndef FNCURVE_H
#define FNCURVE_H

#include "types.h"
#include "functions.h"
#include "Vector.h"

// The value at a time. t runs from 0 to 1, as the x of the nodes does. A curve that is repeated every m_loop_freq goes by real_t instead, the time in frames,
// and is read backwards
inline float FnCurve::Query(float real_t, float t)
{
    slong i;
    slong integer_t;

    if (m_type == fncurve_max_value) {
        return m_max;
    }

    if (m_type == fncurve_rnd_value) {
        return get_frandom_number(m_min, m_max);
    }

    if (m_type == fncurve_linear) {
        if (m_loop_freq > 0.0f) {
            real_t = real_t / m_loop_freq;
            integer_t = (slong) real_t;
            real_t -= integer_t;
            t = 1.0f - real_t;
        }

        for (i = 1; i < m_num_nodes; i++) {
            if (t < m_nodes[i].x) {
                float t_between_points = m_nodes[i].x - m_nodes[i - 1].x;
                float t_from_first_point = t - m_nodes[i - 1].x;
                float weight = t_from_first_point / t_between_points;

                return m_min + (m_max - m_min) * (m_nodes[i - 1].y + (m_nodes[i].y - m_nodes[i - 1].y) * weight);
            }
        }
        return 0.0f;
    }
    return 0.0f;
}

inline fncurve_type_e FnCurve::get_type()
{
    return m_type;
}

inline float FnCurve::get_loop_freq()
{
    return m_loop_freq;
}

inline float FnCurve::get_min()
{
    return m_min;
}

inline float FnCurve::get_max()
{
    return m_max;
}

inline void FnCurve::set_min(float min)
{
    m_min = min;
}

inline void FnCurve::set_max(float max)
{
    m_max = max;
}

#endif
