// CutSceneCamera.h -- the camera of the scenes in between
#ifndef CUTSCENECAMERA_H
#define CUTSCENECAMERA_H

#include "types.h"
#include "names.h"
#include "BaseCamera.h"
#include "Target.h"

inline void CutsceneCamera::set_lookat(Target &new_at)
{
    m_lookat = new_at;
}

inline void CutsceneCamera::set_from(Target &new_from)
{
    m_from = new_from;
}

inline Target &CutsceneCamera::get_lookat()
{
    return m_lookat;
}

inline void CutsceneCamera::set_csc_flags(int flags)
{
    m_cut_flags |= flags;
}

inline void CutsceneCamera::set_die_timer(float frames)
{
    m_cut_timer = frames;
    set_csc_flags(CSC_TIMED);
}

inline void CutsceneCamera::set_floor(int new_floor)
{
    m_floor = new_floor;
}

inline void CutsceneCamera::set_fade_time(float fade_time)
{
    m_fade_time = fade_time;
}

inline float CutsceneCamera::get_fade_time()
{
    return m_fade_time;
}

inline void CutsceneCamera::set_magic_timing_tweaker(float time_tweak)
{
    m_magic_timing_tweaker = time_tweak;
}

inline lbool CutsceneCamera::is_mortal_exit_camera()
{
    return m_cut_flags & CSC_MORTAL_EXIT;
}

#endif
