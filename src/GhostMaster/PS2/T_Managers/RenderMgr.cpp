// RenderMgr.cpp -- what the PS2 draws in a frame: makes the packets of the sorted meshes and sprites, for vector unit 1 and the graphics chip. There are
// two buffers for them: one is filled while the other one is sent

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "DisplayMgr.h"
#include "BaseDisplayMgr.h"
#include "MiniFindpath.h"
#include "Sprite.h"
#include "Matrix.h"
#include "Vector.h"
#include "geom3d.h"
#include "List.h"
#include "RenderMgr.h"
#include "BaseRenderMgr.h"
#include "TextureMgr.h"
#include "BaseTextureMgr.h"
#include "CameraMgr.h"
#include "BaseCamera.h"
#include "SceneGraph.h"
#include "Frustum.h"
#include "vif1.h"
#include "MeshDma.h"

Vec4 bg_zero_pivot(0.0f, 0.0f, 0.0f);

RenderMgr render_mgr;

// for meshes that have no matrix of their own. guess: the last number, a million, only makes it differ from every real matrix
float bg_zero_local_matrix[16] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1000000.0f };
vu1_light_matrix_s zero_light_matrix = { 0, 1.0f, 0, 0, { { { { 0.0f, 0.0f, 0.0f, 1.0f } } } } };

// the corners of a sprite's picture
float quad_sts[16] = {
    0.0f, 0.0f, 1.0f, 0.0f,
    1.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 1.0f, 0.0f,
    1.0f, 1.0f, 1.0f, 0.0f
};

// where the program for meshes goes on, for each kind of mesh: how it draws, and how it cuts a strip at the edge of the view
mc_jmp_entry_t mc_jump_table[8] = {
    { (u_int) &bg_not_clipped >> 3, (u_int) &bg_line_case_0 >> 3, (u_int) &bg_edge_case_0 >> 3 },
    { (u_int) &bg_clipped >> 3, (u_int) &bg_line_case_2 >> 3, (u_int) &bg_edge_case_4 >> 3 },
    { (u_int) &bg_gband_clipped >> 3, (u_int) &bg_line_case_1 >> 3, (u_int) &bg_edge_case_2 >> 3 },
    { (u_int) &bg_shadow_texture >> 3, (u_int) &bg_line_case_3 >> 3, (u_int) &bg_edge_case_6 >> 3 },
    { (u_int) &bg_shadow_bg >> 3, 0, (u_int) &bg_edge_case_1 >> 3 },
    { (u_int) &bg_dummy >> 3, 0, (u_int) &bg_edge_case_5 >> 3 },
    { (u_int) &bg_dummy >> 3, 0, (u_int) &bg_edge_case_3 >> 3 },
    { (u_int) &bg_dummy >> 3, 0, (u_int) &bg_edge_case_7 >> 3 }
};
unsigned long vu1_bg_render_table[2] = { (int) &bg_renderer_init >> 3, (int) &bg_renderer_change_mode >> 3 };

// indexed by the blend mode: the registers TEST, ALPHA and TEXA, and the bit of TEX0 that says that the texture's alpha counts
bms_s blend_mode_table[12] = {
    { 0, 0, 0, 0 },
    { SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL), 0, 0x8000008080, 0 },
    { SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL), 0, 0x8000008080, 0x400000000 },
    { SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL), 0x48, 0x8000008080, 0 },
    { SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL), 0x80000000A1, 0x8000008080, 0 },
    { SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL), 0x44, 0x8000008080, 0x400000000 },
    { SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL), 0x8000000081, 0x8000008080, 0 },
    { SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL), 0x44, 0x8000008080, 0x400000000 },
    { SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL), 0x44, 0x8000008080, 0x400000000 },
    { SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL), 0, 0x8000008080, 0 },
    { SCE_GS_SET_TEST(1, 0, 0, 2, 0, 0, 1, SCE_GS_ZGEQUAL), 0, 0x8000008080, 0 },
    { SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL), 0x44, 0x8000008080, 0x400000000 }
};

static gif_tag_s sprite_gif_tags[4] = {
    { 0, 1, 0, 0, 1, 22, 0, 5, 2, 1, 5, 2, 5 },
    { 0, 1, 0, 0, 1, 19, 0, 13, 2, 1, 5, 2, 5, 2, 5, 2, 5, 2, 5, 2, 5 },
    { 0, 1, 0, 0, 1, 86, 0, 5, 2, 1, 5, 2, 5 },
    { 0, 1, 0, 0, 1, 83, 0, 13, 2, 1, 5, 2, 5, 2, 5, 2, 5, 2, 5, 2, 5 }
};

lbool debug_bg_microcode = 0;
ulong context2_tex_id = 6;
int context2_blend_mode = 5 << 20;

// how finely a strip is cut into smaller ones near the edge of the view: set_context2 sets the borders
subdiv_data_s subdiv_variables = {
    { 1.0f, 0.0f, 1, 0.0f, 1.0e8f, 0.0f, 4095.0f, 4095.0f },
    { 1.0f, 0.0f, 0, 0.0f, 1.0e8f, 0.0f, 4095.0f, 4095.0f }
};
gif_tag_s context2_gif_tag = { 0, 1, 0, 0, 1, 604, 0, 3, 2, 1, 5 };

