// vif1.cpp -- builds packets for the vector units and the graphics chip, and sends them. A packet is a chain of DMA tags, each with its data behind it

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"
#include "vif1.h"
#include "Vector.h"

Vif1_packet vifpacket;

/*
================
Vif1_packet::add_qword_data

Copies 16 bytes. Returns where they lie in the packet, as the next functions do
================
*/
ulong *Vif1_packet::add_qword_data(void *data_p)
{
    ulong *ret_p = m_current_address_p;

    *m_current_address_p++ = ((ulong *) data_p)[0];
    *m_current_address_p++ = ((ulong *) data_p)[1];
    *m_current_address_p++ = ((ulong *) data_p)[2];
    *m_current_address_p++ = ((ulong *) data_p)[3];
    return ret_p;
}

/*
================
Vif1_packet::add_qword_data

Copies count times 16 bytes
================
*/
ulong *Vif1_packet::add_qword_data(void *data_p, int count)
{
    ulong *ret_p = m_current_address_p;

    memcpy(m_current_address_p, data_p, count * 16);
    m_current_address_p += count * 4;
    return ret_p;
}

/*
================
Vif1_packet::add_dword_data

Copies 8 bytes
================
*/
ulong *Vif1_packet::add_dword_data(void *data_p)
{
    ulong *ret_p = m_current_address_p;

    *(u_long *) m_current_address_p = *(u_long *) data_p;
    m_current_address_p += 2;
    return ret_p;
}

/*
================
Vif1_packet::add_dword_data_value
================
*/
ulong *Vif1_packet::add_dword_data_value(u_long data)
{
    ulong *ret_p = m_current_address_p;

    *(u_long *) m_current_address_p = data;
    m_current_address_p += 2;
    return ret_p;
}

/*
================
Vif1_packet::start_tag

Begins a DMA tag. id is the kind: 1 the data stand behind it, 3 and 4 they stand at src_address_p, 5 calls the chain there, 6 returns, 7 is the last one.
What is added up to end_tag belongs to it
================
*/
void Vif1_packet::start_tag(ulong id, ulong qwc, void *src_address_p)
{
    if (m_tag_p) {
        SHUT_DOWN("Vif1 Tag Already Active!", 170)
    }

    m_current_address_p[0] = m_current_address_p[1] = 0;
    m_tag_p = (source_chain_dma_tag_s *) m_current_address_p;
    m_current_address_p += 2;

    m_tag_p->id = id;
    m_tag_p->addr = (ulong) src_address_p;
    m_tag_p->qwc = qwc;
}

/*
================
Vif1_packet::get_align_value

How many words are missing up to the next 16 bytes
================
*/
int Vif1_packet::get_align_value()
{
    int pad = (ulong) m_current_address_p & 0xF;

    if (pad) {
        pad = (16 - pad) >> 2;
    }
    return pad;
}

/*
================
Vif1_packet::align

Fills up to the next 16 bytes with NOPs
================
*/
void Vif1_packet::align()
{
    ulong pad = (ulong) m_current_address_p & 0xF;

    if (pad) {
        pad = (16 - pad) >> 2;
        while (pad--) {
            add_nop();
        }
    }
}

/*
================
Vif1_packet::end_tag

Ends the tag and writes the size of the data into it. The kinds without data of their own (0, 3 and 4) keep the size that start_tag was given
================
*/
void Vif1_packet::end_tag()
{
    align();

    switch (m_tag_p->id) {
    case 0:
    case 3:
    case 4:
        break;
    default: {
        ulong bytes;

        bytes = (ulong) m_current_address_p - (ulong) m_tag_p;
        m_tag_p->qwc = (bytes >> 4) - 1;
    }
    }
    m_tag_p = NULL;
}

/*
================
Vif1_packet::start_packet

Begins a packet in the memory given, which has room for qword_size times 16 bytes. In the fast memory of the processor (0x70000000, 16 KB)
addresses need the highest bit for the DMA
================
*/
void Vif1_packet::start_packet(ulong *base_address_p, int qword_size)
{
    m_base_address_p = base_address_p;
    m_qword_size = qword_size;
    m_current_address_p = base_address_p;

    if ((ulong) base_address_p < 0x70000000 || (ulong) base_address_p >= 0x70004000) {
        m_spr_mem_or = 0;
        m_spr_mem_and = 0x0FFFFFFF;
    } else {
        m_spr_mem_or = 0x80000000;
        m_spr_mem_and = 0xFFFFFFFF;
    }

    m_tag_p = NULL;
    m_num_direct_regs = 0;
    m_direct_vif_code_p = NULL;
    m_direct_gif_tag_p = NULL;
}

