// Profile.cpp -- measures how long the parts of a frame take, and shows it as bars and as text

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Profile.h"

Profile profiler(64, 256);

/*
================
Profile::Profile

Sets the limits for profile handles and entries, clears the timing state, and picks the default position and size of the bar on screen.
================
*/
Profile::Profile(int max_profile_handles, int max_profiles)
{
    m_whole_frame_time = 0;

    m_frame_time = 0;
    m_peak_frame_time = 0;
    m_frame_count = 0.0f;

    m_max_profile_handles = max_profile_handles;
    m_max_profiles = max_profiles;

    m_number_of_profiles = 0;

    m_profile_log_p = NULL;
    m_profile_handles_p = NULL;

    m_profiling_now = false;
    m_number_of_profile_handles = 0;

    m_number_of_display_frames = 3;
    m_display_total_width = 600.0f;
    m_display_total_height = 16.0f;
    m_bar_x = 20.0f;
    m_bar_y = 378.0f;
}

/*
================
Profile::~Profile

Frees the profile log and handle tables.
================
*/
Profile::~Profile()
{
    dbg_free(m_profile_log_p);
    dbg_free(m_profile_handles_p);
}

/*
================
Profile::init

Allocates the profile tables, starts timer 0, measures the length of one vertical blank to calibrate frame times, and begins the first frame.
================
*/
void Profile::init()
{
    global_new_name_p = "Profiler";

    m_profile_log_p = (my_profile_s *) dbg_malloc(0, m_max_profiles * sizeof(my_profile_s), 135, __FILE__, "m_profile_log_p");
    m_profile_handles_p = (my_prof_handle_s *) dbg_malloc(0, m_max_profile_handles * sizeof(my_prof_handle_s), 136, __FILE__, "m_profile_handles_p");

    global_new_name_p = NULL;

    m_t0_mode.CLKS = 2;    // a tick is 256 of the bus clock
    m_t0_mode.GATE = 0;
    m_t0_mode.GATS = 0;
    m_t0_mode.GATM = 0;
    m_t0_mode.ZRET = 0;
    m_t0_mode.CUE = 1;     // count
    m_t0_mode.CMPE = 0;
    m_t0_mode.OVFE = 0;
    m_t0_mode.EQUF = 0;
    m_t0_mode.OVFF = 0;
    *(tT_MODE *) T0_MODE = m_t0_mode;

    sceGsSyncV(0);
    *T0_COUNT = 0;
    sceGsSyncV(0);
    m_whole_frame_time = *T0_COUNT;

    reset_max_times();

    frame_profile_start();
}

/*
================
Profile::sample

Returns the ticks of timer 0 since the frame began.
================
*/
u_int Profile::sample()
{
    return *T0_COUNT;
}

/*
================
Profile::sample

Returns the ticks of timer 0 since time, an earlier sample.
================
*/
u_int Profile::sample(u_int time)
{
    return *T0_COUNT - time;
}

/*
================
Profile::frame_profile_end

Closes any open section, converts the frame's tick count into frames, and updates the peak frame time,
resetting it every 64 frames without a new peak.
================
*/
void Profile::frame_profile_end()
{
    static int peak_counter = 0;

    if (m_profiling_now) {
        end_profile();
    }

    m_frame_time = *T0_COUNT;
    m_frame_count = (float) m_frame_time / m_whole_frame_time;

    if (m_frame_time > m_peak_frame_time) {
        m_peak_frame_time = m_frame_time;
        peak_counter = 1;
    } else {
        if ((peak_counter & 0x3F) == 0) {
            m_peak_frame_time = m_frame_time;
        }
        peak_counter++;
    }
}

/*
================
Profile::frame_profile_start

Resets timer 0 and clears the counters for a new frame's profile entries.
================
*/
void Profile::frame_profile_start()
{
    m_profiling_now = false;
    m_number_of_profiles = 0;
    *T0_COUNT = 0;
    m_number_of_profile_handles = 0;
}

