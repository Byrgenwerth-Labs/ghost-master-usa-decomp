// framebuf.cpp -- the two pictures and the depth buffer in the graphics chip's memory, and the packets that show them and begin to draw them. The
// chip mixes a picture with itself, moved down by one line, half and half: that takes the flicker out of an interlaced screen

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "DisplayMgr.h"

/*
================
CalcFrameBufferPositions

Where the two pictures and the depth buffer lie, in pages of 8192 bytes
================
*/
void CalcFrameBufferPositions(fsAABuff *buff, short dispW, short dispH, short dispPSM)
{
    int bpp;
    int buff_addr;

    switch (dispPSM) {
    case SCE_GS_PSMZ32:
    case SCE_GS_PSMZ24:
        bpp = 4;
        break;
    case SCE_GS_PSMZ16:
    case SCE_GS_PSMZ16S:
        bpp = 2;
        break;
    default:
        bpp = 4;
        break;
    }

    buff_addr = dispW * dispH * bpp / 8192;
    buff->dispFBP0 = 0;
    buff->dispFBP1 = buff_addr;
    buff->zFBP = buff_addr * 2;
}

/*
================
SetupFS_AA_buffer

Prepares everything for a size of the screen. dispPSM and zPSM are pixel formats, ztest the test of the depth. clear: drawing begins with an
empty picture (SetDrawBuffersSmall doesn't ask for it)
================
*/
void SetupFS_AA_buffer(fsAABuff *buff, short dispW, short dispH, short dispPSM, short ztest, short zPSM, short clear)
{
    buff->dispW = dispW;
    buff->dispH = dispH;
    buff->dispPSM = dispPSM;
    buff->zPSM = zPSM;

    CalcFrameBufferPositions(buff, dispW, dispH, dispPSM);

    SetDispBuffers(buff, dispW, dispH, dispPSM, buff->dispFBP0, buff->dispFBP1);
    SetDrawBuffersSmall(buff, dispW, dispH, dispPSM, buff->dispFBP0, buff->dispFBP1, buff->zFBP, ztest, zPSM, clear);
}

/*
================
SetDispBuffers

Makes the registers that show the two pictures
================
*/
void SetDispBuffers(fsAABuff *buff, short w, short h, short psm, short fbp0, short fbp1)
{
    sceGsSetDefDispEnv((sceGsDispEnv *) &buff->disp0, psm, w, h, 0, 0);
    buff->disp0.dispfb.FBP = fbp0;

    // the first way to the screen gets the picture as it is, the second one begins one line further down
    *(u_long *) &buff->disp0.dispfb1 = *(u_long *) &buff->disp0.dispfb;
    *(u_long *) &buff->disp0.display1 = *(u_long *) &buff->disp0.display;
    buff->disp0.dispfb.DBY = 1;
    buff->disp0.display.DH -= 1;
    buff->disp0.display.DX += 2;
    buff->disp0.pmode.ALP = 128;
    buff->disp0.pmode.EN1 = 1;
    buff->disp0.pmode.EN2 = 1;

    sceGsSetDefDispEnv((sceGsDispEnv *) &buff->disp1, psm, w, h, 0, 0);
    buff->disp1.dispfb.FBP = fbp1;

    *(u_long *) &buff->disp1.dispfb1 = *(u_long *) &buff->disp1.dispfb;
    *(u_long *) &buff->disp1.display1 = *(u_long *) &buff->disp1.display;
    buff->disp1.dispfb.DBY = 1;
    buff->disp1.display.DH -= 1;
    buff->disp1.display.DX += 2;
    buff->disp1.pmode.ALP = 128;
    buff->disp1.pmode.EN1 = 1;
    buff->disp1.pmode.EN2 = 1;
}

