// SoundMgr.cpp -- the sound of the PS2: music in two streams from the disc, speech in a third one, and samples in the sound chip's memory. The channels
// 0 and 1 are the music's, 2 is the speech's, and the samples take what is free

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"
#include "game.h"
#include "AppTimer.h"
#include "FileMgr.h"
#include "List.h"
#include "MiniFindpath.h"
#include "Panel.h"
#include "SoundMgr.h"

lbool allow_streaming = 1;
int bank_id = 2;
int num_samples = 0;
lbool SoundEnabled = 1;
int speech_stream = -1;
int left_stream = -1;
int right_stream = -1;
float speech_volume = 0.75f;
float music_volume = 0.5f;
lbool fade_music = 0;
float fade_music_dec = 0.0f;
float fade_music_volume = 0.0f;
float sfx_volume = 0.75f;
lbool pause_speech = 0;

/*
================
SoundMgr::init

Starts the sound's server.
================
*/
bool SoundMgr::init()
{
    if (!SoundEnabled) {
        return true;
    }

    if (!init_multistream()) {
        return false;
    }

    m_last_check = 0;

    if (!BaseSoundMgr::init()) {
        return false;
    }

    m_send_cam_matrix = 0;

    m_first_time_3d = 0;

    m_music_stream_name_p[0] = 0;

    return true;
}

/*
================
SoundMgr::execute

Once a frame: goes on with fading, asks the server what it is doing and sends it what has collected; every third frame also the camera, for the
sounds in the world. When the speech has ended, the text in the panel goes, too.
================
*/
bool SoundMgr::execute()
{
    if (!SoundEnabled) {
        return true;
    }

    m_send_cam_matrix++;

    if (m_send_cam_matrix > 2) {
        m_send_cam_matrix = 0;
        SOUND_UploadCameraData();
    }

    fade_volumes();

    SOUND_GetStatus(SOUND_GetLoadRequest(), 0);

    SOUND_HandleCDErrors();

    FlushIOPCommand(1);

    if (!BaseSoundMgr::execute()) {
        return false;
    }
    if (g_panel_p) {
        if (game.get_level_number() != LEVEL_MASTERCLASS && game.get_level_number() != LEVEL_GHOULROOM) {
            if (has_speech_finished() && g_panel_p->done_pause_after_speech_finished()) {
                g_panel_p->set_box_text(NULL);
                g_panel_p->set_error_text(NULL);
            }
        }
    }

    return true;
}

/*
================
SoundMgr::shutdown

Nothing to do; the server goes on.
================
*/
bool SoundMgr::shutdown()
{
    if (!BaseSoundMgr::shutdown()) {
        return false;
    }

    return true;
}

/*
================
SoundMgr::fade_music_out

Lets the music become silent within time seconds, and then starts new_music_name_p, if it isn't NULL. With a time of 0 it starts at once.
================
*/
void SoundMgr::fade_music_out(float time, char *new_music_name_p)
{
    if (time > 0.0f) {
        fade_music = 1;

        fade_music_volume = music_volume;
        fade_music_dec = music_volume / time;
        if (new_music_name_p) {
            strcpy(new_music_name, new_music_name_p);
        } else {
            new_music_name[0] = 0;
        }
    } else {
        if (new_music_name_p) {
            fade_music = 0;
            play_music_stream(new_music_name_p, true);
            new_music_name[0] = 0;
        }
    }
}

/*
================
SoundMgr::music_fading

Is the music just becoming silent?
================
*/
lbool SoundMgr::music_fading()
{
    return fade_music;
}

/*
================
SoundMgr::stop_fade_volumes

Leaves the music as loud as it is now.
================
*/
void SoundMgr::stop_fade_volumes()
{
    fade_music = 0;
    new_music_name[0] = 0;
}

