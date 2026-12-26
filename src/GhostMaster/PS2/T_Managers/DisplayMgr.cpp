// DisplayMgr.cpp -- the screen: sets it up, shows one picture while the other one is drawn, and saves it as a file

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"
#include "DisplayMgr.h"

lbool vram_clear = 1;    // DisplayMgr::init empties the graphics chip's memory

DisplayMgr display_mgr;

/*
================
reset_display

Sets the screen up again after a film, and leaves what is in the graphics chip's memory
================
*/
void reset_display()
{
    vram_clear = 0;
    display_mgr.init(640, 448);
    vram_clear = 1;
}

/*
================
DisplayMgr::init
================
*/
bool DisplayMgr::init(int width, int height)
{
    ps2_init(PS2DISP_2CIRCUIT_AA, width, height, 32);

    m_scale_x = width / 640.0f;
    m_scale_y = height / 480.0f;

    if (vram_clear) {
        clear_vram(0, 0, 0, 0);
        set_bg_colour(0, 0, 0, 128);
    }
    if (!BaseDisplayMgr::init(width, height)) {
        return false;
    }
    // BUG: nothing is returned here, and the caller gets what BaseDisplayMgr::init gave
}

/*
================
DisplayMgr::ps2_init

Chooses the pixel formats for bpp bits, works out where the free memory of the graphics chip begins, and sets the chip up. The structures for the
pictures are used through their uncached addresses (0x20000000), because the DMA reads them
================
*/
void DisplayMgr::ps2_init(display_mode_e mode, int width, int height, int bpp)
{
    m_whichbuffer = 0;
    m_lastbuffer = -1;
    m_screen_centre_x = 2048;
    m_screen_centre_y = 2048;
    m_show_console = true;

    m_width = width;
    m_height = height;
    m_display_mode = mode;

    m_db_p = (sceGsDBuff *) (((ulong) &m_db & 0x0FFFFFFF) | 0x20000000);
    m_pAAbuff = (fsAABuff *) ((ulong) &m_aaBuff | 0x20000000);

    sceGsResetPath();
    sceDmaReset(1);

    switch (bpp) {
    case 16:
        m_bpp = 2;
        m_bppz = 2;
        m_psf = SCE_GS_PSMCT16;
        m_zbf = SCE_GS_PSMZ16;
        break;
    case 24:
        m_bpp = 4;
        m_bppz = 4;
        m_psf = SCE_GS_PSMCT24;
        m_zbf = SCE_GS_PSMZ24;
        break;
    case 32:
        m_bpp = 4;
        m_bppz = 4;
        m_psf = SCE_GS_PSMCT32;
        m_zbf = SCE_GS_PSMZ32;
        break;
    default:
        SHUT_DOWN("Unsupported BPP specified", 227)
    }

    // two pictures and the depth buffer
    m_display_bytes = m_width * m_height * m_bpp * 2 + m_width * m_height * m_bppz;
    m_display_bytes += 256 - (m_display_bytes & 0xFF);

    switch (mode) {
    case PS2DISP_FRAME:
        sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
        sceGsSetDefDBuff(m_db_p, m_psf, width, height, SCE_GS_DEPTH_GREATER, m_zbf, SCE_GS_CLEAR);
        m_aspect_ratio = (float) width / ((float) height * 2.0f);
        break;
    case PS2DISP_FIELD:
        sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FIELD);
        SetupFS_AA_buffer(m_pAAbuff, width, height, m_psf, SCE_GS_DEPTH_GREATER, m_zbf, 1);
        m_aspect_ratio = (float) width / (float) height;
        break;
    case PS2DISP_2CIRCUIT_AA:
        sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FIELD);
        SetupFS_AA_buffer(m_pAAbuff, width, height, m_psf, SCE_GS_DEPTH_GREATER, m_zbf, 1);
        m_aspect_ratio = (float) width / (float) height;
        break;
    default:
        SHUT_DOWN("Unsupported display mode specified", 265)
    }
}

/*
================
DisplayMgr::swap_buffers

Shows the picture that was drawn and begins with the other one. vsync waits for the end of the screen's picture first
================
*/
void DisplayMgr::swap_buffers(lbool vsync)
{
    dbg_text_reset();

    profiler.new_profile("DisplayMgr::swap_buffers");
    profiler.start_profile("sceGsSyncPath");
    sceGsSyncPath(0, 0);
    profiler.end_profile();

    if (vsync) {
        render_fog(0);
        render_fog(1);
        print_debug_info();
        profiler.frame_profile_end();
        sceGsSyncV(0);
        profiler.frame_profile_start();
    }

    m_whichbuffer = 1 - m_whichbuffer;

    PutDispBuffer(m_pAAbuff, !m_whichbuffer, 1);
    sceGsSyncPath(0, 0);
    PutDrawBufferSmall(m_pAAbuff, m_whichbuffer, 1);
    sceGsSyncPath(0, 0);
}

