// VideoPlayer.cpp -- plays a film from the disc: gets the memory for it, and tidies up behind it

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "DisplayMgr.h"
#include "playpss.h"

// The memory for a film, in bytes
#define MPEG_BUFF_SIZE (MOVIE_MAX_WIDTH * MOVIE_MAX_HEIGHT * 9 / 2 + 10240)    // our name: what sceMpegCreate needs: three pictures with half the colours
#define DEMUX_BUFF_SIZE 0x30000    // our name
#define AUDIO_BUFF_SIZE 0xC000    // our name
#define IOP_BUFF_SIZE 0x6000    // our name
#define ZERO_BUFF_SIZE 2048    // our name

char *VERSION = "1.0";
int movie_just_finished = 0;

/*
================
play_movie

Plays the film of this name from the folder Movies. Returns false if a button ended it, or if there is no such film.
================
*/
bool play_movie(const char *realname, bool IsLetterBox)
{
    char all_name[256];
    playPssRsrcs rsrcs;
    bool button_exit;

    sceGsSyncV(0);

    SOUND_CloseStreamBuffer(0);
    SOUND_InitWaitUpdate();
    SOUND_FlushIOPCommand(0);

    rsrcs.mpegBuff = (u_char *) dbg_malloc(64, MPEG_BUFF_SIZE, 63, __FILE__, "MpegBuff");
    rsrcs.mpegBuffSize = MPEG_BUFF_SIZE;

    rsrcs.rgb32 = (sceIpuRGB32 *) memalign(64, MOVIE_MAX_MACROBLOCKS * sizeof(sceIpuRGB32));

    rsrcs.path3tag = (u_int *) dbg_malloc(64, MOVIE_TAGS_SIZE * 2, 69, __FILE__, "MpegPath3");

    rsrcs.demuxBuff = dbg_malloc(64, DEMUX_BUFF_SIZE, 71, __FILE__, "MpegDeMux");
    rsrcs.demuxBuffSize = DEMUX_BUFF_SIZE;

    rsrcs.audioBuff = (u_char *) dbg_malloc(64, AUDIO_BUFF_SIZE, 74, __FILE__, "MpegAudio");
    rsrcs.audioBuffSize = AUDIO_BUFF_SIZE;

    rsrcs.iopBuff = iopalloc(IOP_BUFF_SIZE, "audio buffer");
    rsrcs.iopBuffSize = IOP_BUFF_SIZE;

    rsrcs.zeroBuff = (u_char *) dbg_malloc(64, ZERO_BUFF_SIZE, 80, __FILE__, "MpegZero");
    rsrcs.iopZeroBuff = iopalloc(ZERO_BUFF_SIZE, "zero buffer");

    sprintf(all_name, "cdrom0:\\Movies\\%s_N.pss;1", realname);

    while (!strFileOpen(all_name)) {
        printf("Can't open file %s\n", all_name);
        return false;
    }

    button_exit = playPss(strFileRead, &rsrcs);

    strFileClose();

    dbg_free(rsrcs.mpegBuff);
    dbg_free(rsrcs.rgb32);
    dbg_free(rsrcs.path3tag);
    dbg_free(rsrcs.demuxBuff);
    dbg_free(rsrcs.audioBuff);
    sceSifFreeIopHeap((void *) rsrcs.iopBuff);
    dbg_free(rsrcs.zeroBuff);
    sceSifFreeIopHeap((void *) rsrcs.iopZeroBuff);

    SOUND_AllocateStreamBuffer(0, 0x5010, 0x10000);
    SOUND_FlushIOPCommand(0);

    sceGsSyncV(0);

    display_mgr.swap_buffers(1);

    reset_display();

    display_mgr.swap_buffers(1);
    display_mgr.swap_buffers(1);

    movie_just_finished = 2;

    init_loading_icon();

    return button_exit;
}

/*
================
iopalloc

Gets memory of the I/O processor. If there is none, the game stops here.
================
*/
int iopalloc(unsigned int size, char *desc)
{
    void *ret;

    ret = sceSifAllocIopHeap(size);
    if (!ret) {
        printf("Cannot allocate %d bytes of IOP memory for %s\n", size, desc);
        while (1) {
        }
    }

    printf("Allocated %7d bytes of IOP memory for %s\n", size, desc);
    return (int) ret;
}

char *commandname;
