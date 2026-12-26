// Body.cpp -- drawing the bodies and the limbs that have come off, their boxes in the level, and the lights that reach them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "LevelData.h"
#include "RenderMgr.h"
#include "vif1.h"
#include "List.h"
#include "BaseBody.h"
#include "entity.h"
#include "SceneGraph.h"
#include "objectmgr.h"
#include "CameraMgr.h"
#include "Vector.h"
#include "Body.h"
#include "TextureMgr.h"
#include "Light.h"
#include "AppTimer.h"

Runtimeinfo Body::m_classBody = { "Body", &BaseBody::m_classBaseBody };

/*
================
Body::get_runtime_info
================
*/
Runtimeinfo *Body::get_runtime_info() const
{
    return &m_classBody;
}

Runtimeinfo GibLimb::m_classGibLimb = { "GibLimb", &BaseGibLimb::m_classBaseGibLimb };

/*
================
GibLimb::get_runtime_info
================
*/
Runtimeinfo *GibLimb::get_runtime_info() const
{
    return &m_classGibLimb;
}

float light_distances[3];
FloatColour colours[3];

Vec4 light_dirs[3];

Vec4 positions[3];

/*
================
Body::Body
================
*/
Body::Body()
{
    m_render_on_off = 1;
}

/*
================
Body::~Body
================
*/
Body::~Body()
{
}

/*
================
Body::execute

Moves the animation on, and works out the box, the fading and the clip code for this frame
================
*/
void Body::execute()
{
    BaseBody::execute();
    calculate_world_bbox();
    update_fade();

    u_int code;

    test_sphere_guardband_frustum_intersection(m_rendered_centre, m_rendered_radius, code);
    get_tracker().set_clip_code(code);
}

/*
================
Body::render_shadow

Puts the shapes on the list once more, to be drawn as a shadow
================
*/
void Body::render_shadow(Shadow *shadow_p)
{
    Shape3d *shape_p = get_shapes_p();

    for (int i = 0; i < get_num_shapes(); i++, shape_p++) {
        shape_p->m_mesh.m_flags = BLEND_MODE_SHADOW | 0x10;
        shape_p->m_mesh.m_texture_page = 0;

        mesh_qsort_node_s *node_p = render_mgr.add_mesh_to_display_list(&shape_p->m_mesh, 0, 3, 0, 128.0f, 0);    // our name

        node_p->misc_data_p = shadow_p;
    }
}

prim_mode_s g_prim_modes[2] = {
    { 0, 1, 0, 0, 1, 0, 0, 0, 0, 0 },
    { 0, 1, 1, 0, 1, 0, 0, 0, 0, 0 }
};

float bar_offset1 = 21.0f;

float bar_offset2 = 15.0f;

float bar_ghost_offset = 50.0f;

