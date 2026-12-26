// AppTimer.h -- how much time the last frame took
#ifndef APPTIMER_H
#define APPTIMER_H

#include "types.h"

inline int AppTimer::get_num_gameloops()
{
    return m_num_gameloops;
}

inline float AppTimer::get_frames_passed()
{
    return m_frames_passed;
}

inline float AppTimer::get_frametime_passed_in_seconds()
{
    return m_frames_passed_in_seconds;
}

inline float AppTimer::get_total_time()
{
    return m_total_time;
}

#endif