/*
================
Vif1_packet::end_packet

Adds the tag that ends the chain, and returns its place. Stops the game when the packet has grown out of its memory
================
*/
ulong *Vif1_packet::end_packet()
{
    ulong *ret_p = m_current_address_p;

    start_tag(7, 0, NULL);
    end_tag();

    m_last_completed_qwc = (int) ((ulong) m_current_address_p - (ulong) m_base_address_p) >> 4;
    if (m_last_completed_qwc >= m_qword_size) {
        SHUT_DOWN("Vif Packet Overflow!", 321)
    }
    return ret_p;
}

/*
================
Vif1_packet::call_vif1_dma

Adds the data of another packet, without a copy: a tag that points to them
================
*/
ulong *Vif1_packet::call_vif1_dma(Vif1_packet &vif_to_call)
{
    ulong *ret_p = m_current_address_p;
    source_chain_dma_tag_s *tag_p = (source_chain_dma_tag_s *) vif_to_call.get_base_address();    // our name

    start_tag(3, tag_p->qwc, (void *) (((ulong) &tag_p[1] & m_spr_mem_and) | m_spr_mem_or));
    end_tag();
    return ret_p;
}

/*
================
Vif1_packet::get_as_dma_ref

The tag that call_vif1_dma would add, for a packet that is built elsewhere
================
*/
source_chain_dma_tag_s Vif1_packet::get_as_dma_ref(Vif1_packet &vif_to_call)
{
    source_chain_dma_tag_s tag;
    source_chain_dma_tag_s *tag_p = (source_chain_dma_tag_s *) vif_to_call.get_base_address();    // our name

    memset(&tag, 0, sizeof(tag));

    tag.id = 3;
    tag.addr = ((ulong) &tag_p[1] & m_spr_mem_and) | m_spr_mem_or;
    tag.qwc = tag_p->qwc;
    return tag;
}

/*
================
Vif1_packet::send_packet_vif0

Sends the packet to vector unit 0. blocking waits until everything has arrived. Returns 0 when the packet is empty
================
*/
ulong Vif1_packet::send_packet_vif0(bool blocking)
{
    if (m_current_address_p == m_base_address_p) {
        return 0;
    }

    *D0_QWC = 0;
    *D0_TADR = ((ulong) m_base_address_p & m_spr_mem_and) | m_spr_mem_or;
    *D_STAT = 1;

    FlushCache(0);
    SYNC();
    *D0_CHCR = 0x145;    // start, chain of tags, from the memory, with the tags' own data

    if (blocking) {
        sceGsSyncPath(0, 0);
    }
    return 1;
}

/*
================
Vif1_packet::send_packet_vif1

The same for vector unit 1
================
*/
ulong Vif1_packet::send_packet_vif1(bool blocking)
{
    if (m_current_address_p == m_base_address_p) {
        return 0;
    }

    *D1_QWC = 0;
    *D1_TADR = ((ulong) m_base_address_p & m_spr_mem_and) | m_spr_mem_or;
    *D_STAT = 2;

    FlushCache(0);
    SYNC();
    *D1_CHCR = 0x145;

    if (blocking) {
        sceGsSyncPath(0, 0);
    }
    return 1;
}

/*
================
Vif1_packet::skip_qwords

Leaves room for qwc_to_skip times 16 bytes and returns its place
================
*/
ulong *Vif1_packet::skip_qwords(ulong qwc_to_skip)
{
    ulong *ret_p = m_current_address_p;

    m_current_address_p += qwc_to_skip * 4;
    return ret_p;
}

/*
================
Vif1_packet::skip_data

Leaves room for ints_to_skip words and returns its place
================
*/
ulong *Vif1_packet::skip_data(ulong ints_to_skip)
{
    ulong *ret_p = m_current_address_p;

    m_current_address_p += ints_to_skip;
    return ret_p;
}

/*
================
Vif1_packet::send_micro_code_vif0

Sends a program to vector unit 0 and waits until it is there. The program stands in the memory as a chain of tags
================
*/
void Vif1_packet::send_micro_code_vif0(ulong *micro_code_cpu_mem_address)
{
    *D0_QWC = 0;
    *D0_TADR = (ulong) micro_code_cpu_mem_address & 0x0FFFFFFF;
    *D_STAT = 1;
    FlushCache(0);
    SYNC();
    *D0_CHCR = 0x145;

    sceGsSyncPath(0, 0);
}

