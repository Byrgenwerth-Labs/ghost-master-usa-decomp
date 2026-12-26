// Ribbon.cpp -- ribbons that fly to a target on winding ways, as when the ghost master sends a power

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "Vector.h"
#include "Target.h"
#include "Matrix.h"
#include "CameraMgr.h"
#include "BaseCamera.h"
#include "CutSceneCamera.h"
#include "List.h"
#include "entity.h"
#include "geom3d.h"
#include "Ribbon.h"
#include "GFXSystem.h"
#include "LevelData.h"

Runtimeinfo RibbonEffect::m_classRibbonEffect = { "RibbonEffect", &GFXSystem::m_classGFXSystem };

/*
================
RibbonEffect::get_runtime_info
================
*/
Runtimeinfo *RibbonEffect::get_runtime_info() const
{
    return &m_classRibbonEffect;
}

/*
================
RibbonEffect::RibbonEffect
================
*/
RibbonEffect::RibbonEffect()
{
    m_ribbon_data_p = NULL;
    m_num_ribbons = m_num_segments_in_ribbon = 0;
    set_colour(255, 255, 255, 255);
    m_ribbon_flags = 0;
    m_up_vector.x = m_up_vector.z = 0.0f;
    m_up_vector.y = m_up_vector.w = 1.0f;
    set_width(2.0f);
    set_behaviour(RIBBON_B_DORMANT);
    set_message(GFX_MESSAGE_NULL);
}

/*
================
RibbonEffect::~RibbonEffect
================
*/
RibbonEffect::~RibbonEffect()
{
    Ribbon *r_p = m_ribbon_data_p;

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        release_geometry_memory(r_p->m_gfx_mesh_p);
    }
    if (m_ribbon_data_p) {
        dbg_free(m_ribbon_data_p);
    }
}

/*
================
RibbonEffect::init

Starts the effect without a target of its ribbons. The setters and set_target come behind it. It lives until all ribbons are there
================
*/
void RibbonEffect::init(Matrix &matrix, int num_ribbons, int num_segments_in_ribbon, Vec4 &target, int parent_handle)
{
    Entity::init("RibbonEffect", matrix);

    m_parent_handle = parent_handle;
    set_life(99999999);
    set_fade_in_life(0);
    set_fade_out_life(0);
    m_num_ribbons = num_ribbons;
    m_num_segments_in_ribbon = num_segments_in_ribbon;
    m_terminal_velocity = 1.875f;
    m_terminal_velocity_var = 0.2f;
    m_ribbon_data_p = (Ribbon *) dbg_malloc(0, num_ribbons * sizeof(Ribbon), 138, __FILE__, NULL);

    Ribbon *r_p = m_ribbon_data_p;

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        r_p->m_gfx_mesh_p = allocate_geometry_memory(m_num_segments_in_ribbon * 2 + 2, BLEND_MODE_ADD, 1);
        r_p->m_gfx_mesh_p->m_mesh.set_matrix_p(NULL);
        r_p->m_target.reset();
        r_p->m_flags = 0;
        r_p->m_counter0 = r_p->m_counter1 = 0.0f;
    }
}

/*
================
RibbonEffect::init
================
*/
void RibbonEffect::init(Vec3 &pos, int num_ribbons, int num_segments_in_ribbon, Vec4 &target, int parent_handle)
{
    Matrix matrix;

    matrix.do_glLoadIdentity();
    matrix.set_translation(pos);
    init(matrix, num_ribbons, num_segments_in_ribbon, target, parent_handle);
}

