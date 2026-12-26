// Shadow.cpp -- the shadows of the bodies: a disc under the feet, or the body's outline, drawn as a texture and laid on the floor

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "RenderMgr.h"
#include "vif1.h"
#include "Vector.h"
#include "BaseBody.h"
#include "entity.h"
#include "SceneGraph.h"
#include "LevelData.h"
#include "List.h"
#include "Frustum.h"
#include "Shadow.h"
#include "TextureMgr.h"
#include "DisplayMgr.h"
#include "Matrix.h"
#include "MiniFindpath.h"
#include "logging.h"

long disc_shadow_tex_id = -1;
u_int shadow_texture_old_tbp = 0;
u_int shadow_texture_tbp = 0;
u_int shadow_gs_address = 0;
void *shadow_texture_byte_address_p = NULL;
u_long shadow_texture_text0 = 0;
u_long shadow_texture_text1 = 0;
sceVu0FVECTOR light_y_dir = { 0.0f, 1.0f, 0.0f, 1.0f };
long num_shadow_bg_objects = 0;
long num_shadow_bg_meshes = 0;
float shadow_far_clip = 50.0f;
gif_tag_s shadow_background_gif_tag = { 0, 1, 0, 0, 1, 84, 0, 3, 2, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
gif_tag_s shadow_textute_gif_tag = { 0, 1, 0, 0, 1, 4, 0, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

Frustum shadow_frustum;

fe_vert_s drop_shadow_verts[384];

/*
================
render_shadow_background_on

From now on the graphics chip lays the shadow's texture onto what is drawn
================
*/
void render_shadow_background_on(mesh_qsort_node_s *qsort_node_p)
{
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();        // our name
    Shadow *shadow_p;

    vif1.start_tag(1, 0, NULL);
    vif1.add_data(0x11000000);                              // VIF1 FLUSH
    render_mgr.add_blend_mode_to_dma_chain(BLEND_MODE_SHADOW, shadow_texture_text0);

    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_CLAMP_1, 5);                 // clamp S and T
    vif1.add_direct_reg(SCE_GS_TEX1_1, shadow_texture_text1);
    vif1.set_direct_eop();
    vif1.end_direct();

    shadow_p = (Shadow *) qsort_node_p->misc_data_p;

    vif1.add_data(0x6C050013);                              // UNPACK V4_32, 5 qwords at VU1 address 0x13
    vif1.add_qword_data(&shadow_textute_gif_tag);
    vif1.add_qword_data(shadow_p->get_world_to_uv_p(), 4);

    vif1.end_tag();
}

/*
================
render_shadow_background_off

Sets the registers back to what they were before render_shadow_background_on
================
*/
void render_shadow_background_off()
{
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();        // our name
    int last_tex_id = texture_mgr.get_last_texture_id();  // our name

    vif1.start_tag(1, 0, NULL);
    vif1.add_data(0x11000000);                              // VIF1 FLUSH
    vif1.add_nop();

    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_CLAMP_1, 0);                 // repeat
    vif1.add_direct_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    vif1.add_direct_reg(SCE_GS_TEX0_1, texture_mgr.get_tex0_registers(last_tex_id));
    vif1.add_direct_reg(SCE_GS_TEX1_1, texture_mgr.get_tex1_registers(last_tex_id));
    vif1.set_direct_eop();
    vif1.end_direct();
    vif1.end_tag();
}

