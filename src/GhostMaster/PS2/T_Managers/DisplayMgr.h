// DisplayMgr.h -- the pictures in the graphics chip's memory. Addresses there are counted in pages of 8 KB
#ifndef DISPLAYMGR_H
#define DISPLAYMGR_H

#include "types.h"
#include "BaseDisplayMgr.h"

inline display_mode_e DisplayMgr::get_display_mode() const
{
    return m_display_mode;
}

// The first byte behind the pictures: from here on the memory is free for textures
inline int DisplayMgr::get_base_vram_address() const
{
    return m_display_bytes;
}

inline int DisplayMgr::get_which_buffer()
{
    return m_whichbuffer;
}

inline u_int DisplayMgr::get_buffer_gs_base_pointer(int which)
{
    return which ? m_pAAbuff->dispFBP0 : m_pAAbuff->dispFBP1;
}

inline u_int DisplayMgr::get_front_buffer_gs_base_pointer()
{
    return m_whichbuffer ? m_pAAbuff->dispFBP1 : m_pAAbuff->dispFBP0;
}

inline u_int DisplayMgr::get_back_buffer_gs_base_pointer()
{
    return m_whichbuffer ? m_pAAbuff->dispFBP0 : m_pAAbuff->dispFBP1;
}

inline u_int DisplayMgr::get_z_buffer_gs_base_pointer()
{
    return m_pAAbuff->zFBP;
}

inline float DisplayMgr::get_scale_x()
{
    return m_scale_x;
}

inline float DisplayMgr::get_scale_y()
{
    return m_scale_y;
}

#endif
