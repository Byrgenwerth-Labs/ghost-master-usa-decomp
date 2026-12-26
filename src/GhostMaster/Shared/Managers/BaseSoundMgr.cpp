// BaseSoundMgr.cpp -- the part of the sound that is the same on every machine: playing a sound by its number. The samples from SFX_HAUNTER_VINES to
// SFX_MORTAL_MALE_CRY_1 (the ghosts and the people) were recorded with 11,000 values a second, all others with
// 16,000; a pitch of 4096 means 48,000

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "MiniFindpath.h"

/*
================
BaseSoundMgr::init

Nothing to do here; SoundMgr does it.
================
*/
bool BaseSoundMgr::init()
{
    return true;
}

/*
================
BaseSoundMgr::execute

Nothing to do here; SoundMgr does it.
================
*/
bool BaseSoundMgr::execute()
{
    return true;
}

/*
================
BaseSoundMgr::shutdown

Nothing to do here; SoundMgr does it.
================
*/
bool BaseSoundMgr::shutdown()
{
    return true;
}

/*
================
BaseSoundMgr::play_sfx

Plays a sound once, at full volume. Returns the number of its channel.
================
*/
int BaseSoundMgr::play_sfx(int id)
{
    int pitch;

    if (id < SFX_HAUNTER_VINES || id > SFX_MORTAL_MALE_CRY_1) {
        pitch = 16000 * 4096 / 48000;
    } else {
        pitch = 11000 * 4096 / 48000;
    }

    return platform_play_sfx(id, 0x3FFF, 0x3FFF, pitch, 0);
}

/*
================
BaseSoundMgr::play_sfx

Plays a sound once; vol goes from 0 to 1.
================
*/
int BaseSoundMgr::play_sfx(int id, float vol)
{
    int pitch;
    int volume;

    volume = (int) (vol * 16383.0f);

    if (id < SFX_HAUNTER_VINES || id > SFX_MORTAL_MALE_CRY_1) {
        pitch = 16000 * 4096 / 48000;
    } else {
        pitch = 11000 * 4096 / 48000;
    }

    return platform_play_sfx(id, volume, volume, pitch, 0);
}

/*
================
BaseSoundMgr::play_sfx

Plays a sound once or, with loop, until it is stopped.
================
*/
int BaseSoundMgr::play_sfx(int id, float vol, bool loop)
{
    int pitch;
    int volume;

    volume = (int) (vol * 16383.0f);

    if (id < SFX_HAUNTER_VINES || id > SFX_MORTAL_MALE_CRY_1) {
        pitch = 16000 * 4096 / 48000;
    } else {
        pitch = 11000 * 4096 / 48000;
    }

    return platform_play_sfx(id, volume, volume, pitch, loop);
}

/*
================
BaseSoundMgr::play_sfx

Plays a sound at a place in the world.
================
*/
int BaseSoundMgr::play_sfx(int id, float vol, bool loop, Vec4 pos)
{
    int pitch;

    if (id < SFX_HAUNTER_VINES || id > SFX_MORTAL_MALE_CRY_1) {
        pitch = 16000 * 4096 / 48000;
    } else {
        pitch = 11000 * 4096 / 48000;
    }

    return platform_play_sfx3d(id, (int) (vol * 65535.0f), pitch, loop, pos);
}

/*
================
BaseSoundMgr::play_sfx

Plays a sound faster or slower; Hz is added to the number of values a second.
================
*/
int BaseSoundMgr::play_sfx(int id, float vol, int Hz, bool loop)
{
    int pitch;
    int volume;

    volume = (int) (vol * 16383.0f);

    if (id < SFX_HAUNTER_VINES || id > SFX_MORTAL_MALE_CRY_1) {
        pitch = (Hz + 16000) * 4096 / 48000;
    } else {
        pitch = (Hz + 11000) * 4096 / 48000;
    }

    return platform_play_sfx(id, volume, volume, pitch, loop);
}

/*
================
BaseSoundMgr::play_sfx

The same at a place in the world.
================
*/
int BaseSoundMgr::play_sfx(int id, float vol, int Hz, bool loop, Vec4 pos)
{
    int pitch;

    if (id < SFX_HAUNTER_VINES || id > SFX_MORTAL_MALE_CRY_1) {
        pitch = (Hz + 16000) * 4096 / 48000;
    } else {
        pitch = (Hz + 11000) * 4096 / 48000;
    }

    return platform_play_sfx3d(id, (int) (vol * 65535.0f), pitch, loop, pos);
}

/*
================
BaseSoundMgr::get_pan

Returns how far left or right of the camera's view something is: -1 to 1, 0 in front of it and behind it.
================
*/
float BaseSoundMgr::get_pan(Vec4 pos, Vec4 cam_pos, Vec4 cam_dir)
{
    Vec4 pos_to_cam_dir;
    float angle;

    pos_to_cam_dir = cam_pos - pos;
    pos_to_cam_dir.normalize();
    pos_to_cam_dir.y = 0.0f;

    angle = cam_dir.signed_xz_angle_between(pos_to_cam_dir);
    return sinf(angle);
}
