// Panel.h -- the bar with the ghosts and the clock at the bottom of the screen, and its text box.
#ifndef PANEL_H
#define PANEL_H

#include "types.h"

// How long done_pause_after_speech_finished waits, in seconds
inline void Panel::set_box_text_pause(float duration)
{
    m_box_text_pause_duration = duration;
}

inline char *Panel::get_box_text()
{
    return m_box_text_p;
}

inline char *Panel::get_error_text()
{
    return m_error_text_p;
}

inline void Panel::set_error_text(char *box_text_p)
{
    m_error_text_p = box_text_p;
}

#endif