/*
================
RibbonEffect::create_verts

Every ribbon moves on by one segment: each pair of corners takes the place of the pair before it,
and the first pair lies where the ribbon's head is now, flat and across its way
================
*/
void RibbonEffect::create_verts()
{
    Ribbon *r_p = m_ribbon_data_p;

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        if (r_p->m_flags & RIBBON_GONE) {
            continue;
        }

        GfxMesh *gfx_mesh_p = r_p->m_gfx_mesh_p;
        gfx_vert_s *in_vert_p;
        gfx_vert_s *out_vert_p;
        packed_uv_s *in_uv_p;
        packed_uv_s *out_uv_p;
        packed_colour4_s *in_col_p;
        packed_colour4_s *out_col_p;

        for (int k = 0; k < gfx_mesh_p->m_num_verts - 2; k++) {
            in_vert_p = gfx_mesh_p->get_vert_drawing(k, &in_uv_p, &in_col_p);
            out_vert_p = gfx_mesh_p->get_vert(k + 2, &out_uv_p, &out_col_p);

            out_vert_p->x = in_vert_p->x;
            out_vert_p->y = in_vert_p->y;
            out_vert_p->z = in_vert_p->z;

            *out_col_p = *in_col_p;
        }

        Vec4 z = r_p->m_direction;
        Vec4 right = z.cross3(m_up_vector);

        right.normalize3();
        right *= m_width;

        Vec4 vert1 = r_p->m_position - right;
        Vec4 vert2 = r_p->m_position + right;
        gfx_vert_s *out_vert1_p;
        gfx_vert_s *out_vert2_p;
        packed_uv_s *out_uv1_p;
        packed_uv_s *out_uv2_p;
        packed_colour4_s *out_col1_p;
        packed_colour4_s *out_col2_p;

        out_vert1_p = gfx_mesh_p->get_vert(0, &out_uv1_p, &out_col1_p);
        out_vert2_p = gfx_mesh_p->get_vert(1, &out_uv2_p, &out_col2_p);

        ubyte r = (ubyte) m_colour.r;                     // our name
        ubyte g = (ubyte) m_colour.g;                     // our name
        ubyte b = (ubyte) m_colour.b;                     // our name

        out_vert1_p->x = vert1.x;
        out_vert1_p->y = vert1.y;
        out_vert1_p->z = vert1.z;

        out_vert2_p->x = vert2.x;
        out_vert2_p->y = vert2.y;
        out_vert2_p->z = vert2.z;

        out_col1_p->r = out_col2_p->r = r;
        out_col1_p->g = out_col2_p->g = g;
        out_col1_p->b = out_col2_p->b = b;

        gfx_mesh_p->update_dma();
    }
}

/*
================
RibbonEffect::render
================
*/
void RibbonEffect::render()
{
    if (!m_ribbon_data_p) {
        return;
    }
    add_to_display_list();
}

/*
================
RibbonEffect::add_to_display_list
================
*/
void RibbonEffect::add_to_display_list()
{
    if (!dbg_gfx_on_off) {
        return;
    }

    long force_flags = 2;
    Ribbon *r_p = m_ribbon_data_p;

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        if (r_p->m_flags & RIBBON_GONE) {
            continue;
        }
        g_temp_mesh_cam_dist = r_p->m_position.distance(camera_mgr.get_current_camera().get_pos());
        render_mgr.add_mesh_to_display_list(&r_p->m_gfx_mesh_p->m_mesh, force_flags, 2, 0x3F, get_alpha_platform(), 0);
    }
}

float sped = 1.5f;                                      // nothing uses it
float ts = 0.15f;                                       // how fast a ribbon turns to its target

// When a ribbon leaves the way to its target for a place beside it
float initial_split_time = 5.0f;
float split_min_time = 7.0f;
float split_max_time = 12.0f;
float min_split_angle = 12.0f;
float max_split_angle = 120.0f;
float min_split_dist = 200.0f;
float max_split_dist = 250.0f;
float split_reduction = 0.6f;

