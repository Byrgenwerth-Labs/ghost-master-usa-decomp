// SplineEffect.cpp -- a ribbon of light along a curve: sparks, a twister, vines, the beam of a power

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "entity.h"
#include "Matrix.h"
#include "CameraMgr.h"
#include "BaseCamera.h"
#include "List.h"
#include "SplineEffect.h"
#include "GFXSystem.h"
#include "Vector.h"

Runtimeinfo SplineEffect::m_classSplineEffect = { "SplineEffect", &GFXSystem::m_classGFXSystem };

/*
================
SplineEffect::get_runtime_info
================
*/
Runtimeinfo *SplineEffect::get_runtime_info() const
{
    return &m_classSplineEffect;
}

/*
================
SplineEffect::SplineEffect
================
*/
SplineEffect::SplineEffect()
{
    memset(&m_spline, 0, sizeof(SplineList));
    m_node_anim_data_p = NULL;
    m_state = SPLINE_ERROR;
    set_colour(255, 255, 255, 255);
    m_mapping_mode = 0;
    m_texture_id = 0;
    m_up_vector.x = m_up_vector.z = 0.0f;
    m_up_vector.y = m_up_vector.w = 1.0f;
    set_uv_delta(0.0f, 0.0f);
    set_uv_scale(1.0f, 1.0f);
    set_num_segments(64);
    set_behaviour(SPLINE_B_DORMANT);
}

/*
================
SplineEffect::~SplineEffect
================
*/
SplineEffect::~SplineEffect()
{
    if (m_spline.m_nodes_p) {
        dbg_free(m_spline.m_nodes_p);
    }
    if (m_node_anim_data_p) {
        dbg_free(m_node_anim_data_p);
    }
    release_geometry_memory(m_gfx_mesh_p);
}

/*
================
SplineEffect::init

Starts the effect along num_nodes places. The setters and load_texture come behind it. It lives until somebody says how long
================
*/
void SplineEffect::init(Matrix &matrix, int num_nodes, Vec4 *node_positions_p, lbool is_closed)
{
    Entity::init("SplineEffect", matrix);

    Vec4 entity_pos = get_pos();                        // nothing reads it

    set_life(99999999);
    set_fade_in_life(0);
    set_fade_out_life(0);
    set_min_max_width(8.0f, 16.0f);
    set_uv_delta(0.0f, 0.05f);
    set_uv_scale(1.0f, 0.04f);
    m_uv_pos.u = m_uv_pos.v = 0.0f;
    if (is_closed) {
        m_num_segments++;
    }
    m_spline_flags = 0;
    if (is_closed) {
        m_spline.m_flags = 1;
    } else {
        m_spline.m_flags = 0;
    }
    m_gfx_mesh_p = allocate_geometry_memory(m_num_segments * 2 + 2, BLEND_MODE_ADD, 1);
    m_spline.m_num_nodes = num_nodes;
    m_spline.m_nodes_p = (SplineNode *) dbg_malloc(0, num_nodes * sizeof(SplineNode), 166, __FILE__, NULL);
    for (int i = 0; i < num_nodes; i++) {
        m_spline.m_nodes_p[i].m_pos = node_positions_p[i];
        m_spline.m_nodes_p[i].m_next_cp = node_positions_p[i];
        m_spline.m_nodes_p[i].m_prev_cp = node_positions_p[i];
        m_spline.m_nodes_p[i].m_u_val = 0.0f;
    }
    set_blend_mode(BLEND_MODE_ADD);
}

/*
================
SplineEffect::init
================
*/
void SplineEffect::init(Vec3 &pos, int num_nodes, Vec4 *node_positions_p, lbool is_closed)
{
    Matrix matrix;

    matrix.do_glLoadIdentity();
    matrix.set_translation(pos);
    init(matrix, num_nodes, node_positions_p, is_closed);
}