/*
================
RenderMgr::set_context2

Sets the second set of the graphics chip's drawing registers. Meshes that are drawn a second time use it, for light that is added to them
================
*/
void RenderMgr::set_context2()
{
    subdiv_variables.inner.min_x = 2048.0f - g_guard_band_inner_w * 0.5f;
    subdiv_variables.inner.min_y = 2048.0f - g_guard_band_inner_h * 0.5f;
    subdiv_variables.inner.near = camera_mgr.get_near_clip();
    subdiv_variables.inner.size_x = 2048.0f + g_guard_band_inner_w * 0.5f;
    subdiv_variables.inner.size_y = 2048.0f + g_guard_band_inner_h * 0.5f;
    subdiv_variables.inner.size_z = camera_mgr.get_far_clip();

    subdiv_variables.outer.min_x = 2048.0f - g_guard_band_w * 0.5f;
    subdiv_variables.outer.min_y = 2048.0f - g_guard_band_h * 0.5f;
    subdiv_variables.outer.near = camera_mgr.get_near_clip();
    subdiv_variables.outer.size_x = 2048.0f + g_guard_band_w * 0.5f;
    subdiv_variables.outer.size_y = 2048.0f + g_guard_band_h * 0.5f;
    subdiv_variables.outer.size_z = camera_mgr.get_far_clip();

    if (dbg_subdiv_as_wireframe) {
        context2_gif_tag.prim = 2;
    } else {
        context2_gif_tag.prim = 91;
    }

    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_tag(1, 0, NULL);

    bms_s &bm = blend_mode_table[context2_blend_mode >> 20];

    vif.start_direct();

    u_long tex0;

    if (texture_mgr.has_alpha_channel(context2_tex_id)) {
        tex0 = texture_mgr.get_tex0_registers(context2_tex_id) | bm.tcc;
    } else {
        tex0 = texture_mgr.get_tex0_registers(context2_tex_id);
    }

    vif.add_direct_reg(SCE_GS_TEX0_2, tex0);
    vif.add_direct_reg(SCE_GS_TEX1_2, texture_mgr.get_tex1_registers(context2_tex_id));
    vif.add_direct_reg(SCE_GS_TEST_2, bm.test);
    vif.add_direct_reg(SCE_GS_ALPHA_2, bm.alpha);

    vif.add_direct_reg(SCE_GS_FRAME_2, display_mgr.get_back_buffer_gs_base_pointer() | 640 / 64 << 16);
    vif.add_direct_reg(SCE_GS_TEST_2, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    vif.add_direct_reg(SCE_GS_SCISSOR_2, SCE_GS_SET_SCISSOR(0, 639, 0, 447));
    vif.add_direct_reg(SCE_GS_CLAMP_1, 0);    // BUG: guess: CLAMP_2 is meant. Both are 0 here

    vif.add_direct_reg(SCE_GS_XYOFFSET_2, SCE_GS_SET_XYOFFSET((4096 - display_mgr.get_width()) / 2 << 4, (4096 - display_mgr.get_height()) / 2 << 4));
    vif.add_direct_reg(SCE_GS_ZBUF_2, (display_mgr.get_z_buffer_gs_base_pointer() | SCE_GS_PSMZ32 << 24) | (u_long) 1 << 32);

    vif.set_direct_eop();
    vif.end_direct();
    vif.end_tag();
}

int num_obj_matrices = 0;

/*
================
RenderMgr::reset_display_list_stuff
================
*/
void RenderMgr::reset_display_list_stuff()
{
    num_obj_matrices = 0;
}

/*
================
RenderMgr::init
================
*/
bool RenderMgr::init()
{
    if (!BaseRenderMgr::init()) {
        return false;
    }
    m_last_field = 2;
    m_fill_buffer = 0;

    m_dma_buf_qwc = 0x7800;

    m_frame_mode = display_mgr.get_display_mode() == PS2DISP_FRAME;
    m_wait_draw_mode = 0;

    // addresses past the cache: 0x20000000
    m_dma_buffer[0] = (QWdata *) ((u_int) dbg_malloc(64, 0x7800 * sizeof(QWdata), 738, __FILE__, "r_mgr:dma_buffer0") & 0x0FFFFFFF | 0x20000000);

    m_dma_buffer[1] = (QWdata *) ((u_int) dbg_malloc(64, m_dma_buf_qwc * sizeof(QWdata), 740, __FILE__, "r_mgr:dma_buffer1") & 0x0FFFFFFF
            | 0x20000000);

    create_mskpath3_dma_call();

    start_vif();
    set_context2();

    enable_drawing();
    return true;
}

/*
================
RenderMgr::execute

Draws a frame
================
*/
bool RenderMgr::execute()
{
    profiler.new_profile("RenderMgr::execute");

    begin_scene();

    if (!BaseRenderMgr::execute()) {
        return false;
    }

    profiler.start_profile("camera_mgr.execute()");
    camera_mgr.execute();

    if (g_scene_graph.get_level_p()) {
        profiler.start_profile("Add Scene Graph To Disp List");
        g_scene_graph.render();
    }

    reset_drop_shadows();

    if (drawing_enabled()) {
        profiler.start_profile("render_entities");
        object_mgr.render_entities();

        if (m_num_mesh_qsort_nodes) {
            profiler.start_profile("Sort Mesh Nodes");
            sort_mesh_nodes();
            if (dbg_bg_meshes) {
                display_qsort_node_info();
            }
        }

        if (m_num_mesh_qsort_nodes) {
            profiler.start_profile("build_world_dma");
            build_world_dma(0);
        }

        if (dbg_draw_sprite_switch && m_num_sprite_qsort_nodes) {
            profiler.start_profile("Sort Sprite Nodes");
            sort_sprite_nodes();
            profiler.start_profile("build_sprite_dma");
            build_sprite_dma();
        }

        if (drawing_enabled() && dbg_draw_shadows) {
            draw_all_drop_shadows();
        }
        if (drawing_enabled()) {
            draw_ghost_cursor();
        }
    }

    update_frame_buffer_render_texture();

    // the meshes that show the picture as it is so far
    if (drawing_enabled() && m_num_mesh_qsort_nodes) {
        profiler.start_profile("build_world_dma");
        build_world_dma(1);
    }

    render_mgr.reset_mesh_display_list();

    show_browse_texture();

    if (drawing_enabled() && dbg_line_switch) {
        profiler.start_profile("Lines -> W-DMA");
        add_world_space_lines_to_world_dma();
    }

    object_mgr.render_objects();

    end_scene();

    reset_ghost_cursor();

    return true;
}

static lbool in_scene = 0;

/*
================
RenderMgr::begin_scene

Sends the packets of the last frame, and its textures, and begins to fill the other buffer
================
*/
void RenderMgr::begin_scene()
{
    if (in_scene) {
        return;
    }

    profiler.start_profile("Start Texture Upload");

    texture_mgr.start_path3_texture_upload();
    texture_mgr.swap_dma_buffers();

    end_vif();
    send_vif();

    texture_mgr.start_texture_dma_chain();

    FlushCache(0);

    start_vif();

    set_context2();

    reset_display_list_stuff();

    in_scene = 1;
}

/*
================
RenderMgr::end_scene
================
*/
void RenderMgr::end_scene()
{
    if (!in_scene) {
        return;
    }

    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_tag(1, 0, NULL);
    vif.add_data(0x10000000);    // FLUSHE: waits for vector unit 1
    vif.add_nop(96);
    vif.enable_path3_transfer();
    vif.end_tag();

    profiler.start_profile("End W-DMA/PATH3 DMA");

    texture_mgr.end_texture_dma_chain();

    profiler.end_profile();

    display_mgr.swap_buffers(1);

    in_scene = 0;
}

/*
================
RenderMgr::shutdown
================
*/
bool RenderMgr::shutdown()
{
    if (!BaseRenderMgr::shutdown()) {
        return false;
    }
    return true;
}

/*
================
RenderMgr::add_sprite_to_display_list

A sprite that lies on the screen is only shown as a circle
================
*/
void RenderMgr::add_sprite_to_display_list(Sprite *sprite_p)
{
    u_long render_type = sprite_p->rotate == 0.0f ? 1 : 2;

    if (sprite_p->flags & SPRITE_ON_SCREEN) {
        draw_screen_space_circle(sprite_p->pos, 8.0f, DBG_WHITE);
        return;
    }

    mesh_qsort_node_s *node_p = &m_sprite_qsort_nodes_p[m_num_sprite_qsort_nodes];

    m_sprite_qsort_nodes_pp[m_num_sprite_qsort_nodes] = node_p;

    node_p->render_parms = render_type | sprite_p->blend_type
            | (u_long) texture_mgr.get_nelly(sprite_p->nelly_id).uv_pos[(int) sprite_p->frame_num] << 8;
    node_p->data.sprite_p = sprite_p;
    m_num_sprite_qsort_nodes++;
}

/*
================
RenderMgr::add_blend_mode_to_dma_chain

Makes this the texture and the way to blend for what is drawn next. The bits 20 to 23 of blend_mode count
================
*/
void RenderMgr::add_blend_mode_to_dma_chain(long blend_mode, long tex_id)
{
    bms_s &bm = blend_mode_table[blend_mode >> 20];
    u_long tex0;
    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_direct();

    if (texture_mgr.has_alpha_channel(tex_id)) {
        tex0 = texture_mgr.get_tex0_registers(tex_id) | bm.tcc;
    } else {
        tex0 = texture_mgr.get_tex0_registers(tex_id);
    }

    vif.add_direct_reg(SCE_GS_TEX0_1, tex0);
    vif.add_direct_reg(SCE_GS_TEST_1, bm.test);
    vif.add_direct_reg(SCE_GS_ALPHA_1, bm.alpha);
    vif.set_direct_eop();
    vif.end_direct();
}

/*
================
RenderMgr::add_blend_mode_to_dma_chain_with_tag

The same as a packet of its own
================
*/
void RenderMgr::add_blend_mode_to_dma_chain_with_tag(long blend_mode, long tex_id)
{
    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_tag(1, 0, NULL);

    bms_s &bm = blend_mode_table[blend_mode >> 20];
    u_long tex0;

    vif.start_direct();

    if (texture_mgr.has_alpha_channel(tex_id)) {
        tex0 = texture_mgr.get_tex0_registers(tex_id) | bm.tcc;
    } else {
        tex0 = texture_mgr.get_tex0_registers(tex_id);
    }

    vif.add_direct_reg(SCE_GS_TEX0_1, tex0);
    vif.add_direct_reg(SCE_GS_TEST_1, bm.test);
    vif.add_direct_reg(SCE_GS_ALPHA_1, bm.alpha);
    vif.set_direct_eop();
    vif.end_direct();

    vif.end_tag();
}

/*
================
RenderMgr::add_blend_mode_to_dma_chain
================
*/
void RenderMgr::add_blend_mode_to_dma_chain(long blend_mode, u_long tex0)
{
    const bms_s &bm = blend_mode_table[blend_mode >> 20];    // our name
    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_direct();

    vif.add_direct_reg(SCE_GS_TEX0_1, tex0);
    vif.add_direct_reg(SCE_GS_TEST_1, bm.test);
    vif.add_direct_reg(SCE_GS_ALPHA_1, bm.alpha);
    vif.set_direct_eop();
    vif.end_direct();
}

/*
================
RenderMgr::add_blend_mode_to_dma_chain_with_tag

For what has no texture
================
*/
void RenderMgr::add_blend_mode_to_dma_chain_with_tag(long blend_mode)
{
    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_tag(1, 0, NULL);

    const bms_s &bm = blend_mode_table[blend_mode >> 20];    // our name

    vif.start_direct();

    vif.add_direct_reg(SCE_GS_TEST_1, bm.test);
    vif.add_direct_reg(SCE_GS_ALPHA_1, bm.alpha);
    vif.set_direct_eop();
    vif.end_direct();

    vif.end_tag();
}

lbool debug_sprite_microcode = 0;

/*
================
RenderMgr::build_sprite_dma

Makes the packets of the sorted sprites. Sprites that are drawn the same way go to the vector unit together; it turns them to the camera
================
*/
void RenderMgr::build_sprite_dma()
{
    int num_nodes = m_num_sprite_qsort_nodes;
    mesh_qsort_node_s **curr_node_pp = m_sprite_qsort_nodes_pp;
    int tex_id;
    long num_sprites_in_unpack = 0;
    long num_qwc_in_unpack = 0;
    long rp;
    long last_rp = -1;
    long renderer;
    long blend_mode;
    long last_blend_mode = -1;
    QWdata *header_p = NULL;
    QWdata colour;
    long max_sprites_for_unpack = 10000;
    ulong render_addr = 0;

    if (num_nodes <= 0) {
        return;
    }

    Matrix billboard_mat;
    Vec4 z = -camera_mgr.get_current_camera().get_dir();
    Vec4 right = z.cross(geom3d::up);
    Vec4 up = right.cross(z);

    billboard_mat.set_x_axis(right);
    billboard_mat.set_y_axis(up);
    billboard_mat.set_z_axis(z);
    billboard_mat.transpose();

    Vif1_packet &vif1 = get_vif1_dma();    // our name

    if (!debug_sprite_microcode) {
        vif1.add_microcode(vu1_spr_renderers_begin);
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_data(0x01000101);    // STCYCL: every quadword goes behind the last one
    vif1.add_data(0x6C100000);    // UNPACK: 16 quadwords to 0
    vif1.add_qword_data(camera_mgr.get_world_to_screen_matrix(), 4);
    vif1.add_qword_data(quad_sts, 4);
    vif1.add_qword_data(camera_mgr.get_view_clip_matrix(), 4);
    vif1.add_qword_data(&billboard_mat, 4);
    vif1.add_data(0x15000000 | (u_int) &sprites_init >> 3);    // MSCALF
    vif1.add_data(0x10000000);                                 // FLUSHE
    vif1.add_data(0x03000000);                                 // BASE 0
    vif1.add_data(0x02000200);                                 // OFFSET 512: the unit's memory has two halves for sprites

    u_int *unpack_p = NULL;

    while (num_nodes--) {
        mesh_qsort_node_s *curr_node_p = *curr_node_pp;
        Sprite *sprite_p = curr_node_p->data.sprite_p;

        rp = curr_node_p->render_parms;

        if (rp != last_rp || num_sprites_in_unpack >= max_sprites_for_unpack) {
            if (num_qwc_in_unpack) {
                long index = (!((int) renderer & 1))
                        | ((blend_mode == BLEND_MODE_ADD || blend_mode == BLEND_MODE_ALPHA || blend_mode == BLEND_MODE_SUBTRACT) << 1);
                gif_tag_s &gif_tag = sprite_gif_tags[index];    // our name

                gif_tag.nloop = num_sprites_in_unpack;
                header_p->ui32[0] = num_sprites_in_unpack;
                memcpy(header_p + 1, &gif_tag, sizeof(gif_tag_s));

                vif1.set_unpack(unpack_p, 0x6C, num_qwc_in_unpack, false);
                vif1.add_data(0x14000000 | render_addr);    // MSCAL

                num_qwc_in_unpack = 0;
                num_sprites_in_unpack = 0;
            }

            if (rp != last_rp) {
                renderer = rp & 0xFF;
                blend_mode = rp & BLEND_MODE_MASK;

                switch (renderer) {
                case 1:
                    render_addr = (u_int) &sprites_normal >> 3;
                    max_sprites_for_unpack = 51;
                    break;
                case 2:
                    render_addr = (u_int) &sprites_rotate >> 3;
                    max_sprites_for_unpack = 19;
                    break;
                case 5:
                    render_addr = (u_int) &sprites_normal_2d >> 3;
                    max_sprites_for_unpack = 51;
                    break;
                case 6:
                    render_addr = (u_int) &sprites_rotate_2d >> 3;
                    max_sprites_for_unpack = 19;
                    break;
                }

                tex_id = (rp & 0xFFF00) >> 8;

                lbool uploaded_one = 0;

                if (texture_mgr.add_texture_to_list(tex_id)) {
                    Vif1_packet &vif = render_mgr.get_vif1_dma();    // our name

                    vif.end_tag();
                    add_mskpath3_texture_packet(tex_id, blend_mode >> 20);
                    last_blend_mode = blend_mode;
                    vif.start_tag(1, 0, NULL);
                    uploaded_one = 1;
                }

                if (blend_mode != last_blend_mode) {
                    bms_s &bm = blend_mode_table[blend_mode >> 20];
                    u_long tex0;

                    if (!uploaded_one) {
                        vif1.add_data(0x10000000);    // FLUSHE
                    }
                    vif1.start_direct();

                    if (texture_mgr.has_alpha_channel(tex_id)) {
                        tex0 = texture_mgr.get_tex0_registers(tex_id) | bm.tcc;
                    } else {
                        tex0 = texture_mgr.get_tex0_registers(tex_id);
                    }

                    vif1.add_direct_reg(SCE_GS_TEX0_1, tex0);
                    vif1.add_direct_reg(SCE_GS_TEST_1, bm.test);
                    vif1.add_direct_reg(SCE_GS_ALPHA_1, bm.alpha);
                    vif1.set_direct_eop();
                    vif1.end_direct();

                    last_blend_mode = blend_mode;
                }

                last_rp = rp;
            }

            if (num_qwc_in_unpack == 0) {
                // the command and the first two quadwords are written when the number of sprites is known
                unpack_p = vif1.skip_data(1);
                vif1.reset_unpack(0x8000);
                header_p = (QWdata *) vif1.skip_qwords(2);
                num_qwc_in_unpack = 2;
            }
        }

        float w = sprite_p->width;
        float h = sprite_p->height;
        Vec4 pos = sprite_p->pos;
        float half_w = w * 0.5f;
        float half_h = h * 0.5f;
        u_int flags = sprite_p->flags;

        if (flags & SPRITE_ANCHOR_BOTTOM) {
            pos.y -= half_h;
        } else if (flags & SPRITE_ANCHOR_TOP) {
            pos.y += half_h;
        } else if (flags & SPRITE_ANCHOR_CORNER) {
            pos.x += half_w;
            pos.y += half_h;
        }

        Vec4 temp = sprite_p->pos;    // never read
        QWdata temp_qw;

        if (sprite_p->flags & SPRITE_ON_SCREEN) {
            pos.x += 1728.0f;
            pos.y += 1824.0f;
            temp_qw.float32[0] = half_w;
            temp_qw.float32[1] = half_h;
        } else {
            if ((int) (renderer & 1)) {
                pos.w = 0.0f;
            } else {
                pos.w = w * 200.0f;
            }
        }
        vif1.add_qword_data(&pos);

        if ((int) (renderer & 1)) {
            vif1.add_float_data(half_w);
            vif1.add_float_data(half_h);
            vif1.add_data(0);
            vif1.add_data(0);
        }

        colour.ui32[0] = sprite_p->colour.r >> 1;
        colour.ui32[1] = sprite_p->colour.g >> 1;
        colour.ui32[2] = sprite_p->colour.b >> 1;
        colour.ui32[3] = (sprite_p->colour.a >> 1) + 1;
        vif1.add_qword_data(&colour);

        switch (renderer) {
        case 5:
            vif1.add_qword_data(&temp_qw);
            num_qwc_in_unpack++;
        case 1:
            num_qwc_in_unpack += 3;
            break;
        case 6:
            vif1.add_qword_data(&temp_qw);
            num_qwc_in_unpack++;
        case 2:
            vif1.add_qword_data(&sprite_p->get_matrix(), 4);
            num_qwc_in_unpack += 6;
            break;
        }

        num_sprites_in_unpack++;
        curr_node_pp++;
    }

    if (num_qwc_in_unpack) {
        long index = (!((int) renderer & 1))
                | ((blend_mode == BLEND_MODE_ADD || blend_mode == BLEND_MODE_ALPHA || blend_mode == BLEND_MODE_SUBTRACT) << 1);
        gif_tag_s &gif_tag = sprite_gif_tags[index];    // our name

        gif_tag.nloop = num_sprites_in_unpack;
        header_p->ui32[0] = num_sprites_in_unpack;
        memcpy(header_p + 1, &gif_tag, sizeof(gif_tag_s));

        vif1.set_unpack(unpack_p, 0x6C, num_qwc_in_unpack, false);
        vif1.add_data(0x14000000 | render_addr);    // MSCAL
    }

    vif1.add_data(0x10000000);    // FLUSHE
    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    vif1.add_direct_reg(SCE_GS_ALPHA_1, 0);
    vif1.set_direct_eop();
    vif1.end_direct();
    vif1.end_tag();
}

/*
================
RenderMgr::build_world_dma

Makes the packets of all meshes, in their sorted order. Registers, texture, light and matrix are only sent where they differ from the last mesh's.
Those that show the picture behind them wait for a second call, with post_render
================
*/
void RenderMgr::build_world_dma(lbool post_render)
{
    if (m_num_mesh_qsort_nodes == 0) {
        return;
    }

    mesh_qsort_node_s **curr_node_pp = m_mesh_qsort_nodes_pp;
    int num_nodes = m_num_mesh_qsort_nodes;
    int tex_id;
    long blend_mode;
    long last_blend_mode = -1;
    long renderer;
    long last_renderer = -1;
    static Matrix id;    // never used
    Vif1_packet &vif = get_vif1_dma();    // our name
    Matrix *last_mat_p = (Matrix *) bg_zero_local_matrix;
    Matrix *matrix_p;
    vu1_light_matrix_s *light_data_p = &zero_light_matrix;    // guess: this value. Each way sets another one before it is read
    vu1_light_matrix_s *last_light_data_p = NULL;
    lbool rendering_into_shadow_texture = 0;
    lbool rendering_shadow_bg = 0;
    float last_ambient = -1.0f;
    ulong last_prim_mode = 0xFFFFFFFF;
    float temp_gbw = g_guard_band_w;
    float temp_gbh = g_guard_band_h;

    if (post_render) {
        // guess: cuts strips at the picture's edge, because the texture ends there
        g_guard_band_w = 640.0f;
        g_guard_band_h = 448.0f;
        camera_mgr.execute();
    }

    add_init_geom_dma_packets();

    while (num_nodes) {
        mesh_qsort_node_s *curr_node_p = *curr_node_pp;
        ulong rp = curr_node_p->render_parms;
        ulong flags = curr_node_p->data.mesh_p->m_flags;

        renderer = rp & 0xFF;

        blend_mode = rp >> 20 & 0xF;
        tex_id = rp >> 8 & 0xFFF;

        if (post_render) {
            if (!(flags & 0x20)) {
                curr_node_pp++;
                num_nodes--;
                continue;
            }
        } else {
            if (flags & 0x20) {
                curr_node_pp++;
                num_nodes--;
                continue;
            }
        }

        renderer &= ~8;
        ulong lit = rp & 8;

        ulong prim_mode = curr_node_p->material.ui32[0];

        if (prim_mode != last_prim_mode) {
            vif.start_tag(1, 0, NULL);

            vif.add_data(0x11000000);    // FLUSH
            vif.start_direct();
            vif.set_direct_eop();
            vif.end_direct();

            vif.add_data(0x13000000);    // FLUSHA
            vif.start_direct();
            long flag = prim_mode == 0;
            vif.add_direct_reg(SCE_GS_PRMODECONT, flag);
            if (!flag) {
                vif.add_direct_reg(SCE_GS_PRMODE, prim_mode);
            }
            vif.set_direct_eop();
            vif.end_direct();
            vif.end_tag();
            last_prim_mode = prim_mode;
        }

        if (renderer != 3) {
            if (renderer != 4) {
                if (rendering_shadow_bg) {
                    render_shadow_background_off();
                    rendering_shadow_bg = 0;
                } else if (rendering_into_shadow_texture) {
                    render_shadow_texture_off();
                    rendering_into_shadow_texture = 0;
                }

                float ambient = curr_node_p->material.float32[3];

                if (last_ambient != ambient) {
                    vif.start_tag(1, 0, NULL);
                    vif.add_data(0x10000000);    // FLUSHE
                    vif.add_data(0x6C01001B);    // UNPACK: 1 quadword to 27
                    vif.add_qword_data(&curr_node_p->material, 1);
                    vif.end_tag();

                    last_ambient = ambient;
                }

                lbool uploaded_one = 0;

                if (tex_id && texture_mgr.add_texture_to_list(tex_id)) {
                    add_mskpath3_texture_packet(tex_id, blend_mode);
                    last_blend_mode = blend_mode;
                    uploaded_one = 1;
                }

                if (blend_mode != last_blend_mode) {
                    last_blend_mode = blend_mode;

                    bms_s &bm = blend_mode_table[blend_mode];
                    u_long tex0;

                    vif.start_tag(1, 0, NULL);

                    if (!uploaded_one || tex_id == 0) {
                        vif.add_data(0x10000000);    // FLUSHE
                    }
                    vif.start_direct();

                    if (texture_mgr.has_alpha_channel(tex_id)) {
                        tex0 = texture_mgr.get_tex0_registers(tex_id) | bm.tcc;
                    } else {
                        tex0 = texture_mgr.get_tex0_registers(tex_id);
                    }

                    vif.add_direct_reg(SCE_GS_TEX0_1, tex0);
                    vif.add_direct_reg(SCE_GS_TEST_1, bm.test);
                    vif.add_direct_reg(SCE_GS_ALPHA_1, bm.alpha);

                    vif.set_direct_eop();
                    vif.end_direct();

                    vif.end_tag();
                }

                if (dbg_dynamic_light_switch) {
                    if (lit) {
                        light_data_p = (vu1_light_matrix_s *) curr_node_p->misc_data_p;
                    } else {
                        light_data_p = &zero_light_matrix;
                    }

                    if (light_data_p != last_light_data_p) {
                        last_light_data_p = light_data_p;

                        vif.start_tag(1, 0, NULL);
                        vif.add_data(0x10000000);    // FLUSHE
                        vif.add_data(0x6C090012);    // UNPACK: 9 quadwords to 18
                        vif.add_qword_data(last_light_data_p, 9);
                        vif.end_tag();
                    }
                }
            } else {
                if (!rendering_shadow_bg) {
                    render_shadow_background_on(curr_node_p);
                    rendering_shadow_bg = 1;
                }
            }
        } else {
            if (!rendering_into_shadow_texture) {
                render_shadow_texture_on(2, curr_node_p);
                rendering_into_shadow_texture = 1;
            }
        }

        if (flags & 0x10) {
            matrix_p = curr_node_p->data.mesh_p->m_matrix_p;
        } else {
            matrix_p = (Matrix *) bg_zero_local_matrix;
        }

        if (matrix_p != last_mat_p) {
            last_mat_p = matrix_p;

            vif.start_tag(1, 0, NULL);
            vif.add_data(0x10000000);    // FLUSHE
            vif.add_data(0x6C05000D);    // UNPACK: 5 quadwords to 13
            vif.add_qword_data(last_mat_p, 5);
            vif.end_tag();
        }

        if (renderer != last_renderer) {
            last_renderer = renderer;
            ((MeshDma *) curr_node_p->data.mesh_p->m_data_p)->add_to_vif_chain(vif, renderer, curr_node_p->clip_code);
        } else {
            ((MeshDma *) curr_node_p->data.mesh_p->m_data_p)->add_to_vif_chain(vif, curr_node_p->clip_code);
        }

        curr_node_pp++;
        num_nodes--;
    }

    if (post_render) {
        g_guard_band_w = temp_gbw;
        g_guard_band_h = temp_gbh;
        camera_mgr.execute();
    }

    if (rendering_into_shadow_texture) {
        render_shadow_texture_off();
    }

    vif.start_tag(1, 0, NULL);
    vif.add_data(0x10000000);    // FLUSHE

    vif.start_direct();
    vif.add_direct_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    vif.add_direct_reg(SCE_GS_ALPHA_1, 0);
    vif.add_direct_reg(SCE_GS_PRMODECONT, 1);

    vif.set_direct_eop();
    vif.end_direct();

    vif.end_tag();
}

/*
================
RenderMgr::add_init_geom_dma_packets

Brings the program for meshes into vector unit 1, with all that it needs for every mesh: the jump table, the planes of the view, no matrix, no light,
and the camera's matrices
================
*/
void RenderMgr::add_init_geom_dma_packets()
{
    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.add_microcode(vu1_bg_renderers_begin);

    vif.start_tag(1, 0, NULL);

    vif.start_direct();
    vif.add_direct_reg(SCE_GS_CLAMP_1, 0);
    vif.add_direct_reg(SCE_GS_COLCLAMP, 1);
    vif.add_direct_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    vif.set_direct_eop();
    vif.end_direct();

    vif.add_data(0x10000000);    // FLUSHE
    vif.add_data(0x01000404);    // STCYCL
    vif.reset_unpack(0);

    ulong *const unpack_p = vif.add_data(0);    // our name

    vif.add_qword_data(mc_jump_table, 8);

    vif.add_qword_data(camera_mgr.get_guardband_frustum_plane(2));
    vif.add_qword_data(camera_mgr.get_guardband_frustum_plane(3));
    vif.add_qword_data(camera_mgr.get_guardband_frustum_plane(4));
    vif.add_qword_data(camera_mgr.get_guardband_frustum_plane(5));
    vif.add_qword_data(camera_mgr.get_guardband_frustum_plane(0));

    vif.add_qword_data(bg_zero_local_matrix, 5);
    vif.add_qword_data(&zero_light_matrix, 9);
    vif.add_qword_data(&zero_light_matrix, 1);
    vif.add_qword_data(camera_mgr.get_world_to_screen_matrix(), 4);
    vif.add_qword_data(camera_mgr.get_view_clip_matrix(), 4);

    vif.set_unpack(unpack_p, 0x6C, 36, false);

    vif.add_data(0x14000000 | (u_int) vu1_bg_render_table[0]);    // MSCAL
    vif.add_data(0x03000000 | 28);    // BASE
    vif.add_data(0x02000000 | 498);    // OFFSET

    vif.end_tag();
}

long new_tcc = 0;

/*
================
RenderMgr::add_mskpath3_texture_packet

Lets the next texture arrive from the texture manager's chain, and makes it the texture for what is drawn next
================
*/
inline void RenderMgr::add_mskpath3_texture_packet(int tex_id, long blend_mode)
{
    bms_s &bm = blend_mode_table[blend_mode];
    long tcc;
    long tex0;
    long tex1;
    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_tag(1, 0, NULL);
    vif.add_data(0x13000000);    // FLUSHA

    vif.start_direct();
    vif.add_direct_reg(SCE_GS_TEXFLUSH, 0);

    tcc = bm.tcc;
    if (tcc && !texture_mgr.has_alpha_channel(tex_id)) {
        tcc = new_tcc;
    }

    tex0 = texture_mgr.get_tex0_registers(tex_id) | tcc;
    tex1 = texture_mgr.get_tex1_registers(tex_id);

    const u_long miptbp1 = texture_mgr.get_miptbp1_register(tex_id);    // our name

    if (miptbp1) {
        // the distance at which the smaller versions begin
        tex1 = (tex1 & 0xFFFFFFFF) | k_levels[tex1 >> 2 & 7];
        vif.add_direct_reg(SCE_GS_MIPTBP1_1, miptbp1);
    }

    vif.add_direct_reg(SCE_GS_TEX1_1, tex1);
    vif.add_direct_reg(SCE_GS_TEX0_1, tex0);

    vif.add_direct_reg(SCE_GS_TEST_1, bm.test);
    vif.add_direct_reg(SCE_GS_ALPHA_1, bm.alpha);

    vif.set_direct_eop();
    vif.end_direct();

    vif.end_tag();

    add_path3_enable_disable();
}

/*
================
RenderMgr::add_path3_enable_disable

Calls the packet that create_mskpath3_dma_call has made
================
*/
inline void RenderMgr::add_path3_enable_disable()
{
    Vif1_packet &vif = get_vif1_dma();    // our name

    vif.start_tag(5, 0, m_mskpath3_dma_p);
    vif.add_nop();
    vif.add_nop();
    vif.end_tag();
}

/*
================
RenderMgr::debug_display
================
*/
void RenderMgr::debug_display()
{
    dbg_printf("Background Tri Count  = %d\n", m_num_background_tris_rendered);
    dbg_printf("Background Mesh Count = %d\n", m_num_mesh_qsort_nodes);
    dbg_printf("Sprite Count          = %d\n", m_num_sprite_qsort_nodes);
}

/*
================
RenderMgr::create_mskpath3_dma_call

Makes a packet that others can call: it opens the way for textures for a moment, long enough for one to begin, and closes it again. The next one has
to wait until the packet is called again
================
*/
void RenderMgr::create_mskpath3_dma_call()
{
    unsigned int temp_dma[1024];
    Vif1_packet vif1;
    static int num_nops = 96;

    vif1.start_packet(temp_dma, 256);

    vif1.start_tag(6, 0, NULL);

    vif1.add_nop();
    vif1.enable_path3_transfer();
    vif1.add_nop(num_nops);
    vif1.disable_path3_transfer();

    vif1.end_tag();
    vif1.end_packet();

    const int size = vif1.get_size_in_bytes();    // our name

    m_mskpath3_dma_p = dbg_malloc(0, size, 2368, __FILE__, "MskPath3 Dma");

    memcpy(m_mskpath3_dma_p, vif1.get_base_address(), size);
}

static long render_texture_id = -1;

/*
================
RenderMgr::render_texture_on

What follows is drawn into this texture. Returns 0 if another one is on already
================
*/
lbool RenderMgr::render_texture_on(long tex_id, long add_tag)
{
    if (render_texture_id < 0) {
        u_long fbp;
        u_long tbw;
        long render_w;
        long render_h;

        render_texture_id = tex_id;

        Vif1_packet &vif = get_vif1_dma();    // our name

        if (add_tag) {
            vif.start_tag(1, 0, NULL);
        }

        vif.start_direct();

        vif.add_direct_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, SCE_GS_ZGEQUAL));

        // the texture's address counts blocks of 256 bytes, the one for drawing pages of 8 KB
        const u_long tex0 = texture_mgr.get_tex0_registers(tex_id);    // our name

        fbp = tex0 & 0x3FFF;
        tbw = tex0 >> 14 & 0x3F;
        fbp /= 32;

        render_w = texture_mgr.get_texture_width(tex_id);
        render_h = texture_mgr.get_texture_height(tex_id);

        vif.add_direct_reg(SCE_GS_FRAME_1, fbp | tbw << 16);
        vif.add_direct_reg(SCE_GS_SCISSOR_1, SCE_GS_SET_SCISSOR(0, render_w - 1, 0, render_h - 1));

        vif.set_direct_eop();
        vif.end_direct();

        if (add_tag) {
            vif.end_tag();
        }
        return 1;
    }
    return 0;
}

