// BaseDisplayMgr.h -- the size of the screen
#ifndef BASEDISPLAYMGR_H
#define BASEDISPLAYMGR_H

#include "types.h"

inline int BaseDisplayMgr::get_width() const
{
    return m_width;
}

inline int BaseDisplayMgr::get_height() const
{
    return m_height;
}

inline int BaseDisplayMgr::get_centre_x() const
{
    return m_screen_centre_x;
}

inline int BaseDisplayMgr::get_centre_y() const
{
    return m_screen_centre_y;
}

inline float BaseDisplayMgr::get_aspect_ratio() const
{
    return m_aspect_ratio;
}

inline void BaseDisplayMgr::show_console(bool show_console)
{
    m_show_console = show_console;
}

#endif