/*
================
SplineEffect::create_verts

Builds the band along the curve, flat towards the camera: two corners for each segment. m_mapping_mode says how the picture lies on it:
0 repeats it along the band, 1 turns it from one segment to the next, 2 stretches it over the whole
================
*/
void SplineEffect::create_verts()
{
    if (!m_gfx_mesh_p) {
        return;
    }

    float ft = get_frametime();

    m_uv_pos.u += m_uv_delta.u * ft;
    m_uv_pos.v += m_uv_delta.v * ft;

    float min_u = m_uv_pos.u * m_uv_scale.u;
    float max_u = min_u + m_uv_scale.u;
    float min_v = m_uv_pos.v * m_uv_scale.v;

    m_up_vector = -(Vec4 &) camera_mgr.get_current_camera().get_dir();
    set_pivot((Vec4 &) get_pos());

    float width = m_width_max * 0.5f;                     // our name
    Vec4 pos;
    Vec4 vert1;                                         // these two are not used
    Vec4 vert2;
    Vec4 prev_pos;
    gfx_vert_s *vert1_p;
    gfx_vert_s *vert2_p;
    packed_uv_s *uv1_p;
    packed_uv_s *uv2_p;
    packed_colour4_s *col1_p;
    packed_colour4_s *col2_p;
    ubyte r = (ubyte) m_colour.r;
    ubyte g = (ubyte) m_colour.g;
    ubyte b = (ubyte) m_colour.b;
    float delta_u;
    float u;

    if (m_spline.m_flags & 1) {
        delta_u = 1.0f / (m_num_segments - 1);
    } else {
        delta_u = 1.0f / m_num_segments;
    }
    if (m_spline.m_flags & 1) {
        m_spline.get_position(1.0f, prev_pos);
    } else {
        m_spline.get_position(delta_u, prev_pos);
    }

    u = 0.0f;

    int seg = 0;

    for (int i = 0; i < m_num_segments + 1; i++) {
        vert1_p = m_gfx_mesh_p->get_vert(seg++, &uv1_p, &col1_p);
        vert2_p = m_gfx_mesh_p->get_vert(seg++, &uv2_p, &col2_p);

        m_spline.get_position(u, pos);

        Vec4 z = pos - prev_pos;
        Vec4 right = z.cross3(m_up_vector);

        right.normalize3();
        right *= width;

        Vec4 vert1 = pos - right;
        Vec4 vert2 = pos + right;

        switch (m_mapping_mode) {
        case 0:
            uv1_p->u = (short) (min_u * 2048.0f);
            uv2_p->u = (short) (max_u * 2048.0f);
            uv1_p->v = uv2_p->v = (short) (min_v * 2048.0f);
            min_v += m_uv_scale.v;
            if (min_v >= 512.0f) {
                min_v -= 512.0f;
            }
            break;
        case 1:
            uv1_p->u = uv2_p->u = (short) ((i & 1) * 2048.0f);
            uv1_p->v = 0;
            uv2_p->v = 2048;
            break;
        case 2:
            uv1_p->u = (short) (min_u * 2048.0f);
            uv2_p->u = (short) (max_u * 2048.0f);
            uv1_p->v = uv2_p->v = (short) ((1.0f - u) * 2048.0f);
            break;
        }

        vert1_p->x = vert1.x;
        vert1_p->y = vert1.y;
        vert1_p->z = vert1.z;

        vert2_p->x = vert2.x;
        vert2_p->y = vert2.y;
        vert2_p->z = vert2.z;

        vert1_p->w = vert2_p->w = 0.0f;
        col1_p->r = col2_p->r = r;
        col1_p->g = col2_p->g = g;
        col1_p->b = col2_p->b = b;

        prev_pos = pos;
        u += delta_u;
        if (u > 1.0f) {
            u = 1.0f;
        }
    }
    m_gfx_mesh_p->update_dma();
}

/*
================
SplineEffect::render

Only when it is in sight, unless SPLINE_ALWAYS_DRAWN is set
================
*/
void SplineEffect::render()
{
    if (!m_gfx_mesh_p) {
        return;
    }
    if (in_focus() || is_flag_set(SPLINE_ALWAYS_DRAWN)) {
        if (m_spline.m_num_nodes != 0) {
            add_to_display_list();
        }
    }
}

/*
================
SplineEffect::add_to_display_list
================
*/
void SplineEffect::add_to_display_list()
{
    if (!dbg_gfx_on_off) {
        return;
    }

    g_temp_mesh_cam_dist = get_pos().distance(camera_mgr.get_current_camera().get_pos());
    render_mgr.add_mesh_to_display_list(&m_gfx_mesh_p->m_mesh, 2, 2, 0x3F, get_alpha_platform(), 0);
}

