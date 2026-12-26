// AppTimer.cpp -- the game's clock: how long the last frame took, measured with one of the processor's timers

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Profile.h"

/*
================
AppTimer::AppTimer

Starts with one whole frame of a sixtieth of a second, and lets timer 1 count the lines of the picture.
================
*/
AppTimer::AppTimer()
{
    m_num_gameloops = 0;
    m_fps = 60.0f;
    m_framerate = 1.0f / m_fps;
    m_frames_passed = 1.0f;
    m_frames_passed_in_seconds = m_framerate;
    m_total_time = 0.0f;
    m_scale = 1.0f;

    m_t1_mode.CLKS = 2;    // a tick is 256 of the bus clock
    m_t1_mode.GATE = 0;
    m_t1_mode.GATS = 0;
    m_t1_mode.GATM = 0;
    m_t1_mode.ZRET = 0;
    m_t1_mode.CUE = 1;     // count
    m_t1_mode.CMPE = 0;
    m_t1_mode.OVFE = 0;
    m_t1_mode.EQUF = 0;
    m_t1_mode.OVFF = 0;
    *(tT_MODE *) T1_MODE = m_t1_mode;

    *T1_COUNT = 0;
}

/*
================
AppTimer::reset_frametime

Pretends that the last frame took exactly one frame, for example after loading.
================
*/
void AppTimer::reset_frametime()
{
    m_frames_passed = 1.0f;
    m_frames_passed_in_seconds = m_framerate;
}

/*
================
AppTimer::execute

Once a frame: reads the time since the last call and turns it into frames and seconds. Three frames are the most, so that nothing jumps too far.
================
*/
void AppTimer::execute()
{
    u_int actual_time_passed;

    actual_time_passed = *T1_COUNT;
    *T1_COUNT = 0;

    m_frames_passed = profiler.time_to_frame(actual_time_passed);

    if (m_frames_passed > 3.0f) {
        m_frames_passed = 3.0f;
    }
    m_frames_passed *= m_scale;

    m_frames_passed_in_seconds = m_frames_passed * m_framerate;

    m_total_time += m_frames_passed_in_seconds;

    m_num_gameloops++;
}

AppTimer app_timer;