/*
================
RenderMgr::render_texture_off

What follows is drawn into the picture again

BUG: the texture with the number 0 is never left
================
*/
void RenderMgr::render_texture_off(long add_tag)
{
    if (render_texture_id > 0) {
        u_long dest_buff;
        Vif1_packet &vif = get_vif1_dma();    // our name

        if (add_tag) {
            vif.start_tag(1, 0, NULL);
        }
        vif.start_direct();

        dest_buff = display_mgr.get_back_buffer_gs_base_pointer();

        vif.add_direct_reg(SCE_GS_FRAME_1, dest_buff | (u_long) (display_mgr.get_width() / 64) << 16);

        vif.add_direct_reg(SCE_GS_SCISSOR_1, SCE_GS_SET_SCISSOR(0, display_mgr.get_width() - 1, 0, display_mgr.get_height() - 1));

        vif.set_direct_eop();
        vif.end_direct();

        if (add_tag) {
            vif.end_tag();
        }
        render_texture_id = -1;
    }
}

/*
================
RenderMgr::clear_render_texture

Fills the texture that is drawn into with one colour
================
*/
void RenderMgr::clear_render_texture(long r, long g, long b, long a)
{
    if (render_texture_id > 0) {
        Vec4 v1(0.0f, 0.0f, 0.0f);

        long w = (long) (texture_mgr.get_texture_width(render_texture_id) * (640.0f / display_mgr.get_width()));      // our name
        long h = (long) (texture_mgr.get_texture_height(render_texture_id) * (480.0f / display_mgr.get_height()));    // our name
        draw_screen_space_rectangle(v1, w - 1, h - 1, r, g, b, false, a);
    }
}