/*
================
SplineEffect::behaviour_power_generic

The curve trembles around its places, its two ends excepted, and flickers between blue and nearly white. The first call returns 1, the others 0
================
*/
lbool SplineEffect::behaviour_power_generic()
{
    int b = rand() & 0x80;

    set_colour(b, b, 255, 255);
    if (!(m_spline_flags & GFX_STARTED)) {
        m_node_anim_data_p = (spline_node_anim_s *) dbg_malloc(0, m_spline.m_num_nodes * sizeof(spline_node_anim_s), 489, __FILE__, NULL);
        memset(m_node_anim_data_p, 0, m_spline.m_num_nodes * sizeof(spline_node_anim_s));
        for (int i = 1; i < m_spline.m_num_nodes - 1; i++) {
            Vec3 delta;

            delta.set(get_frandom_number(-8.0f, 8.0f), get_frandom_number(-8.0f, 8.0f), get_frandom_number(-8.0f, 8.0f));
            m_spline.m_nodes_p[i].m_pos += delta;
            delta.set(get_frandom_number(-2.0f, 2.0f), get_frandom_number(-2.0f, 2.0f), get_frandom_number(-2.0f, 2.0f));
            m_spline.m_nodes_p[i].m_next_cp = m_spline.m_nodes_p[i].m_pos + delta;
            m_spline.m_nodes_p[i].m_prev_cp = m_spline.m_nodes_p[i].m_pos - delta;
            m_node_anim_data_p[i].dir = m_spline.m_nodes_p[i].m_pos;    // here the place that the node trembles around
        }
        m_spline.normalise_u_values();
        m_spline_flags |= GFX_STARTED;
        return 1;
    }
    for (int i = 1; i < m_spline.m_num_nodes - 1; i++) {
        Vec3 delta;

        delta.set(get_frandom_number(-8.0f, 8.0f), get_frandom_number(0.0f, 1.0f), get_frandom_number(-8.0f, 8.0f));
        m_spline.m_nodes_p[i].m_pos = m_node_anim_data_p[i].dir + delta;
        delta.set(get_frandom_number(-8.0f, 8.0f), 0.0f, get_frandom_number(-8.0f, 8.0f));
        m_spline.m_nodes_p[i].m_next_cp = m_spline.m_nodes_p[i].m_pos + delta;
        m_spline.m_nodes_p[i].m_prev_cp = m_spline.m_nodes_p[i].m_pos - delta;
    }
    m_spline.normalise_u_values();
    return 0;
}

/*
================
SplineEffect::behaviour_sparks

The same as behaviour_power_generic
================
*/
lbool SplineEffect::behaviour_sparks()
{
    int b = rand() & 0x80;

    set_colour(b, b, 255, 255);
    if (!(m_spline_flags & GFX_STARTED)) {
        m_node_anim_data_p = (spline_node_anim_s *) dbg_malloc(0, m_spline.m_num_nodes * sizeof(spline_node_anim_s), 553, __FILE__, NULL);
        memset(m_node_anim_data_p, 0, m_spline.m_num_nodes * sizeof(spline_node_anim_s));
        for (int i = 1; i < m_spline.m_num_nodes - 1; i++) {
            Vec3 delta;

            delta.set(get_frandom_number(-8.0f, 8.0f), get_frandom_number(-8.0f, 8.0f), get_frandom_number(-8.0f, 8.0f));
            m_spline.m_nodes_p[i].m_pos += delta;
            delta.set(get_frandom_number(-2.0f, 2.0f), get_frandom_number(-2.0f, 2.0f), get_frandom_number(-2.0f, 2.0f));
            m_spline.m_nodes_p[i].m_next_cp = m_spline.m_nodes_p[i].m_pos + delta;
            m_spline.m_nodes_p[i].m_prev_cp = m_spline.m_nodes_p[i].m_pos - delta;
            m_node_anim_data_p[i].dir = m_spline.m_nodes_p[i].m_pos;    // here the place that the node trembles around
        }
        m_spline.normalise_u_values();
        m_spline_flags |= GFX_STARTED;
        return 1;
    }
    for (int i = 1; i < m_spline.m_num_nodes - 1; i++) {
        Vec3 delta;

        delta.set(get_frandom_number(-8.0f, 8.0f), get_frandom_number(0.0f, 1.0f), get_frandom_number(-8.0f, 8.0f));
        m_spline.m_nodes_p[i].m_pos = m_node_anim_data_p[i].dir + delta;
        delta.set(get_frandom_number(-8.0f, 8.0f), 0.0f, get_frandom_number(-8.0f, 8.0f));
        m_spline.m_nodes_p[i].m_next_cp = m_spline.m_nodes_p[i].m_pos + delta;
        m_spline.m_nodes_p[i].m_prev_cp = m_spline.m_nodes_p[i].m_pos - delta;
    }
    m_spline.normalise_u_values();
    return 0;
}