/*
================
Vif1_packet::send_micro_code_vif1

The same for vector unit 1
================
*/
void Vif1_packet::send_micro_code_vif1(ulong *micro_code_cpu_mem_address)
{
    *D1_QWC = 0;
    *D1_TADR = (ulong) micro_code_cpu_mem_address & 0x0FFFFFFF;
    *D_STAT = 2;
    FlushCache(0);
    SYNC();
    *D1_CHCR = 0x145;

    sceGsSyncPath(0, 0);
}

/*
================
Vif1_packet::add_microcode

Calls a program for the vector unit, which stands in the memory as a chain of tags
================
*/
void Vif1_packet::add_microcode(u_long128 &start_address)
{
    start_tag(5, 0, (void *) ((ulong) &start_address & 0x0FFFFFFF));
    add_nop();
    add_nop();
    end_tag();
}

/*
================
Vif1_packet::display_vif_stat

Prints what the way to a vector unit (0 or 1) and the way to the graphics chip are doing, bit by bit of their registers
================
*/
void Vif1_packet::display_vif_stat(int vif0_or_vif1)
{
    ulong stat;
    char string[512] = "";

    if (vif0_or_vif1 == 0) {
        stat = *VIF0_STAT;
    } else {
        stat = *VIF1_STAT;
    }

    scePrintf("***************************\n");
    scePrintf("*        VIF%d STATE\n", vif0_or_vif1);
    scePrintf("***************************\n");

    switch (stat & 3) {
    case 0:
        strcat(string, "Idle\n");
        break;
    case 1:
        strcat(string, "Waits For Data Following VIF Code\n");
        break;
    case 2:
        strcat(string, "Decoding VIF Code\n");
        break;
    case 3:
        strcat(string, "Decomressing/Transfering Data Following Vif Code\n");
        break;
    }

    if (vif0_or_vif1) {
        if (stat & 8) {
            strcat(string, "Waiting For Enf Of GIF Transfer\n");
        }
        if (stat & 0x80) {
            strcat(string, "Using Base/Offset Double Buffering\n");
        }
    }
    if (stat & 4) {
        strcat(string, "Executing a VU Program\n");
    }
    if (stat & 0x40) {
        strcat(string, "MARK Detected\n");
    }
    if (stat & 0x100) {
        strcat(string, "Stalled By STOP\n");
    }
    if (stat & 0x200) {
        strcat(string, "Stalled By Force Break\n");
    }
    if (stat & 0x400) {
        strcat(string, "Stalled By i Bit\n");
    }
    if (stat & 0x800) {
        strcat(string, "i Bit Detected\n");
    }
    if (stat & 0x1000) {
        strcat(string, "DMA Tag Mismatch Error(DMA Tag Detected In Vif Packet)\n");
    }
    if (stat & 0x2000) {
        strcat(string, "VIF Code Error (Undefined VIF Code)\n");
    }

    if (vif0_or_vif1) {
        if (stat & 0x800000) {
            strcat(string, "VIF1-FIFO Dir = Main/Spr->VIF1 )\n");
        } else {
            strcat(string, "VIF1-FIFO Dir = VIF1->Main/Spr )\n");
        }
    } else {
        char string2[256];
        ulong qwc;

        qwc = stat >> 24 & 0xF;
        if (qwc) {
            sprintf(string2, "%d of Effective Qword Data in VIF-FIFO (0 = Empty, 8 = Full\n", qwc);
            strcat(string, string2);
        }
    }
    scePrintf(string);

    stat = *GIF_STAT;
    string[0] = 0;

    scePrintf("***************************\n");
    scePrintf("*        GIF STATE        *\n");
    scePrintf("***************************\n");
    scePrintf("Gif Stat = %08x\n", stat);

    if (stat & 1) {
        strcat(string, "PATH3 Mask, Masked By MR3 flag of GIF_MODE Reg\n");
    }
    if (stat & 2) {
        strcat(string, "PATH3 VIF Mask, Masked By MSKPATH3 of VIF\n");
    }
    if (stat & 4) {
        strcat(string, "PATH3 IMT, Intermittent Mode\n");
    } else {
        strcat(string, "PATH3 IMT, Continuous Mode\n");
    }
    if (stat & 8) {
        strcat(string, "Transfer Stopped By PSE Flag of GIF_MODE Reg\n");
    }
    if (stat & 0x20) {
        strcat(string, "Interrupted  Transfer Via PATH 3\n");
    }
    if (stat & 0x40) {
        strcat(string, "Request To Wait For Processing In PATH 3\n");
    }
    if (stat & 0x80) {
        strcat(string, "Request To Wait For Processing In PATH 2\n");
    }
    if (stat & 0x100) {
        strcat(string, "Request To Wait For Processing In PATH 1\n");
    }

    strcat(string, "Output Path ");
    strcat(string, stat & 0x200 ? "Idle\n" : "Outputting Data\n");

    // BUG: the two bits aren't moved down, so this only ever finds 0
    switch (stat & 0xC00) {
    case 0:
        strcat(string, "Transfer Idle\n");
        break;
    case 1:
        strcat(string, "Transferring Via PATH 1\n");
        break;
    case 2:
        strcat(string, "Transferring Via PATH 2\n");
        break;
    case 3:
        strcat(string, "Transferring Via PATH 3\n");
        break;
    }

    strcat(string, "Transfer Dir ");
    if (stat & 0x1000) {
        strcat(string, "GS to EE\n");
    } else {
        strcat(string, "EE To GS\n");
    }

    char temp[16];

    strcat(string, "Effective Data Count In GIF-FIFO = ");
    sprintf(temp, "%d\n", 0);    // always 0: the count isn't read
    strcat(string, temp);
    scePrintf(string);
}