/*
================
Profile::end_profile

Finishes the section currently being timed, storing its elapsed timer ticks in the frame log if there is room.
================
*/
void Profile::end_profile()
{
    if (m_number_of_profiles < m_max_profiles) {
        m_profile_log_p[m_number_of_profiles].time = *T0_COUNT - m_profile_log_p[m_number_of_profiles++].timestamp;
    }

    m_profiling_now = false;
}

/*
================
Profile::new_profile

Registers a named group for subsequent profile entries if there is room in the handle table.
================
*/
void Profile::new_profile(char *name_p)
{
    if (m_number_of_profile_handles < m_max_profile_handles) {
        m_profile_handles_p[m_number_of_profile_handles].name_p = name_p;
        m_number_of_profile_handles++;
    }
}

/*
================
Profile::start_profile

Begins timing a named section under the most recently registered group, finishing any section still running.
================
*/
void Profile::start_profile(char *name_p)
{
    if (m_profiling_now) {
        end_profile();
    }

    m_profiling_now = true;

    strcpy(m_profile_log_p[m_number_of_profiles].name, name_p);
    m_profile_log_p[m_number_of_profiles].handle = m_number_of_profile_handles ? m_number_of_profile_handles - 1 : 0;

    m_profile_log_p[m_number_of_profiles].timestamp = *T0_COUNT;
}

/*
================
Profile::change_last_profile_name

Renames the section currently being timed. Does nothing if no section is active.
================
*/
void Profile::change_last_profile_name(char *name_p)
{
    if (m_profiling_now) {
        strcpy(m_profile_log_p[m_number_of_profiles].name, name_p);
    }
}

/*
================
Profile::reset_max_times

Clears the peak recorded time for each group up to the current log count.
================
*/
void Profile::reset_max_times()
{
    for (long i = 0; i < m_number_of_profiles; i++) {
        m_profile_handles_p[i].max_prof.time = 0;
    }
}

