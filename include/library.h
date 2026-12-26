// The functions of the libraries that the game calls. Their files have no records, so the parameters are from general knowledge; written by hand.
// memset, fopen, fread, fseek, ftell and fclose aren't here: the game has its own (Replacement.cpp), as C++ functions, and functions.h declares them
#ifndef LIBRARY_H
#define LIBRARY_H

#include "types.h"

#define RAND_MAX 0x7FFFFFFF

// ctype.h: these names and macros are the C library's own
extern "C" const char _ctype_[257];
#define _L 2
#define _N 4
#define isdigit(c) ((_ctype_ + 1)[(unsigned) (c)] & _N)
#define islower(c) ((_ctype_ + 1)[(unsigned) (c)] & _L)
#define toupper(c) __extension__ ({ int __x = (c); islower(__x) ? (__x - 'a' + 'A') : __x; })

extern "C" {
// C library
int atexit(void (*function)());
double atof(const char *s);
int atoi(const char *s);
void exit(int status);
int fprintf(FILE *file, const char *format, ...);
void free(void *p);
int fscanf(FILE *file, const char *format, ...);
size_t fwrite(const void *data, size_t size, size_t n, FILE *file);
char *index(const char *s, int c);
struct mallinfo mallinfo();
void *malloc(unsigned int size);
void *memalign(unsigned int alignment, unsigned int size);
int memcmp(const void *a, const void *b, unsigned int n);
int printf(const char *format, ...);
void qsort(void *base, unsigned int n, unsigned int size, int (*compare)(const void *, const void *));
int rand();
void *realloc(void *p, unsigned int size);
void scePrintf(const char *format, ...);
int sprintf(char *buf, const char *format, ...);
void srand(unsigned int seed);
int sscanf(const char *str, const char *format, ...);
int strcasecmp(const char *a, const char *b);
char *strcat(char *dst, const char *src);
char *strchr(const char *s, int c);
int strcmp(const char *a, const char *b);
char *strcpy(char *dst, const char *src);
unsigned int strlen(const char *s);
int strncmp(const char *a, const char *b, unsigned int n);
char *strncpy(char *dst, const char *src, unsigned int n);
char *strrchr(const char *s, int c);
char *strstr(const char *s, const char *find);
char *strupr(char *a);
int vsprintf(char *str, const char *format, va_list ap);

// Mathematics
double acos(double x);
float acosf(float x);
double asin(double x);
float asinf(float x);
double atan(double x);
double atan2(double y, double x);
float atan2f(float y, float x);
float atanf(float x);
double ceil(double x);
double cos(double x);
float cosf(float x);
double exp(double x);
float expf(float x);
float fabsf(float x);
double floor(double x);
double fmod(double x, double y);
double log(double x);
float logf(float x);
double pow(double x, double y);
double sin(double x);
float sinf(float x);
double sqrt(double x);
float sqrtf(float x);
float tanf(float x);

// Kernel, caches and threads
int ChangeThreadPriority(int id, int priority);
int CreateThread(ThreadParam *param);
int DeleteThread(int id);
void FlushCache(int operation);
int GetThreadId();
void InvalidDCache(void *from, void *to);
int StartThread(int id, void *arg);
int TerminateThread(int id);

// The connection to the I/O processor
void *sceSifAllocIopHeap(unsigned int size);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize, sceSifEndFunc end, void *end_param);
int sceSifCheckStatRpc(sceSifRpcData *cd);
int sceSifDmaStat(unsigned int id);
int sceSifFreeIopHeap(void *addr);
int sceSifInitIopHeap();
void sceSifInitRpc(unsigned int mode);
int sceSifLoadModule(const char *name, int args, const char *argp);
int sceSifRebootIop(const char *image);
void sceSifRegisterRpc(sceSifServeData *server, unsigned int id, sceSifRpcFunc func, void *buf, sceSifRpcFunc cfunc, void *cbuf, sceSifQueueData *queue);
sceSifServeData *sceSifRemoveRpc(sceSifServeData *server, sceSifQueueData *queue);
void sceSifRpcLoop(sceSifQueueData *queue);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
void sceSifSetRpcQueue(sceSifQueueData *queue, int thread);
int sceSifSyncIop();