/*
================
SoundMgr::fade_volumes

Once a frame: makes the music a little quieter, until it is silent and the next one starts or none.
================
*/
void SoundMgr::fade_volumes()
{
    if (fade_music) {
        float adj;

        if (left_stream == -1 && right_stream == -1) {
            printf("Error: Can't fade: left_stream: %d right_stream: %d\n", left_stream, right_stream);
            fade_music = 0;
            new_music_name[0] = 0;
            return;
        }

        adj = fade_music_dec * app_timer.get_frametime_passed_in_seconds();
        fade_music_volume -= adj;

        if (fade_music_volume > 0.0f) {
            set_fading_volume(fade_music_volume);
        } else {
            fade_music_volume = 0.0f;
            fade_music_dec = 0.0f;
            fade_music = 0;
            if (new_music_name[0]) {
                play_music_stream(new_music_name, true);
                new_music_name[0] = 0;
            } else {
                stop_music_stream(0);
            }
        }
    }
}

/*
================
SoundMgr::set_fading_volume

Sets how loud the music is, from 0 to 1.
================
*/
void SoundMgr::set_fading_volume(float vol)
{
    int fade_vol = (int) (vol * 16383.0f);

    SOUND_SetChannelVolume(0, fade_vol, fade_vol);
    SOUND_SetChannelVolume(1, fade_vol, fade_vol);
}

/*
================
SoundMgr::init_multistream

Starts the sound's server with a stack for the thread that hears from it, and gives each of its four streams 64 KB of the sound chip's memory.
The samples come behind them, at 0x45010.
================
*/
bool SoundMgr::init_multistream()
{
    int iStackAddr;

    iStackAddr = (int) dbg_malloc(64, 0x8000, 377, __FILE__, "SoundStack");

    if (SOUND_InitIOP() < 0) {
        return false;
    }

    SOUND_InitSPU();

    SOUND_InitCD(2);

    SOUND_InitStreamData(0, 8, 0);
    SOUND_FlushIOPCommand(0);

    ChangeThreadPriority(GetThreadId(), 10);
    SOUND_InitFastLoad(8, iStackAddr, 0x8000);
    SOUND_FlushIOPCommand(0);

    SOUND_SetFastLoadMode(1);
    SOUND_SetFastLoadMode(2);
    SOUND_InitWaitUpdate();
    SOUND_FlushIOPCommand(0);

    SOUND_SetMaxStreamLimit(4);

    FlushIOPCommand(0);

    for (int i = 0; i < 4; i++) {
        SOUND_AllocateStreamBuffer(i, 0x5010 + i * 0x10000, 0x10000);
    }

    SOUND_SetSPUWriteAddress(0x45010);

    FlushIOPCommand(0);

    return true;
}

/*
================
SoundMgr::set_music_volume

Sets how loud the music is, from 0 to 1.
================
*/
void SoundMgr::set_music_volume(float volume_0_1)
{
    set_fading_volume(volume_0_1);
}

/*
================
SoundMgr::play_speech_stream

Stops the speech and starts another one. Returns the number of its stream, or -1.
================
*/
int SoundMgr::play_speech_stream(const char *filename_p, bool looping)
{
    stop_speech_stream(0);

    return play_stream(filename_p, "PS2SOUND\\SPEECH\\", looping);
}

/*
================
SoundMgr::has_speech_finished

Is nobody speaking?
================
*/
lbool SoundMgr::has_speech_finished()
{
    return has_channel_finished(speech_stream);
}

/*
================
SoundMgr::has_channel_finished

Is this channel of the sound chip silent?
================
*/
lbool SoundMgr::has_channel_finished(int channel)
{
    return SOUND_SPUKeyStatus[channel] == 0;
}

