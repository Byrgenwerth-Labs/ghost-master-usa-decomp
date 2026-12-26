// audiodec.cpp -- the sound of the films: a ring buffer of samples here, and one in the I/O processor's memory that the sound chip plays. From Sony's
// sample code; here it goes through the sound library (sound.cpp)

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

// AudioDec::state
#define AUDIODEC_INIT 0    // our name: the head of the sound isn't there yet
#define AUDIODEC_PRESET 1    // our name: the buffer of the I/O processor is being filled
#define AUDIODEC_PLAY 2    // our name
#define AUDIODEC_PAUSE 3    // our name

#define AUDIODEC_HEADER_SIZE (sizeof(SpuStreamHeader) + sizeof(SpuStreamBody))    // our name

// Registers of the sound chip, the first of its two cores
#define SPU_MASTER_VOLUME_LEFT 0x980    // our name
#define SPU_MASTER_VOLUME_RIGHT 0xA80    // our name
#define SPU_INPUT_VOLUME_LEFT 0xF80    // our name
#define SPU_INPUT_VOLUME_RIGHT 0x1080    // our name

static void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos);
static int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);
static int sendToIOP(int dst, u_char *src, int size);
static void changeMasterVolume(u_int val);
static void changeInputVolume(u_int val);

/*
================
audioDecCreate

Prepares the sound with the buffers that the caller has: buff here and iopBuff on the I/O processor. zeroBuff and iopZeroBuff are for silence, which
plays while the film stands still.
================
*/
int audioDecCreate(AudioDec *ad, u_char *buff, int buffSize, int iopBuff, int iopBuffSize, u_char *zeroBuff, int iopZeroBuff, int zeroBuffSize)
{
    ad->state = AUDIODEC_INIT;
    ad->hdrCount = 0;
    ad->data = buff;
    ad->put = 0;
    ad->count = 0;
    ad->size = buffSize;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;

    ad->iopBuffSize = iopBuffSize;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;

    ad->iopBuff = iopBuff;

    ad->iopZeroSize = zeroBuffSize;
    ad->iopZero = iopZeroBuff;
    memset(zeroBuff, 0, zeroBuffSize);
    sendToIOP(ad->iopZero, zeroBuff, zeroBuffSize);

    changeMasterVolume(0x3FFF);

    return 1;
}

/*
================
audioDecDelete

Ends the sound. The buffers are the caller's.
================
*/
int audioDecDelete(AudioDec *ad)
{
    changeMasterVolume(0);

    return 1;
}

/*
================
audioDecPause

Stops the sound and plays silence.
================
*/
void audioDecPause(AudioDec *ad)
{
    ad->state = AUDIODEC_PAUSE;

    changeInputVolume(0);

    SOUND_TransIOPToSPU(ad->iopZero, 0x4000, ad->iopZeroSize);
    SOUND_FlushIOPCommand(0);
}

/*
================
audioDecResume

Says that the sound plays again. It once set the volume and started the transfer, too, as audioDecStart does.
================
*/
void audioDecResume(AudioDec *ad)
{
    SOUND_FlushIOPCommand(0);

    ad->state = AUDIODEC_PLAY;
}

/*
================
audioDecStart

Starts the sound, as loud as the music.
================
*/
void audioDecStart(AudioDec *ad)
{
    float SoundNewMusicVolume;

    SoundNewMusicVolume = music_volume;
    SoundNewMusicVolume *= 32767.0f;

    changeInputVolume((int) SoundNewMusicVolume);

    // 3: written to the sound chip from the place in the last argument on, 0x10: again and again
    SOUND_BlockTrans(0, 0x10 | 3, ad->iopBuff, ad->iopBuffSize / 1024 * 1024, ad->iopBuff + ad->iopPausePos);

    SOUND_FlushIOPCommand(0);
    ad->state = AUDIODEC_PLAY;
}

/*
================
audioDecReset

Stops the sound, and forgets all of it.
================
*/
void audioDecReset(AudioDec *ad)
{
    audioDecPause(ad);

    ad->state = AUDIODEC_INIT;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;
}

/*
================
audioDecBeginPut

Says where there is room for sound, in two pieces. The first bytes of a film's sound are its head.
================
*/
void audioDecBeginPut(AudioDec *ad, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int len;

    if (ad->state == AUDIODEC_INIT) {
        *ptr0 = (u_char *) &ad->sshd + ad->hdrCount;
        *len0 = AUDIODEC_HEADER_SIZE - ad->hdrCount;
        *ptr1 = ad->data;
        *len1 = ad->size;
        return;
    }

    len = ad->size - ad->count;

    if (len <= ad->size - ad->put) {
        *ptr0 = ad->data + ad->put;
        *len0 = len;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = ad->data + ad->put;
        *len0 = ad->size - ad->put;
        *ptr1 = ad->data;
        *len1 = len - (ad->size - ad->put);
    }
}

/*
================
audioDecEndPut

Says how much sound was put there.
================
*/
void audioDecEndPut(AudioDec *ad, int size)
{
    if (ad->state == AUDIODEC_INIT) {
        int hdr_add = size < AUDIODEC_HEADER_SIZE - ad->hdrCount ? size : AUDIODEC_HEADER_SIZE - ad->hdrCount;

        ad->hdrCount += hdr_add;

        if (ad->hdrCount >= AUDIODEC_HEADER_SIZE) {
            ad->state = AUDIODEC_PRESET;

            printf("-------- audio information --------------------\n");
            printf("[%c%c%c%c]\n"
                   "header size:                            %d\n"
                   "type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
                   "sampling rate:                          %dHz\n"
                   "channels:                               %d\n"
                   "interleave size:                        %d\n"
                   "interleave start block address:         %d\n"
                   "interleave end block address:           %d\n",
                   ad->sshd.id[0], ad->sshd.id[1], ad->sshd.id[2], ad->sshd.id[3], ad->sshd.size, ad->sshd.type, ad->sshd.rate, ad->sshd.ch,
                   ad->sshd.interSize, ad->sshd.loopStart, ad->sshd.loopEnd);

            printf("[%c%c%c%c]\n"
                   "data size:                              %d\n",
                   ad->ssbd.id[0], ad->ssbd.id[1], ad->ssbd.id[2], ad->ssbd.id[3], ad->ssbd.size);
        }

        size -= hdr_add;
    }
    ad->put = (ad->put + size) % ad->size;
    ad->count += size;
    ad->totalBytes += size;
}