/*
================
DisplayMgr::clear_vram

Fills the graphics chip's memory with a colour: one sprite of 1024 x 1024 pixels
================
*/
void DisplayMgr::clear_vram(ubyte r, ubyte g, ubyte b, ubyte a)
{
    sceGifPacket gif_pkt;
    u_long128 *base_ptr;
    sceDmaChan *dma_gif;

    base_ptr = (u_long128 *) memalign(16, 240);
    if (!base_ptr) {
        printf("ERROR: Not enough memory! line:(%d), file:(%s)\n", 344, __FILE__);
        exit(0);
    }

    sceGifPkInit(&gif_pkt, base_ptr);
    sceGifPkReset(&gif_pkt);

    // nine registers follow, each as value and number
    sceGifPkAddGsData(&gif_pkt, SCE_GIF_SET_TAG(9, 1, 0, 0, SCE_GIF_PACKED, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GIF_PACKED_AD);

    sceGifPkAddGsData(&gif_pkt, 1);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRMODECONT);

    // from the first page on, 16 * 64 pixels wide
    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_FRAME(0, 16, SCE_GS_PSMCT24, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_FRAME_1);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYOFFSET_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_SCISSOR(0, 1024, 0, 1024));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_SCISSOR_1);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEST_1);

    sceGifPkAddGsData(&gif_pkt, 6);    // a sprite: two corners
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRIM);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_RGBAQ);

    sceGifPkAddGsData(&gif_pkt, 0);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZ(1024 << 4, 1024 << 4, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkTerminate(&gif_pkt);
    FlushCache(0);

    dma_gif = sceDmaGetChan(SCE_DMA_GIF);
    sceDmaSendN(dma_gif, (void *) ((ulong) gif_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt));
    sceGsSyncPath(0, 0);

    free(base_ptr);
}

/*
================
DisplayMgr::get_free_vram

In bytes
================
*/
int DisplayMgr::get_free_vram()
{
    return 0x400000 - m_display_bytes;
}

/*
================
DisplayMgr::tex_pages_to_bytes
================
*/
int DisplayMgr::tex_pages_to_bytes(int num_tex_pages)
{
    return num_tex_pages * 8192;
}

/*
================
DisplayMgr::set_bg_colour

The colour that each picture begins with
================
*/
void DisplayMgr::set_bg_colour(ubyte r, ubyte g, ubyte b, ubyte a)
{
    switch (m_display_mode) {
    case PS2DISP_FRAME:
        *(u_long *) &m_db.clear0.rgbaq = SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000);
        *(u_long *) &m_db.clear1.rgbaq = SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000);
        break;
    case PS2DISP_FIELD:
    case PS2DISP_2CIRCUIT_AA:
        *(u_long *) &m_aaBuff.clearSmall0.rgbaq = SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000);
        *(u_long *) &m_aaBuff.clearSmall1.rgbaq = SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000);
        break;
    }
}

/*
================
DisplayMgr::screen_shot

Saves the picture as Ghost_shot000.tga and so on. It is fetched from the graphics chip in two halves, one above the other
================
*/
void DisplayMgr::screen_shot()
{
    u_int *odst1;
    u_int *odst2;
    sceGsStoreImage gs_simage;
    char filename[64];
    u_int *original_image_p;
    static int screen_shot_num = 0;

    odst1 = (u_int *) dbg_malloc(0, 640 * 224 * 4, 473, __FILE__, NULL);
    odst2 = (u_int *) dbg_malloc(0, 640 * 224 * 4, 476, __FILE__, NULL);

    sceGsSetDefStoreImage(&gs_simage, m_pAAbuff->dispFBP0 * 16, 640 / 64, SCE_GS_PSMCT32, 0, 0, 640, 224);
    FlushCache(0);
    sceGsExecStoreImage(&gs_simage, (u_long128 *) odst1);
    sceGsSyncPath(0, 0);

    sceGsSetDefStoreImage(&gs_simage, (int) (m_pAAbuff->dispFBP0 * 16 + 640 * 224 * 4 / 256.0f), 640 / 64, SCE_GS_PSMCT32, 0, 0, 640, 224);
    FlushCache(0);
    sceGsExecStoreImage(&gs_simage, (u_long128 *) odst2);
    sceGsSyncPath(0, 0);

    original_image_p = (u_int *) dbg_malloc(0, 640 * 448 * 4, 491, __FILE__, NULL);
    memset(original_image_p, 0, 640 * 448 * 4);
    memcpy(original_image_p, odst1, 640 * 224 * 4);
    memcpy(original_image_p + 640 * 224, odst2, 640 * 224 * 4);

    sprintf(filename, "Ghost_shot%03d.tga", screen_shot_num);
    save_tga(filename, (ubyte *) original_image_p, 640, 448);
    screen_shot_num++;

    dbg_free(original_image_p);
    dbg_free(odst1);
    dbg_free(odst2);
}
