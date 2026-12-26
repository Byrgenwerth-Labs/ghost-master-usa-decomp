// Profile.h -- how much of a frame a time is, and what the profiler has measured
#ifndef PROFILE_H
#define PROFILE_H

#include "types.h"

inline float Profile::time_to_frame(u_int time)
{
    return (float) time / m_whole_frame_time;
}

inline int Profile::get_number_of_handles()
{
    return m_number_of_profile_handles;
}

inline int Profile::get_number_of_profiles()
{
    return m_number_of_profiles;
}

inline my_profile_s &Profile::get_log_entry(int i)
{
    return m_profile_log_p[i];
}

inline void Profile::set_num_display_frames(int num)
{
    m_number_of_display_frames = num;
}

#endif
