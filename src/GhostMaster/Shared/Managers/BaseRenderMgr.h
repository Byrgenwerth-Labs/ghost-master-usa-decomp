// BaseRenderMgr.h -- the lists of what is drawn in a frame. Fog and a view that stands still were never built in: their questions have fixed answers
#ifndef BASERENDERMGR_H
#define BASERENDERMGR_H

#include "types.h"

inline lbool BaseRenderMgr::fog_clip_enabled()
{
    return 0;
}

inline float BaseRenderMgr::get_fog_end()
{
    return 1000000.0f;
}

inline lbool BaseRenderMgr::frustum_view_is_locked()
{
    return 0;
}

inline void BaseRenderMgr::inc_background_poly_count(int num)
{
    m_num_background_tris_rendered += num;
}

#endif
