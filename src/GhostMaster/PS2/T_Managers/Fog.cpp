// Fog.cpp -- fog as a second step: the depths of the finished picture become an alpha, and a sprite with the fog's colour is laid over the picture.
// None of it is called in the end

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "DisplayMgr.h"

int fog_r = 0;
int fog_g = 0;
int fog_b = 0;
float fog_dist = 1181909.0f;
static sceDmaChan *dmaGIF = NULL;
sprite_s sprite;

/*
================
SetSpriteRGBA
================
*/
void SetSpriteRGBA(u_char r, u_char g, u_char b, u_char a)
{
    sprite.r = r;
    sprite.g = g;
    sprite.b = b;
    sprite.a = a;
}

/*
================
SetSpriteCoords

Turns the pixels into the units of the graphics chip, 1/16 pixel. center: read the texture in the middle of its pixels
================
*/
void SetSpriteCoords(short u0, short v0, short u1, short v1, int x, int y, int w, int h, short center)
{
    sprite.u0 = u0 << 4;
    sprite.v0 = v0 << 4;

    sprite.u1 = u1 << 4;
    sprite.v1 = v1 << 4;

    if (center) {
        sprite.u0 += 8;
        sprite.u1 += 8;
        sprite.v0 += 8;
        sprite.v1 += 8;
    }

    sprite.x = x << 4;
    sprite.y = y << 4;

    sprite.w = w << 4;
    sprite.h = h << 4;

    sprite.x0 = sprite.x + 0x6C00;
    sprite.y0 = sprite.y + 0x7200;

    sprite.x1 = sprite.x0 + sprite.w;
    sprite.y1 = sprite.y0 + sprite.h;

    sprite.r = 128;
    sprite.g = 128;
    sprite.b = 128;
    sprite.a = 128;
}

/*
================
MoveRG2BA

Copies red and green of one buffer to blue and alpha of another: both are drawn as if they had 16 bits, and there each pair of colours is a
column of 8 pixels of its own
================
*/
void MoveRG2BA(int src_buff, int dest_buff)
{
    static unsigned long long mem[180];
    sceGifPacket gif_pkt;
    int cnt;
    int dest_strip_width;
    int src_strip_width;
    int src_xoffset;
    int dest_xoffset;
    int height = 896;    // our name

    dest_strip_width = 8;
    src_strip_width = 8;

    src_xoffset = 0;
    dest_xoffset = 8;
    const int num_strips = 640 / src_strip_width;    // our name

    sceGifPkInit(&gif_pkt, (u_long128 *) ((u_int) mem | 0x20000000));
    sceGifPkReset(&gif_pkt);

    sceGifPkAddGsData(&gif_pkt, SCE_GIF_SET_TAG(12 + num_strips * 2, 1, 0, 0, SCE_GIF_PACKED, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GIF_PACKED_AD);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_FRAME(dest_buff, 640 / 64, SCE_GS_PSMCT16, 0x3FFF));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_FRAME_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_ZBUF(display_mgr.get_z_buffer_gs_base_pointer(), SCE_GS_PSMZ24, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_ZBUF_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEST_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYOFFSET(0x6C00, 0x7200));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYOFFSET_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_SCISSOR(0, 639, 0, 895));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_SCISSOR_1);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEXFLUSH);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_TEXA(0, 0, 0x80));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEXA);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEX1_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_TEX0(src_buff, 640 / 64, SCE_GS_PSMZ16, 10, 10, 1, 1, 0, 0, 0, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEX0_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 0, 0, 1, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRIM);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_RGBAQ(sprite.r, sprite.g, sprite.b, sprite.a, 0x3F800000));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_RGBAQ);

    for (cnt = 0; cnt < num_strips; cnt += 2) {
        SetSpriteCoords(src_xoffset, 0, src_xoffset + src_strip_width, height, dest_xoffset, 0, dest_strip_width, height, 1);

        sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_UV(sprite.u0, sprite.v0));
        sceGifPkAddGsData(&gif_pkt, SCE_GS_UV);
        sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZ(sprite.x0, sprite.y0, 0));
        sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZ2);

        sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_UV(sprite.u1, sprite.v1));
        sceGifPkAddGsData(&gif_pkt, SCE_GS_UV);
        sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZ(sprite.x1, sprite.y1, 0));
        sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZ2);

        src_xoffset += src_strip_width * 2;
        dest_xoffset += dest_strip_width * 2;
    }

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_SCISSOR(0, 639, 0, 447));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_SCISSOR_1);

    sceGifPkTerminate(&gif_pkt);

    sceDmaSendN(dmaGIF, (void *) ((u_int) gif_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt));

    while ((*D2_CHCR & 0x100) && (*GIF_STAT & 0xC00)) {
    }
}

/*
================
FogSprite

Lays the fog's colour over the whole picture, in columns of 32 pixels. The picture's own alpha says how much of it
================
*/
void FogSprite()
{
    static unsigned long long mem[52];
    sceGifPacket gif_pkt;
    int cnt;
    int strip_width;
    int xoffset;

    strip_width = 32;
    xoffset = 0;
    const int num_strips = 640 / strip_width;    // our name

    sceGifPkInit(&gif_pkt, (u_long128 *) ((u_int) mem | 0x20000000));
    sceGifPkReset(&gif_pkt);

    sceGifPkAddGsData(&gif_pkt, SCE_GIF_SET_TAG(7 + num_strips * 2, 1, 0, 0, SCE_GIF_PACKED, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GIF_PACKED_AD);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_FRAME(display_mgr.get_front_buffer_gs_base_pointer(), 640 / 64, SCE_GS_PSMCT32, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_FRAME_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_ZBUF(display_mgr.get_z_buffer_gs_base_pointer(), SCE_GS_PSMZ24, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_ZBUF_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEST_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYOFFSET(0x6C00, 0x7200));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYOFFSET_1);

    sceGifPkAddGsData(&gif_pkt, 1 | 1 << 4);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_ALPHA_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 1, 0, 0, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRIM);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_RGBAQ(sprite.r, sprite.g, sprite.b, sprite.a, 0x3F800000));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_RGBAQ);

    for (cnt = 0; cnt < num_strips; cnt++) {
        sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZ((xoffset << 4) + 0x6C00, 0x7200, 0x8000));
        sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZ2);
        sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZ((xoffset + strip_width << 4) + 0x6C00, 0x8E00, 0x8000));
        sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZ2);
        xoffset += strip_width;
    }

    sceGifPkTerminate(&gif_pkt);

    sceDmaSendN(dmaGIF, (void *) ((u_int) gif_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt));

    while ((*D2_CHCR & 0x100) && (*GIF_STAT & 0xC00)) {
    }
}

/*
================
render_fog
================
*/
void render_fog(int pass)
{
    max_z_value = 2147483648.0f;
}
