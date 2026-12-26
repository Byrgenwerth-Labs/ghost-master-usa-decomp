// ShockWave.cpp -- a ring that grows out of a place, stands, and shrinks again: in light, or as a distortion of the picture

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "geom3d.h"
#include "Matrix.h"
#include "CameraMgr.h"
#include "Vector.h"
#include "AppTimer.h"
#include "List.h"
#include "Light.h"
#include "ShockWave.h"
#include "GFXSystem.h"
#include "game.h"
#include "LevelData.h"

Runtimeinfo Shockwave::m_classShockwave = { "Shockwave", &GFXSystem::m_classGFXSystem };

// For the rings that distort the picture: the program of the vector unit, and in w of the texture's movement a 1
static vu1_light_matrix_s light_data = { (ulong) &char_predator_strips >> 3, 0.0f, 0, 0, { 0.0f, 0.0f, 0.0f, 1.0f } };

/*
================
Shockwave::get_runtime_info
================
*/
Runtimeinfo *Shockwave::get_runtime_info() const
{
    return &m_classShockwave;
}

/*
================
Shockwave::Shockwave
================
*/
Shockwave::Shockwave()
{
    m_shockwave_flags = 0;
    m_num_segments = 50;
    m_grow_life = 100;
    m_stable_life = 16;
    m_shrink_life = 100;
    m_state = SHOCK_ERROR;
    m_delta_rotation = 1.0f;
    m_start_in_height = 0.0f;
    m_end_in_height = 0.0f;
    m_start_in_radius = 1.0f;
    m_end_in_radius = 200.0f;
    m_start_out_height = 0.0f;
    m_end_out_height = 0.0f;
    m_start_out_radius = 50.0f;
    m_end_out_radius = 251.0f;
    set_colour(64, 0, 0);
    m_mapping_mode = 0;
    memset(m_texture_ids, 0, sizeof(m_texture_ids));
    m_num_textures = 0;
    m_texture_id = 0;
}

/*
================
Shockwave::~Shockwave
================
*/
Shockwave::~Shockwave()
{
    release_geometry_memory(m_gfx_mesh_p);
}

/*
================
Shockwave::init

Starts the ring with everything that the setters have said before. Without a time to grow it has its full size at once
================
*/
void Shockwave::init(Matrix &matrix)
{
    Entity::init("Shockwave", matrix);

    Vec3 pos = get_pos();                               // nothing reads it

    set_life(m_grow_life + m_shrink_life + m_stable_life);
    set_fade_in_life(40);
    set_fade_out_life(40);
    m_gfx_mesh_p = allocate_geometry_memory(m_num_segments * 2 + 2, m_pending_blend_mode, 1);

    m_rotation = 0.0f;

    if (m_grow_life) {
        float one_over_grow = 1.0f / m_grow_life;

        m_delta_in_radius = (m_end_in_radius - m_start_in_radius) * one_over_grow;
        m_delta_out_radius = (m_end_out_radius - m_start_out_radius) * one_over_grow;
        m_delta_in_height = (m_end_in_height - m_start_in_height) * one_over_grow;
        m_delta_out_height = (m_end_out_height - m_start_out_height) * one_over_grow;
        m_inner_radius = m_start_in_radius;
        m_outer_radius = m_start_out_radius;
        m_inner_height = m_start_in_height;
        m_outer_height = m_start_out_height;
        m_state = SHOCK_GROW;
    } else {
        m_delta_in_radius = m_delta_out_radius = m_delta_in_height = m_delta_out_height = 0.0f;
        m_inner_radius = m_end_in_radius;
        m_outer_radius = m_end_out_radius;
        m_inner_height = m_end_in_height;
        m_outer_height = m_end_out_height;
        m_state = SHOCK_STABLE;
    }
    m_anim_state_id = game.get_unique_id();
    m_hit_state_id = 0;

    if (m_shockwave_flags & 2) {
        m_gfx_mesh_p->m_mesh.m_texture_page = fb_render_texture;
        set_blend_mode(BLEND_MODE_ALPHA);
        m_gfx_mesh_p->m_mesh.m_flags |= 0x20;
    } else {
        m_gfx_mesh_p->m_mesh.m_texture_page = m_texture_id;
    }
    m_gfx_mesh_p->m_mesh.m_flags |= 0x10;
    m_gfx_mesh_p->m_mesh.set_matrix_p(&get_matrix());
    maintain();
}

