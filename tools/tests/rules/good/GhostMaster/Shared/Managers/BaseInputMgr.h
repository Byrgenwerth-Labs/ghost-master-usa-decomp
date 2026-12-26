// BaseInputMgr.h -- the part of the input that is the same on every machine
#ifndef BASEINPUTMGR_H
#define BASEINPUTMGR_H

#include "types.h"

// What a client wants to hear of: input_client_handle_s::input_streams
static const ulong ISTR_NONE = 0;
static const ulong ISTR_KEYBOARD = 1;
static const ulong ISTR_MOUSE = 2;
static const ulong ISTR_JOYPAD = 4;

inline void BaseInputMgr::set_rumble(float rumble, float decay)
{
    m_rumble = rumble;
    m_rumble_decay = decay;
}

#endif
