// FollowCam.h -- a camera that follows somebody at a distance
#ifndef FOLLOWCAM_H
#define FOLLOWCAM_H

#include "types.h"
#include "BaseCamera.h"

inline void FollowCamera::render()
{
}

inline obj_handle FollowCamera::get_entity_looking_at()
{
    return m_entity_handle;
}

#endif