// DVD, files and memory card
int sceCdDiskReady(int mode);
int sceCdGetError();
int sceCdInit(int mode);
int sceCdMmode(int media);
int sceCdRead(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdSearchFile(sceCdlFILE *file, const char *name);
int sceCdSync(int mode);
int sceClose(int fd);
int sceFsReset();
int sceLseek(int fd, int offset, int where);
int sceMcClose(int fd);
int sceMcDelete(int port, int slot, const char *name);
int sceMcFormat(int port, int slot);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcInit();
int sceMcMkdir(int port, int slot, const char *name);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcRead(int fd, void *buf, int size);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcWrite(int fd, const void *buf, int size);
int sceOpen(const char *name, int flags, ...);
int scePcStop();
void sceScfGetGMTfromRTC(sceCdCLOCK *clock);
int sceScfGetLanguage();
int sceScfGetSummerTime();
int sceScfGetTimeZone();
int sceWrite(int fd, const void *buf, int size);

// Pads
int scePadEnd();
int scePadEnterPressMode(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadGetState(int port, int slot);
int scePadInfoAct(int port, int slot, int actno, int term);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadInfoPressMode(int port, int slot);
int scePadInit(int mode);
int scePadPortClose(int port, int slot);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadSetActAlign(int port, int slot, const unsigned char *data);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
int scePadSetMainMode(int port, int slot, int offs, int lock);

// Graphics: GS, GIF, DMA, vector units
int sceDevVif0Reset();
int sceDevVif1Reset();
int sceDevVu0Reset();
int sceDevVu1Reset();
sceDmaChan *sceDmaGetChan(int id);
int sceDmaReset(int mode);
void sceDmaSendN(sceDmaChan *d, void *addr, int size);
int sceDmaSync(sceDmaChan *d, int mode, int timeout);
void sceGifPkAddGsData(sceGifPacket *packet, unsigned long data);
void sceGifPkCloseGifTag(sceGifPacket *packet);
void sceGifPkInit(sceGifPacket *packet, u_long128 *base);
void sceGifPkOpenGifTag(sceGifPacket *packet, u_long128 giftag);
void sceGifPkReset(sceGifPacket *packet);
unsigned int sceGifPkSize(sceGifPacket *packet);
void sceGifPkTerminate(sceGifPacket *packet);
int sceGsExecLoadImage(sceGsLoadImage *lp, u_long128 *srcaddr);
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr);
int sceGsPutDispEnv(sceGsDispEnv *disp);
int sceGsPutDrawEnv(sceGifTag *giftag);
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsResetPath();
int sceGsSetDefClear(sceGsClear *cp, short ztest, short x, short y, short w, short h, unsigned char r, unsigned char g, unsigned char b, unsigned char a, unsigned int z);
void sceGsSetDefDBuff(sceGsDBuff *dp, short psm, short w, short h, short ztest, short zpsm, short clear);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w, short h);
int sceGsSetDefStoreImage(sceGsStoreImage *sp, short sbp, short sbw, short spsm, short x, short y, short w, short h);
int sceGsSetDefTexEnv(sceGsTexEnv *tex, int flush, short tbp0, short tbw, short psm, short w, short h, short tfx, short cbp, short cpsm, short cld, short filter);
int sceGsSetHalfOffset(sceGsDrawEnv1 *draw, short centerx, short centery, short halfoff);
int sceGsSwapDBuff(sceGsDBuff *dp, int id);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGsSyncV(int mode);
int (*sceGsSyncVCallback(int (*function)(int)))(int);
void sceVu0ApplyMatrix(sceVu0FVECTOR v0, sceVu0FMATRIX m, sceVu0FVECTOR v1);
void sceVu0CameraMatrix(sceVu0FMATRIX m, sceVu0FVECTOR p, sceVu0FVECTOR zd, sceVu0FVECTOR yd);
void sceVu0MulMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FMATRIX m2);
void sceVu0RotMatrixX(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float rx);
void sceVu0RotMatrixY(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float ry);
void sceVu0RotTransPers(sceVu0IVECTOR v0, sceVu0FMATRIX m, sceVu0FVECTOR v1, int mode);
void sceVu0UnitMatrix(sceVu0FMATRIX m);
void sceVu0ViewScreenMatrix(sceVu0FMATRIX m, float scrz, float ax, float ay, float cx, float cy, float zmin, float zmax, float nearz, float farz);

// Films
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch, sceMpegCallback callback, void *anyData);
int sceMpegCreate(sceMpeg *mp, unsigned char *work, int size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegDemuxPss(sceMpeg *mp, u_char *pss, int size);
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount);
int sceMpegInit();
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
}

// stdarg.h of the compiler: a function's variable arguments. The first ones came in registers, which it has saved in front of the others
#define va_start(ap, last) \
    ((ap) = ((char *) __builtin_next_arg(last) \
            - (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0)))