/*
================
Body::render

Lights the body, puts its shapes on the list of what is to be drawn and draws its shadow. Humans may have two bars over their
heads, for health or sleep and for resistance, ghosts one
================
*/
void Body::render()
{
    if (!dbg_render_characters) {
        return;
    }
    if (!m_render_on_off) {
        return;
    }

    if (m_render_body) {
        lbool transparent_override;
        float transparency;

        if (object_mgr.get_paused()) {
            memcpy(m_vu1_skin_matrix_p, m_skin_matrix_p, get_num_limbs() * sizeof(Matrix));
        }

        if (get_fade() != 1.0f) {
            set_trans_ratio(get_fade());
            set_flag(BODY_TRANSPARENT);
        } else {
            clear_flag(BODY_TRANSPARENT);
        }
        transparent_override = test_flag(BODY_TRANSPARENT);
        transparency = get_trans_ratio();

        if (!dbg_draw_body_as_skeleton) {
            ulong force_render_flags = 0;
            ulong clip_code;
            ulong renderer;
            Shape3d *shape_p;
            int *save_gif_packets_p;

            set_flag(BODY_LIT);
            if (test_flag(BODY_LIT)) {
                if (light_me()) {
                    global_light_matrix_p = &m_light_matrix;
                    force_render_flags = 8;
                }
            }

            clip_code = get_tracker().get_clip_code();
            if (clip_code == 0) {
                renderer = 0;
            } else {
                renderer = 1;                             // never read. guess: the original set something here that has no effect
                renderer = 2;
            }
            clip_code = 0x3F;

            shape_p = get_shapes_p();
            g_temp_mesh_cam_dist = get_pos().distance(camera_mgr.get_current_camera().get_pos());

            for (long i = 0; i < get_num_shapes(); i++) {
                int *dma_p = shape_p->get_draw_gif_packet() + shape_p->get_gif_packet_offset() + 4;
                ulong alpha = dma_p[-4];

                if (transparent_override) {
                    float al = alpha / 128.0f;

                    al *= transparency;
                    alpha = (int) (al * 128.0f);
                }

                if (alpha == 128) {
                    shape_p->m_mesh.m_flags = BLEND_MODE_SOLID | 0x10;
                } else if (!transparent_override) {
                    shape_p->m_mesh.m_flags = BLEND_MODE_ALPHA | 0x10;
                } else {
                    shape_p->m_mesh.m_flags = BLEND_MODE_DEPTH_FIRST | 0x10;
                }
                shape_p->m_mesh.m_texture_page = shape_p->get_texture_id();
                shape_p->m_mesh.m_data_p = dma_p;

                if (!shape_p->is_skinned()) {
                    shape_p->m_shape_matrix = m_skeleton_matrix_p[shape_p->get_limb_index()];
                    shape_p->m_shape_matrix.to_bobspace();
                    shape_p->m_shape_pivot.x = shape_p->m_shape_pivot.y = shape_p->m_shape_pivot.z = 0.0f;
                    shape_p->m_shape_pivot.w = 1.0f;
                    shape_p->m_mesh.set_matrix_p(&shape_p->m_shape_matrix);
                } else {
                    shape_p->m_mesh.m_flags &= ~0x10;
                }

                if (transparent_override) {
                    long i = shape_p->get_texture_id() != 0;

                    render_mgr.add_mesh_to_display_list(&shape_p->m_mesh, force_render_flags, renderer, clip_code, alpha,
                            *(ulong *) &g_prim_modes[i]);
                } else {
                    render_mgr.add_mesh_to_display_list(&shape_p->m_mesh, force_render_flags, renderer, clip_code, alpha, 0);
                }
                shape_p++;
            }

            save_gif_packets_p = m_draw_gif_packets_p;
            m_draw_gif_packets_p = m_draw_buffer_gif_packets_p;
            m_draw_buffer_gif_packets_p = save_gif_packets_p;

            global_light_matrix_p = NULL;
        } else {
            draw_limb(0, 0);
        }

        if (m_shadow_p) {
            m_shadow_p->render();
        }
    }

    if (m_bar_drawing) {
        if (m_bar_drawing == 2) {
            if (!humans[m_copy_index].busted) {
                int head = find_limb("MDL-jnt-HEADBONE");    // our name
                Vec4 pos = *(Vec4 *) m_skeleton_matrix_p[head].m_elements.m_4x4[3];

                pos.y += bar_offset1;
                if (humans[m_copy_index].display_sleep > 0.0f) {
                    draw_world_space_bar(sleep_bar_id, sleep_empty_bar_id, humans[m_copy_index].sleep / 100.0f, pos);
                } else {
                    draw_world_space_bar(ghealth_bar_id, ghealth_empty_bar_id, humans[m_copy_index].health / 100.0f, pos);
                    pos = *(Vec4 *) m_skeleton_matrix_p[head].m_elements.m_4x4[3];
                    pos.y += bar_offset2;
                    draw_world_space_bar(resist_bar_id, resist_empty_bar_id, humans[m_copy_index].resistance / 100.0f, pos);
                }
            }
        } else {
            Vec4 pos = m_rendered_centre;

            pos.y += m_rendered_radius;
            draw_world_space_bar(ghealth_bar_id, ghealth_empty_bar_id, ghosts[m_copy_index].life / 100.0f, pos);
        }
    }
}

