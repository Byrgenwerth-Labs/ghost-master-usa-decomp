// vrview.cpp -- shows the whole memory of the graphics chip on the screen; the pad moves the picture. Made after a sample of Sony's

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

sceDmaChan *dmaGIF = NULL;
int x = 0;                                              // the corner of the memory that the screen shows, in pixels
int y = 0;
int pixel_storage = SCE_GS_PSMCT32;                     // how the memory is read
int scroll_speed = 10;
int frame_1 = 0;
int quit = 0;
sceGsDBuff db;
u_int paddata;
unsigned char rdata[32];
unsigned long long pad_dma_buf[16];

/*
================
view_vram

Shows the memory of the graphics chip until a button ends it, but at least for 30 pictures
================
*/
int view_vram()
{
    int frame_cnt;

    quit = 0;
    frame_cnt = 0;

    InitSystem();
    dmaGIF = sceDmaGetChan(2);
    InitGraphics();

    do {
        input_mgr.execute();

        if (scePadRead(0, 0, rdata) > 0) {
            paddata = 0xFFFF ^ ((rdata[2] << 8) | rdata[3]);
        } else {
            paddata = 0;
        }

        ControlInput();

        *(u_long *) &db.disp[0].dispfb = SCE_GS_SET_DISPFB(frame_1, 640 / 64, pixel_storage, x, y);
        *(u_long *) &db.disp[1].dispfb = SCE_GS_SET_DISPFB(frame_1, 640 / 64, pixel_storage, x, y);
        FlushCache(0);

        if (frame_cnt & 1) {
            sceGsSetHalfOffset(&db.draw1, 2048, 2048, sceGsSyncV(0) ^ 1);
        } else {
            sceGsSetHalfOffset(&db.draw0, 2048, 2048, sceGsSyncV(0) ^ 1);
        }

        FlushCache(0);
        sceGsSwapDBuff(&db, frame_cnt);
        frame_cnt++;
    } while (frame_cnt <= 30 || quit != 1);

    return 0;
}

/*
================
InitPad
================
*/
void InitPad()
{
    scePadInit(0);
    scePadPortOpen(0, 0, pad_dma_buf);
}

/*
================
InitGraphics
================
*/
void InitGraphics()
{
    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
    sceGsSetDefDBuff(&db, SCE_GS_PSMCT32, 640, 224, SCE_GS_ZGREATER, SCE_GS_PSMZ24, 0);
}

/*
================
InitSystem

Resets the vector units, the graphics chip and the DMA
================
*/
void InitSystem()
{
    sceDevVif0Reset();
    sceDevVif1Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceGsResetPath();
    sceDmaReset(1);
}

/*
================
ClearVRAM

Fills 1024 times 1024 pixels of the graphics chip's memory with one colour. pixel_mode isn't used: the pixels have 32 bits
================
*/
void ClearVRAM(u_char r, u_char g, u_char b, u_char a, short pixel_mode)
{
    sceGifPacket gif_pkt;

    // the packet is built in the scratchpad
    sceGifPkInit(&gif_pkt, (u_long128 *) 0x70000000);
    sceGifPkReset(&gif_pkt);

    sceGifPkAddGsData(&gif_pkt, SCE_GIF_SET_TAG(9, 1, 0, 0, SCE_GIF_PACKED, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GIF_PACKED_AD);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_PRMODECONT(1));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRMODECONT);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_FRAME(0, 1024 / 64, SCE_GS_PSMCT32, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_FRAME_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYOFFSET(0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYOFFSET_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_SCISSOR(0, 1024, 0, 1024));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_SCISSOR_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEST_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 0, 0, 0, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRIM);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000));      // Q is 1.0f
    sceGifPkAddGsData(&gif_pkt, SCE_GS_RGBAQ);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZF(0, 0, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZF(1024 << 4, 1024 << 4, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkTerminate(&gif_pkt);

    // the highest bit of an address tells the DMA that it lies in the scratchpad
    sceDmaSendN(dmaGIF, (void *) ((u_int) gif_pkt.pBase | 0x80000000), sceGifPkSize(&gif_pkt));
    sceGsSyncPath(0, 0);
}

/*
================
ControlInput

What the buttons do: they move the picture, choose how the memory is read, clear it, set the speed, and leave
================
*/
void ControlInput()
{
    if (input_mgr.debug_button_down(BUTTON_SQUARE)) {
        x -= scroll_speed;
        if (x <= 0) {
            x = 0;
        }
    }

    input_mgr.debug_button_down(BUTTON_CIRCLE);         // the release does nothing with the answer: only the other way moves x

    if (input_mgr.debug_button_down(BUTTON_TRIANGLE)) {
        y -= scroll_speed;
        if (y <= 0) {
            y = 0;
        }
    }

    if (input_mgr.debug_button_down(BUTTON_CROSS)) {
        y += scroll_speed;
        if (y >= 1632) {
            y = 1632;
        }
    }

    if (input_mgr.debug_button_down(BUTTON_ANALOGUE_STICK_R)) {
        pixel_storage = SCE_GS_PSMCT32;
    }
    if (input_mgr.debug_button_down(BUTTON_SELECT)) {
        pixel_storage = SCE_GS_PSMCT24;
    }
    if (input_mgr.debug_button_down(BUTTON_START)) {
        pixel_storage = SCE_GS_PSMCT16;
    }
    if (input_mgr.debug_button_down(BUTTON_ANALOGUE_STICK_L)) {
        pixel_storage = SCE_GS_PSMCT16S;
    }

    if (input_mgr.debug_button_hit(BUTTON_R1)) {
        quit = 1;
    }

    if (input_mgr.debug_button_down(BUTTON_L2)) {
        ClearVRAM(0, 0, 127, 127, SCE_GS_PSMCT32);
    }

    if (input_mgr.debug_button_down(BUTTON_UP)) {
        scroll_speed = 1;
    } else {
        scroll_speed = 10;
    }
}