#define va_end(ap) ((void) 0)

// Sony's eestruct.h, values for the registers of the GS and for GIF tags
#define SCE_GIF_PACKED 0
#define SCE_GIF_PACKED_AD 0x0E
#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg) \
    ((u_long) (nloop) | ((u_long) (eop) << 15) | ((u_long) (pre) << 46) | ((u_long) (prim) << 47) | ((u_long) (flg) << 58) | ((u_long) (nreg) << 60))

#define SCE_GS_PRIM 0x00
#define SCE_GS_RGBAQ 0x01
#define SCE_GS_XYZF2 0x04
#define SCE_GS_XYZ2 0x05
#define SCE_GS_TEX0_1 0x06
#define SCE_GS_CLAMP_1 0x08
#define SCE_GS_TEX1_1 0x14
#define SCE_GS_XYOFFSET_1 0x18
#define SCE_GS_PRMODECONT 0x1A
#define SCE_GS_TEXFLUSH 0x3F
#define SCE_GS_SCISSOR_1 0x40
#define SCE_GS_TEST_1 0x47
#define SCE_GS_FRAME_1 0x4C

#define SCE_GS_NOINTERLACE 0
#define SCE_GS_INTERLACE 1
#define SCE_GS_NTSC 2
#define SCE_GS_PAL 3
#define SCE_GS_FIELD 0
#define SCE_GS_FRAME 1

#define SCE_GS_PSMCT32 0
#define SCE_GS_PSMCT24 1
#define SCE_GS_PSMCT16 2
#define SCE_GS_PSMCT16S 10
#define SCE_GS_PSMZ32 48
#define SCE_GS_PSMZ24 49
#define SCE_GS_PSMZ16 50
#define SCE_GS_ZALWAYS 1
#define SCE_GS_ZGEQUAL 2
#define SCE_GS_ZGREATER 3
#define SCE_GS_PRIM_SPRITE 6

#define SCE_GS_SET_DISPFB(fbp, fbw, psm, dbx, dby) \
    ((u_long) (fbp) | ((u_long) (fbw) << 9) | ((u_long) (psm) << 15) | ((u_long) (dbx) << 32) | ((u_long) (dby) << 43))
#define SCE_GS_SET_FRAME(fbp, fbw, psm, fbmask) ((u_long) (fbp) | ((u_long) (fbw) << 16) | ((u_long) (psm) << 24) | ((u_long) (fbmask) << 32))
#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix) \
    ((u_long) (prim) | ((u_long) (iip) << 3) | ((u_long) (tme) << 4) | ((u_long) (fge) << 5) | ((u_long) (abe) << 6) | ((u_long) (aa1) << 7) \
            | ((u_long) (fst) << 8) | ((u_long) (ctxt) << 9) | ((u_long) (fix) << 10))
#define SCE_GS_SET_PRMODECONT(ac) ((u_long) (ac))
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) \
    ((u_long) (r) | ((u_long) (g) << 8) | ((u_long) (b) << 16) | ((u_long) (a) << 24) | ((u_long) (q) << 32))
#define SCE_GS_SET_SCISSOR(scax0, scax1, scay0, scay1) \
    ((u_long) (scax0) | ((u_long) (scax1) << 16) | ((u_long) (scay0) << 32) | ((u_long) (scay1) << 48))
#define SCE_GS_SET_TEST(ate, atst, aref, afail, date, datm, zte, ztst) \
    ((u_long) (ate) | ((u_long) (atst) << 1) | ((u_long) (aref) << 4) | ((u_long) (afail) << 12) | ((u_long) (date) << 14) \
            | ((u_long) (datm) << 15) | ((u_long) (zte) << 16) | ((u_long) (ztst) << 17))
#define SCE_GS_SET_XYOFFSET(ofx, ofy) ((u_long) (ofx) | ((u_long) (ofy) << 32))
#define SCE_GS_SET_XYZF(x, y, z, f) ((u_long) (x) | ((u_long) (y) << 16) | ((u_long) (z) << 32) | ((u_long) (f) << 56))

// States and questions of Sony's libpad, as in its libpad.h
#define scePadReqStateComplete 0                           // scePadGetReqState
#define scePadReqStateFaild 1                              // Sony's spelling
#define scePadReqStateBusy 2
#define scePadStateDiscon 0                                // scePadGetState
#define scePadStateFindCTP1 2
#define scePadStateExecCmd 5
#define scePadStateStable 6
#define scePadStateError 7
#define InfoModeCurID 1                                    // scePadInfoMode
#define InfoModeCurExID 2
#define InfoModeCurExOffs 3
#define InfoModeIdTable 4
#define InfoActFunc 1                                      // scePadInfoAct
#define InfoActSub 2
#define InfoActSize 3
#define InfoActCurr 4