/*
================
SoundMgr::play_stream

Starts a stream of speech from the archive. Returns its number, or -1 if there is no such file.
================
*/
int SoundMgr::play_stream(const char *filename_p, char *dir_p, bool looping)
{
    u_short volume;
    char filename[256];
    nob_file_s *nob_file_p;

    pause_speech = 0;
    if (!allow_streaming) {
        return -1;
    }

    volume = (int) (speech_volume * 16383.0f);

    sprintf(filename, "%s%s%s", dir_p, filename_p, ".MSV");

    nob_file_p = find_nob_file_in_fat(main_nob_p, filename);

    if (!nob_file_p) {
        printf("Missing Stream '%s'!\n", filename);
        return -1;
    }

    const u_int lsn = file_mgr.get_lsn(main_nob_p->file_manage_handle) + nob_file_p->sector;    // our name

    speech_id = SOUND_SetFileInfo(-1, lsn, nob_file_p->size_in_bytes, 1, 48);

    speech_stream = SOUND_PlayStream(speech_id, SOUND_ANY_STREAM, 2, volume, volume, SOUND_HzToSPU(24000), looping ? 0 : 1, 0, 0);

    FlushIOPCommand(0);

    return speech_stream;
}

/*
================
SoundMgr::pause_speech_stream

Stops the speech and the music where they are or, if they are stopped, lets them go on.
================
*/
void SoundMgr::pause_speech_stream()
{
    if (speech_stream != -1) {
        if (!pause_speech) {
            SOUND_PauseSPUChannels(left_stream, left_stream);
            SOUND_PauseSPUChannels(right_stream, right_stream);
            SOUND_PauseSPUChannels(speech_stream, speech_stream);
        } else {
            SOUND_ResumeSPUChannels(left_stream, left_stream);
            SOUND_ResumeSPUChannels(right_stream, right_stream);
            SOUND_ResumeSPUChannels(speech_stream, speech_stream);
        }

        pause_speech ^= 1;
    }
}

/*
================
SoundMgr::stop_speech_stream

Stops the speech; with blocking the server hears of it at once.
================
*/
void SoundMgr::stop_speech_stream(lbool blocking)
{
    if (speech_stream != -1) {
        SOUND_StopStream(speech_stream);
        SOUND_FreeFileID(speech_id);
        speech_stream = -1;
    }

    if (blocking) {
        FlushIOPCommand(0);
    }
}

/*
================
SoundMgr::stop_music_stream

Stops the music; with blocking the server hears of it at once.
================
*/
void SoundMgr::stop_music_stream(lbool blocking)
{
    if (left_stream != -1) {
        SOUND_StopStream(left_stream);
        SOUND_FreeFileID(left_id);
        left_stream = -1;
    }

    if (right_stream != -1) {
        SOUND_StopStream(right_stream);
        SOUND_FreeFileID(right_id);
        right_stream = -1;
    }

    if (blocking) {
        FlushIOPCommand(0);
    }
}

/*
================
SoundMgr::stop_all_sound

Stops speech, music and samples.
================
*/
void SoundMgr::stop_all_sound(lbool blocking)
{
    stop_speech_stream(blocking);
    stop_music_stream(blocking);

    platform_stop_all_sfx(blocking);
}

/*
================
SoundMgr::platform_stop_all_sfx

Stops all samples.
================
*/
void SoundMgr::platform_stop_all_sfx(lbool blocking)
{
    for (int i = 3; i < 48; i++) {
        SOUND_StopSound(i);

        if (blocking) {
            FlushIOPCommand(0);
        }
    }
}

/*
================
SoundMgr::platform_stop_looped_sfx

Stops the sample on this channel.
================
*/
void SoundMgr::platform_stop_looped_sfx(int channel)
{
    SOUND_StopSound(channel);
}

/*
================
SoundMgr::play_music_stream

Stops the music and starts another one.
================
*/
int SoundMgr::play_music_stream(const char *filename_p, bool looping)
{
    strcpy(m_music_stream_name_p, filename_p);

    return play_stereo_stream(filename_p, "PS2SOUND\\MUSIC\\", looping);
}

/*
================
SoundMgr::get_music_stream_name

Returns which music is playing, or NULL.
================
*/
char *SoundMgr::get_music_stream_name()
{
    if (left_stream != -1 && right_stream != -1) {
        return m_music_stream_name_p;
    }

    return NULL;
}

