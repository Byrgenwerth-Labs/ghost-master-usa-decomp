// SimCam.h -- the camera that the player moves over the level
#ifndef SIMCAM_H
#define SIMCAM_H

#include "types.h"
#include "BaseCamera.h"

// tutorial_controler_flags: the directions of the two sticks
static const ulong TUTORIAL_RIGHT_X = 1;
static const ulong TUTORIAL_RIGHT_Y = 2;
static const ulong TUTORIAL_LEFT_X = 4;
static const ulong TUTORIAL_LEFT_Y = 8;
static const ulong TUTORIAL_ALL_ANALOGUE = 15;

inline void SimCamera::render()
{
}

inline void BobCamera::render()
{
}

#endif
