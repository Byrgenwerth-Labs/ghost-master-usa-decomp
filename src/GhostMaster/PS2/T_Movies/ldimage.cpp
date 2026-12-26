// ldimage.cpp -- the DMA tags and the GS packets that load a picture of a film into the video memory. From Sony's sample code

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

static void setLoadImageTagsYX(u_int *tags, void *image, int skip, int x, int y, int width, int height);
static void setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc);
static void setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop);
static void setGIFad(u_int *p, u_int reg, u_long value);
static void setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm);
static void setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay);
static void setTRXREG(u_int *p, u_int rrw, u_int rrh);
static void setTRXDIR(u_int *p, u_int xdir);

/*
================
setLoadImageTags

Makes the packet that loads a picture to x, y.
================
*/
void setLoadImageTags(u_int *tags, void *image, int x, int y, int width, int height)
{
    setLoadImageTagsYX(tags, image, 16 * 16 * 4, x, y, width, height);
}

/*
================
setLoadImageTagsTile

The same with one block of 16 by 16 pixels again and again.
================
*/
void setLoadImageTagsTile(u_int *tags, void *image, int x, int y, int width, int height)
{
    setLoadImageTagsYX(tags, image, 0, x, y, width, height);
}

/*
================
setLoadImageTagsYX

Loads each block of 16 by 16 pixels on its own, one column after the other. The blocks lie skip bytes apart.
================
*/
static void setLoadImageTagsYX(u_int *tags, void *image, int skip, int x, int y, int width, int height)
{
    u_int *p;
    int mbx;
    int mby;
    int i;
    int j;

    mbx = width >> 4;
    mby = height >> 4;

    p = (u_int *) (((u_int) tags & 0x0FFFFFFF) | 0x20000000);

    setDMAscTag(p, 0, NULL, 0, 1, 0, 3);
    p += 4;
    setGIFtag(p, SCE_GIF_PACKED_AD, 1, SCE_GIF_PACKED, 0, 0, 0, 2);
    p += 4;
    setBITBLTBUF(p, 0, 12, SCE_GS_PSMCT32);
    p += 4;
    setTRXREG(p, 16, 16);
    p += 4;

    for (i = 0; i < mbx; i++) {
        for (j = 0; j < mby; j++) {
            int eop = (j == mby - 1 && i == mbx - 1) ? 1 : 0;

            setDMAscTag(p, 0, NULL, 0, 1, 0, 4);
            p += 4;
            setGIFtag(p, SCE_GIF_PACKED_AD, 1, SCE_GIF_PACKED, 0, 0, 0, 2);
            p += 4;
            setTRXPOS(p, 0, x + i * 16, y + j * 16);
            p += 4;
            setTRXDIR(p, 0);
            p += 4;
            setGIFtag(p, 0, 0, SCE_GIF_IMAGE, 0, 0, eop, 16 * 16 * 4 / 16);
            p += 4;

            setDMAscTag(p, 0, (void *) ((u_int) image & 0x0FFFFFFF), 0, 3, 0, 16 * 16 * 4 / 16);
            p += 4;
            image = (char *) image + skip;
        }
    }

    setDMAscTag(p, 0, NULL, 0, 7, 0, 0);
}

/*
================
setDMAscTag

Writes a tag of a DMA chain. id is 1 for data behind the tag, 3 for data at addr, and 7 for the end.
================
*/
static void setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc)
{
    *(u_long *) p = ((u_long) spr << 63) | ((u_long) ((u_int) addr & ~15) << 32) | ((u_long) irq << 31) | ((u_long) id << 28)
        | ((u_long) pce << 26) | (u_long) qwc;
}

/*
================
setGIFtag

Writes a tag for the graphics interface.
================
*/
static void setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop)
{
    p[0] = (eop << 15) | nloop;
    p[1] = (pre << 14) | (prim << 15) | (flg << 26) | (nreg << 28);
    p[2] = regs & 0xFFFFFFFF;
    p[3] = regs >> 32;
}

/*
================
setGIFad

Writes a register of the GS with its value.
================
*/
static void setGIFad(u_int *p, u_int reg, u_long value)
{
    p[0] = value & 0xFFFFFFFF;
    p[1] = value >> 32;
    p[2] = reg;
    p[3] = 0;
}

/*
================
setBITBLTBUF

Writes the register for the picture that is loaded into.
================
*/
static void setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm)
{
    setGIFad(p, SCE_GS_BITBLTBUF, ((u_long) dpsm << 56) | ((u_long) dbw << 48) | ((u_long) dbp << 32));
}

/*
================
setTRXPOS

Writes the register for the place in it.
================
*/
static void setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay)
{
    setGIFad(p, SCE_GS_TRXPOS, ((u_long) dir << 59) | ((u_long) dsay << 48) | ((u_long) dsax << 32));
}

/*
================
setTRXREG

Writes the register for the size.
================
*/
static void setTRXREG(u_int *p, u_int rrw, u_int rrh)
{
    setGIFad(p, SCE_GS_TRXREG, ((u_long) rrh << 32) | (u_long) rrw);
}

/*
================
setTRXDIR

Writes the register that starts the transfer.
================
*/
static void setTRXDIR(u_int *p, u_int xdir)
{
    setGIFad(p, SCE_GS_TRXDIR, xdir);
}

/*
================
loadImage

Sends the packet.
================
*/
void loadImage(u_int *tags)
{
    *D2_TADR = (u_int) tags & 0x0FFFFFFF;
    *D2_QWC = 0;
    *D2_CHCR = 0x105;
}
