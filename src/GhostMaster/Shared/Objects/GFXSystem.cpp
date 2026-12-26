// GFXSystem.cpp -- the base of all effects: their geometry, how long they live and how they fade

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "GFXSystem.h"
#include "Vector.h"
#include "entity.h"
#include "CameraMgr.h"
#include "vif1.h"
#include "MeshDma.h"
#include "List.h"
#include "MiniFindpath.h"

Runtimeinfo GFXSystem::m_classGFXSystem = { "GFXSystem", &Entity::m_classEntity };

/*
================
GFXSystem::get_runtime_info
================
*/
Runtimeinfo *GFXSystem::get_runtime_info() const
{
    return &m_classGFXSystem;
}

/*
================
allocate_gfx_memory
================
*/
void *allocate_gfx_memory(size_t size)
{
    return dbg_malloc(0, size, 79, __FILE__, NULL);
}

/*
================
free_gfx_memory
================
*/
void free_gfx_memory(void *mem_p)
{
    dbg_free(mem_p);
}

/*
================
GFXSystem::allocate_geometry_memory

A strip of triangles for an effect, with the packets that draw it. create_verts of the effect fills it
================
*/
GfxMesh *GFXSystem::allocate_geometry_memory(int num_verts, int blend_mode, lbool textured)
{
    GfxMesh *gfx_mesh_p;

    gfx_mesh_p = (GfxMesh *) dbg_malloc(0, sizeof(GfxMesh), 116, __FILE__, "GfxMesh");
    gfx_mesh_p->m_vert_offsets_p = gfx_mesh_p->m_copy_vert_offsets_p = NULL;
    gfx_mesh_p->m_current_dma_buffer = 0;
    gfx_mesh_p->m_num_copy_verts = 0;
    gfx_mesh_p->m_dma_buffers[0] = gfx_mesh_p->m_dma_buffers[1] = NULL;
    gfx_mesh_p->m_num_tris = num_verts - 2;
    gfx_mesh_p->m_num_verts = num_verts;
    gfx_mesh_p->m_texture_id = 0;
    gfx_mesh_p->m_blend_mode = blend_mode;
    memset(&gfx_mesh_p->m_mesh, 0, sizeof(TriMesh));
    if (!gfx_mesh_p) {                                    // BUG: too late, everything above has written through it
        gfx_mesh_p = m_gfx_mesh_p;
    }
    create_dma_chain(gfx_mesh_p, textured);
    return gfx_mesh_p;
}

/*
================
GFXSystem::release_geometry_memory
================
*/
void GFXSystem::release_geometry_memory(GfxMesh *gfx_mesh_p)
{
    if (!gfx_mesh_p) {
        return;
    }
    if (gfx_mesh_p->m_dma_buffers[0]) {
        dbg_free(gfx_mesh_p->m_dma_buffers[0]);
    }
    if (gfx_mesh_p->m_copy_vert_offsets_p) {
        dbg_free(gfx_mesh_p->m_copy_vert_offsets_p);
    }
    if (gfx_mesh_p->m_vert_offsets_p) {
        dbg_free(gfx_mesh_p->m_vert_offsets_p);
    }
    dbg_free(gfx_mesh_p);
}

/*
================
GFXSystem::set_blend_mode

execute sets the mode when there is no geometry yet
================
*/
void GFXSystem::set_blend_mode(ulong mode)
{
    m_pending_blend_mode = mode;
    if (m_gfx_mesh_p) {
        m_gfx_mesh_p->m_blend_mode = mode;
        m_gfx_mesh_p->m_mesh.m_flags &= ~BLEND_MODE_MASK;
        m_gfx_mesh_p->m_mesh.m_flags |= mode;
    }
}

/*
================
GFXSystem::send_message

To the power that made this effect
================
*/
void GFXSystem::send_message(gfx_message_e message_type, void *params_p)
{
    GhostPower *power_p = (GhostPower *) object_mgr.get_object_ptr(m_parent_power_handle);    // our name

    if (power_p) {
        power_p->set_message(m_power_child_index, message_type, params_p);
    }
}

