#ifndef LIBMPEG_H
#define LIBMPEG_H

/* Public layouts from the game's include/types.h. */
typedef struct {
    unsigned int d4madr, d4tadr, d4qwc, d4chcr;
    unsigned int d3madr, d3qwc, d3chcr;
    unsigned int ipubp, ipuctrl;
} sceIpuDmaEnv;

typedef struct {
    unsigned char y[256], cb[64], cr[64];
} sceIpuRAW8;

typedef struct {
    unsigned int pix[256];
} sceIpuRGB32;

typedef struct {
    int width, height, frameCount;
    long pts, dts;
    unsigned long flags;
    long pts2nd, dts2nd;
    unsigned long flags2nd;
    void *sys;
} sceMpeg;

typedef enum {
    sceMpegCbError, sceMpegCbNodata, sceMpegCbStopDMA, sceMpegCbRestartDMA,
    sceMpegCbBackground, sceMpegCbTimeStamp, sceMpegCbStr
} sceMpegCbType;

typedef struct {
    sceMpegCbType type;
    char *errMessage;
} sceMpegCbDataError;
typedef struct {
    sceMpegCbType type;
    long pts, dts;
} sceMpegCbDataTimeStamp;
typedef struct {
    sceMpegCbType type;
    unsigned char *header, *data;
    unsigned int len;
    long pts, dts;
} sceMpegCbDataStr;
typedef union {
    sceMpegCbType type;
    sceMpegCbDataError error;
    sceMpegCbDataTimeStamp ts;
    sceMpegCbDataStr str;
} sceMpegCbData;

void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);

/* Our names for private decoder types and fields. Unknown ranges are
 * delimited by the references in init.c, defhandler.c and csc.c. */
typedef struct {
    int (*func)();
    void *arg;
    void *gp;
} MpegCallbackSlot;

/* _RefImageInit writes both dimensions and their macroblock counts.
 * _initSeq sets up nine such descriptors at intervals of 0x68. */
typedef struct {
    sceIpuRAW8 *data;
    int width, height;
    int mb_width, mb_height;
    unsigned char unknown14[0x68 - 0x14];
} MpegRefImage;

typedef struct {
    unsigned char unknown0[12];
    MpegCallbackSlot callbacks[7];
    unsigned char unknown60[8];
    sceIpuDmaEnv env;
    unsigned char unknown8c[0xf0 - 0x8c];
    sceIpuRGB32 *rgb;
    unsigned char unknownf4[8];
    int mbcount;
    unsigned char unknown100[0x114 - 0x100];
    sceIpuRAW8 *ref_buffers[3];
    unsigned char unknown120[0x13c - 0x120];
    int horizontal_size, vertical_size;
    int mb_width, mb_height;
    int bit_rate, vbv_buffer_size;
    int progressive_sequence, chroma_format, matrix_coefficients;
    int display_horizontal_size, display_vertical_size;
    unsigned char unknown168[0x200 - 0x168];
    MpegRefImage images[9];
    unsigned char unknown5a8[0x858 - 0x5a8];
    int load_intra_quantiser_matrix, load_non_intra_quantiser_matrix;
    int mpeg2;
    unsigned char unknown864[12];
    sceMpeg *mp;
} MpegDecoder;

/* Our names for the two DMA handler records. */
typedef struct {
    int completed, error, blocks;
    unsigned int next;
    int transfers;
} CscOutput;
typedef struct {
    unsigned int remaining, next;
} CscInput;

int _dispatchMpegCallback(sceMpeg *mp, sceMpegCbData *cb);
void _waitIpuIdle(MpegDecoder *dec);
void _sendIpuCommand(MpegDecoder *dec, unsigned int cmd);
void _ipuSetMPEG1(int enable);
unsigned int _nextBit(MpegDecoder *dec, int count);
void _Error(MpegDecoder *dec, const char *message);

#define IPU_CMD  (*(unsigned int *)0x10002000)
#define IPU_CTRL (*(int *)0x10002010)
#define D3_CHCR  (*(int *)0x1000b000)
#define D3_MADR  (*(unsigned int *)0x1000b010)
#define D3_QWC   (*(unsigned int *)0x1000b020)
#define D4_CHCR  (*(int *)0x1000b400)
#define D4_MADR  (*(unsigned int *)0x1000b410)
#define D4_QWC   (*(unsigned int *)0x1000b420)
#define D_STAT   (*(unsigned int *)0x1000e010)
#define DMA_ADDR(p) ((unsigned int)(p) & 0x0fffffff)
#define DMA_START 0x100
#define DMA_TO_IPU (DMA_START | 1)
#define IPU_BCLR 0

#endif