/*
================
Body::calculate_world_bbox

Moves the boxes of the limbs and of the shapes without skin to where the body stands, and puts a sphere round them:
m_rendered_centre is the mean of their corners, m_rendered_radius the distance to the farthest
================
*/
void Body::calculate_world_bbox()
{
    slong i = 0;
    Vec4 vert;
    Matrix chr_matrix;
    bounding_box_s *limb_bbox_p;
    bounding_box_s *trans_bbox_p;
    Matrix *skin_mat_p;

    chr_matrix.do_glLoadIdentity();
    chr_matrix.m_elements.m_4x4[0][0] = chr_matrix.m_elements.m_4x4[1][1] = chr_matrix.m_elements.m_4x4[2][2] = get_scale();

    m_rendered_radius = m_rendered_centre.x = m_rendered_centre.y = m_rendered_centre.z = m_rendered_centre.w = 0.0f;

    trans_bbox_p = m_trans_limb_boxes_p;
    limb_bbox_p = get_limb_boxes_p();
    skin_mat_p = m_skin_matrix_p;
    for (i = 0; i < get_num_limbs(); i++) {
        if (limb_bbox_p->active) {
            vert = limb_bbox_p->top0 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top0.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->top1 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top1.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->top2 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top2.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->top3 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top3.x, chr_matrix.m_elements.m_4x4, &vert.x);

            vert = limb_bbox_p->btm0 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm0.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->btm1 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm1.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->btm2 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm2.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->btm3 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm3.x, chr_matrix.m_elements.m_4x4, &vert.x);

            m_rendered_centre += trans_bbox_p->top0;
            m_rendered_centre += trans_bbox_p->top1;
            m_rendered_centre += trans_bbox_p->top2;
            m_rendered_centre += trans_bbox_p->top3;
            m_rendered_centre += trans_bbox_p->btm0;
            m_rendered_centre += trans_bbox_p->btm1;
            m_rendered_centre += trans_bbox_p->btm2;
            m_rendered_centre += trans_bbox_p->btm3;

            if ((trans_bbox_p->draw_count || dbg_draw_body_as_skeleton) && limb_bbox_p->active == 1) {
                draw_world_space_line(trans_bbox_p->top0, trans_bbox_p->top1, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->top1, trans_bbox_p->top2, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->top2, trans_bbox_p->top3, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->top3, trans_bbox_p->top0, 0xFF0000, 0xFF0000);

                draw_world_space_line(trans_bbox_p->top0, trans_bbox_p->btm0, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->top1, trans_bbox_p->btm1, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->top2, trans_bbox_p->btm2, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->top3, trans_bbox_p->btm3, 0xFF0000, 0xFF0000);

                draw_world_space_line(trans_bbox_p->btm0, trans_bbox_p->btm1, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->btm1, trans_bbox_p->btm2, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->btm2, trans_bbox_p->btm3, 0xFF0000, 0xFF0000);
                draw_world_space_line(trans_bbox_p->btm3, trans_bbox_p->btm0, 0xFF0000, 0xFF0000);

                if (trans_bbox_p->draw_count) {
                    trans_bbox_p->draw_count--;
                }
            }
        }
        limb_bbox_p++;
        trans_bbox_p++;
        skin_mat_p++;
    }

    trans_bbox_p = m_trans_shape_boxes_p;
    skin_mat_p = m_skin_matrix_p;

    Shape3d *shape_p = get_shapes_p();

    for (i = 0; i < get_num_shapes(); i++) {
        limb_bbox_p = &shape_p->get_bbox();
        if (!shape_p->is_skinned() && limb_bbox_p->active) {
            vert = limb_bbox_p->top0 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top0.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->top1 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top1.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->top2 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top2.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->top3 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->top3.x, chr_matrix.m_elements.m_4x4, &vert.x);

            vert = limb_bbox_p->btm0 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm0.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->btm1 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm1.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->btm2 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm2.x, chr_matrix.m_elements.m_4x4, &vert.x);
            vert = limb_bbox_p->btm3 * *skin_mat_p;
            sceVu0ApplyMatrix(&trans_bbox_p->btm3.x, chr_matrix.m_elements.m_4x4, &vert.x);

            m_rendered_centre += trans_bbox_p->top0;
            m_rendered_centre += trans_bbox_p->top1;
            m_rendered_centre += trans_bbox_p->top2;
            m_rendered_centre += trans_bbox_p->top3;
            m_rendered_centre += trans_bbox_p->btm0;
            m_rendered_centre += trans_bbox_p->btm1;
            m_rendered_centre += trans_bbox_p->btm2;
            m_rendered_centre += trans_bbox_p->btm3;

            if ((trans_bbox_p->draw_count || dbg_draw_body_as_skeleton) && limb_bbox_p->active == 1) {
                draw_world_space_line(trans_bbox_p->top0, trans_bbox_p->top1, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->top1, trans_bbox_p->top2, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->top2, trans_bbox_p->top3, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->top3, trans_bbox_p->top0, 0x0000FF, 0x0000FF);

                draw_world_space_line(trans_bbox_p->top0, trans_bbox_p->btm0, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->top1, trans_bbox_p->btm1, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->top2, trans_bbox_p->btm2, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->top3, trans_bbox_p->btm3, 0x0000FF, 0x0000FF);

                draw_world_space_line(trans_bbox_p->btm0, trans_bbox_p->btm1, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->btm1, trans_bbox_p->btm2, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->btm2, trans_bbox_p->btm3, 0x0000FF, 0x0000FF);
                draw_world_space_line(trans_bbox_p->btm3, trans_bbox_p->btm0, 0x0000FF, 0x0000FF);

                if (trans_bbox_p->draw_count) {
                    trans_bbox_p->draw_count--;
                }
            }
        }
        shape_p++;
        trans_bbox_p++;
        skin_mat_p++;
    }

    m_rendered_centre *= 1.0f / m_rendered_centre.w;

    float dist;

    trans_bbox_p = m_trans_limb_boxes_p;
    limb_bbox_p = get_limb_boxes_p();
    for (i = 0; i < get_num_limbs(); i++) {
        if (limb_bbox_p->active) {
            dist = trans_bbox_p->top0.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
            dist = trans_bbox_p->top1.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
            dist = trans_bbox_p->top2.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
            dist = trans_bbox_p->top3.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
            dist = trans_bbox_p->btm0.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
            dist = trans_bbox_p->btm1.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
            dist = trans_bbox_p->btm2.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
            dist = trans_bbox_p->btm3.distance2(m_rendered_centre);
            if (dist > m_rendered_radius) {
                m_rendered_radius = dist;
            }
        }
        limb_bbox_p++;
        trans_bbox_p++;
    }

    if (m_rendered_radius != 0.0f) {
        m_rendered_radius = sqrtf(m_rendered_radius);
    } else {
        m_rendered_radius = 30.0f;
        m_rendered_centre = get_pos();
    }
}

