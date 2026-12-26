// playpss.cpp -- plays a film: the pictures go through Sony's MPEG library, the sound through audiodec.cpp. From Sony's sample code

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "playpss.h"

// The first timer counts the lines of the picture
#define TIMER_COUNT_LINES 0x83    // our name: on, and counts the horizontal blanks
#define LINES_FOR_READING 500    // our name: so long a frame goes on with reading, of about 525
#define DMA_MAX_BYTES 4096    // our name: for one transfer to the image processing unit
#define DMA_START_FROM_MEMORY 0x101    // our name: for D4_CHCR

static int videoCallback(sceMpeg *mp, sceMpegCbDataStr *cbstr, void *data);
static int audioCallback(sceMpeg *mp, sceMpegCbDataStr *cbstr, void *data);
static int nodataCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data);
static int backgroundCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data);
static int errorCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data);
static int fillBuff(sceMpeg *mp, int blocking);
static void clearBackground(u_int val);

int pausecount = 0;
int pausetype = 0;

static int isStarted;
static AudioDec audioDec;
static int (*fileRead)(void *, int);
static int bgDuration;    // so many lines the library decodes before it lets the rest of the player run
static char muxBuff[32768];
static int muxBuffFullness;
static u_int *path3tag;

// The ring buffer with the pictures' data. Between Present and Future lies what is being sent to the image processing unit, up to Past what comes next
static char *demuxBuff;
static int demuxBuffSize;
static char *demuxBuffPast;
static char *demuxBuffPresent;
static char *demuxBuffFuture;

/*
================
playPss

Plays a film, which it gets with cbFileRead, until its end or until the cross is pressed. Returns false if a button ended it.
================
*/
bool playPss(int (*cbFileRead)(void *, int), playPssRsrcs *rsrcs)
{
    sceMpeg mp;
    int drawid;
    sceGsDispEnv disp;
    int button_delay;
    bool button_exit;

    button_exit = true;
    scePcStop();
    drawid = 1;

    button_delay = 0;

    sceGsResetGraph(0, 1, 2, 0);
    sceGsResetPath();
    path3tag = rsrcs->path3tag;

    sceMpegInit();

    audioDecCreate(&audioDec, rsrcs->audioBuff, rsrcs->audioBuffSize, rsrcs->iopBuff, rsrcs->iopBuffSize, rsrcs->zeroBuff, rsrcs->iopZeroBuff, 2048);

    isStarted = 0;
    clearBackground(0x80000000);

    sceMpegCreate(&mp, rsrcs->mpegBuff, rsrcs->mpegBuffSize);

    sceMpegAddStrCallback(&mp, sceMpegStrM2V, 0, (sceMpegCallback) videoCallback, NULL);
    sceMpegAddStrCallback(&mp, sceMpegStrPCM, 0, (sceMpegCallback) audioCallback, NULL);
    sceMpegAddCallback(&mp, sceMpegCbNodata, (sceMpegCallback) nodataCallback, NULL);
    sceMpegAddCallback(&mp, sceMpegCbBackground, (sceMpegCallback) backgroundCallback, NULL);
    sceMpegAddCallback(&mp, sceMpegCbError, (sceMpegCallback) errorCallback, NULL);

    muxBuffFullness = 0;

    demuxBuff = (char *) rsrcs->demuxBuff;
    demuxBuffSize = rsrcs->demuxBuffSize;
    demuxBuffPast = demuxBuff + 16;
    demuxBuffPresent = demuxBuff;
    demuxBuffFuture = demuxBuff + 16;

    fileRead = cbFileRead;

    printf("Preload start\n");
    while (fillBuff(&mp, 1)) {
    }
    printf("**** preload complete\n");

    // The screen shows the middle of the picture
    sceGsSetDefDispEnv(&disp, 0, 640, 448, 0, 0);
    disp.dispfb.DBX = (MOVIE_MAX_WIDTH - 640) / 2;
    disp.dispfb.DBY = (MOVIE_MAX_HEIGHT - 448) / 2;
    disp.dispfb.FBW = 12;
    sceGsPutDispEnv(&disp);

    while (sceGsSyncV(0) == 1) {
    }

    while (!sceMpegIsEnd(&mp) && button_exit == true) {
        *T0_MODE = TIMER_COUNT_LINES;
        *T0_COUNT = 0;

        while (sceMpegGetPicture(&mp, rsrcs->rgb32, MOVIE_MAX_MACROBLOCKS) < 0) {
            printf("sceMpegGetPicture failed\n");
            while (1) {
            }
        }

        if (mp.frameCount == 0) {
            int origin_x = (MOVIE_MAX_WIDTH - mp.width) / 2;
            int origin_y = (MOVIE_MAX_HEIGHT - mp.height) / 2;

            setLoadImageTags(path3tag, rsrcs->rgb32, origin_x, origin_y, mp.width, mp.height);
            setLoadImageTags(path3tag + MOVIE_TAGS_SIZE / 4, rsrcs->rgb32, origin_x, origin_y + MOVIE_MAX_HEIGHT, mp.width, mp.height);
            bgDuration = (int) ((float) mp.width * (float) mp.height * 0.000151f);
        }

        sceGsSyncPath(0, 0);
        loadImage(drawid == 0 ? path3tag : path3tag + MOVIE_TAGS_SIZE / 4);

        audioDecSendToIOP(&audioDec);

        if (!isStarted && audioDecIsPreset(&audioDec)) {
            audioDecStart(&audioDec);
            isStarted = 1;
        }

        // the rest of the frame is for reading
        while (*T0_COUNT < LINES_FOR_READING) {
            fillBuff(&mp, 0);
        }

        while (sceGsSyncV(0) == 1) {
        }

        // now that picture is shown, and the next one is drawn into the other half
        if (drawid) {
            disp.dispfb.FBP = 192;
            drawid = 0;
        } else {
            disp.dispfb.FBP = 0;
            drawid = 1;
        }

        sceGsPutDispEnv(&disp);

        if (button_delay > 10) {
            input_mgr.execute();

            if (input_mgr.debug_button_hit(BUTTON_CROSS)) {
                button_exit = false;
            }
        } else {
            button_delay++;
        }
    }

    clearBackground(0x80000000);
    while (sceGsSyncV(0) == 1) {
    }
    audioDecReset(&audioDec);

    sceMpegReset(&mp);

    sceMpegDelete(&mp);

    return button_exit;
}

