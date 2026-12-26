// RenderMgr.h -- the two buffers with the packets for the graphics
#ifndef RENDERMGR_H
#define RENDERMGR_H

#include "types.h"

inline int RenderMgr::get_fill_buffer() const
{
    return m_fill_buffer;
}

inline QWdata *RenderMgr::get_current_buffer() const
{
    return m_dma_buffer[m_fill_buffer];
}

inline int RenderMgr::get_dma_qwc() const
{
    return m_dma_buf_qwc;
}

inline Vif1_packet &RenderMgr::get_vif1_dma()
{
    return m_vif1_dma[m_fill_buffer];
}

inline void RenderMgr::swap_vif_buffers()
{
    m_fill_buffer ^= 1;
}

inline void RenderMgr::start_vif()
{
    get_vif1_dma().start_packet((ulong *) m_dma_buffer[m_fill_buffer], m_dma_buf_qwc);
    m_dma_p = m_dma_buffer[m_fill_buffer];
}

inline void RenderMgr::end_vif()
{
    get_vif1_dma().end_packet();
}

inline void RenderMgr::send_vif()
{
    get_vif1_dma().send_packet_vif1(0);
    swap_vif_buffers();
}

inline lbool RenderMgr::drawing_enabled()
{
    return m_draw_enabled;
}

inline void RenderMgr::disable_drawing()
{
    m_draw_enabled = 0;
}

inline void RenderMgr::enable_drawing()
{
    m_draw_enabled = 1;
}

#endif