/*
================
Body::draw_limb

For debugging: a white line from the limb above to this one, and so on to all limbs that hang on it
================
*/
void Body::draw_limb(slong limb, slong last_limb)
{
    slong i;

    {
        Vec4 point1;
        Vec4 point2;

        point1 = *(Vec4 *) m_skeleton_matrix_p[last_limb].m_elements.m_4x4[3];
        point2 = *(Vec4 *) m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        draw_world_space_line(point1, point2, 0xFFFFFF, 0xFFFFFF);
    }

    for (i = 0; i < get_skel_p()[limb].num_children; i++) {
        draw_limb(get_child_list_index_p()[get_skel_p()[limb].child_list_index + i], limb);
    }
}

/*
================
Body::add_add_mskpath3_texture_packet

Waits for the texture's turn on the third path to the graphics chip: lets it through for a moment and closes it again
================
*/
inline void Body::add_add_mskpath3_texture_packet(Vif1_packet &vif1, u_long tex_id)
{
    vif1.start_tag(1, 0, NULL);
    vif1.start_direct();
    vif1.add_direct_reg(SCE_GS_TEXFLUSH, 0);
    vif1.add_direct_reg(SCE_GS_TEX0_1, texture_mgr.get_tex0_registers(tex_id));
    vif1.set_direct_eop();
    vif1.end_direct();

    vif1.enable_path3_transfer();
    vif1.add_nop(96);
    vif1.disable_path3_transfer();

    vif1.end_tag();
}

/*
================
GibLimb::execute
================
*/
void GibLimb::execute()
{
    profiler.start_profile("GibLimb::execute");
    BaseGibLimb::execute();
}

/*
================
GibLimb::render

Nothing is seen of it: Shape3d::render does nothing
================
*/
void GibLimb::render()
{
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();        // our name

    vif1.start_tag(1, 0, NULL);
    vif1.add_data(0x03000000);
    vif1.add_data(0x02000200);
    vif1.end_tag();

    m_shape.set_clipped(1);
    m_shape.set_transparent(0, 1.0f);
    m_shape.render(m_matrix, 1.0f);

    vif1.start_tag(1, 0, NULL);
    vif1.add_data(0x11000000);
    if (m_shape.is_transparent()) {
        vif1.start_direct();
        vif1.set_direct_eop();
        vif1.end_direct();
    }
    vif1.end_tag();
}