/*
================
SetDrawBuffersSmall

Makes the packets that begin a frame, one for each picture: where to draw, and a black sprite that clears the picture and the depth. Without a test
of the depth nothing is written into the depth buffer, either
================
*/
void SetDrawBuffersSmall(fsAABuff *buff, short w, short h, short psm, short fbp0, short fbp1, short zbp, short ztest,
        short zpsm, int clear)
{
    sceGsSetDefDrawEnv(&buff->drawSmall0, psm, w, h, ztest, zpsm);
    buff->drawSmall0.frame1.FBP = fbp0;
    if (ztest == 0) {
        *(u_long *) &buff->drawSmall0.zbuf1 = SCE_GS_SET_ZBUF(zbp, zpsm & 0xF, 1);
    } else {
        *(u_long *) &buff->drawSmall0.zbuf1 = SCE_GS_SET_ZBUF(zbp, zpsm & 0xF, 0);
    }

    // 8 registers for the drawing and 6 for clearing
    *(u_long128 *) &buff->giftagDrawSmall0 = 0;
    buff->giftagDrawSmall0.NLOOP = 14;
    buff->giftagDrawSmall0.EOP = 1;
    buff->giftagDrawSmall0.NREG = 1;
    buff->giftagDrawSmall0.REGS0 = SCE_GIF_PACKED_AD;
    sceGsSetDefClear(&buff->clearSmall0, ztest, 2048 - (w >> 1), 2048 - (h >> 1), w, h, 0, 0, 0, 0, 0);

    sceGsSetDefDrawEnv(&buff->drawSmall1, psm, w, h, ztest, zpsm);
    buff->drawSmall1.frame1.FBP = fbp1;
    if (ztest == 0) {
        *(u_long *) &buff->drawSmall1.zbuf1 = SCE_GS_SET_ZBUF(zbp, zpsm & 0xF, 1);
    } else {
        *(u_long *) &buff->drawSmall1.zbuf1 = SCE_GS_SET_ZBUF(zbp, zpsm & 0xF, 0);
    }

    *(u_long128 *) &buff->giftagDrawSmall1 = 0;
    buff->giftagDrawSmall1.NLOOP = 14;
    buff->giftagDrawSmall1.EOP = 1;
    buff->giftagDrawSmall1.NREG = 1;
    buff->giftagDrawSmall1.REGS0 = SCE_GIF_PACKED_AD;
    sceGsSetDefClear(&buff->clearSmall1, ztest, 2048 - (w >> 1), 2048 - (h >> 1), w, h, 0, 0, 0, 0, 0);
}

/*
================
PutDispBuffer

Shows a picture. both: through both ways to the screen, mixed. Otherwise only the second one is used
================
*/
void PutDispBuffer(fsAABuff *buff, int bufferNum, int both)
{
    if (bufferNum == 0) {
        if (both) {
            buff->disp0.pmode.EN1 = 1;
            buff->disp0.pmode.EN2 = 1;
        } else {
            buff->disp0.pmode.EN1 = 0;
            buff->disp0.pmode.EN2 = 1;
        }

        *GS_PMODE = *(u_long *) &buff->disp0.pmode;
        *GS_SMODE2 = *(u_long *) &buff->disp0.smode2;
        *GS_DISPFB2 = *(u_long *) &buff->disp0.dispfb;
        *GS_DISPLAY2 = *(u_long *) &buff->disp0.display;
        *GS_BGCOLOR = *(u_long *) &buff->disp0.bgcolor;

        *GS_DISPLAY1 = *(u_long *) &buff->disp0.display1;
        *GS_DISPFB1 = *(u_long *) &buff->disp0.dispfb1;
    } else {
        if (both) {
            buff->disp1.pmode.EN1 = 1;
            buff->disp1.pmode.EN2 = 1;
        } else {
            buff->disp1.pmode.EN1 = 0;
            buff->disp1.pmode.EN2 = 1;
        }

        *GS_PMODE = *(u_long *) &buff->disp1.pmode;
        *GS_SMODE2 = *(u_long *) &buff->disp1.smode2;
        *GS_DISPFB2 = *(u_long *) &buff->disp1.dispfb;
        *GS_DISPLAY2 = *(u_long *) &buff->disp1.display;
        *GS_BGCOLOR = *(u_long *) &buff->disp1.bgcolor;

        *GS_DISPLAY1 = *(u_long *) &buff->disp1.display1;
        *GS_DISPFB1 = *(u_long *) &buff->disp1.dispfb1;
    }
}

/*
================
PutDrawBufferSmall

Begins to draw a picture. clear: empties it first. The two packets are the same up to there, so the number of their registers is enough
================
*/
void PutDrawBufferSmall(fsAABuff *buff, int bufferNum, int clear)
{
    if (clear) {
        buff->giftagDrawSmall0.NLOOP = 14;
        buff->giftagDrawSmall1.NLOOP = 14;
    } else {
        buff->giftagDrawSmall0.NLOOP = 8;
        buff->giftagDrawSmall1.NLOOP = 8;
    }

    if (bufferNum == 0) {
        sceGsPutDrawEnv(&buff->giftagDrawSmall0);
    } else {
        sceGsPutDrawEnv(&buff->giftagDrawSmall1);
    }
}
