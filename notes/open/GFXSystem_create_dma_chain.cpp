// OPEN: GFXSystem.cpp, behind default_prim and trans_prim. 8 of 590 instructions differ, all of them only in the place of a number on the stack;
// the records are the same.
// The places 0x9690 to 0x969C hold num_upacks + 1, verts_to_go - real_verts_to_add, v + real_verts_to_add and num_copy_verts + 2 over the loops.
// The original gives them out in another order. The compiler goes in the order of a hash over the numbers of its registers, so the original has six
// or seven registers less in front of real_verts_to_add, or a slightly longer function.
// Tried: six forms of the minimum, base_p from mesh_dma_p and from &buffer[0], the last statements in other orders, forms of add_unpack, add_data
// and add_nop, each store into gif_tag left out (all of them are needed), the equal cases joined (37 differ), the third unpack as add_unpack(0x6E,
// .., true) (24 differ).

/*
================
GFXSystem::create_dma_chain

Builds the packets that draw the strip, twice: one is drawn while create_verts writes the other. The vector unit takes 16 corners at a time,
so a longer strip is cut, and every piece begins with the last two corners of the one before. The corners' places in the packets are kept
================
*/
void GFXSystem::create_dma_chain(GfxMesh *gfx_mesh_p, lbool textured)
{
    unsigned char buffer[24576];
    gfx_ps2_vert_glue_s local_copy_verts_p[128];
    gfx_ps2_vert_glue_s local_vert_offsets_p[1024];
    MeshDma *mesh_dma_p = (MeshDma *) buffer;

    memset(mesh_dma_p, 0, sizeof(MeshDma));

    Vif1_packet vif1;
    gif_tag_s gif_tag;

    vif1.start_packet((ulong *) mesh_dma_p->get_dma_p(), (sizeof(buffer) - sizeof(MeshDma)) / 16);
    vif1.start_tag(6, 0, NULL);                         // DMA tag "ret"
    vif1.add_nop(2);

    gif_tag.eop = 1;
    gif_tag.pre = 1;

    Vec4 arse(0.0f, 0.0f, 0.0f, 1.0f);

    set_pivot(arse);

    switch (gfx_mesh_p->m_blend_mode) {
    case 0x500000:
        gif_tag.prim = trans_prim[textured & 1];
        break;
    case 0x200000:
        gif_tag.prim = default_prim[textured & 1];
        break;
    case 0x300000:
        gif_tag.prim = trans_prim[textured & 1];
        break;
    case 0x400000:
        gif_tag.prim = trans_prim[textured & 1];
        break;
    default:
        gif_tag.prim = default_prim[textured & 1];
        break;
    }
    gif_tag.id = 0;
    gif_tag.flg = 0;
    gif_tag.nloop = 0;
    gif_tag.nreg = 3;
    gif_tag.regs0 = 2;                                  // the texture's place
    gif_tag.regs1 = 1;                                  // the colour
    gif_tag.regs2 = 5;                                  // the corner

    int verts_to_go = gfx_mesh_p->m_num_verts;
    int num_upacks = 0;
    QWdata *params_p;
    int v = 0;
    int num_copy_verts = 0;
    int add_copy_verts = 0;
    ulong *base_p = (ulong *) buffer;
    int real_verts_to_add;
    int dma_verts_to_add;

    while (verts_to_go) {
        real_verts_to_add = 16 - add_copy_verts;
        if (verts_to_go < real_verts_to_add) {
            real_verts_to_add = verts_to_go;
        }
        dma_verts_to_add = real_verts_to_add + add_copy_verts;

        vif1.add_nop(3);

        // The GIF tag and the corners
        vif1.reset_unpack(0x8000);
        vif1.add_unpack(0x6C, dma_verts_to_add + 2, false);
        params_p = (QWdata *) vif1.skip_qwords(1);
        vif1.add_qword_data(&gif_tag, 1);
        params_p->ui32[0] = dma_verts_to_add;
        if (add_copy_verts) {
            local_copy_verts_p[num_copy_verts].vert = (vif1.skip_qwords(1) - base_p) | ((v - 2) << 16);
            local_copy_verts_p[num_copy_verts + 1].vert = (vif1.skip_qwords(1) - base_p) | ((v - 1) << 16);
        }
        for (int j = 0; j < real_verts_to_add; j++) {
            local_vert_offsets_p[v + j].vert = vif1.skip_qwords(1) - base_p;
        }

        // Where the texture lies on them
        vif1.reset_unpack(0x803F);
        vif1.add_unpack(0x65, dma_verts_to_add, false);
        if (add_copy_verts) {
            local_copy_verts_p[num_copy_verts].uv = vif1.skip_data(1) - base_p;
            local_copy_verts_p[num_copy_verts + 1].uv = vif1.skip_data(1) - base_p;
        }
        for (int j = 0; j < real_verts_to_add; j++) {
            local_vert_offsets_p[v + j].uv = vif1.skip_data(1) - base_p;
        }

        // Their colours, without a sign
        vif1.reset_unpack(0x80B9);
        vif1.add_data(0x6E00C0B9 | (dma_verts_to_add << 16));
        if (add_copy_verts) {
            local_copy_verts_p[num_copy_verts].col = vif1.skip_data(1) - base_p;
            local_copy_verts_p[num_copy_verts + 1].col = vif1.skip_data(1) - base_p;
        }
        for (int j = 0; j < real_verts_to_add; j++) {
            local_vert_offsets_p[v + j].col = vif1.skip_data(1) - base_p;
        }

        if (add_copy_verts) {
            num_copy_verts += 2;
        }
        v += real_verts_to_add;
        verts_to_go -= real_verts_to_add;
        vif1.add_data(0x17000000);                      // MSCNT: the program goes on
        num_upacks++;
        add_copy_verts = 2;
    }
    vif1.end_tag();
    vif1.end_packet();
    mesh_dma_p->set_num_unpack(num_upacks);

    int size = vif1.get_size_in_bytes() + sizeof(MeshDma);

    gfx_mesh_p->m_dma_buffers[0] = (ulong *) dbg_malloc(0, size * 2, 841, __FILE__, "GfxDma");
    gfx_mesh_p->m_dma_buffers[1] = (ulong *) ((ubyte *) gfx_mesh_p->m_dma_buffers[0] + size);
    memcpy(gfx_mesh_p->m_dma_buffers[0], buffer, size);
    memcpy(gfx_mesh_p->m_dma_buffers[1], buffer, size);

    gfx_mesh_p->m_vert_offsets_p = (gfx_ps2_vert_glue_s *) dbg_malloc(0, v * sizeof(gfx_ps2_vert_glue_s), 851, __FILE__, "GfxVerts");
    memcpy(gfx_mesh_p->m_vert_offsets_p, local_vert_offsets_p, v * sizeof(gfx_ps2_vert_glue_s));
    if (num_copy_verts) {
        gfx_mesh_p->m_num_copy_verts = num_copy_verts;
        gfx_mesh_p->m_copy_vert_offsets_p = (gfx_ps2_vert_glue_s *) dbg_malloc(0, num_copy_verts * sizeof(gfx_ps2_vert_glue_s),
                861, __FILE__, "GfxCopyVerts");
        memcpy(gfx_mesh_p->m_copy_vert_offsets_p, local_copy_verts_p, num_copy_verts * sizeof(gfx_ps2_vert_glue_s));
    }
}