/*
================
render_shadow_texture_on

Directs rendering into the 128 x 128 shadow texture, clears it, sets the shadow's opacity and scissor border,
and uploads the body's shadow projection matrix to VU1
================
*/
void render_shadow_texture_on(long scissor_extra_border, mesh_qsort_node_s *qsort_node_p)
{
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();        // our name

    vif1.start_tag(1, 0, NULL);
    vif1.add_data(0x11000000);                              // VIF1 FLUSH
    vif1.add_nop();

    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_FRAME_1, shadow_gs_address >> 13 | 0x20000); // 128px wide shadow buffer
    vif1.add_direct_reg(SCE_GS_TEST_1, 0x1001);             // alpha test NEVER, FB_ONLY
    vif1.add_direct_reg(SCE_GS_SCISSOR_1, (u_long) 127 << 16 | (u_long) 127 << 48); // 0..127

    Vec4 v1(0.0f, 0.0f, 0.004f, 1.0f);

    vif1.add_direct_reg(SCE_GS_PRIM, SCE_GS_PRIM_SPRITE);
    vif1.add_direct_reg(SCE_GS_RGBAQ, 0x3F80000000002000UL); // clear colour (G = 32, A = 0, Q = 1.0)
    vif1.add_direct_reg(SCE_GS_XYZ2, (u_long) (((int) v1.x << 4) + 0x6C00) | (u_long) (((int) v1.y << 4) + 0x7200) << 16);
    vif1.add_direct_reg(SCE_GS_XYZ2, (u_long) (((int) (v1.x + 128.0f) << 4) + 0x6C00) | (u_long) (((int) (v1.y + 128.0f) << 4) + 0x7200) << 16);

    Shadow *shadow_p = (Shadow *) qsort_node_p->misc_data_p;
    int i;

    if (shadow_p->get_parent_body_p()->test_flag(BODY_TRANSPARENT)) {
        i = (int) (shadow_p->get_light_params().intensity * shadow_p->get_parent_body_p()->get_trans_ratio() * 32.0f);
    } else {
        i = (int) (shadow_p->get_light_params().intensity * 32.0f);
    }

    vif1.add_direct_reg(SCE_GS_RGBAQ, (u_long) i << 24 | 0x3F80000000000000UL); // shadow alpha, Q = 1.0
    vif1.add_direct_reg(SCE_GS_SCISSOR_1,
            (u_long) scissor_extra_border | (u_long) (126 - scissor_extra_border) << 16 |
            (u_long) scissor_extra_border << 32 | (u_long) (126 - scissor_extra_border) << 48);
    vif1.set_direct_eop();
    vif1.end_direct();

    vif1.add_data(0x6C050013);                              // UNPACK V4_32, 5 qwords at VU1 address 0x13
    vif1.add_qword_data(&shadow_textute_gif_tag);
    vif1.add_qword_data(shadow_p->get_world_to_texture_p(), 4);

    vif1.end_tag();
}

/*
================
render_shadow_texture_off

Restores rendering to the screen's back buffer and flushes the texture cache after drawing into the shadow texture
================
*/
void render_shadow_texture_off()
{
    u_int back_buffer = display_mgr.get_back_buffer_gs_base_pointer();    // our name
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();        // our name

    vif1.start_tag(1, 0, NULL);
    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_FRAME_1, back_buffer | 0xA0000); // 640px wide back buffer
    vif1.add_direct_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    vif1.add_direct_reg(SCE_GS_SCISSOR_1, (u_long) 639 << 16 | (u_long) 447 << 48); // 0..639 x 0..447
    vif1.add_direct_reg(SCE_GS_TEXFLUSH, 0);
    vif1.set_direct_eop();
    vif1.end_direct();
    vif1.end_tag();
}