/*
================
RibbonEffect::behaviour_home_with_rnd

The ribbons leave in all directions and turn to their target. Now and then one is thrown off its course.
The first half of them splits once: such a ribbon flies to a place beside its way and ends there. Always returns 0
================
*/
lbool RibbonEffect::behaviour_home_with_rnd()
{
    if (!(m_ribbon_flags & GFX_STARTED)) {
        Vec3 entity_pos = get_pos();
        int splitter_count = m_num_ribbons >> 1;
        float splitter_timer = initial_split_time;
        float delta = 359.0f / m_num_ribbons * geom3d::PI / 180.0f;
        float theta = 0.0f;
        Ribbon *r_p = m_ribbon_data_p;

        for (int i = 0; i < m_num_ribbons; i++, r_p++) {
            if (r_p->m_flags & RIBBON_GONE) {
                continue;
            }
            if (r_p->m_target.get_type() == TARGET_NULL) {
                if (m_ribbon_flags & RIBBON_HAS_PATH) {
                    r_p->m_target.set(m_mini_findpath, 10.0f);
                } else {
                    r_p->m_target = m_target;
                }
            }

            Vec3 target = r_p->m_target.get_pos();
            GfxMesh *gfx_mesh_p = r_p->m_gfx_mesh_p;
            float v;
            float dv;

            r_p->m_position = entity_pos;
            r_p->m_direction = target - entity_pos;
            r_p->m_direction.normalize();
            r_p->m_heading = r_p->m_direction;

            r_p->m_direction.x = cosf(theta);
            r_p->m_direction.y = 0.0f;
            r_p->m_direction.z = sinf(theta);
            theta += delta;

            r_p->m_velocity = r_p->m_terminal_velocity = get_frandom_number(m_terminal_velocity - m_terminal_velocity_var,
                    m_terminal_velocity + m_terminal_velocity_var);
            r_p->m_acceleration = 0.1f;
            r_p->m_counter0 = get_frandom_number(2.0f, 9.0f);
            if (splitter_count) {
                splitter_count--;
                r_p->m_counter1 = splitter_timer;
                r_p->m_flags |= 1;
                splitter_timer += get_frandom_number(split_min_time, split_max_time);
            }

            v = 0.0f;
            dv = 1.0f / ((gfx_mesh_p->m_num_verts >> 1) - 2.0f);
            for (int j = 0; j < gfx_mesh_p->m_num_verts; j += 2) {
                gfx_vert_s *vert1_p;
                gfx_vert_s *vert2_p;
                packed_uv_s *uv1_p;
                packed_uv_s *uv2_p;
                packed_colour4_s *col1_p;
                packed_colour4_s *col2_p;

                vert1_p = gfx_mesh_p->get_vert(j, &uv1_p, &col1_p);
                vert2_p = gfx_mesh_p->get_vert(j + 1, &uv2_p, &col2_p);

                vert1_p->x = entity_pos.x;
                vert1_p->y = entity_pos.y;
                vert1_p->z = entity_pos.z;

                vert2_p->x = entity_pos.x;
                vert2_p->y = entity_pos.y;
                vert2_p->z = entity_pos.z;

                uv1_p->u = 0;
                uv2_p->u = 2048;
                uv1_p->v = uv2_p->v = (short) (v * 2048.0f);

                vert1_p = gfx_mesh_p->get_vert_drawing(j, &uv1_p, &col1_p);
                vert2_p = gfx_mesh_p->get_vert_drawing(j + 1, &uv2_p, &col2_p);

                vert1_p->x = entity_pos.x;
                vert1_p->y = entity_pos.y;
                vert1_p->z = entity_pos.z;

                vert2_p->x = entity_pos.x;
                vert2_p->y = entity_pos.y;
                vert2_p->z = entity_pos.z;

                uv1_p->u = 0;
                uv2_p->u = 2048;
                uv1_p->v = uv2_p->v = (short) (v * 2048.0f);

                vert1_p->w = vert2_p->w = 0.0f;
                v += dv;
            }
            gfx_mesh_p->update_dma();
        }
        set_blend_mode(BLEND_MODE_ADD);
        m_ribbon_flags |= GFX_STARTED;
    }

    int num_updated = 0;
    float ft = get_frametime();
    Ribbon *r_p = m_ribbon_data_p;

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        if (r_p->m_flags & RIBBON_GONE) {
            continue;
        }
        num_updated++;

        r_p->m_position += r_p->m_direction * r_p->m_velocity;
        if (r_p->m_target.get_type() == TARGET_ACTOR_LIMB || r_p->m_target.get_type() == TARGET_ACTOR) {
            if (!r_p->m_target.get_actor()) {
                r_p->m_flags |= RIBBON_GONE;
                continue;
            }
        }

        r_p->m_heading = r_p->m_target.get_pos() - r_p->m_position;
        r_p->m_heading.normalize();

        float dot = r_p->m_heading.dot(r_p->m_direction);    // our name. Negative: it flies away from its target

        if (dot < 0.0f) {
            r_p->m_velocity -= r_p->m_acceleration * ft;
            if (r_p->m_velocity < 0.0f) {
                r_p->m_velocity = 0.0f;
            }
        } else {
            r_p->m_velocity += r_p->m_acceleration * ft;
            if (r_p->m_velocity > r_p->m_terminal_velocity) {
                r_p->m_velocity = r_p->m_terminal_velocity;
            }
        }

        float dist = r_p->m_position.distance(r_p->m_target.get_pos());    // our name
        Vec4 h;

        if (dist < 30.0f) {
            h = r_p->m_heading * (ts * ((30.0f - dist) / 30.0f * 2.0f + 1.0f));
        } else {
            h = r_p->m_heading * ts;
        }
        r_p->m_direction += h * ft;
        r_p->m_direction.normalize();

        Vec4 delta = r_p->m_direction * r_p->m_velocity;

        r_p->m_position += delta * ft;
        r_p->m_counter0 -= ft;
        if (r_p->m_counter0 < 0.0f) {
            r_p->m_counter0 = 0.0f;
        }
        if (r_p->m_counter0 == 0.0f) {
            r_p->m_direction = r_p->m_direction.rotated(get_frandom_number(-80.0f, 80.0f), geom3d::up);
            r_p->m_counter0 = get_frandom_number(12.0f, 27.0f);
        }
        if ((r_p->m_flags & 1) && r_p->m_counter1 != 0.0f) {
            r_p->m_counter1 -= ft;
            if (r_p->m_counter1 < 0.0f) {
                r_p->m_counter1 = 0.0f;
            }
            if (r_p->m_counter1 == 0.0f) {
                float a = get_frandom_number(-max_split_angle, max_split_angle);

                if (a < 0.0f) {
                    if (a > -min_split_angle) {
                        a -= min_split_angle;
                    }
                } else {
                    if (a < min_split_angle) {
                        a += min_split_angle;
                    }
                }

                Vec3 new_target = r_p->m_heading.rotated(a, geom3d::up);

                new_target *= get_frandom_number(min_split_dist, max_split_dist);
                new_target += r_p->m_position;
                r_p->set_target(new_target, 16.0f);
                r_p->m_terminal_velocity *= split_reduction;
            }
        }
        if (r_p->m_position.distance(r_p->m_target.get_pos()) < r_p->m_target.get_radius()) {
            if (!(r_p->m_flags & 1)) {
                if (r_p->m_target.get_type() == TARGET_MINI_FINDPATH) {
                    int fp_index = r_p->m_target.get_misc();

                    fp_index++;
                    if (fp_index >= r_p->m_target.get_mini_fp_p()->get_num_positions()) {
                        r_p->m_target = m_target;
                    } else {
                        r_p->m_target.set_misc(fp_index);
                    }
                } else {
                    if (!(m_ribbon_flags & RIBBON_MESSAGE_SENT)) {
                        if (get_message() != GFX_MESSAGE_NULL) {
                            send_message(get_message(), &r_p->m_target);
                        }
                        m_ribbon_flags |= RIBBON_MESSAGE_SENT;
                        m_ribbon_flags &= ~RIBBON_HAS_PATH;
                    }
                    r_p->m_flags |= RIBBON_GONE;
                }
            } else {
                r_p->m_flags |= RIBBON_GONE;
            }
        }
    }
    if (num_updated == 0) {
        set_life(0);
    }
    return 0;
}