/*
================
GFXSystem::GFXSystem
================
*/
GFXSystem::GFXSystem()
{
    m_gfx_init_data.m_max_render_distance = 1500.0f;
    m_gfx_init_data.m_fade_boundary = 800.0f;
    m_gfx_init_data.m_time_multiplier = 1.0f;
    m_fade_alpha = 0.0f;
    m_gfx_trail_system_p = NULL;
    m_gfx_death_system_p = NULL;
    set_alpha(1.0f);
    set_life(99999999);
    set_fade_in_life(0);
    set_fade_out_life(0);
    m_gfx_mesh_p = NULL;
    m_pending_blend_mode = BLEND_MODE_ADD;
    m_render_count = 0;
}

/*
================
GFXSystem::~GFXSystem
================
*/
GFXSystem::~GFXSystem()
{
}

/*
================
GFXSystem::get_rand_plus_minus

A place around base, by up to rx, ry and rz on both sides. The next call overwrites it
================
*/
Vec3 &GFXSystem::get_rand_plus_minus(Vec3 &base, float rx, float ry, float rz)
{
    static Vec3 pos;
    Vec3 delta(get_frandom_number(-rx, rx), get_frandom_number(-ry, ry), get_frandom_number(-rz, rz));

    pos = base + delta;
    return pos;
}

/*
================
GFXSystem::hide_if_not_on_current_floor

0 when it is hidden
================
*/
lbool GFXSystem::hide_if_not_on_current_floor()
{
    if (get_floor_from_ypos(get_pos().y) != current_floor) {
        set_flag(ENT_FLAG_ENT_HIDDEN);
        return 0;
    } else {
        clear_flag(ENT_FLAG_ENT_HIDDEN);
        return 1;
    }
}

/*
================
GFXSystem::execute

The time of an effect is taken under its own name
================
*/
void GFXSystem::execute()
{
    if (m_pending_blend_mode && m_gfx_mesh_p) {
        set_blend_mode(m_pending_blend_mode);
        m_pending_blend_mode = 0;
    }

    {
        char name[256];

        sprintf(name, "GFX execute(%s)", get_name());
        profiler.start_profile(name);
    }

    if (!set_fade_alpha()) {
        return;
    }
    create();
    maintain();
    if (is_finished()) {
        object_mgr.remove_object(get_handle(), __FILE__, 433, 0);
    }
}

/*
================
GFXSystem::handle_fade_in_out
================
*/
void GFXSystem::handle_fade_in_out()
{
    m_fade_dir = 0;
    if (m_fade_in_life) {
        float l = (float) (m_life_max - get_life());

        if (l < m_fade_in_life) {
            set_alpha(l / m_fade_in_life);
            m_fade_dir = 1;
        }
    }
    if (m_fade_out_life) {
        if (m_life < m_fade_out_life) {
            set_alpha((float) m_life / (float) m_fade_out_life);
            m_fade_dir = -1;
        }
    }
}

/*
================
GFXSystem::set_fade_alpha

Fades the effect with its distance from the camera. 0 when it is too far away to be drawn
================
*/
lbool GFXSystem::set_fade_alpha()
{
    Vec4 cam_pos = camera_mgr.get_current_camera().get_pos();
    float inner_boundary;

    m_fade_alpha = 0.0f;
    inner_boundary = m_gfx_init_data.m_max_render_distance - m_gfx_init_data.m_fade_boundary;
    m_distance_from_camera = get_pos().distance(cam_pos);
    if (m_distance_from_camera > m_gfx_init_data.m_max_render_distance) {
        return 0;
    }
    if (m_distance_from_camera > inner_boundary) {
        m_fade_alpha = 1.0f - (m_distance_from_camera - inner_boundary) / m_gfx_init_data.m_fade_boundary;
    } else {
        m_fade_alpha = 1.0f;
    }
    return 1;
}

/*
================
GFXSystem::write_data_chunk
================
*/
lbool GFXSystem::write_data_chunk(int file_handle)
{
    ulong chunk_type = 0x10000;

    file_mgr.write_file(file_handle, &chunk_type, sizeof(chunk_type));
    file_mgr.write_file(file_handle, &m_gfx_init_data, sizeof(m_gfx_init_data));
    return 1;
}

/*
================
GFXSystem::read_data_chunk
================
*/
lbool GFXSystem::read_data_chunk(int file_handle)
{
    ulong chunk_type;

    file_mgr.read_file(file_handle, &chunk_type, sizeof(chunk_type));
    if (chunk_type != 0x10000) {
        printf("Read CHUNK ID (0x%x), expecting GFX ID (0x%x)!\n", chunk_type, 0x10000);
        return 0;
    }
    file_mgr.read_file(file_handle, &m_gfx_init_data, sizeof(m_gfx_init_data));
    return 1;
}