/*
================
SplineEffect::behaviour_twister

Each place of the curve but the two ends moves off in a direction of its own. The first call returns 1, the others 0
================
*/
lbool SplineEffect::behaviour_twister()
{
    float frames;

    if (!(m_spline_flags & GFX_STARTED)) {
        m_node_anim_data_p = (spline_node_anim_s *) dbg_malloc(0, m_spline.m_num_nodes * sizeof(spline_node_anim_s), 615, __FILE__, NULL);
        memset(m_node_anim_data_p, 0, m_spline.m_num_nodes * sizeof(spline_node_anim_s));
        for (int i = 1; i < m_spline.m_num_nodes - 1; i++) {
            Vec3 delta;

            delta.set(get_frandom_number(-8.0f, 8.0f), get_frandom_number(-8.0f, 8.0f), get_frandom_number(-8.0f, 8.0f));
            m_spline.m_nodes_p[i].m_pos += delta;
            delta.set(rand() & 7, rand() & 7, rand() & 7);
            m_spline.m_nodes_p[i].m_next_cp = m_spline.m_nodes_p[i].m_pos + delta;
            m_spline.m_nodes_p[i].m_prev_cp = m_spline.m_nodes_p[i].m_pos - delta;
            m_node_anim_data_p[i].dir.x = get_frandom_number(-0.3f, 0.3f);
            m_node_anim_data_p[i].dir.y = get_frandom_number(0.0f, 0.25f);
            m_node_anim_data_p[i].dir.z = get_frandom_number(-0.3f, 0.3f);
            m_node_anim_data_p[i].dir2.x = get_frandom_number(-0.1f, 0.1f);
            m_node_anim_data_p[i].dir2.y = get_frandom_number(-0.1f, 0.1f);
            m_node_anim_data_p[i].dir2.z = get_frandom_number(-0.1f, 0.1f);
        }
        m_spline.normalise_u_values();
        m_spline_flags |= GFX_STARTED;
        return 1;
    }
    frames = get_frametime();
    for (int i = 1; i < m_spline.m_num_nodes - 1; i++) {
        m_spline.m_nodes_p[i].m_pos += m_node_anim_data_p[i].dir * frames;
        m_spline.m_nodes_p[i].m_next_cp += m_node_anim_data_p[i].dir2 * frames;
        m_spline.m_nodes_p[i].m_next_cp -= m_node_anim_data_p[i].dir2 * frames;     // BUG: takes the line before back; m_prev_cp has to move
    }
    m_spline.normalise_u_values();
    return 0;
}