/*
================
RibbonEffect::maintain

Moves the ribbons one frame on. With a path to follow, searches it again when the target has gone to another room.
0 when nothing is left to draw
================
*/
lbool RibbonEffect::maintain()
{
    if (m_ribbon_flags & RIBBON_HAS_PATH) {
        Actor *target_actor_p = m_target.get_actor();

        if (target_actor_p) {
            int d_floor = target_actor_p->get_floor();
            int d_room = target_actor_p->get_room();
            Vec3 d_pos = target_actor_p->get_pos();

            if (d_floor != m_mini_findpath.get_dest_floor() || m_mini_findpath.get_dest_room() != d_room) {
                int max = -1;
                Ribbon *r_p = m_ribbon_data_p;
                int cnt = 0;

                for (int i = 0; i < m_num_ribbons; i++, r_p++) {
                    if (r_p->m_target.get_type() == TARGET_MINI_FINDPATH) {
                        int fp_index = r_p->m_target.get_misc();    // our name

                        if (fp_index > max) {
                            max = fp_index;
                        }
                        r_p->m_target.set_misc(0);
                        cnt++;
                    }
                }
                if (cnt) {
                    a_node_s &node = m_mini_findpath.get_position_node(max);    // our name
                    Vec3 new_source_pos = node.entry_point;

                    m_mini_findpath.search(new_source_pos, d_pos, node.floor, node.room, d_floor, d_room);
                }
            }
        }
        m_mini_findpath.maintain();
    }

    Ribbon *r_p = m_ribbon_data_p;
    Vec3 pos(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        pos += r_p->m_position;
    }
    m_rendered_centre = pos / m_num_ribbons;
    m_rendered_radius = 1000.0f;

    float ft = get_frametime();

    if (get_life() != 99999999) {
        dec_life((int) ft);
    }
    if (!m_ribbon_data_p) {
        return 0;
    }
    if (is_finished()) {
        return 0;
    }
    switch (m_behaviour) {
    case RIBBON_B_DORMANT:
        break;
    case RIBBON_B_HOME_IN_WITH_RND:
        behaviour_home_with_rnd();
        break;
    }
    handle_fade_in_out();
    create_verts();
    return 1;
}

