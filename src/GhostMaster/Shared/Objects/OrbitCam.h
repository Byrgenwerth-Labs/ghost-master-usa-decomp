// OrbitCam.h -- a camera that circles around a point
#ifndef ORBITCAM_H
#define ORBITCAM_H

#include "types.h"
#include "BaseCamera.h"

inline OrbitCamera::OrbitCamera() : m_yrot(0.0f), m_xrot(0.0f), m_distance(100.0f), m_focal_point(0.0f, 0.0f, 0.0f)
{
}

inline OrbitCamera::~OrbitCamera()
{
}

#endif
