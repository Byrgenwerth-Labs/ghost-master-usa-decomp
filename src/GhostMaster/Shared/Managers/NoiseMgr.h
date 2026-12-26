// NoiseMgr.h -- random numbers that change smoothly, for shaking cameras and drifting particles
#ifndef NOISEMGR_H
#define NOISEMGR_H

#include "types.h"
#include "library.h"

// Each one starts at a place of its own in the noise, so that no two run alike
inline NoiseFloat::NoiseFloat()
{
    m_num_octaves = 3;
    m_freq_mult = 0.08f;
    m_seed = rand();
}

inline NoiseFloat::~NoiseFloat()
{
}

#endif