/*
================
SplineEffect::behaviour_vines

Vines come out of the ground, sway, and sink again in the last frames of their life. The first call returns 1, the others 0
================
*/
lbool SplineEffect::behaviour_vines()
{
    float frames;

    if (!(m_spline_flags & GFX_STARTED)) {
        set_state(SPLINE_VINES_RISE);
        m_node_anim_data_p = (spline_node_anim_s *) dbg_malloc(0, m_spline.m_num_nodes * sizeof(spline_node_anim_s), 684, __FILE__, NULL);
        memset(m_node_anim_data_p, 0, m_spline.m_num_nodes * sizeof(spline_node_anim_s));
        for (int i = 0; i < m_spline.m_num_nodes; i++) {
            Vec3 delta;

            delta.set(get_frandom_number(-24.0f, 24.0f), get_frandom_number(10.0f, 20.0f), get_frandom_number(-24.0f, 24.0f));
            m_spline.m_nodes_p[i].m_next_cp = m_spline.m_nodes_p[i].m_pos + delta;
            m_spline.m_nodes_p[i].m_prev_cp = m_spline.m_nodes_p[i].m_pos - delta;
            m_node_anim_data_p[i].base_pos = m_spline.m_nodes_p[i].m_pos;
            m_node_anim_data_p[i].dest_pos = get_rand_plus_minus(m_node_anim_data_p[i].base_pos, 30.0f, 0.0f, 30.0f);
            m_node_anim_data_p[i].timer0 = (rand() & 0x1F) + 4;
            m_node_anim_data_p[i].dir2.x = get_frandom_number(-0.1f, 0.1f);
        }
        m_spline.normalise_u_values();
        m_spline_flags |= GFX_STARTED;
        return 1;
    }
    frames = get_frametime();
    switch (m_state) {
    case SPLINE_VINES_RISE: {
        float rate = frames * 0.3f;

        for (int i = 0; i < m_spline.m_num_nodes; i++) {
            m_spline.m_nodes_p[i].m_pos.y += rate;
            m_spline.m_nodes_p[i].m_next_cp.y += rate;
            m_spline.m_nodes_p[i].m_prev_cp.y += rate;
            m_node_anim_data_p[i].base_pos.y += rate;
            m_node_anim_data_p[i].dest_pos.y += rate;
        }
        if (m_spline.m_nodes_p[0].m_pos.y >= get_pos().y - 2.0f) {
            set_state(SPLINE_VINES_MOVE);
        }
        break;
    }
    case SPLINE_VINES_MOVE:
        if (get_life() < 10) {
            set_state(SPLINE_VINES_FALL);
            set_life(60);
            set_fade_out_life(20);
        }
        break;
    case SPLINE_VINES_FALL: {
        float rate = frames;                              // our name

        for (int i = 0; i < m_spline.m_num_nodes; i++) {
            m_spline.m_nodes_p[i].m_pos.y -= rate;
            m_spline.m_nodes_p[i].m_next_cp.y -= rate;
            m_spline.m_nodes_p[i].m_prev_cp.y -= rate;
            m_node_anim_data_p[i].base_pos.y -= rate;
            m_node_anim_data_p[i].dest_pos.y -= rate;
        }
        break;
    }
    }
    for (int i = 1; i < m_spline.m_num_nodes; i++) {
        Vec3 delta = m_node_anim_data_p[i].dest_pos - m_spline.m_nodes_p[i].m_pos;

        if (delta.x + delta.y + delta.z < 1.0f) {
            if (m_node_anim_data_p[i].timer0-- == 0) {
                m_node_anim_data_p[i].dest_pos = get_rand_plus_minus(m_node_anim_data_p[i].base_pos, 30.0f, 0.0f, 30.0f);
                m_node_anim_data_p[i].timer0 = (rand() & 0x1F) + 4;
            }
        }
        delta *= 1.0f / 64.0f;
        m_spline.m_nodes_p[i].m_pos += delta * frames;
        delta *= 0.5f;
        m_spline.m_nodes_p[i].m_next_cp += delta * frames;

        Vec3 temp = m_spline.m_nodes_p[i].m_pos - m_spline.m_nodes_p[i].m_next_cp;

        m_spline.m_nodes_p[i].m_prev_cp = m_spline.m_nodes_p[i].m_pos + temp;
    }
    m_spline.normalise_u_values();
    return 0;
}

/*
================
SplineEffect::maintain

Moves the curve one frame on, as its behaviour says. 0 when it has no geometry or is over
================
*/
lbool SplineEffect::maintain()
{
    float ft;

    m_rendered_centre = get_pos();
    m_rendered_radius = 1000.0f;
    ft = get_frametime();
    if (get_life() != 99999999) {
        dec_life((int) ft);
    }
    if (m_gfx_mesh_p->m_num_verts == 0) {
        return 0;
    }
    if (is_finished()) {
        return 0;
    }
    switch (m_behaviour) {
    case SPLINE_B_DORMANT:
        break;
    case SPLINE_B_SPARKS:
        behaviour_sparks();
        break;
    case SPLINE_B_TWISTER:
        behaviour_twister();
        break;
    case SPLINE_B_VINES:
        behaviour_vines();
        break;
    case SPLINE_B_POWER_GENERIC:
        behaviour_power_generic();
        break;
    }
    handle_fade_in_out();
    create_verts();
    return 1;
}

/*
================
SplineEffect::is_finished
================
*/
lbool SplineEffect::is_finished()
{
    return m_life == 0;
}

/*
================
SplineEffect::load_texture
================
*/
void SplineEffect::load_texture(char *filename_p, int mapping_mode)
{
    m_texture_id = texture_mgr.load_texture(filename_p, 0, false, NULL);
    m_mapping_mode = mapping_mode;
    m_gfx_mesh_p->m_mesh.m_texture_page = m_texture_id;
}

/*
================
SplineEffect::display_debug_info
================
*/
int SplineEffect::display_debug_info()
{
    Entity::display_debug_info();
    if (m_spline.m_flags & 1) {
        dbg_printf("Closed Loop\n");
    }
    dbg_printf("%d Segments\n", m_num_segments);
    dbg_printf("Texture '%s'\n", texture_mgr.get_texture_name(m_texture_id));
    return 0;
}