/*
================
Shadow::find_light_source

Works out where the light for the shadow comes from: the mean place of the lights that reach the body, weighted by how near they
are, or a place above it. The target is moved on by the body's radius, and the light is brought up to twice the radius
================
*/
void Shadow::find_light_source(shadow_source_s &result)
{
    result.current_target = m_parent_body_p->get_rendered_centre();

    switch (m_type) {
    default:
        dbg_printf("Illegal Shadow Type\n");
    case SHADOW_TYPE_USE_SCENE: {
        Sector *sector_p = m_parent_body_p->get_tracker().get_current_sector();
        long num_lights = sector_p->get_num_lights();
        long hits = 0;

        if (num_lights) {
            List<StaticLight *> list;

            // the nearest first
            for (long i = 0; i < num_lights; i++) {
                StaticLight *light_p = sector_p->get_light_p(i);
                float dist = result.current_target.distance(light_p->m_pos);    // our name

                if (dist < light_p->m_outer_radius) {
                    list.AddSorted(light_p, (int) dist);
                    hits++;
                }
            }

            if (hits) {
                float intensity = 0.0f;
                Vec4 ambient_pos = result.current_target;               // set, but not used

                ambient_pos.y += 1000.0f;

                float cnt = 0.0f;
                List<StaticLight *>::Element *node_p = list.Head();
                Vec3 pos(0.0f, 0.0f, 0.0f);

                while (!list.IsEnd(node_p)) {
                    List<StaticLight *>::Element *next_p = node_p->Next;
                    StaticLight *light_p = node_p->Remove();    // our name

                    // BUG: node_p has just been deleted
                    float ratio = node_p->m_priority / light_p->m_outer_radius;
                    float nearness = 1.0f - ratio;        // our name
                    Vec4 delta_pos = light_p->m_pos - result.current_target;
                    float li = (light_p->m_colour.r + light_p->m_colour.g + light_p->m_colour.b) * (1.0f / 3.0f);

                    li *= ratio;
                    if (li * ratio > 1.0f) {
                        intensity += 1.0f;
                    } else {
                        intensity += li;
                    }

                    delta_pos *= nearness;
                    delta_pos += result.current_target;
                    pos += (Vec3) delta_pos;

                    node_p = next_p;
                    hits--;
                    cnt += 1.0f;
                }

                intensity /= cnt;
                pos /= cnt;
                result.source = pos;
                result.intensity = intensity;

                if (hits) {
                    list.Reset();
                }
                break;
            }
        }
    }
    case SHADOW_TYPE_TOP_DOWN:
        result.source = result.current_target;
        result.source.x += 10.0f;
        result.source.y += 1000.0f;
        result.intensity = 0.25f;
        break;
    }

    result.dir = result.current_target - result.source;
    result.dir.normalize();
    result.dir.w = 1.0f;

    result.current_target += result.dir * m_parent_body_p->get_rendered_radius();

    float dist = result.current_target.distance(result.source);    // our name
    float max_dist = m_parent_body_p->get_rendered_radius() * 2.0f;    // our name

    if (dist > max_dist) {
        result.source = result.current_target - result.dir * max_dist;
    }
}