// The errors of Sony's libcdvd, as in its libcdvd.h
#define SCECdErFAIL (-1)                                   // sceCdGetError itself didn't work
#define SCECdErNO 0
#define SCECdErABRT 1                                      // stopped by a command
#define SCECdErNORDY 0x13                                  // still busy with a command
#define SCECdErCUD 0x14                                    // not for this kind of disc
#define SCECdErREAD 0x30
#define SCECdErTRMOPN 0x31                                 // the cover was opened
#define SCECdErEOM 0x32                                    // the end of the disc

// Where fseek counts from, as in the C library's stdio.h
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

// Registers of the processor's second timer, as in Sony's eeregs.h
#define T1_COUNT ((volatile u_int *) 0x10000800)            // counts up; writing 0 starts anew
#define T1_MODE ((volatile u_int *) 0x10000810)             // what it counts, see tT_MODE

// Registers of the first timer and of two DMA channels, as in Sony's eeregs.h: 2 goes to the GS, 4 to the image processing unit
#define T0_COUNT ((volatile u_int *) 0x10000000)
#define T0_MODE ((volatile u_int *) 0x10000010)
#define D2_CHCR ((volatile u_int *) 0x1000A000)             // starts the transfer
#define D2_QWC ((volatile u_int *) 0x1000A020)              // how many quadwords
#define D2_TADR ((volatile u_int *) 0x1000A030)             // where the next tag is
#define D4_CHCR ((volatile u_int *) 0x1000B400)
#define D4_MADR ((volatile u_int *) 0x1000B410)             // where the data are
#define D4_QWC ((volatile u_int *) 0x1000B420)

// More of Sony's names for the GS (eestruct.h, libgraph.h)
#define SCE_GIF_IMAGE 2
#define SCE_GS_BITBLTBUF 0x50
#define SCE_GS_TRXPOS 0x51
#define SCE_GS_TRXREG 0x52
#define SCE_GS_TRXDIR 0x53
#define SCE_GS_SET_ALPHA(a, b, c, d, fix) \
    ((u_long) (a) | ((u_long) (b) << 2) | ((u_long) (c) << 4) | ((u_long) (d) << 6) | ((u_long) (fix) << 32))

// How sceOpen opens a file (sifdev.h)
#define SCE_RDONLY 0x0001
#define SCE_WRONLY 0x0002
#define SCE_CREAT 0x0200

// The linker's names for the parts of the program and for the stack. Only their addresses mean something
extern "C" {
extern u_int ENTRYPOINT[];
extern u_int _fbss[];
extern u_int _end[];
extern u_int _stack[];
extern u_int _stack_size[];
extern void *_gp;    // the middle of the small data: a thread starts with it in $gp
}

// What sceSifLoadModule returns below 0, as in Sony's sifrpc.h. App::load_module has the names in its messages
#define SCE_EBINDMISS 0x10000
#define SCE_ECALLMISS 0x10001
#define SCE_ETYPEMISS 0x10002
#define SCE_ELOADMISS 0x10003
#define SCE_EVERSIONMISS 0x10004

