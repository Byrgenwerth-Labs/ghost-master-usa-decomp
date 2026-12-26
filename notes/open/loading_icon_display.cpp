// loading_icon_display, GhostMaster/PS2/T_Misc/LoadIcon.cpp, lines 156 to 230. OPEN: 2 of 209 instructions. The original has `move a0,sp` (the first argument of sceGifPkInit,
// line 173) in front of `move s2,v0` (dmaGIF, line 165), ours the other way round. The records are the same.
// Tried without effect: dmaGIF set where it is declared, a cast of the result, the three locals in another order, the address of mem in a local or in two steps, casts to u_long
// and int, `do {} while`, `for`, mem as u_long128, `u` set in a statement of its own, a test of the channel. `|` as `+`, and the channel in front of the wait, are further away.
// It stands between kill_loading_icon and vsync_callback.

/*
================
loading_icon_display

Draws the icon as one rectangle, by itself, past the lists of the rest of the game. It gets narrower and wider, so it seems to turn.
In the packet each value stands in front of the number of the register of the graphics chip that gets it
================
*/
void loading_icon_display()
{
    static unsigned long long mem[52];
    int u = icon_u_table[vsync_count % 60] << 4;
    sceDmaChan *dmaGIF;
    sceGifPacket gif_pkt;

    // Until the graphics chip has taken all that it was sent
    while ((*D2_CHCR & 0x100) && (*GIF_STAT & 0xc00)) {
    }

    dmaGIF = sceDmaGetChan(2);

    sceGifPkInit(&gif_pkt, (u_long128 *) ((u_int) mem | 0x20000000));
    sceGifPkReset(&gif_pkt);

    // The tag: twelve pairs, and then the end
    sceGifPkAddGsData(&gif_pkt, 0x100000000000800c);
    sceGifPkAddGsData(&gif_pkt, 14);

    sceGifPkAddGsData(&gif_pkt, 5);
    sceGifPkAddGsData(&gif_pkt, 8);                 // CLAMP_1

    sceGifPkAddGsData(&gif_pkt, blend_mode_table[icon_bm >> 20].texa);
    sceGifPkAddGsData(&gif_pkt, 59);                // TEXA

    sceGifPkAddGsData(&gif_pkt, icon_tex1);
    sceGifPkAddGsData(&gif_pkt, 20);                // TEX1_1

    sceGifPkAddGsData(&gif_pkt, icon_tex0 | blend_mode_table[icon_bm >> 20].tcc);
    sceGifPkAddGsData(&gif_pkt, 6);                 // TEX0_1

    sceGifPkAddGsData(&gif_pkt, blend_mode_table[icon_bm >> 20].test);
    sceGifPkAddGsData(&gif_pkt, 71);                // TEST_1

    sceGifPkAddGsData(&gif_pkt, blend_mode_table[icon_bm >> 20].alpha);
    sceGifPkAddGsData(&gif_pkt, 66);                // ALPHA_1

    sceGifPkAddGsData(&gif_pkt, 0x156);             // a sprite with texture and blending
    sceGifPkAddGsData(&gif_pkt, 0);                 // PRIM

    sceGifPkAddGsData(&gif_pkt, 0x3f80000080808080);
    sceGifPkAddGsData(&gif_pkt, 1);                 // RGBAQ

    sceGifPkAddGsData(&gif_pkt, 0x200020);
    sceGifPkAddGsData(&gif_pkt, 3);                 // UV

    sceGifPkAddGsData(&gif_pkt, (u_long) (icon_pos_x[0] - u) | ((u_long) icon_pos_y[0] << 16) | ((u_long) 0xffffffff << 32));
    sceGifPkAddGsData(&gif_pkt, 5);                 // XYZ2

    sceGifPkAddGsData(&gif_pkt, (u_long) (icon_tex_w << 4) | ((u_long) (icon_tex_h << 4) << 16));
    sceGifPkAddGsData(&gif_pkt, 3);                 // UV

    sceGifPkAddGsData(&gif_pkt, (u_long) (icon_pos_x[0] + u) | ((u_long) icon_pos_y[1] << 16) | ((u_long) 0xffffffff << 32));
    sceGifPkAddGsData(&gif_pkt, 5);                 // XYZ2

    sceGifPkTerminate(&gif_pkt);
    sceDmaSendN(dmaGIF, (void *) ((u_int) gif_pkt.pBase & 0xfffffff), sceGifPkSize(&gif_pkt));

    while ((*D2_CHCR & 0x100) && (*GIF_STAT & 0xc00)) {
    }

    display_mgr.swap_buffers(false);
}