/*
================
Shadow::create_shadow_matrix

Finds the body's light source and builds the matrices that map world space into light space, the shadow texture
and texture coordinates, along with the near and far bounds
================
*/
void Shadow::create_shadow_matrix()
{
    find_light_source(m_light_params);

    float dist = m_light_params.current_target.distance(m_light_params.source);    // our name
    sceVu0FVECTOR light_source;
    sceVu0FVECTOR light_z_dir;
    float s;
    float cx;
    float cy;
    float cz;
    sceVu0FMATRIX mt;
    sceVu0FVECTOR far;
    sceVu0FVECTOR near;

    light_source[0] = m_light_params.source.x;
    light_source[1] = m_light_params.source.y;
    light_source[2] = m_light_params.source.z;
    light_source[3] = 1.0f;

    light_z_dir[0] = -m_light_params.dir.x;
    light_z_dir[1] = -m_light_params.dir.y;
    light_z_dir[2] = -m_light_params.dir.z;
    light_z_dir[3] = 1.0f;

    sceVu0CameraMatrix(m_world_to_light, light_source, light_z_dir, light_y_dir);

    // to the middle of the texture: its corner is drawn at 1728, 1824
    s = 128.0f / dist;
    cx = 1792.0f;
    cy = 1888.0f;
    cz = 0.0f;

    sceVu0UnitMatrix(mt);
    mt[0][0] = s;
    mt[1][1] = s;
    mt[2][2] = 1.0f;
    mt[3][0] = cx;
    mt[3][1] = cy;
    mt[3][2] = cz;
    sceVu0MulMatrix(m_world_to_texture, mt, m_world_to_light);

    s = 1.0f / dist;
    cx = 0.5f;
    cy = 0.5f;
    cz = 0.0f;

    sceVu0UnitMatrix(mt);
    mt[0][0] = s;
    mt[1][1] = s;
    mt[2][2] = 128.0f;
    mt[3][0] = cx;
    mt[3][1] = cy;
    mt[3][2] = cz;
    sceVu0MulMatrix(m_world_to_uv, mt, m_world_to_light);

    far[0] = m_light_params.source.x + m_parent_body_p->get_rendered_radius();
    far[1] = m_light_params.source.y + m_parent_body_p->get_rendered_radius();
    far[2] = m_light_params.source.z + m_parent_body_p->get_rendered_radius();
    far[3] = 1.0f;

    // BUG: adds the radius instead of subtracting it, so near equals far
    near[0] = m_light_params.source.x + m_parent_body_p->get_rendered_radius();
    near[1] = m_light_params.source.y + m_parent_body_p->get_rendered_radius();
    near[2] = m_light_params.source.z + m_parent_body_p->get_rendered_radius();
    near[3] = 1.0f;

    sceVu0ApplyMatrix(far, m_world_to_light, far);
    sceVu0ApplyMatrix(near, m_world_to_light, near);

    m_near = near[0] < (near[1] < near[2] ? near[1] : near[2]) ? near[0] : near[1] < near[2] ? near[1] : near[2];
    m_far = far[0] > (far[1] > far[2] ? far[1] : far[2]) ? far[0] : far[1] > far[2] ? far[1] : far[2];
}

/*
================
get_size_pow2

Returns the base-2 logarithm of a texture dimension between 16 and 1024, or stops the game on any other value
================
*/
int get_size_pow2(int size)
{
    switch (size) {
    case 16:
        return 4;
    case 32:
        return 5;
    case 64:
        return 6;
    case 128:
        return 7;
    case 256:
        return 8;
    case 512:
        return 9;
    case 1024:
        return 10;
    default:
        SHUT_DOWN("Illegal Texture Size", 592);
    }
}

/*
================
Shadow::render_texture_on

Directs rendering into the 128 x 128 shadow texture, clears it, and sets this shadow's opacity and scissor border
================
*/
void Shadow::render_texture_on(long scissor_extra_border)
{
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();        // our name

    vif1.start_tag(1, 0, NULL);
    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_FRAME_1, shadow_gs_address >> 13 | 0x20000); // 128px wide shadow buffer
    vif1.add_direct_reg(SCE_GS_TEST_1, 0x1001);             // alpha test NEVER, FB_ONLY
    vif1.add_direct_reg(SCE_GS_SCISSOR_1, (u_long) 127 << 16 | (u_long) 127 << 48); // 0..127

    Vec4 v1(0.0f, 0.0f, 0.004f, 1.0f);

    vif1.add_direct_reg(SCE_GS_PRIM, SCE_GS_PRIM_SPRITE);
    vif1.add_direct_reg(SCE_GS_RGBAQ, 0x3F80000000002000UL); // clear colour (G = 32, A = 0, Q = 1.0)
    vif1.add_direct_reg(SCE_GS_XYZ2, (u_long) (((int) v1.x << 4) + 0x6C00) | (u_long) (((int) v1.y << 4) + 0x7200) << 16);
    vif1.add_direct_reg(SCE_GS_XYZ2, (u_long) (((int) (v1.x + 128.0f) << 4) + 0x6C00) | (u_long) (((int) (v1.y + 128.0f) << 4) + 0x7200) << 16);

    int i;

    if (m_parent_body_p->test_flag(BODY_TRANSPARENT)) {
        i = (int) (m_light_params.intensity * m_parent_body_p->get_trans_ratio() * 32.0f);
    } else {
        i = (int) (m_light_params.intensity * 32.0f);
    }

    vif1.add_direct_reg(SCE_GS_RGBAQ, (u_long) i << 24 | 0x3F80000000000000UL); // shadow alpha, Q = 1.0
    vif1.add_direct_reg(SCE_GS_SCISSOR_1,
            (u_long) scissor_extra_border | (u_long) (126 - scissor_extra_border) << 16 |
            (u_long) scissor_extra_border << 32 | (u_long) (126 - scissor_extra_border) << 48);
    vif1.set_direct_eop();
    vif1.end_direct();
    vif1.end_tag();
}

