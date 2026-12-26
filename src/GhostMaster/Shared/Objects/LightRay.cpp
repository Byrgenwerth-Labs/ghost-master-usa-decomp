// LightRay.cpp -- rays of light around a place: a ghost on its way, the place where it goes, and one that grows

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "entity.h"
#include "geom3d.h"
#include "LevelData.h"
#include "Matrix.h"
#include "CameraMgr.h"
#include "BaseCamera.h"
#include "Vector.h"
#include "List.h"
#include "LightRay.h"
#include "GFXSystem.h"
#include "logging.h"

Runtimeinfo LightRay::m_classLightRay = { "LightRay", &GFXSystem::m_classGFXSystem };

/*
================
LightRay::get_runtime_info
================
*/
Runtimeinfo *LightRay::get_runtime_info() const
{
    return &m_classLightRay;
}

/*
================
LightRay::LightRay
================
*/
LightRay::LightRay()
{
    m_state = LIGHTRAY_ERROR;
    m_lightray_flags = 0;
    set_colour_inner(32, 32, 200, 255);
    set_colour_outer(0, 0, 0, 255);
    m_up_vector.x = m_up_vector.z = 0.0f;
    m_up_vector.y = m_up_vector.w = 1.0f;
    set_behaviour(LIGHTRAY_B_DORMANT);
}

/*
================
LightRay::~LightRay
================
*/
LightRay::~LightRay()
{
    if (m_anim_data_p) {
        dbg_free(m_anim_data_p);
    }
    release_geometry_memory(m_gfx_mesh_p);
}

/*
================
LightRay::init

Starts the effect. It lives for 700 frames, or as long as its behaviour says
================
*/
void LightRay::init(Matrix &matrix, int num_rays, lightray_behaviour_e behaviour)
{
    Entity::init("LightRay", matrix);

    Vec4 entity_pos = get_pos();                        // nothing reads it

    set_life(700);
    set_width_inner(1.0f);
    set_width_outer(16.0f);
    set_width_outer_max(96.0f);
    m_num_rays = num_rays;
    m_gfx_mesh_p = allocate_geometry_memory(num_rays * 4, BLEND_MODE_ADD, 0);
    set_behaviour(behaviour);
    maintain();
}

/*
================
LightRay::init
================
*/
void LightRay::init(Vec3 &pos, int num_rays, lightray_behaviour_e behaviour)
{
    Matrix matrix;

    matrix.do_glLoadIdentity();
    matrix.set_translation(pos);
    init(matrix, num_rays, behaviour);
}

/*
================
LightRay::render
================
*/
void LightRay::render()
{
    if (m_gfx_mesh_p) {
        add_to_display_list();
    }
}

/*
================
LightRay::add_to_display_list
================
*/
void LightRay::add_to_display_list()
{
    if (!dbg_gfx_on_off) {
        return;
    }

    g_temp_mesh_cam_dist = get_pos().distance(camera_mgr.get_current_camera().get_pos());
    render_mgr.add_mesh_to_display_list(&m_gfx_mesh_p->m_mesh, 2, 2, 0x3F, get_alpha_platform(), 0);
}

/*
================
LightRay::behaviour_ghost_move_init

Rays in all directions, each with a turn of its own. They stay until somebody removes the effect
================
*/
void LightRay::behaviour_ghost_move_init()
{
    set_life(99999999);
    for (int i = 0; i < m_num_rays; i++) {
        m_anim_data_p[i].angles.x = get_frandom_number(0.0f, 359.0f);
        m_anim_data_p[i].angles.y = get_frandom_number(0.0f, 359.0f);
        m_anim_data_p[i].angles.z = get_frandom_number(0.0f, 359.0f);
        m_anim_data_p[i].delta_angles.x = get_frandom_number(0.1f, 3.0f);
        m_anim_data_p[i].delta_angles.y = get_frandom_number(0.1f, 3.0f);
        m_anim_data_p[i].delta_angles.z = get_frandom_number(0.1f, 3.0f);
        m_anim_data_p[i].inner_radius = 0.0f;
        m_anim_data_p[i].outer_radius = get_frandom_number(m_anim_data_p[i].inner_radius + 20.0f, 40.0f);
    }
    float_vars[0] = 0.0f;
}

/*
================
LightRay::behaviour_ghost_move

Turns the rays. Their blue comes and goes, float_vars[0] is the angle of that wave. Returns 0
================
*/
lbool LightRay::behaviour_ghost_move(float frames)
{
    Vec4 pos = get_pos();                               // nothing reads it

    for (int i = 0; i < m_num_rays; i++) {
        m_anim_data_p[i].angles += m_anim_data_p[i].delta_angles;
    }
    set_colour_inner(32, 32,
            (ulong) (cosf(float_vars[0] * geom3d::PI / 180.0f) * 126.0f + 128.0f), 255);
    float_vars[0] += 2.0f;
    return 0;
}