/*
================
audioDecIsPreset

Has the I/O processor enough to start?
================
*/
int audioDecIsPreset(AudioDec *ad)
{
    return ad->totalBytesSent >= ad->iopBuffSize;
}

/*
================
audioDecSendToIOP

Sends the I/O processor as much sound as it has room for, in pieces of 1024 bytes. Returns how much.
================
*/
int audioDecSendToIOP(AudioDec *ad)
{
    int pd0;
    int pd1;
    int d0;
    int d1;
    u_char *ps0;
    u_char *ps1;     // our name
    int s0;
    int s1;
    int count_sent = 0;
    int countAdj;    // our name
    int pos;         // our name
    SOUND_PCM_INFO PCMInfo;

    switch (ad->state) {
    case AUDIODEC_INIT:
        return 0;

    case AUDIODEC_PRESET:
        pd0 = ad->iopBuff + ad->totalBytesSent % ad->iopBuffSize;
        d0 = ad->iopBuffSize - ad->totalBytesSent;
        pd1 = 0;
        d1 = 0;
        break;

    case AUDIODEC_PLAY:
        SOUND_FlushIOPCommand(0);
        SOUND_GetPCMInfo(&PCMInfo);
        pos = PCMInfo.IOPCurrent - ad->iopBuff;

        iopGetArea(&pd0, &d0, &pd1, &d1, ad, pos);
        break;

    case AUDIODEC_PAUSE:
        printf("state paused..\n");
        return 0;
    }

    ps0 = ad->data + (ad->put - ad->count + ad->size) % ad->size;
    ps1 = ad->data;

    countAdj = ad->count / 1024 * 1024;

    s0 = ad->data + ad->size - ps0 < countAdj ? ad->data + ad->size - ps0 : countAdj;
    s1 = countAdj - s0;

    if (d0 + d1 >= 1024 && s0 + s1 >= 1024) {
        count_sent = sendToIOP2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);
    }

    ad->count -= count_sent;

    ad->totalBytesSent += count_sent;
    ad->iopLastPos = (ad->iopLastPos + count_sent) % ad->iopBuffSize;

    return count_sent;
}

/*
================
iopGetArea

Says where the ring buffer of the I/O processor has room, in two pieces. pos is the place that is playing.
================
*/
static void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos)
{
    int len = (pos + ad->iopBuffSize - ad->iopLastPos - 1024) % ad->iopBuffSize;
    int diff;

    diff = pos - ad->iopLastPos;

    // what plays is just behind what was sent last: no room
    if (diff >= 0 && diff < 1024) {
        *pd0 = ad->iopBuff;
        *d0 = 0;
        *pd1 = ad->iopBuff;
        *d1 = 0;
        return;
    }

    len = len / 1024 * 1024;

    if (len <= ad->iopBuffSize - ad->iopLastPos) {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = len;
        *pd1 = 0;
        *d1 = 0;
    } else {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = ad->iopBuffSize - ad->iopLastPos;
        *pd1 = ad->iopBuff;
        *d1 = len - (ad->iopBuffSize - ad->iopLastPos);
    }
}

/*
================
sendToIOP2area

Sends two pieces, one behind the other, into a space that is in two pieces as well. Returns how much there was room for.
================
*/
static int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        int diff = s0 + s1 - (d0 + d1);

        if (diff >= s1) {
            s0 -= diff - s1;
            s1 = 0;
        } else {
            s1 -= diff;
        }
    }

    if (s0 >= d0) {
        sendToIOP(pd0, ps0, d0);
        sendToIOP(pd1, ps0 + d0, s0 - d0);
        sendToIOP(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, d0 - s0);
            sendToIOP(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
        } else {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, s1);
        }
    }

    return s0 + s1;
}

/*
================
sendToIOP

Sends sound to an address of the I/O processor, and waits until it is there.
================
*/
static int sendToIOP(int dst, u_char *src, int size)
{
    sceSifDmaData transData;
    int did;

    if (size <= 0) {
        return 0;
    }

    transData.data = (u_int) src;
    transData.addr = dst;
    transData.size = size;
    transData.mode = 0;
    FlushCache(0);

    did = sceSifSetDma(&transData, 1);

    while (sceSifDmaStat(did) >= 0) {
    }

    return size;
}

/*
================
changeMasterVolume

Sets how loud everything is, on both cores of the sound chip.
================
*/
static void changeMasterVolume(u_int val)
{
    int i;

    for (i = 0; i < 2; i++) {
        SOUND_SetParam(i | SPU_MASTER_VOLUME_LEFT, val);
        SOUND_SetParam(i | SPU_MASTER_VOLUME_RIGHT, val);
    }

    SOUND_FlushIOPCommand(0);
}

/*
================
changeInputVolume

Sets how loud the film is.
================
*/
static void changeInputVolume(u_int val)
{
    SOUND_SetParam(SPU_INPUT_VOLUME_LEFT, val);
    SOUND_SetParam(SPU_INPUT_VOLUME_RIGHT, val);

    SOUND_FlushIOPCommand(0);
}