/*
================
SoundMgr::play_stereo_stream

Starts two streams, one for each ear, at the same moment: a file with -L and one with -R from the archive. Returns 0 if streams aren't allowed.
================
*/
int SoundMgr::play_stereo_stream(const char *filename_p, char *dir_p, bool looping)
{
    int volume;
    char songname[128];               // never used
    char filename_left[128];
    char filename_right[128];
    char psx2_filename_left[128];     // never used
    char psx2_filename_right[128];    // never used
    nob_file_s *nob_file_p;

    if (!allow_streaming) {
        return 0;
    }

    volume = (int) (music_volume * 16383.0f);
    pause_speech = 0;
    stop_music_stream(1);

    sprintf(filename_left, "%s%s-L%s", dir_p, filename_p, ".MSV");
    sprintf(filename_right, "%s%s-R%s", dir_p, filename_p, ".MSV");

    nob_file_p = find_nob_file_in_fat(main_nob_p, filename_left);
    left_id = SOUND_SetFileInfo(-1, file_mgr.get_lsn(main_nob_p->file_manage_handle) + nob_file_p->sector, nob_file_p->size_in_bytes, 1, 48);

    nob_file_p = find_nob_file_in_fat(main_nob_p, filename_right);
    right_id = SOUND_SetFileInfo(-1, file_mgr.get_lsn(main_nob_p->file_manage_handle) + nob_file_p->sector, nob_file_p->size_in_bytes, 1, 48);

    left_stream = SOUND_PlayStream(left_id, SOUND_ANY_STREAM, 0, volume, 0, 0, looping ? 0 : 1, 0, 0);
    right_stream = SOUND_PlayStream(right_id, SOUND_ANY_STREAM, 1, 0, volume, 0, looping ? 0 : 1, 0, 0);
    SOUND_CheckAndStartStereo(left_stream, right_stream, SOUND_HzToSPU(24000));
    FlushIOPCommand(0);

    return 1;
}

/*
================
SoundMgr::platform_play_sfx

Plays a sample, once or again and again. Returns its channel.
================
*/
int SoundMgr::platform_play_sfx(int id, int voll, int volr, int pitch, int loop_flag)
{
    int spu_channel;
    char sound_name[128];    // never used

    spu_channel = SOUND_FindFreeSPUChannel(0, 47);

    voll = (int) (voll * sfx_volume);
    volr = (int) (volr * sfx_volume);

    if (loop_flag) {
        SOUND_PlaySFXLoop(id, spu_channel, voll, volr, pitch, 0, 32, 0);
    } else {
        SOUND_PlaySFX(id, spu_channel, voll, volr, pitch, 0, 32);
    }

    return spu_channel;
}

/*
================
SoundMgr::platform_play_sfx3d

Plays a sample at a place in the world, always once. Returns its channel.
================
*/
int SoundMgr::platform_play_sfx3d(int id, int vol, int pitch, int loop_flag, Vec4 &pos)
{
    int spu_channel;
    char sound_name[128];    // never used

    spu_channel = SOUND_FindFreeSPUChannel(0, 47);

    if (!m_first_time_3d) {
        m_first_time_3d = 1;
        SOUND_UploadCameraData();
    }

    vol = (int) (vol * sfx_volume);
    SOUND_PlaySFX3D(id, spu_channel, vol, pitch, 0, 32, pos);

    return spu_channel;
}

/*
================
SoundMgr::load_sfx_bank

Loads a bank of samples: the .MSH file says where each one is, and the .MSB file has the samples themselves. BUG: there is no return.
================
*/
int SoundMgr::load_sfx_bank(const char *filename_p)
{
    char filename[256];    // never used

    if (!load_sfx_bank_header(filename_p)) {
        SHUT_DOWN_WITH(843, "Can't load '%s' header file (%s%s)!", filename_p, filename_p, ".MSH")
    }

    if (!load_sfx_bank_data(filename_p)) {
        SHUT_DOWN_WITH(847, "Can't load '%s' body file (%s%s)!", filename_p, filename_p, ".MSB")
    }
}

