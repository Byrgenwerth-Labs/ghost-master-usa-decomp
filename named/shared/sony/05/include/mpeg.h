#ifndef EE_MPEG_H
#define EE_MPEG_H

#include "kernel.h"

/* Public types from the game's types.h. */
typedef struct {
    int width, height, frameCount;
    long pts, dts;
    u_long flags;
    long pts2nd, dts2nd;
    u_long flags2nd;
    void *sys;
} sceMpeg;

typedef int (*sceMpegCallback)();
typedef enum {
    sceMpegCbError, sceMpegCbNodata, sceMpegCbStopDMA, sceMpegCbRestartDMA,
    sceMpegCbBackground, sceMpegCbTimeStamp, sceMpegCbStr
} sceMpegCbType;

typedef struct {
    sceMpegCbType type;
    char *errMessage;
} sceMpegCbDataError;

enum { TOP_FIELD = 1, BOTTOM_FIELD = 2, FRAME_PICTURE = 3 };
enum { I_TYPE = 1, P_TYPE = 2, B_TYPE = 3 };
enum { PTM_PENDING = 1, PTM_READY = 2, OUTPUT_DONE = 2 };
enum { FLAG_STRUCTURE = 3, FLAG_REPEAT = 5, FLAG_TOP_FIRST = 6,
       FLAG_PROGRESSIVE = 7, FLAG_PROGRESSIVE_SEQ = 8 };
#define MB_BYTES 384U
#define MB_PIXELS 256
#define DMA_ALIGNMENT 64
#define ERROR_LENGTH 256
#define SETIQ_INTRA 0x50000000
#define SETIQ_NON_INTRA 0x58000000
#define PHYSICAL(p) ((u_int)(p) & 0x0fffffff)
#define UNCACHED(p) ((u_char *)(PHYSICAL(p) | UNCACHED_SEG))

/* Private type and field names below are ours. Unidentified regions are
   left opaque. Offsets follow the EE decoder and its callers. */
typedef struct {
    sceMpegCallback func;
    void *data, *gp;
} MpegCallbackSlot;

typedef struct {
    u_char *base;
    int size;
    u_char *next, *dynamic;
} MpegAllocator;

typedef struct {
    u_char *data;
    int width, height, mbWidth, mbHeight;
    long pts, dts;
    int valid;
    int pictureType, pictureStructure;
    int progressiveSequence, progressiveFrame, topFieldFirst, repeatFirstField;
    int centerX[3], centerY[3];
    int displayWidth, displayHeight;
} RefImage;                  /* 0x68 */

typedef struct {
    RefImage *forward, *backward, *current, *aux;
} RefSet;

typedef struct {
    u_char *scratch, *work;
    u_char *forward[4], *backward[4];
    u_char motionData[0x12c - 0x28]; /* guess */
    int count;
    u_char unknown[0x10];
} MpegDmaBuffer;             /* 0x140 */

typedef struct {
    u_long tag, data;
} MpegDmaTag;

typedef struct {
    int decodeState, outputEnabled, outputState;
    MpegCallbackSlot callbacks[7];
    u_char streamState[0x8c - 0x60];
    int useDefaultGap;
    long ptsGap;
    int lastPts;
    long showCount;
    int rounding;
    int decodeMode[3];
    int referenceCounts[2];  /* guess */
    int unknownC0, outputFrame, convertColor;
    int centerX[3], centerY[3];
    int displayWidth, displayHeight, codingFlags;
    u_char *output;          /* 0xf0 */
    int outWidth, outHeight, outBlocks;
    int forceBrokenLink;
    long ptm;
    int ptmState;
    u_char *buffers[3];
    MpegAllocator allocator;
    int frameNumber, slice, secondField;
    int width, height, mbWidth, mbHeight;
    int bitRate, vbvSize;
    int progressiveSequence, chromaFormat, matrixCoefficients;
    int displayHorizontalSize, displayVerticalSize;
    int pictureType;        /* 0x168 */
    int fullPelForward, forwardFCode, fullPelBackward, backwardFCode;
    int fCode[2][2];
    int pictureStructure;   /* 0x18c */
    int topFieldFirst, framePredFrameDct, concealmentMotionVectors;
    int repeatFirstField, progressiveFrame;
    int frameCenterX[3], frameCenterY[3];
    int closedGop, brokenLink, temporalIndex, unknown1C8, unknown1CC;
    RefSet frame, top, bottom;
    RefImage frames[3], topFields[3], bottomFields[3];
    MpegDmaBuffer dma[2];   /* 0x5a8 */
    int dmaIndex, unknown82C, firstPicture, unknown834, hasOutput;
    long pts, dts;
    u_char unknown850[8];
    int loadIntra, loadNonIntra, mpeg2;
    int temporalBase, maxTemporalIndex, newGop;
    sceMpeg *mp;            /* 0x870 */
    u_char unknown874[0xc];
    u_char ipuTags[0x800];  /* guess at capacity, aligned at runtime */
} MpegSys;                   /* prefix only */

extern u_char _defIQM[64], _defNIQM[64];
int sprintf(char *buf, const char *fmt, ...);
void _ipuSetMPEG1(int on);
int sceIpuSync(int mode, int timeout);
void _waitIpuIdle(MpegSys *sys);
void _sendIpuCommand(MpegSys *sys, u_int command);
void _setDefaultQM(MpegSys *sys, u_int command, u_char *matrix);
void _alalcFree(MpegAllocator *allocator);
void *_alalcAlloc(MpegSys *sys, MpegAllocator *allocator, u_int bytes, int align);
void _dispatchMpegCallback(sceMpeg *mp, sceMpegCbDataError *error);
void _sendDataToIPU(MpegSys *sys, u_char *data, int bytes);
void _Error(MpegSys *sys, char *message);
void _initSeq(sceMpeg *mp);
u_int _nextBit(MpegSys *sys, int bits);
void _flushBuf(MpegSys *sys, int bits);
void _extensionAndUserData(MpegSys *sys);
int _pictureData0(MpegSys *sys);
void _csc_storeRefImage(MpegSys *sys, RefImage *image);
void _dispRefImage(MpegSys *sys, RefImage *image, int frame);
void _dispRefImageField(MpegSys *sys, RefImage *top, RefImage *bottom, int frame);

/* Load one matrix from the bitstream, waiting on both sides of SETIQ. */
#define LOAD_QM(sys, command) {      \
    _waitIpuIdle(sys);               \
    _sendIpuCommand(sys, command);   \
    _waitIpuIdle(sys);               \
}

#endif