/*
================
videoCallback

The library has found data of the pictures: puts them into the ring buffer. Returns 0 if there is no room yet.
================
*/
static int videoCallback(sceMpeg *mp, sceMpegCbDataStr *cbstr, void *data)
{
    int availSpace;
    int spill;

    availSpace = demuxBuffPresent - demuxBuffPast;
    if (availSpace < 0) {
        availSpace += demuxBuffSize;
    }
    if (availSpace == 0) {
        availSpace = demuxBuffPresent == demuxBuffFuture ? demuxBuffSize : 0;
    }

    if (cbstr->len > availSpace) {
        return 0;
    }
    spill = demuxBuffPast - demuxBuff + cbstr->len - demuxBuffSize;

    if (spill > 0) {
        memcpy((void *) (((u_int) demuxBuffPast & 0x0FFFFFFF) | 0x20000000), cbstr->data, cbstr->len - spill);
        memcpy((void *) (((u_int) demuxBuff & 0x0FFFFFFF) | 0x20000000), cbstr->data + (cbstr->len - spill), spill);
        demuxBuffPast = demuxBuff + spill;
    } else {
        memcpy((void *) (((u_int) demuxBuffPast & 0x0FFFFFFF) | 0x20000000), cbstr->data, cbstr->len);
        demuxBuffPast += cbstr->len;
    }

    return 1;
}