// Values of Sony's libraries: the registers of the graphics chip, and what they take
#define SCE_GS_ST 0x02
#define SCE_GS_UV 0x03
#define SCE_GS_TEX0_2 0x07
#define SCE_GS_CLAMP_2 0x09
#define SCE_GS_XYZF3 0x0C
#define SCE_GS_XYZ3 0x0D
#define SCE_GS_TEX1_2 0x15
#define SCE_GS_XYOFFSET_2 0x19
#define SCE_GS_PRMODE 0x1B
#define SCE_GS_MIPTBP1_1 0x34
#define SCE_GS_MIPTBP1_2 0x35
#define SCE_GS_MIPTBP2_1 0x36
#define SCE_GS_TEXA 0x3B
#define SCE_GS_FOGCOL 0x3D
#define SCE_GS_SCISSOR_2 0x41
#define SCE_GS_ALPHA_1 0x42
#define SCE_GS_ALPHA_2 0x43
#define SCE_GS_COLCLAMP 0x46
#define SCE_GS_TEST_2 0x48
#define SCE_GS_PABE 0x49
#define SCE_GS_FBA_1 0x4A
#define SCE_GS_FRAME_2 0x4D
#define SCE_GS_ZBUF_1 0x4E
#define SCE_GS_ZBUF_2 0x4F
#define SCE_GS_PSMT8 19
#define SCE_GS_PSMT4 20
#define SCE_GS_PSMT8H 27
#define SCE_GS_PSMT4HL 36
#define SCE_GS_PSMT4HH 44
#define SCE_GS_PSMZ16S 58
#define SCE_GS_DEPTH_GEQUAL 2                               // a pixel is drawn when it isn't farther away than what is there
#define SCE_GS_DEPTH_GREATER 3
#define SCE_GS_CLEAR 1                                      // sceGsSetDefDBuff: clear the picture first
#define SCE_DMA_VIF0 0                                      // sceDmaGetChan
#define SCE_DMA_VIF1 1
#define SCE_DMA_GIF 2
#define SCE_GS_TEXCLUT 0x1C                                 // where the colours stand in a table that is a picture itself
#define SCE_SEEK_CUR 1                                      // sceLseek
#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((u_long) (tbp) | ((u_long) (tbw) << 14) | ((u_long) (psm) << 20) | ((u_long) (tw) << 26) | ((u_long) (th) << 30) | ((u_long) (tcc) << 34) \
            | ((u_long) (tfx) << 35) | ((u_long) (cbp) << 37) | ((u_long) (cpsm) << 51) | ((u_long) (csm) << 55) | ((u_long) (csa) << 56) \
            | ((u_long) (cld) << 61))
#define SCE_GS_SET_TEXA(ta0, aem, ta1) ((u_long) (ta0) | ((u_long) (aem) << 15) | ((u_long) (ta1) << 32))
#define SCE_GS_SET_UV(u, v) ((u_long) (u) | ((u_long) (v) << 16))
#define SCE_GS_SET_XYZ(x, y, z) ((u_long) (x) | ((u_long) (y) << 16) | ((u_long) (z) << 32))
#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) ((u_long) (zbp) | ((u_long) (psm) << 24) | ((u_long) (zmsk) << 32))

// Registers of the hardware, as Sony's eeregs.h has them. They are volatile there too
#define GIF_MODE ((volatile u_int *) 0x10003010)
#define VIF1_FIFO ((volatile u_long128 *) 0x10005000)      // what is written here goes the way of channel 1
#define GIF_STAT ((volatile u_int *) 0x10003020)            // state of the way to the graphics chip
#define VIF0_STAT ((volatile u_int *) 0x10003800)           // states of the two ways to the vector units
#define VIF1_STAT ((volatile u_int *) 0x10003C00)
#define D0_CHCR ((volatile u_int *) 0x10008000)             // DMA channel 0, to vector unit 0: control, size, address of the next tag
#define D0_QWC ((volatile u_int *) 0x10008020)
#define D0_TADR ((volatile u_int *) 0x10008030)
#define D1_CHCR ((volatile u_int *) 0x10009000)             // the same for channel 1, to vector unit 1
#define D1_QWC ((volatile u_int *) 0x10009020)
#define D1_TADR ((volatile u_int *) 0x10009030)
#define GS_PMODE ((volatile u_long *) 0x12000000)           // the graphics chip's way to the screen: two pictures, each with place and size
#define GS_SMODE2 ((volatile u_long *) 0x12000020)
#define GS_DISPFB1 ((volatile u_long *) 0x12000070)
#define GS_DISPLAY1 ((volatile u_long *) 0x12000080)
#define GS_DISPFB2 ((volatile u_long *) 0x12000090)
#define GS_DISPLAY2 ((volatile u_long *) 0x120000A0)
#define GS_BGCOLOR ((volatile u_long *) 0x120000E0)
#define D_STAT ((volatile u_int *) 0x1000E010)              // a bit for each channel says that it has finished. Writing the bit clears it

// ---------------------------------------------------------------- macros of our own (NOTES.md, "Macros")

// The original had one like this, without brackets round x: of a difference it takes the wrong sign, `-a - b`. The name is ours
#define ABS(x) (x > 0.0f ? x : -x)

// Single instructions that C++ can't give
#define SYNC() __asm__ __volatile__("sync.l")               // waits until all writes to the memory are done
#define EI() __asm__ __volatile__("ei")                     // lets interrupts in again

// Copies 16 bytes through $6, as Sony's inline functions do (sceVu0CopyVector). In C++ the compiler takes a register of its own choice
#define COPY_QWORD(dest_p, src_p) asm("lq $6, 0(%1)\n\tsq $6, 0(%0)" : : "r" (dest_p), "r" (src_p) : "$6")

#endif