/*
================
RibbonEffect::is_finished
================
*/
lbool RibbonEffect::is_finished()
{
    return m_life == 0;
}

/*
================
RibbonEffect::load_texture
================
*/
void RibbonEffect::load_texture(char *filename_p)
{
    int tex_id = texture_mgr.load_texture(filename_p, 0, false, NULL);
    Ribbon *r_p = m_ribbon_data_p;

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        GfxMesh *gfx_mesh_p = r_p->m_gfx_mesh_p;

        gfx_mesh_p->m_texture_id = gfx_mesh_p->m_mesh.m_texture_page = tex_id;
    }
}

/*
================
RibbonEffect::set_blend_mode
================
*/
void RibbonEffect::set_blend_mode(int mode)
{
    if (!m_ribbon_data_p) {
        return;
    }

    Ribbon *r_p = m_ribbon_data_p;

    for (int i = 0; i < m_num_ribbons; i++, r_p++) {
        GfxMesh *gfx_mesh_p = r_p->m_gfx_mesh_p;

        gfx_mesh_p->m_blend_mode = mode;
        gfx_mesh_p->m_mesh.m_flags &= ~BLEND_MODE_MASK;
        gfx_mesh_p->m_mesh.m_flags |= mode;
    }
}

/*
================
RibbonEffect::set_target
================
*/
void RibbonEffect::set_target(Vec3 &pos, float radius)
{
    m_target.set((Vec4 &) pos, radius);
}

/*
================
RibbonEffect::set_target
================
*/
void RibbonEffect::set_target(Actor &actor, int joint_index, float radius)
{
    m_target.set(&actor, joint_index, radius);
}

/*
================
RibbonEffect::display_debug_info
================
*/
int RibbonEffect::display_debug_info()
{
    Entity::display_debug_info();
    dbg_printf("%d Ribbons\n", m_num_ribbons);
    return 0;
}

/*
================
RibbonEffect::start_mini_findpath

Searches a path from the ghost to a target in another room, for the ribbons to fly along. Always returns 0
================
*/
lbool RibbonEffect::start_mini_findpath()
{
    Actor *ghost_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    Actor *target_actor_p = m_target.get_actor();
    int s_floor = ghost_p->get_floor();
    int s_room = ghost_p->get_room();
    int d_floor = target_actor_p->get_floor();
    int d_room = target_actor_p->get_room();

    if (s_floor != d_floor || s_room != d_room) {
        m_mini_findpath.set_offset(0.0f, 30.0f, 0.0f);

        Vec3 source_pos = ghost_p->get_pos();
        Vec3 dest_pos = target_actor_p->get_pos();

        if (!m_mini_findpath.search(source_pos, dest_pos, s_floor, s_room, d_floor, d_room)) {
            printf("Room Could Not Be Reached!\n");
        } else {
            m_ribbon_flags |= RIBBON_HAS_PATH;
        }
    }
    return 0;
}

/*
================
Ribbon::set_target
================
*/
void Ribbon::set_target(Vec3 &pos, float radius)
{
    m_target.set((Vec4 &) pos, radius);
}