/*
================
Profile::display

Draws a bar with one tick for each display frame, the time of the last frame, the peak, and one block for each section that was timed under the
given handle; with display_text also a list of these sections, of which the highlighted one flashes.
================
*/
void Profile::display(u_int handle, int display_text, int highlight_index)
{
    int i;
    u_char pc1;
    u_char pc2;
    u_char pc3;
    float x;
    float y;
    float y2;
    float inc;
    u_char col = 32;
    float z;
    int count = 0;
    float total;
    float time;
    char arse[512];
    int num = 1;
    int tog;
    int current_colours[2] = { DBG_WHITE, DBG_GREEN };
    int current_selected[4] = { DBG_WHITE, DBG_RED, DBG_GREEN, DBG_RED };
    static float pass = 0.0f;
    int hight_light_tog = ((int) pass >> 4) & 1;

    pass += m_frame_count < 1.0f ? 1.0f : m_frame_count;

    int first = -1;

    for (i = 0; i < m_number_of_profiles; i++) {
        if (m_profile_log_p[i].handle == handle) {
            if (first == -1) {
                first = i;
            }
            count++;
        }
    }

    if (display_text) {
        dbg_text_set_colour(DBG_GREEN);
        dbg_printf("Frame Count %0.2f\n", m_frame_count);
        dbg_printf("\n");

        if (count) {
            tog = 0;
            dbg_text_set_colour(DBG_WHITE);
            dbg_printf("      >> %s <<\n", m_profile_handles_p[handle].name_p);

            total = 0.0f;

            for (i = 0; i < m_number_of_profiles; i++) {
                if (m_profile_log_p[i].handle == handle) {
                    if (i - first == highlight_index) {
                        dbg_text_set_colour(current_selected[hight_light_tog | (tog << 1)]);
                    } else {
                        dbg_text_set_colour(current_colours[tog]);
                    }

                    memset(arse, ' ', sizeof(arse));
                    sprintf(arse, "  %d. %s", num++, m_profile_log_p[i].name);
                    arse[strlen(arse)] = ' ';

                    time = (float) m_profile_log_p[i].time / m_whole_frame_time;
                    total += time;
                    sprintf(&arse[35], "%0.2f - %d\n", time, m_profile_log_p[i].time);
                    dbg_printf(arse);

                    tog ^= 1;

                    if (m_profile_log_p[i].time > m_profile_handles_p[handle].max_prof.time) {
                        m_profile_handles_p[handle].max_prof = m_profile_log_p[i];
                    }
                }
            }

            dbg_text_set_colour(DBG_WHITE);

            if (num != 1) {
                memset(arse, ' ', sizeof(arse));
                sprintf(&arse[35], "-----------\n");
                dbg_printf(arse);

                memset(arse, ' ', sizeof(arse));
                sprintf(&arse[35], "%0.2f Frames\n", total);
                dbg_printf(arse);
            }

            memset(arse, ' ', sizeof(arse));
            sprintf(arse, "\nMax  %s", m_profile_handles_p[handle].max_prof.name);
            arse[strlen(arse)] = ' ';

            time = (float) m_profile_handles_p[handle].max_prof.time / m_whole_frame_time;
            sprintf(&arse[35], "%0.2f - %d\n", time, m_profile_handles_p[handle].max_prof.time);
            dbg_printf(arse);
        }
    }

    u_char f1;
    u_char f2;
    u_char f3;

    if ((int) pass & 0x10) {
        f1 = 16;
        f2 = 16;
        f3 = 16;
    } else {
        f1 = 255;
        f2 = 0;
        f3 = 0;
    }

    // one tick for each display frame
    x = m_bar_x;
    y = m_bar_y;
    inc = m_display_total_width / m_number_of_display_frames;
    y -= 4.0f;
    y2 = m_number_of_profiles ? y + m_display_total_height + 8.0f + 1.0f : y + m_display_total_height * 0.5f + 8.0f - 1.0f;

    for (i = 0; i < m_number_of_display_frames; i++) {
        Vec4 pos(x, y, 0.04f, 0.0f);

        draw_screen_space_rectangle(pos, inc, y2 - y + 1.0f, col, col, col, false, 128);
        col ^= 15;
        x += inc;
    }

    // the time of the last frame, and the peak
    x = m_bar_x;
    y = m_bar_y;
    z = 0.03f;

    Vec4 pos;
    pos = Vec4(x, y, z, 0.0f);
    draw_screen_space_rectangle(pos, (float) m_frame_time / m_whole_frame_time * (m_display_total_width / m_number_of_display_frames),
        m_display_total_height * 0.5f, 128, 0, 255, false, 128);

    pos.z = 0.02f;
    pos.x += (float) m_peak_frame_time / m_whole_frame_time * (m_display_total_width / m_number_of_display_frames) - 2.0f;
    pos.y -= 2.0f;
    draw_screen_space_rectangle(pos, 2.0f, m_display_total_height * 0.5f + 4.0f, 64, 255, 64, false, 128);

    pc1 = 224;
    pc2 = 224;
    pc3 = 224;

    if (count) {
        z = 0.03f;
        y += m_display_total_height * 0.5f + 1.0f;

        for (i = 0; i < m_number_of_profiles; i++) {
            if (m_profile_log_p[i].handle == handle) {
                x = m_bar_x + (float) m_profile_log_p[i].timestamp / m_whole_frame_time * (m_display_total_width / m_number_of_display_frames);
                inc = (float) m_profile_log_p[i].time / m_whole_frame_time * (m_display_total_width / m_number_of_display_frames);
                pos = Vec4(x, y, z, 0.0f);

                if (display_text && i - first == highlight_index) {
                    draw_screen_space_rectangle(pos, inc, m_display_total_height * 0.5f, f1, f2, f3, false, 128);
                } else {
                    draw_screen_space_rectangle(pos, inc, m_display_total_height * 0.5f, pc1, pc2, pc3, false, 128);
                }

                pc1 ^= 0xDF;
                pc2 ^= 0xDF;
                pc3 ^= 0xDF;
            }
        }
    }
}