/*
================
Shadow::render_texture_off

Restores rendering to the screen's back buffer and flushes the texture cache after drawing this shadow's texture
================
*/
void Shadow::render_texture_off()
{
    u_int back_buffer = display_mgr.get_back_buffer_gs_base_pointer();    // our name
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();        // our name

    vif1.start_tag(1, 0, NULL);
    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_FRAME_1, back_buffer | 0xA0000); // 640px wide back buffer
    vif1.add_direct_reg(SCE_GS_TEST_1, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL));
    vif1.add_direct_reg(SCE_GS_SCISSOR_1, (u_long) 639 << 16 | (u_long) 447 << 48); // 0..639 x 0..447
    vif1.add_direct_reg(SCE_GS_TEXFLUSH, 0);
    vif1.set_direct_eop();
    vif1.end_direct();
    vif1.end_tag();
}

/*
================
init_shadow_render_texture

Works out the registers for the texture that the shadows are drawn into, and loads the disc
================
*/
void init_shadow_render_texture()
{
    shadow_texture_tbp = shadow_gs_address >> 8;

    // TEX0: address, width / 64, log2 of width and height, with alpha, colours as they are
    shadow_texture_text0 = (u_long) shadow_texture_tbp | (u_long) 2 << 14 | (u_long) get_size_pow2(128) << 26 | (u_long) get_size_pow2(128) << 30 |
            (u_long) 1 << 34 | (u_long) 1 << 35;
    shadow_texture_text1 = 0x60;                            // TEX1: linear

    disc_shadow_tex_id = texture_mgr.load_texture("StandAloneTex\\shadow_disc.tif", 0, true, NULL);
}

/*
================
debug_draw_shadow_texture

Shows the texture with the shadow in the upper right corner of the screen
================
*/
void debug_draw_shadow_texture()
{
    Vec4 v1;
    Vec4 v2;

    v1.x = 472.0f;
    v1.y = 40.0f;
    v1.z = 0.004f;
    v1.w = 1.0f;

    v2.x = 600.0f;
    v2.y = 168.0f;
    v2.z = 0.004f;
    v2.w = 1.0f;

    draw_screen_space_sprite(shadow_texture_text0, shadow_texture_text1, v1, v2, 0x80FFFFFF, 1);
}

float shadow_scale = 0.3f;

float shadow_scale2 = 0.5f;

ulong disc_shadow_colour = 0x20808080;

ulong disc_shadow_colour2 = 0x10808080;

float temp_falloff = 3.5f;

long num_drop_shadows = 0;

/*
================
reset_drop_shadows
================
*/
void reset_drop_shadows()
{
    num_drop_shadows = 0;
}

/*
================
draw_all_drop_shadows

Draws the discs that Shadow::render has collected, three strips of two triangles each
================
*/
void draw_all_drop_shadows()
{
    fe_vert_s *v_p = drop_shadow_verts;

    for (long i = 0; i < num_drop_shadows * 3; i++) {
        draw_world_space_strip(disc_shadow_tex_id, v_p, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);
        v_p += 4;
    }
}

