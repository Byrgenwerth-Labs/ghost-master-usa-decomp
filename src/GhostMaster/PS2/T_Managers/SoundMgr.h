// SoundMgr.h -- the sound of the PS2, and the numbers that the sound's server on the I/O processor (sound.cpp) understands
#ifndef SOUNDMGR_H
#define SOUNDMGR_H

#include "types.h"

// Where SOUND_LoadFile puts a file
#define SOUND_DEST_IOP 125    // our name: the I/O processor's memory
#define SOUND_DEST_EE 126    // our name: the main memory
#define SOUND_DEST_SPU 127    // our name: the sound chip's memory
// Instead of the number of a stream: any that is free
#define SOUND_ANY_STREAM 128    // our name
#define SOUND_ANY_STREAM_TYPE_1 129    // our name: with 1 in SOUND_StreamType
#define SOUND_ANY_STREAM_TYPE_0 130    // our name: with 0 in SOUND_StreamType

inline lbool SoundMgr::has_sfx_channel_finished(int channel)
{
    return has_channel_finished(channel);
}

#endif