/*
================
Shockwave::init
================
*/
void Shockwave::init(Vec3 &pos)
{
    Matrix matrix;

    matrix.do_glLoadIdentity();
    matrix.set_translation(pos);
    init(matrix);
}

/*
================
Shockwave::create_verts

Puts the ring's corners in their places: an inner and an outer one for each segment, and the first two again at the end
================
*/
void Shockwave::create_verts()
{
    static TexCoord uvs[4] = {
        { 0.0f, 1.0f },
        { 0.0f, 0.0f },
        { 1.0f, 1.0f },
        { 1.0f, 0.0f }
    };
    ubyte r = (ubyte) m_colour.r;
    ubyte g = (ubyte) m_colour.g;
    ubyte b = (ubyte) m_colour.b;
    float delta_angle = 360.0f / m_num_segments * geom3d::PI / 180.0f;
    float angle = m_rotation * geom3d::PI / 180.0f;
    float sin_theta;
    float cos_theta;
    int uvi = 0;
    gfx_vert_s *vert1_p;
    gfx_vert_s *vert2_p;
    packed_uv_s *uv1_p;
    packed_uv_s *uv2_p;
    packed_colour4_s *col1_p;
    packed_colour4_s *col2_p;
    int vi = 0;

    for (int i = 0; i < m_num_segments; i++) {
        vert1_p = m_gfx_mesh_p->get_vert(vi++, &uv1_p, &col1_p);
        vert2_p = m_gfx_mesh_p->get_vert(vi++, &uv2_p, &col2_p);

        sin_theta = sinf(angle);
        cos_theta = cosf(angle);

        vert1_p->x = sin_theta * m_inner_radius;
        vert1_p->y = m_inner_height;
        vert1_p->z = cos_theta * m_inner_radius;
        uv1_p->u = (short) (uvs[uvi & 3].u * 2048.0f);
        uv1_p->v = (short) (uvs[uvi & 3].v * 2048.0f);
        uvi++;

        vert2_p->x = sin_theta * m_outer_radius;
        vert2_p->y = m_outer_height;
        vert2_p->z = cos_theta * m_outer_radius;
        uv2_p->u = (short) (uvs[uvi & 3].u * 2048.0f);
        uv2_p->v = (short) (uvs[uvi & 3].v * 2048.0f);
        uvi++;

        col1_p->r = col2_p->r = r;
        col1_p->g = col2_p->g = g;
        col1_p->b = col2_p->b = b;
        vert1_p->w = vert2_p->w = 0.0f;
        angle += delta_angle;
    }
    m_gfx_mesh_p->copy_vert(vi++, 0);
    m_gfx_mesh_p->copy_vert(vi, 1);
}

/*
================
Shockwave::render
================
*/
void Shockwave::render()
{
    if (m_gfx_mesh_p) {
        add_to_display_list();
    }
}

/*
================
Shockwave::add_to_display_list

With flag 2 the ring distorts the picture behind it, and the distortion moves in a circle
================
*/
void Shockwave::add_to_display_list()
{
    if (!dbg_gfx_on_off) {
        return;
    }

    g_temp_mesh_cam_dist = get_pos().distance(camera_mgr.get_current_camera().get_pos());

    if (m_shockwave_flags & 2) {
        float a = app_timer.get_num_gameloops();

        a *= get_frametime() * 60.0f * 0.5f;
        light_data.info.predator.uv_offset[0] = cosf(a * geom3d::PI / 180.0f) * 3.0f;
        light_data.info.predator.uv_offset[1] = sinf(a * geom3d::PI / 180.0f) * 3.0f;

        global_light_matrix_p = &light_data;
        render_mgr.add_mesh_to_display_list(&m_gfx_mesh_p->m_mesh, 8, 1, 0x3F, get_alpha_platform(), 0);
        global_light_matrix_p = NULL;
    } else {
        render_mgr.add_mesh_to_display_list(&m_gfx_mesh_p->m_mesh, 2, 2, 0x3F, get_alpha_platform(), 0);
    }
}