/*
================
Shadow::render

A disc goes into the list of draw_all_drop_shadows, with a smaller one for each foot. For the outline of the body the body is drawn
from the light's place, and what the shadow can fall on is worked out
================
*/
void Shadow::render()
{
    if (!dbg_draw_shadows) {
        return;
    }

    switch (m_type) {
    case SHADOW_TYPE_NULL:
        return;
    case SHADOW_TYPE_DISC: {
        if (num_drop_shadows == 32) {
            return;
        }

        Vec4 chr_pos = m_parent_body_p->get_pos();
        Vec4 rend_pos = m_parent_body_p->get_rendered_centre();
        Vec4 pos(rend_pos.x, chr_pos.y + 1.0f, rend_pos.z, 1.0f);
        float scale = m_parent_body_p->get_rendered_radius() * shadow_scale;    // our name
        Matrix &matrix = m_parent_body_p->get_matrix();   // our name
        Vec3 x_axis;
        Vec3 z_axis;

        matrix.get_x_axis(x_axis);
        matrix.get_z_axis(z_axis);

        fe_vert_s *verts = &drop_shadow_verts[num_drop_shadows * 3 * 4];

        verts[0].color = verts[1].color = verts[2].color = verts[3].color = disc_shadow_colour;
        verts[0].tu = verts[2].tu = verts[0].tv = verts[1].tv = 0.0f;
        verts[1].tu = verts[3].tu = verts[2].tv = verts[3].tv = 1.0f;

        Vec3 work_xa = x_axis * scale;
        Vec3 work_za = z_axis * scale;

        verts[0].position = pos - Vec4(work_xa + work_za);
        verts[1].position = pos + Vec4(work_xa - work_za);
        verts[2].position = pos + Vec4(work_za - work_xa);
        verts[3].position = pos + Vec4(work_xa + work_za);
        verts += 4;

        // the feet
        Vec4 pos2;

        work_xa = x_axis * (scale * shadow_scale2);
        work_za = z_axis * (scale * shadow_scale2);

        float step = scale - temp_falloff;                // our name

        pos2 = pos + Vec4(step * x_axis);
        pos2 += 1.0f;

        verts[0].color = verts[1].color = verts[2].color = verts[3].color = disc_shadow_colour2;
        verts[0].tu = verts[2].tu = verts[0].tv = verts[1].tv = 0.0f;
        verts[1].tu = verts[3].tu = verts[2].tv = verts[3].tv = 1.0f;

        verts[0].position = pos2 - Vec4(work_xa + work_za);
        verts[1].position = pos2 + Vec4(work_xa - work_za);
        verts[2].position = pos2 + Vec4(work_za - work_xa);
        verts[3].position = pos2 + Vec4(work_xa + work_za);
        verts += 4;

        pos2 = pos - Vec4(step * x_axis);
        pos2 += 1.0f;

        verts[0].color = verts[1].color = verts[2].color = verts[3].color = disc_shadow_colour2;
        verts[0].tu = verts[2].tu = verts[0].tv = verts[1].tv = 0.0f;
        verts[1].tu = verts[3].tu = verts[2].tv = verts[3].tv = 1.0f;

        verts[0].position = pos2 - Vec4(work_xa + work_za);
        verts[1].position = pos2 + Vec4(work_xa - work_za);
        verts[2].position = pos2 + Vec4(work_za - work_xa);
        verts[3].position = pos2 + Vec4(work_xa + work_za);

        num_drop_shadows++;
        break;
    }
    case SHADOW_TYPE_TOP_DOWN:
    case SHADOW_TYPE_USE_SCENE:
        if (!m_parent_body_p->get_tracker().get_current_sector()) {
            return;
        }

        create_shadow_matrix();

        profiler.start_profile("Render Shadow Texture");
        ((Body *) m_parent_body_p)->render_shadow(this);

        profiler.start_profile("Add Shadow BG Geom To DMA");
        shadow_frustum.generate(m_light_params.source, *(Matrix *) m_world_to_light, 0.0f, 1.0f, m_near, m_far);
        break;
    }

    profiler.start_profile("render entities (Cont)");
}