/*
================
GfxMesh::copy_vert
================
*/
void GfxMesh::copy_vert(int dest_vert, int source_vert)
{
    packed_uv_s *s_uv_p;
    packed_uv_s *d_uv_p;
    packed_colour4_s *s_col_p;
    packed_colour4_s *d_col_p;
    gfx_vert_s *s_vert_p = get_vert(source_vert, &s_uv_p, &s_col_p);
    gfx_vert_s *d_vert_p = get_vert(dest_vert, &d_uv_p, &d_col_p);

    *d_vert_p = *s_vert_p;
    *d_uv_p = *s_uv_p;
    *d_col_p = *s_col_p;
}

static long default_prim[2] = { 12, 28 };               // a textured strip of triangles has bit 4
static long trans_prim[2] = { 76, 92 };                 // the same, transparent

/*
================
GfxMesh::get_vert

A corner in the packet that isn't drawn now
================
*/
gfx_vert_s *GfxMesh::get_vert(int vert_index, packed_uv_s **uv_pp, packed_colour4_s **colour_pp)
{
    ulong *buffer_p = m_dma_buffers[m_current_dma_buffer];

    *uv_pp = (packed_uv_s *) &buffer_p[m_vert_offsets_p[vert_index].uv];
    *colour_pp = (packed_colour4_s *) &buffer_p[m_vert_offsets_p[vert_index].col];
    return (gfx_vert_s *) &buffer_p[m_vert_offsets_p[vert_index].vert];
}

/*
================
GfxMesh::get_copy_vert

A corner at the beginning of a piece, and in source_index which corner it repeats
================
*/
gfx_vert_s *GfxMesh::get_copy_vert(int vert_index, packed_uv_s **uv_pp, packed_colour4_s **colour_pp, ulong &source_index)
{
    ulong *buffer_p = m_dma_buffers[m_current_dma_buffer];

    source_index = m_copy_vert_offsets_p[vert_index].vert >> 16;
    *uv_pp = (packed_uv_s *) &buffer_p[m_copy_vert_offsets_p[vert_index].uv];
    *colour_pp = (packed_colour4_s *) &buffer_p[m_copy_vert_offsets_p[vert_index].col];
    return (gfx_vert_s *) &buffer_p[m_copy_vert_offsets_p[vert_index].vert & 0xFFFF];
}

/*
================
GfxMesh::get_vert_drawing

The same corner in the other packet, as it was one frame before
================
*/
gfx_vert_s *GfxMesh::get_vert_drawing(int vert_index, packed_uv_s **uv_pp, packed_colour4_s **colour_pp)
{
    ulong *buffer_p = m_dma_buffers[m_current_dma_buffer ^ 1];

    *uv_pp = (packed_uv_s *) &buffer_p[m_vert_offsets_p[vert_index].uv];
    *colour_pp = (packed_colour4_s *) &buffer_p[m_vert_offsets_p[vert_index].col];
    return (gfx_vert_s *) &buffer_p[m_vert_offsets_p[vert_index].vert];
}

/*
================
GfxMesh::update_dma

The packet is ready: copies the corners that stand in it twice, has it drawn, and changes to the other
================
*/
void GfxMesh::update_dma()
{
    ulong *mesh_dma_p = m_dma_buffers[m_current_dma_buffer];

    if (m_copy_vert_offsets_p) {
        gfx_vert_s *d_vert_p;
        gfx_vert_s *s_vert_p;
        packed_uv_s *d_uv_p;
        packed_uv_s *s_uv_p;
        packed_colour4_s *d_col_p;
        packed_colour4_s *s_col_p;
        ulong source_index;

        for (int i = 0; i < m_num_copy_verts; i++) {
            d_vert_p = get_copy_vert(i, &d_uv_p, &d_col_p, source_index);
            s_vert_p = get_vert(source_index, &s_uv_p, &s_col_p);

            *d_vert_p = *s_vert_p;
            *d_uv_p = *s_uv_p;
            *d_col_p = *s_col_p;
        }
    }
    m_mesh.m_data_p = mesh_dma_p;
    m_current_dma_buffer ^= 1;
    FlushCache(0);
}