/*
================
LightRay::behaviour_ghost_move_marker_init

The same rays in green: a ghost can go there
================
*/
void LightRay::behaviour_ghost_move_marker_init()
{
    behaviour_ghost_move_init();
    set_colour_inner(32, 200, 32, 255);
}

/*
================
LightRay::behaviour_ghost_move_marker

Turns the rays. Returns 0
================
*/
lbool LightRay::behaviour_ghost_move_marker(float frames)
{
    Vec4 pos = get_pos();                               // nothing reads it

    for (int i = 0; i < m_num_rays; i++) {
        m_anim_data_p[i].angles += m_anim_data_p[i].delta_angles;
    }
    return 0;
}

/*
================
LightRay::behaviour_orbit_increase_size_init

float_vars[0] is the life that is left when the rays begin to get thinner
================
*/
void LightRay::behaviour_orbit_increase_size_init()
{
    for (int i = 0; i < m_num_rays; i++) {
        m_anim_data_p[i].angles.x = get_frandom_number(0.0f, 359.0f);
        m_anim_data_p[i].angles.y = get_frandom_number(0.0f, 359.0f);
        m_anim_data_p[i].angles.z = get_frandom_number(0.0f, 359.0f);
        m_anim_data_p[i].delta_angles.x = get_frandom_number(0.1f, 3.0f);
        m_anim_data_p[i].delta_angles.y = get_frandom_number(0.1f, 3.0f);
        m_anim_data_p[i].delta_angles.z = get_frandom_number(0.1f, 3.0f);
        m_anim_data_p[i].inner_radius = 0.0f;
        m_anim_data_p[i].outer_radius = get_frandom_number(m_anim_data_p[i].inner_radius + 20.0f, 40.0f);
    }
    float_vars[0] = 150.0f;
}

/*
================
LightRay::behaviour_orbit_increase_size

Turns the rays. They get wider at first, and thinner towards the end of their life. All effects of this kind share one wave of blue. Returns 0
================
*/
lbool LightRay::behaviour_orbit_increase_size(float frames)
{
    static float a = 0.0f;
    Vec4 pos = get_pos();                               // nothing reads it

    for (int i = 0; i < m_num_rays; i++) {
        m_anim_data_p[i].angles += m_anim_data_p[i].delta_angles;
    }
    set_colour_inner(32, 32,
            (ulong) (cosf(a * geom3d::PI / 180.0f) * 126.0f + 128.0f), 255);
    a += 2.0f;
    if (float_vars[0] < m_life) {
        m_out_width += 0.5f;
        if (m_out_width > m_out_width_max) {
            m_out_width = m_out_width_max;
        }
    } else {
        m_out_width -= 1.0f;
        if (m_out_width < 1.0f) {
            m_out_width = 1.0f;
        }
    }
    return 0;
}

/*
================
LightRay::maintain

Turns the rays one frame on, as the behaviour says. The first call only starts the behaviour. 0 when there is no geometry
================
*/
lbool LightRay::maintain()
{
    if (get_life() != 99999999) {
        dec_life((int) get_frametime());
    }
    if (!m_gfx_mesh_p) {
        return 0;
    }
    m_rendered_centre = get_pos();
    m_rendered_radius = 1000.0f;
    hide_if_not_on_current_floor();
    if (!(m_lightray_flags & GFX_STARTED)) {
        m_anim_data_p = (lightray_anim_s *) dbg_malloc(0, m_num_rays * sizeof(lightray_anim_s), 536, __FILE__, NULL);
        switch (m_behaviour) {
        default:
            SHUT_DOWN("Code Me!", 542);
            break;
        case LIGHTRAY_B_DORMANT:
            behaviour_ghost_move_init();
            break;
        case LIGHTRAY_B_GHOST_MOVE:
            behaviour_ghost_move_init();
            break;
        case LIGHTRAY_B_GHOST_MOVE_MARKER:
            behaviour_ghost_move_marker_init();
            break;
        case LIGHTRAY_B_ORBIT_INC:
            behaviour_orbit_increase_size_init();
            break;
        }
        m_lightray_flags |= GFX_STARTED;
        return 1;
    }
    switch (m_behaviour) {
    default:
        SHUT_DOWN("Code Me!", 570);
        break;
    case LIGHTRAY_B_DORMANT:
        break;
    case LIGHTRAY_B_GHOST_MOVE:
        behaviour_ghost_move(get_frametime());
        break;
    case LIGHTRAY_B_GHOST_MOVE_MARKER:
        behaviour_ghost_move_marker(get_frametime());
        break;
    case LIGHTRAY_B_ORBIT_INC:
        behaviour_orbit_increase_size(get_frametime());
        break;
    }
    handle_fade_in_out();
    create_verts();
    m_gfx_mesh_p->update_dma();
    return 1;
}

/*
================
LightRay::is_finished
================
*/
lbool LightRay::is_finished()
{
    return m_life == 0;
}

/*
================
LightRay::display_debug_info
================
*/
int LightRay::display_debug_info()
{
    Entity::display_debug_info();
    return 0;
}