float rt_min_u = 0.0f;
float rt_min_v = 0.0f;
float rt_max_u = 0.625f;
float rt_max_v = 0.875f;
ulong rt_colour = 0x80C08080;
float rt_x1 = -1.0f;
float rt_y1 = -2.0f;
float rt_x2 = 255.0f;
float rt_y2 = 273.214264f;

/*
================
update_frame_buffer_render_texture

Copies the last picture, smaller, into the texture for effects that show what is behind them
================
*/
void update_frame_buffer_render_texture()
{
    render_mgr.render_texture_on(fb_render_texture, 1);

    int id = fb_tex_ids[display_mgr.get_which_buffer()];
    fe_vert_s verts[4];

    verts[0].position.x = rt_x1;
    verts[0].position.y = rt_y1;
    verts[0].position.z = 0.004f;
    verts[0].tu = rt_min_u;
    verts[0].tv = rt_min_u;    // BUG: rt_min_v is meant. Both are 0

    verts[1].position.x = rt_x2;
    verts[1].position.y = rt_y1;
    verts[1].position.z = 0.004f;
    verts[1].tu = rt_max_u;
    verts[1].tv = rt_min_v;

    verts[2].position.x = rt_x1;
    verts[2].position.y = rt_y2;
    verts[2].position.z = 0.004f;
    verts[2].tu = rt_min_u;
    verts[2].tv = rt_max_v;

    verts[3].position.x = rt_x2;
    verts[3].position.y = rt_y2;
    verts[3].position.z = 0.004f;
    verts[3].tu = rt_max_u;
    verts[3].tv = rt_max_v;

    verts[0].color = verts[1].color = verts[2].color = verts[3].color = rt_colour;

    g_dont_write_z_buffer = 1;
    draw_screen_space_strip(id, verts, 2, STRIP_TEXTURED);

    g_dont_write_z_buffer = 0;
    render_mgr.render_texture_off(1);
}