/*
================
Shockwave::maintain

Lets the ring grow, stand and shrink, one frame on. Flag 4 keeps it standing, flag 8 shows it on every floor. 0 when it has no geometry
================
*/
lbool Shockwave::maintain()
{
    float ft;

    if (!m_gfx_mesh_p) {
        return 0;
    }
    if (!test_shockwave_flag(8)) {
        hide_if_not_on_current_floor();
    }
    m_rendered_centre = get_pos();
    m_rendered_radius = m_outer_radius < m_inner_radius ? m_inner_radius : m_outer_radius;
    m_rendered_radius = m_inner_height < m_rendered_radius ? m_rendered_radius : m_inner_height;
    m_rendered_radius = m_outer_height < m_rendered_radius ? m_rendered_radius : m_outer_height;

    ft = get_frametime();
    m_rotation += m_delta_rotation * ft;

    switch (m_state) {
    case SHOCK_GROW:
        m_inner_radius += m_inner_move_rate * ft;
        m_outer_radius += m_outer_move_rate * ft;
        m_inner_move_rate -= m_inner_move_decel * ft;
        m_outer_move_rate -= m_outer_move_decel * ft;
        if (m_inner_move_rate < 0.001f) {
            m_inner_move_rate = 0.0f;
        }
        if (m_outer_move_rate < 0.001f) {
            m_outer_move_rate = 0.0f;
        }
        m_inner_height += m_delta_in_height * ft;
        m_outer_height += m_delta_out_height * ft;
        m_inner_radius += m_delta_in_radius * ft;
        m_outer_radius += m_delta_out_radius * ft;
        if (m_grow_life <= 0) {
            m_grow_life = 0;
            m_state = SHOCK_STABLE;
            m_inner_radius = m_end_in_radius;
            m_outer_radius = m_end_out_radius;
        } else {
            m_grow_life -= (int) ft;
        }
        dec_life((int) ft);
        break;
    case SHOCK_STABLE:
        if (m_shockwave_flags & 4) {
            break;
        }
        if (m_stable_life <= 0) {
            if (m_shrink_life) {
                float one_over_shrink = 1.0f / m_shrink_life;

                m_state = SHOCK_SHRINK;
                m_delta_in_radius = -(m_end_in_radius - m_start_in_radius) * one_over_shrink;
                m_delta_out_radius = -(m_end_out_radius - m_start_out_radius) * one_over_shrink;
                m_delta_in_height = -(m_end_in_height - m_start_in_height) * one_over_shrink;
                m_delta_out_height = -(m_end_out_height - m_start_out_height) * one_over_shrink;
            }
        } else {
            m_stable_life -= (int) ft;
        }
        dec_life((int) ft);
        break;
    case SHOCK_SHRINK:
        if (m_life <= 0) {
            m_life = 0;
        } else {
            m_inner_height += m_delta_in_height * ft;
            m_outer_height += m_delta_out_height * ft;
            m_inner_radius += m_delta_in_radius * ft;
            m_outer_radius += m_delta_out_radius * ft;
            dec_life((int) ft);
        }
        break;
    }
    handle_fade_in_out();
    create_verts();
    m_gfx_mesh_p->update_dma();
    return 1;
}

/*
================
Shockwave::is_finished
================
*/
lbool Shockwave::is_finished()
{
    return m_life == 0;
}

/*
================
Shockwave::load_texture

Adds a picture to the four that the ring can have, and shows it. swap_in_texture takes its number
================
*/
void Shockwave::load_texture(char *filename_p, int mapping_mode)
{
    m_texture_id = texture_mgr.load_texture(filename_p, 0, false, NULL);
    m_mapping_mode = mapping_mode;
    m_texture_ids[m_num_textures++] = m_texture_id;
}

/*
================
Shockwave::swap_in_texture
================
*/
void Shockwave::swap_in_texture(int texture_index)
{
    if (texture_index < m_num_textures) {
        m_texture_id = m_texture_ids[texture_index];
        m_gfx_mesh_p->m_mesh.m_texture_page = m_texture_id;
    }
}
