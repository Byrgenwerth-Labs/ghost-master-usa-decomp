// FlyByCamera.h -- a camera that flies along a path and turns to points of interest on its way
#ifndef FLYBYCAMERA_H
#define FLYBYCAMERA_H

#include "types.h"
#include "BaseCamera.h"

inline void FlyByCamera::render()
{
}

inline void FlyByCamera::bail_out()
{
    m_input_data_p = NULL;
}

#endif