/*
================
Vif1_packet::draw_debug_info

Shows on the screen how full the packet was the last time, as numbers and as a bar. y is the upper edge
================
*/
void Vif1_packet::draw_debug_info(char *description_p, float y)
{
    float use_normal;
    float z = 0.004f;    // our name

    dbg_text_set_size(8.0f);
    dbg_text_set_pos(0.0f, y, z);

    if (get_max_qwc()) {
        use_normal = (float) get_last_completed_qwc() / (float) get_max_qwc();
    } else {
        use_normal = 0.0f;
    }

    dbg_printf("%s\n\n", description_p);
    dbg_printf("Maximum QWORD Possible       = %d (%x) = %0.2f Kb\n", get_max_qwc(), get_max_qwc(), get_max_qwc() / 64.0f);
    dbg_printf("Last Completed QWORD Count   = %d (%x) = %0.2f Kb\n", get_last_completed_qwc(), get_last_completed_qwc(),
            get_last_completed_qwc() / 64.0f);
    dbg_printf("Percentage Used              = %0.2f%%\n", use_normal * 100.0f);

    Vec4 pos(20.0f, y + 56.0f, z, 1.0f);

    draw_screen_space_rectangle(pos, 600.0f, 8.0f, 40, 40, 40, false, 128);
    pos.z -= 0.001f;
    draw_screen_space_rectangle(pos, use_normal * 600.0f, 8.0f, 0, 128, 0, false, 128);
}

/*
================
Vif1_packet::start_direct

Begins a list of registers for the graphics chip, which add_direct_reg fills and end_direct ends. Its VIF code (DIRECT) stands in the last of four
words, so that the list itself begins at a multiple of 16
================
*/
void Vif1_packet::start_direct()
{
    // one register for each entry (the one with the number 14: address and value), nothing behind it yet
    static gif_tag_s gif_tag = { 1, 0, 0, 0, 0, 0, 0, 1, 14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

    align();
    add_nop(3);

    m_num_direct_regs = 0;
    m_direct_vif_code_p = add_data(0);
    m_direct_gif_tag_p = (gif_tag_s *) add_qword_data(&gif_tag);
    m_direct_gif_tag_p->eop = 0;
}

/*
================
Vif1_packet::set_direct_eop

Marks the list as the last of its picture packet, so that another way may use the graphics chip afterwards
================
*/
void Vif1_packet::set_direct_eop()
{
    m_direct_gif_tag_p->eop = 1;
}

/*
================
Vif1_packet::add_direct_reg
================
*/
QWdata *Vif1_packet::add_direct_reg(u_long reg_index, u_long data)
{
    QWdata *data_p;

    data_p = (QWdata *) skip_qwords(1);
    data_p->ul64[0] = data;
    data_p->ul64[1] = reg_index;
    m_num_direct_regs++;
    return data_p;
}

/*
================
Vif1_packet::end_direct

Writes the number of registers into the VIF code and the tag of the list
================
*/
void Vif1_packet::end_direct()
{
    *m_direct_vif_code_p = (int) (m_num_direct_regs + 1) | 0x51000000;
    m_direct_gif_tag_p->nloop = m_num_direct_regs;

    m_direct_vif_code_p = NULL;
    m_direct_gif_tag_p = NULL;
    m_num_direct_regs = 0;
}