/*
================
Shape3d::render

Does nothing: Body::render puts the shapes on the list of what is to be drawn
================
*/
void Shape3d::render(Matrix &matrix, float scale)
{
}

float light_scale = 1.1f;

/*
================
find_light_index

The place for a light at this distance: one that is free, or else the first one that has a light farther away. -1 if there is none
================
*/
long find_light_index(float dist)
{
    long i = -1;

    if (light_distances[0] > 99999.0f) {
        i = 0;
    } else {
        if (light_distances[1] > 99999.0f) {
            i = 1;
        } else {
            if (light_distances[2] > 99999.0f) {
                i = 2;
            } else {
                if (dist < light_distances[0]) {
                    i = 0;
                } else {
                    if (dist < light_distances[1]) {
                        i = 1;
                    } else {
                        if (dist < light_distances[2]) {
                            i = 2;
                        }
                    }
                }
            }
        }
    }

    return i;
}

/*
================
Body::light_me

Picks the three lights that the program of the vector unit gets for the body: the lights it carries itself, those that move about
the level, and those of the sectors. Returns 0 if there are none and the body is as bright as it can be
================
*/
lbool Body::light_me()
{
    lbool sector_lights_off = 1;
    vu1_light_matrix_s *lm_p = &m_light_matrix;

    memset(lm_p, 0, sizeof(vu1_light_matrix_s));
    lm_p->global_intensity = 1.0f;

    Vec4 body_pos = get_rendered_centre();
    float body_radius = get_rendered_radius();

    light_distances[0] = light_distances[1] = light_distances[2] = 100000.0f;

    // the lights that the body carries
    for (int i = 0; i < MAX_CHILD_ENTITIES; i++) {
        DynamicLight *const child_light_p = (DynamicLight *) object_mgr.get_object_ptr(m_child_handle[i]);    // our name

        if (child_light_p && child_light_p->is_kind_of(&DynamicLight::m_classDynamicLight)) {
            if (child_light_p->test_light_flag(4)) {
                continue;
            }

            Vec4 light_dir = child_light_p->get_pos() - (Vec3) body_pos;
            float dist = light_dir.length();

            light_dir *= 1.0f / dist;
            dist -= body_radius;
            if (dist < 0.0f) {
                dist = 1.0f;
            }

            float outer = child_light_p->get_radius();

            if (dist <= outer) {
                if (dist <= outer) {                        // again, as in the original
                    long light_index = find_light_index(dist);

                    if (light_index >= 0) {
                        float intensity = 0.0f;

                        if (dist >= intensity) {
                            float range = outer - intensity;

                            intensity = (range - (dist - intensity)) / range;
                        } else {
                            intensity = 1.0f;
                        }

                        Vec4 &colour = child_light_p->get_colour();    // our name

                        colours[light_index].r = colour.x * intensity;
                        colours[light_index].g = colour.y * intensity;
                        colours[light_index].b = colour.z * intensity;
                        light_dirs[light_index] = light_dir;
                        light_distances[light_index] = 1.0f;
                        positions[light_index] = child_light_p->get_pos();
                        positions[light_index].w = outer;
                        sector_lights_off = 0;
                    }
                }
            }
        }
    }

    // the lights that move about the level
    if (!test_flag(BODY_NO_MOVING_LIGHTS)) {
        light_list_node *list_node_p = light_list.Head();

        while (!light_list.IsEnd(list_node_p)) {
            DynamicLight *dynamic_light_p = list_node_p->Item;

            if (dynamic_light_p->test_light_flag(4)) {
                list_node_p = list_node_p->Next;
                continue;
            }

            Vec4 light_dir = dynamic_light_p->get_pos() - (Vec3) body_pos;
            float dist = light_dir.length();

            light_dir *= 1.0f / dist;
            dist -= body_radius;
            if (dist < 0.0f) {
                dist = 1.0f;
            }

            float outer = dynamic_light_p->get_radius();

            if (dist <= outer) {
                if (dist <= outer) {                        // again, as in the original
                    long light_index = find_light_index(dist);

                    if (light_index >= 0) {
                        float intensity = 0.0f;

                        if (dist >= intensity) {
                            float range = outer - intensity;

                            intensity = (range - (dist - intensity)) / range;
                        } else {
                            intensity = 1.0f;
                        }

                        Vec4 &colour = dynamic_light_p->get_colour();    // our name

                        colours[light_index].r = colour.x * intensity;
                        colours[light_index].g = colour.y * intensity;
                        colours[light_index].b = colour.z * intensity;
                        light_dirs[light_index] = light_dir;
                        light_distances[light_index] = 1.0f;
                        positions[light_index] = dynamic_light_p->get_pos();
                        positions[light_index].w = outer;
                    }
                }
            }

            list_node_p = list_node_p->Next;
        }
    }

    // the lights of the level itself
    if (!test_flag(BODY_NO_LEVEL_LIGHTS)) {
        Sector *body_sector_p = get_tracker().get_current_sector();

        sector_lights_off = 1;

        for (long s = 0; s < g_scene_graph.m_num_sectors; s++) {
            Sector *my_sector_p = g_scene_graph.m_sectors_p[s];
            long num_sector_lights = my_sector_p->get_num_lights();

            for (long i = 0; i < num_sector_lights; i++) {
                StaticLight *light_p = my_sector_p->get_light_p(i);

                if (light_p->m_flags & 1) {
                    continue;
                }
                if (my_sector_p == body_sector_p) {
                    sector_lights_off = 0;
                }

                Vec4 light_dir = light_p->m_pos - body_pos;
                float dist = light_dir.length();

                light_dir *= 1.0f / dist;
                dist -= body_radius;
                if (dist < 0.0f) {
                    dist = 1.0f;
                }

                float inner = light_p->m_inner_radius * light_scale;
                float outer = light_p->m_outer_radius * light_scale;

                if (dist <= outer) {
                    long light_index = find_light_index(dist);

                    if (light_index >= 0) {
                        float intensity;

                        if ((light_p->m_flags & 2) == 0) {
                            light_p->m_colour.r = 1.25f;
                            light_p->m_colour.g = 1.25f * 227.0f / 255.0f;
                            light_p->m_colour.b = 1.25f * 114.0f / 255.0f;
                        }

                        if (dist >= inner) {
                            float range = outer - inner;

                            intensity = (range - (dist - inner)) / range * 64.0f;
                        } else {
                            intensity = 64.0f;
                        }

                        FloatColour &colour = light_p->m_colour;    // our name

                        colours[light_index].r = colour.r * intensity;
                        colours[light_index].g = colour.g * intensity;
                        colours[light_index].b = colour.b * intensity;
                        light_dirs[light_index] = light_dir;
                        light_distances[light_index] = dist;
                        positions[light_index] = light_p->m_pos;
                        positions[light_index].w = outer;
                    }
                }
            }
        }
    }

    // turned with the body, as the program of the vector unit works with the points before they are moved
    long light_count = 0;
    Matrix chr_matrix = get_matrix();

    chr_matrix.m_elements.m_4x4[3][0] = chr_matrix.m_elements.m_4x4[3][1] = chr_matrix.m_elements.m_4x4[3][2] = 0.0f;

    for (long i = 0; i < 3; i++) {
        if (light_distances[i] > 99999.0f) {
            colours[i].r = colours[i].g = colours[i].b = 0.0f;
        } else {
            Vec4 &dir = light_dirs[i];                    // our name

            sceVu0ApplyMatrix(&dir.x, chr_matrix.m_elements.m_4x4, &dir.x);
            set_vu1_light_matrix(lm_p, light_count, dir, *(Vec4 *) &colours[i]);
            light_count++;
        }
    }

    // darker in a sector without lights, step by step
    if (sector_lights_off) {
        m_target_intensity = 0.3f;
    } else {
        m_target_intensity = 1.0f;
    }

    float delta = m_target_intensity - m_intensity;

    m_intensity += delta * 0.2f;
    if (m_intensity > 1.0f) {
        m_intensity = 1.0f;
    }
    lm_p->global_intensity = m_intensity;

    if (m_intensity != 1.0f) {
        lm_p->type = (ulong) &char_light_strips >> 3;
        return 1;
    }
    return light_count != 0;
}