/*
================
audioCallback

The library has found data of the sound: hands them on. Returns 0 if there is no room yet.
================
*/
static int audioCallback(sceMpeg *mp, sceMpegCbDataStr *cbstr, void *data)
{
    u_char *pd0;
    u_char *pd1;
    int d0;
    int d1;
    int spill;

    audioDecBeginPut(&audioDec, &pd0, &d0, &pd1, &d1);

    cbstr->len -= 4;    // four bytes with the number of the stream
    cbstr->data += 4;

    if (d0 + d1 < cbstr->len) {
        return 0;
    }
    spill = cbstr->len - d0;

    if (spill > 0) {
        memcpy(pd0, cbstr->data, cbstr->len - spill);
        memcpy(pd1, cbstr->data + (cbstr->len - spill), spill);
    } else {
        memcpy(pd0, cbstr->data, cbstr->len);
    }
    audioDecEndPut(&audioDec, cbstr->len);
    return 1;
}

/*
================
nodataCallback

The image processing unit has nothing left: sends it the next piece of the ring buffer.
================
*/
static int nodataCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data)
{
    int dmaSize;
    int availData;

    demuxBuffPresent = demuxBuffFuture;
    availData = demuxBuffPast - demuxBuffPresent;
    if (availData < 0) {
        availData += demuxBuffSize;
    }

    while (availData < DMA_MAX_BYTES) {
        if (!fillBuff(mp, 1)) {
            // the rest is less than a whole number of quadwords
            printf("End of stream presumed\n");
            availData += 15;
            break;
        }

        availData = demuxBuffPast - demuxBuffFuture;
        if (availData < 0) {
            availData += demuxBuffSize;
        }
    }

    dmaSize = availData & ~15;
    if (dmaSize > DMA_MAX_BYTES) {
        dmaSize = DMA_MAX_BYTES;
    }

    if (demuxBuffPresent + dmaSize > demuxBuff + demuxBuffSize) {
        dmaSize = demuxBuff + demuxBuffSize - demuxBuffPresent;
    }

    *D4_QWC = dmaSize / 16;
    *D4_MADR = (u_int) demuxBuffPresent;
    *D4_CHCR = DMA_START_FROM_MEMORY;

    demuxBuffFuture = demuxBuffPresent + dmaSize;

    if (demuxBuffFuture >= demuxBuff + demuxBuffSize) {
        demuxBuffFuture -= demuxBuffSize;
    }

    return 1;
}

/*
================
backgroundCallback

While the image processing unit is busy, there is time for reading.
================
*/
static int backgroundCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data)
{
    int dueTime = *T0_COUNT + bgDuration;

    while (*T0_COUNT < dueTime) {
        fillBuff(mp, 0);
    }
    return 1;
}

/*
================
errorCallback

Something is wrong with the film. The game stops here.
================
*/
static int errorCallback(sceMpeg *mp, sceMpegCbData *cbstr, void *data)
{
    printf("MPEG decoding error: '%s'\n", cbstr->error.errMessage);
    while (1) {
    }
}

int old[32] = { 0 };
int cnt1 = 0;

/*
================
fillBuff

Reads a piece of the film, if the last one is used up, and lets the library take it apart. If blocking isn't 0, it waits for the piece. Returns how many
bytes the library took.
================
*/
static int fillBuff(sceMpeg *mp, int blocking)
{
    char *startPos;
    int procBytes;

    if (muxBuffFullness != 0) {
        startPos = muxBuff + sizeof(muxBuff) - muxBuffFullness;
    } else {
        do {
            muxBuffFullness = fileRead(muxBuff, sizeof(muxBuff));

            if (muxBuffFullness == 0 && !blocking) {
                return 0;
            }
        } while (muxBuffFullness == 0);
        startPos = muxBuff;
    }

    procBytes = sceMpegDemuxPss(mp, (u_char *) startPos, muxBuffFullness);
    muxBuffFullness -= procBytes;

    return procBytes;
}

/*
================
clearBackground

Fills both pictures with one colour.
================
*/
static void clearBackground(u_int val)
{
    int i;
    static unsigned int backTile[256] __attribute__((aligned(64)));
    u_int *p;

    p = (u_int *) (((u_int) backTile & 0x0FFFFFFF) | 0x20000000);
    for (i = 0; i < 256; i++) {
        p[i] = val;
    }

    setLoadImageTagsTile(path3tag, backTile, 0, 0, MOVIE_MAX_WIDTH, MOVIE_MAX_HEIGHT * 2);
    loadImage(path3tag);
    sceGsSyncPath(0, 0);
}