unsigned int s_pitch[256];
unsigned int s_sizes[256];
unsigned int s_offset[256];
char *mih_data_p;
mih_header_s *mih_header_p;
int speech_id;
int left_id;
int right_id;
char new_music_name[32];

/*
================
Display_MSH_HeaderInfo

Keeps size, place and pitch of each sample of a bank, and sends the server what has collected each time. It once printed them, says its name.
================
*/
void Display_MSH_HeaderInfo(u_int HeaderInfo)
{
    SOUND_MSH_INFO buf;
    SOUND_MSH_INFO *buffer;
    int i;

    buffer = &buf;
    SOUND_GetMSHInfo(HeaderInfo, buffer, 0);

    for (i = 0; i < buffer->NumberOfSamples; i++) {
        SOUND_GetMSHInfo(HeaderInfo, buffer, i);

        s_sizes[i] = buffer->Size;
        s_offset[i] = buffer->Offset;
        s_pitch[i] = SOUND_HzToSPU(buffer->Pitch);

        FlushIOPCommand(0);
    }
}

/*
================
SoundMgr::load_sfx_bank_header

Reads the .MSH file of a bank and tells the server where each sample is going to be. Returns whether the file is there; its memory stays taken.
================
*/
bool SoundMgr::load_sfx_bank_header(const char *data_header_p)
{
    char filename[256];
    char *buffer_p;
    int i;

    buffer_p = (char *) dbg_malloc(0, 8192, 917, __FILE__, "load_sfx_bank_header");
    mih_data_p = buffer_p;
    mih_header_p = (mih_header_s *) (buffer_p + 12);

    sprintf(filename, "%s%s%s", "PS2SOUND\\EFFECTS\\", data_header_p, ".MSH");

    if (file_mgr.load_file_pre_alloc(filename, buffer_p) <= 0) {
        return false;
    }
    Display_MSH_HeaderInfo((u_int) buffer_p);

    num_samples = SOUND_GetMSHSampleCount((u_int) buffer_p);

    ((u_int *) mih_data_p)[2] += 6;    // the number of samples

    SOUND_AllocateSpotFXMemory(num_samples + 6);

    for (i = 0; i < num_samples; i++) {
        SOUND_PatchMSH(i, i, (u_int) buffer_p, 0x45010);
        FlushIOPCommand(0);
    }

    FlushIOPCommand(0);

    return true;
}

/*
================
SoundMgr::load_sfx_bank_data

Lets the server load the .MSB file of a bank into the sound chip's memory, and waits for it.
================
*/
bool SoundMgr::load_sfx_bank_data(const char *data_name_p)
{
    char filename[256];
    int load_id;
    int load_stream;

    sprintf(filename, "%s%s%s", "PS2SOUND\\EFFECTS\\", data_name_p, ".MSB");

    load_id = SOUND_CreateFileInfo(-1, file_mgr.get_psx2_filename(filename, NULL), 0);

    printf("Loading MSB %s...\n", data_name_p);

    load_stream = SOUND_LoadFile(SOUND_DEST_SPU, SOUND_ANY_STREAM, load_id, 0x45010);

    FlushIOPCommand(0);

    SOUND_WaitForFileToLoad(load_stream, 0);

    SOUND_FreeFileID(load_id);

    FlushIOPCommand(0);

    return true;
}

/*
================
SoundMgr::free_sfx_bank

Lets the server forget the bank.
================
*/
void SoundMgr::free_sfx_bank()
{
    if (num_samples) {
        SOUND_FreeAllSpotFXIDs();
        SOUND_FreeSpotFXMemory();
    }
}

SoundMgr sound_mgr;
