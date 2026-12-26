// TrackCam.h -- a camera that follows somebody, can swing round behind them and keeps out of the walls
#ifndef TRACKCAM_H
#define TRACKCAM_H

#include "types.h"
#include "BaseCamera.h"

inline void TrackCamera::render()
{
}

inline obj_handle TrackCamera::get_entity_looking_at()
{
    return m_entity_handle;
}

#endif
