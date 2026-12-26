// BaseBody.cpp -- bodies made of limbs: loading, turning and animating them, and the limbs that fly off

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "Vector.h"
#include "entity.h"
#include "AppTimer.h"
#include "Object.h"
#include "List.h"
#include "BaseBody.h"
#include "ResourceMgr.h"
#include "Quat.h"
#include "bodyanim.h"
#include "logging.h"

u_int last_vif = 0xffffff;
long weight_table_index = 0;
static long int_weight_table_index = 0;
bool int_skinning = false;
bool bum = false;
Runtimeinfo BaseBody::m_classBaseBody = { "BaseBody", &Entity::m_classEntity };

BodyResourceSet body_resources;

weight_table_t weight_tables[1024];

/*
================
BaseBody::get_runtime_info
================
*/
Runtimeinfo *BaseBody::get_runtime_info() const
{
    return &m_classBaseBody;
}

Runtimeinfo BaseGibLimb::m_classBaseGibLimb = { "BaseGibLimb", &Entity::m_classEntity };

/*
================
BaseGibLimb::get_runtime_info
================
*/
Runtimeinfo *BaseGibLimb::get_runtime_info() const
{
    return &m_classBaseGibLimb;
}

/*
================
reset_skinning
================
*/
void reset_skinning()
{
    weight_table_index = 0;
    int_weight_table_index = 0;
}

/*
================
is_skinning_finished
================
*/
bool is_skinning_finished()
{
    if (int_weight_table_index != weight_table_index) {
        return false;
    }
    return true;
}

/*
================
BaseBody::BaseBody
================
*/
BaseBody::BaseBody()
{
    m_orientation_angle = 0.0f;
    m_body_velocity.x = m_body_velocity.y = m_body_velocity.z = 0.0f;
    m_render_skeleton = false;
    m_render_body = true;
    m_blend_style = NO_BLEND;
    m_animating = 0;
    m_flash_count = 0;
    m_shadow_p = NULL;
    m_flags = 0;
    m_trans_ratio = 1.0f;
    m_attached_to_body_handle = NULL_OBJ_HANDLE;
    m_attached_to_limb = 0;
    m_fade = 255.0f;
    m_fade_min = 0.0f;
    m_fade_max = 1.0f;
    m_fade_step = 0.0f;
    m_display_ambience = m_ambience = 32;
    m_pivot_point.x = m_pivot_point.y = m_pivot_point.z = 0.0f;
    m_pivot_point.w = 1.0f;
    m_last_anim_finished = 0;
    m_target_intensity = m_intensity = 1.0f;
    m_resource_p = NULL;
    m_bar_drawing = 0;
}

/*
================
BaseBody::~BaseBody

The file or the copy of it: only the file itself is a resource
================
*/
BaseBody::~BaseBody()
{
    Resource *resource_p;

    if (m_shadow_p) {
        kill_shadow();
        m_shadow_p = NULL;
    }
    free_shapes();
    dbg_free(m_mem_p);
    resource_p = body_resources.resource_exists(m_resource_p);
    if (!resource_p) {
        dbg_free(m_resource_p);
    } else {
        resource_p->free();
    }
    m_resource_p = NULL;
}

/*
================
BaseBody::execute

A body that hangs on another one, such as a weapon in a hand, goes where that one's limb is
================
*/
void BaseBody::execute()
{
    BaseBody *attach_body_p = (BaseBody *) object_mgr.get_object_ptr(get_attached_to_handle());    // our name

    if (attach_body_p) {
        m_matrix = attach_body_p->m_skeleton_matrix_p[attached_to()];
        teleport(*(Vec3 *) m_matrix.m_elements.m_4x4[3]);
    }
    animate_body();
    calculate_body_joint_positions(m_display_rotations_p, m_display_translations_p);
}

char *g_xbm_base_mem_p = NULL;

char *g_xbm_mem_p = NULL;

/*
================
BaseBody::load_soft_body

The first body of its kind works on the file itself, each further one on a copy. One piece of memory of its own holds the
matrices, the places and rotations of the limbs, and the boxes. Always returns 1
================
*/
lbool BaseBody::load_soft_body(const char *filename_p)
{
    slong i;                                                // the debug info has it besides the int i of two of the loops
    Resource &res = body_resources.load((char *) filename_p);

    if (res.get_used_count() == 1 && !((BodyResource *) res.get_address())->preprocessed) {
        m_resource_p = (BodyResource *) res.get_address();
    } else {
        ulong new_address;

        m_resource_p = (BodyResource *) dbg_malloc(0, res.get_size(), 350, __FILE__, "CopyChar");
        if (!m_resource_p) {
            SHUT_DOWN("Can't Alloc Mem For Copy Char", 353);
        }
        memcpy(m_resource_p, res.get_address(), res.get_size());
        // the only pointer of the copy that has to lead into the copy
        new_address = (ulong) m_resource_p->m_gif_packets_p - (ulong) res.get_address();
        new_address += (ulong) m_resource_p;
        m_resource_p->m_gif_packets_p = (int *) new_address;
    }

    int num_shapes = get_num_shapes();
    int num_limbs = get_num_limbs();

    m_gif_packets_p = get_gif_packets_from_resource();

    Vec4 pos;
    Vec4 min;
    Vec4 max;
    char *mem_p;
    shape_s *res_shape_p;
    Shape3d *shape_p;

    min = get_min();
    max = get_max();
    pos = get_pos();
    min += pos;
    max += pos;

    // rotations and places: four animations and three for the display; matrices: root, skin twice, skeleton; hashes and two usage tables
    m_mem_p = (char *) dbg_malloc(0,
            (num_limbs * sizeof(Quat) + num_limbs * sizeof(Vec4)) * 7 + num_limbs * sizeof(Matrix) * 4 + num_limbs * sizeof(bounding_box_s) +
            num_shapes * sizeof(bounding_box_s) + num_shapes * sizeof(Shape3d) + num_limbs * sizeof(int) + num_limbs * sizeof(int) +
            num_limbs * sizeof(int),
            406, __FILE__, (char *) filename_p);

    m_draw_gif_packets_p = m_draw_buffer_gif_packets_p = m_gif_packets_p;
    m_vu1_skin_matrix_p = (Matrix *) m_mem_p;
    mem_p = m_mem_p + num_limbs * sizeof(Matrix);

    m_anim_state.m_anim_frame_rot_p = (Quat *) mem_p;
    mem_p += num_limbs * sizeof(Quat);
    m_anim_state_buffer.m_anim_frame_rot_p = (Quat *) mem_p;
    mem_p += num_limbs * sizeof(Quat);
    m_anim_state_buffer3.m_anim_frame_rot_p = (Quat *) mem_p;
    mem_p += num_limbs * sizeof(Quat);
    m_anim_state_buffer4.m_anim_frame_rot_p = (Quat *) mem_p;
    mem_p += num_limbs * sizeof(Quat);
    m_anim_state.m_anim_frame_trans_p = (Vec4 *) mem_p;
    mem_p += num_limbs * sizeof(Vec4);
    m_anim_state_buffer.m_anim_frame_trans_p = (Vec4 *) mem_p;
    mem_p += num_limbs * sizeof(Vec4);
    m_anim_state_buffer3.m_anim_frame_trans_p = (Vec4 *) mem_p;
    mem_p += num_limbs * sizeof(Vec4);
    m_anim_state_buffer4.m_anim_frame_trans_p = (Vec4 *) mem_p;
    mem_p += num_limbs * sizeof(Vec4);

    m_root_matrix_p = (Matrix *) mem_p;
    mem_p += num_limbs * sizeof(Matrix);
    m_skin_matrix_p = (Matrix *) mem_p;
    mem_p += num_limbs * sizeof(Matrix);
    m_skeleton_matrix_p = (Matrix *) mem_p;
    mem_p += num_limbs * sizeof(Matrix);

    m_display_rotations_p = (Quat *) mem_p;
    mem_p += num_limbs * sizeof(Quat);
    m_display_rotations2_p = (Quat *) mem_p;
    mem_p += num_limbs * sizeof(Quat);
    m_display_rotations3_p = (Quat *) mem_p;
    mem_p += num_limbs * sizeof(Quat);
    m_display_translations_p = (Vec4 *) mem_p;
    mem_p += num_limbs * sizeof(Vec4);
    m_display_translations2_p = (Vec4 *) mem_p;
    mem_p += num_limbs * sizeof(Vec4);
    m_display_translations3_p = (Vec4 *) mem_p;
    mem_p += num_limbs * sizeof(Vec4);

    m_trans_limb_boxes_p = (bounding_box_s *) mem_p;
    mem_p += num_limbs * sizeof(bounding_box_s);
    m_trans_shape_boxes_p = (bounding_box_s *) mem_p;
    mem_p += num_shapes * sizeof(bounding_box_s);
    m_shapes_p = (Shape3d *) mem_p;
    mem_p += num_shapes * sizeof(Shape3d);
    m_hashs_p = (int *) mem_p;
    mem_p += num_limbs * sizeof(int);
    m_body_hierarchy_rot_usage_p = (int *) mem_p;
    mem_p += num_limbs * sizeof(int);
    m_body_hierarchy_trans_usage_p = (int *) mem_p;

    res_shape_p = get_resource_shapes_p();
    shape_p = get_shapes_p();
    for (int i = 0; i < num_shapes; i++) {
        shape_p->init(&res, res_shape_p, &m_draw_gif_packets_p, &m_draw_gif_packets_p);
        res_shape_p++;
        shape_p++;
    }
    for (int i = 0; i < num_limbs; i++) {
        m_hashs_p[i] = make_hash(get_skel_p()[i].joint_name.name);
    }

    m_anim_state_p = &m_anim_state;
    m_anim_state_buffer_p = &m_anim_state_buffer;
    m_anim_state_buffer3_p = &m_anim_state_buffer3;
    m_anim_state_buffer4_p = &m_anim_state_buffer4;
    m_anim_state.m_anim_p = m_anim_state_buffer.m_anim_p = m_anim_state_buffer3.m_anim_p = NULL;

    m_centre_joint = find_limb("MDL-NULL12");
    if (m_centre_joint == -1) {
        m_centre_joint = find_limb("MDL-NULL-CONTROLS");
    }
    create_body_root_matrix();

    memcpy(m_display_rotations_p, get_base_rot_p(), num_limbs * sizeof(Quat));
    memcpy(m_display_translations_p, get_base_trans_p(), num_limbs * sizeof(Vec4));
    for (i = 0; i < num_limbs; i++) {
        m_trans_limb_boxes_p[i].draw_count = 0;
    }
    for (i = 0; i < num_shapes; i++) {
        m_trans_shape_boxes_p[i].draw_count = 0;
    }
    return 1;
}

/*
================
BaseBody::face_to_point
================
*/
void BaseBody::face_to_point(Vec4 &point)
{
    Vec4 to_vector;
    Vec4 pos;

    pos = get_pos();
    to_vector.x = point.x - pos.x;
    to_vector.y = 0.0f;
    to_vector.z = point.z - pos.z;
    face_to_vector(to_vector);
}

/*
================
BaseBody::face_to_vector
================
*/
void BaseBody::face_to_vector(const Vec4 &turn_vector)
{
    float angle;
    Vec4 dir;
    Vec4 new_dir;

    new_dir = turn_vector;
    dir = get_dir();
    angle = dir.signed_xz_angle_between(new_dir);
    dir.rotate(-angle * geom3d::TO_DEG, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    dir.w = 1.0f;
    set_dir(dir);
}

/*
================
BaseBody::turn_to_vector

Turns by at most this many degrees
================
*/
void BaseBody::turn_to_vector(const Vec4 &turn_vector, float degrees)
{
    float angle;
    float deg_angle;
    float frametime60 = 1.0f;
    Vec4 dir;
    Vec4 new_dir;

    new_dir = turn_vector;
    dir = get_dir();
    angle = dir.signed_xz_angle_between(new_dir);
    deg_angle = angle * geom3d::TO_DEG;
    if (deg_angle > degrees * frametime60) {
        dir.rotate(-degrees * frametime60, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    } else if (deg_angle < -degrees * frametime60) {
        dir.rotate(degrees * frametime60, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    } else {
        dir.rotate(-deg_angle, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    }
    dir.w = 1.0f;
    set_dir(dir);
}

/*
================
BaseBody::create_body_root_matrix

Works out where the limbs are while no animation moves them; the root matrices lead from there to the limb's own space. With
the first body of a kind the vertices of the file are brought into that space, and the file's matrix numbers become pointers
================
*/
void BaseBody::create_body_root_matrix()
{
    Matrix temp_matrix;
    Matrix *skeleton_matrix_p;
    Matrix *root_p;
    Matrix *skin_matrix_p;
    slong i;                                                // the debug info has it besides the int i of the loops
    Quat quat;
    int num_limbs = get_num_limbs();

    for (int i = 0; i < num_limbs; i++) {
        m_root_matrix_p[i].do_glLoadIdentity();
        m_skin_matrix_p[i].do_glLoadIdentity();
        m_vu1_skin_matrix_p[i].do_glLoadIdentity();
        m_skeleton_matrix_p[i].do_glLoadIdentity();
    }

    temp_matrix.do_glLoadIdentity();
    quat.angle_axis(0.0f, 0.0f, 1.0f, 0.0f);
    quat.get_rotation_matrix(temp_matrix);
    calc_limbs(0, &temp_matrix, get_base_rot_p(), get_base_trans_p());

    skeleton_matrix_p = m_skeleton_matrix_p;
    root_p = m_root_matrix_p;
    skin_matrix_p = m_skin_matrix_p;
    for (i = 0; i < get_num_limbs(); i++) {
        skin_matrix_p[i] = skeleton_matrix_p[i] * root_p[i];
        m_vu1_skin_matrix_p[i] = skin_matrix_p[i];
    }
    for (i = 0; i < get_num_limbs(); i++) {
        m_root_matrix_p[i] = m_skeleton_matrix_p[i].invert();
    }

    Shape3d *shape_p = get_shapes_p();
    Matrix *base_mat_p = m_resource_p->base_skin_matrix_p;

    for (i = 0; i < get_num_shapes(); i++) {
        if (!shape_p->is_skinned()) {
            if (!m_resource_p->preprocessed) {
                parse_dma_s handle;
                int *const dma_p = &m_gif_packets_p[shape_p->get_gif_packet_offset()];    // our name

                get_vert_info_from_dma_start(handle, dma_p + 8, 0);
                while (get_vert_info_from_object_dma(handle)) {
                    for (int i3 = 0; i3 < handle.num_verts; i3++) {
                        Vec3 *const vert_p = (Vec3 *) &handle.verts_p[i3];    // our name
                        Vec3 new_vert = *vert_p * m_root_matrix_p[shape_p->get_limb_index()];

                        *vert_p = new_vert;
                    }
                }
            }
        } else {
            parse_dma_s handle;
            int *const dma_p = &m_gif_packets_p[shape_p->get_gif_packet_offset()];    // our name

            get_vert_info_from_dma_start(handle, dma_p + 8, 1);
            while (get_vert_info_from_object_dma(handle)) {
                ulong *mem_p = handle.skin_mat_pal_p;

                for (int m = 0; m < handle.skin_mat_pal_size; m++) {
                    ulong index = ((source_chain_dma_tag_s *) mem_p)->addr;

                    if (base_mat_p) {
                        index = (Matrix *) index - base_mat_p;
                    }
                    ((source_chain_dma_tag_s *) mem_p)->addr = (ulong) &m_vu1_skin_matrix_p[index];
                    mem_p += 4;
                }
            }
        }
        shape_p++;
    }

    if (!m_resource_p->preprocessed) {
        m_resource_p->base_skin_matrix_p = m_vu1_skin_matrix_p;
        m_resource_p->preprocessed = 1;
    }
}

/*
================
BaseBody::new_animation

BLEND_INTO keeps the old animation going until the new one has taken over. BLEND_BOTH plays two at once and BLEND_QUAD four;
anim_data has a name for each
================
*/
void BaseBody::new_animation(AnimData &anim_data)
{
    AnimState *anim_state_p;

    if (!m_animates) {
        return;
    }

    update_floor_rotation();
    if (!m_animating) {
        anim_data.m_blend_style = NO_BLEND;
    }
    m_blend_style = anim_data.m_blend_style;
    switch (m_blend_style) {
    case BLEND_INTO:
        anim_state_p = m_anim_state_buffer_p;
        m_blend_weight = anim_data.m_blend_rate * app_timer.get_frames_passed();
        m_blend_step = anim_data.m_blend_rate;
        init_anim_state(anim_data, *anim_state_p);
        break;
    case NO_BLEND:
        anim_state_p = m_anim_state_p;
        init_anim_state(anim_data, *anim_state_p);
        break;
    case BLEND_BOTH: {
        AnimData second_anim_data = anim_data;

        second_anim_data.m_name_p = second_anim_data.m_second_name_p;
        anim_state_p = m_anim_state_p;
        init_anim_state(anim_data, *anim_state_p);
        anim_state_p = m_anim_state_buffer_p;
        init_anim_state(second_anim_data, *anim_state_p);
        break;
    }
    case BLEND_QUAD: {
        AnimData second_anim_data = anim_data;

        anim_state_p = m_anim_state_p;
        init_anim_state(anim_data, *anim_state_p);
        second_anim_data.m_name_p = second_anim_data.m_second_name_p;
        anim_state_p = m_anim_state_buffer_p;
        init_anim_state(second_anim_data, *anim_state_p);
        second_anim_data.m_name_p = second_anim_data.m_third_name_p;
        anim_state_p = m_anim_state_buffer3_p;
        init_anim_state(second_anim_data, *anim_state_p);
        second_anim_data.m_name_p = second_anim_data.m_fourth_name_p;
        anim_state_p = m_anim_state_buffer4_p;
        init_anim_state(second_anim_data, *anim_state_p);
        break;
    }
    }
    m_animating = 1;
}

/*
================
BaseBody::init_anim_state

The animation has to be in memory: the game ends otherwise
================
*/
void BaseBody::init_anim_state(AnimData &anim_data, AnimState &anim_state)
{
    anim_state.m_anim_p = lookup_anim_name(anim_data.m_name_p);
    anim_state.create_anim_hierarchy_lookup(this, anim_data.m_joint_name_p);
    anim_state.m_feet_diff.x = anim_state.m_feet_diff.y = anim_state.m_feet_diff.z = 0.0f;
    anim_state.m_pause = 0;
    if (anim_data.m_start_frame > anim_state.m_anim_p->m_num_frames) {
        anim_state.start_animation(0, 0, 0, 1.0f);
    } else {
        anim_state.start_animation(anim_data.m_start_frame, 0, 0, 1.0f);
    }
    anim_state.m_start_direction = get_dir();
    anim_state.m_start_position = get_pos();
}

/*
================
BaseBody::update_floor_rotation

To be called before the next animation begins. An animation that turns the body leaves it turned: what it has turned moves over
into the body's own direction
================
*/
void BaseBody::update_floor_rotation()
{
    AnimState *anim_state_p = m_anim_state_p;

    if (m_blend_style == NO_BLEND) {
        if (anim_state_p->m_anim_p) {
            if (anim_state_p->m_anim_p->m_rotate_angle > 5.0f) {
                Vec3 dir = get_dir();

                dir.rotate(-anim_state_p->m_anim_p->m_rotate_angle, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
                set_dir(dir);
            }
        }
    }
}

/*
================
BaseBody::animate_body

The rotations and places of the limbs for this frame, mixed from one, two or four animations. With BLEND_INTO the weight of the
second one grows until it is the only one
================
*/
void BaseBody::animate_body()
{
    slong joint;

    if (!m_animating || !m_animates) {
        return;
    }

    switch (m_blend_style) {
    case BLEND_INTO: {
        float scale;
        Quat *joint_rot_pp = m_display_rotations_p;
        Vec4 *joint_trans_pp = m_display_translations_p;

        m_anim_state_p->animate_state(this);
        m_anim_state_buffer_p->animate_state(this);
        for (joint = 0; joint < get_num_limbs(); joint++) {
            m_anim_state_p->m_anim_frame_rot_p[joint].quat_slerp(&m_anim_state_buffer_p->m_anim_frame_rot_p[joint], m_blend_weight, joint_rot_pp);
            joint_rot_pp++;
            m_anim_state_p->m_anim_frame_trans_p[joint].lerp3(&m_anim_state_buffer_p->m_anim_frame_trans_p[joint], m_blend_weight,
                    joint_trans_pp);
            joint_trans_pp++;
        }

        scale = 1.0f - m_blend_weight;
        m_body_velocity.x = m_anim_state_p->m_rel_move_vector.x * scale;
        m_body_velocity.y = m_anim_state_p->m_rel_move_vector.y * scale;
        m_body_velocity.z = m_anim_state_p->m_rel_move_vector.z * scale;
        m_body_velocity.x += m_anim_state_buffer_p->m_rel_move_vector.x * m_blend_weight;
        m_body_velocity.y += m_anim_state_buffer_p->m_rel_move_vector.y * m_blend_weight;
        m_body_velocity.z += m_anim_state_buffer_p->m_rel_move_vector.z * m_blend_weight;
        scale = get_scale();
        m_body_velocity.x *= scale;
        m_body_velocity.y *= scale;
        m_body_velocity.z *= scale;

        m_blend_weight += m_blend_step * app_timer.get_frames_passed();
        if (m_blend_weight >= 1.0f) {
            AnimState *new_anim_state_p = m_anim_state_buffer_p;    // our name

            m_anim_state_buffer_p = m_anim_state_p;
            m_anim_state_p = new_anim_state_p;
            m_blend_style = NO_BLEND;
        }
        break;
    }
    case BLEND_BOTH: {
        float scale;
        Quat *joint_rot_pp = m_display_rotations_p;
        Vec4 *joint_trans_pp = m_display_translations_p;

        m_anim_state_p->animate_state(this);
        m_anim_state_buffer_p->animate_state(this);
        for (joint = 0; joint < get_num_limbs(); joint++) {
            m_anim_state_p->m_anim_frame_rot_p[joint].quat_slerp(&m_anim_state_buffer_p->m_anim_frame_rot_p[joint], m_blend_weight, joint_rot_pp);
            joint_rot_pp++;
            m_anim_state_p->m_anim_frame_trans_p[joint].lerp3(&m_anim_state_buffer_p->m_anim_frame_trans_p[joint], m_blend_weight,
                    joint_trans_pp);
            joint_trans_pp++;
        }

        scale = 1.0f - m_blend_weight;
        m_body_velocity.x = m_anim_state_p->m_rel_move_vector.x * scale;
        m_body_velocity.y = m_anim_state_p->m_rel_move_vector.y * scale;
        m_body_velocity.z = m_anim_state_p->m_rel_move_vector.z * scale;
        m_body_velocity.x += m_anim_state_buffer_p->m_rel_move_vector.x * m_blend_weight;
        m_body_velocity.y += m_anim_state_buffer_p->m_rel_move_vector.y * m_blend_weight;
        m_body_velocity.z += m_anim_state_buffer_p->m_rel_move_vector.z * m_blend_weight;
        scale = get_scale();
        m_body_velocity.x *= scale;
        m_body_velocity.y *= scale;
        m_body_velocity.z *= scale;
        break;
    }
    case BLEND_QUAD: {
        Quat *joint_rot_pp2 = m_display_rotations2_p;
        Vec4 *joint_trans_pp2 = m_display_translations2_p;
        Quat *joint_rot_pp3;
        Vec4 *joint_trans_pp3;
        Quat *joint_rot_pp;
        Vec4 *joint_trans_pp;

        m_anim_state_p->animate_state(this);
        m_anim_state_buffer_p->animate_state(this);
        m_anim_state_buffer3_p->animate_state(this);
        m_anim_state_buffer4_p->animate_state(this);

        // the first two, then the other two, then what has come out of both
        for (joint = 0; joint < get_num_limbs(); joint++) {
            if (m_anim_state_p->m_anim_hierarchy_rot_index[joint] != -1 && m_anim_state_buffer_p->m_anim_hierarchy_rot_index[joint] != -1) {
                m_anim_state_p->m_anim_frame_rot_p[m_anim_state_p->m_anim_hierarchy_rot_index[joint]].quat_slerp(
                        &m_anim_state_buffer_p->m_anim_frame_rot_p[m_anim_state_buffer_p->m_anim_hierarchy_rot_index[joint]], m_blend_weight2,
                        joint_rot_pp2);
            }
            joint_rot_pp2++;
            if (m_anim_state_p->m_anim_hierarchy_trans_index[joint] != -1 && m_anim_state_buffer_p->m_anim_hierarchy_trans_index[joint] != -1) {
                m_anim_state_p->m_anim_frame_trans_p[m_anim_state_p->m_anim_hierarchy_trans_index[joint]].lerp3(
                        &m_anim_state_buffer_p->m_anim_frame_trans_p[m_anim_state_buffer_p->m_anim_hierarchy_trans_index[joint]], m_blend_weight2,
                        joint_trans_pp2);
            }
            joint_trans_pp2++;
        }

        joint_rot_pp3 = m_display_rotations3_p;
        joint_trans_pp3 = m_display_translations3_p;
        for (joint = 0; joint < get_num_limbs(); joint++) {
            if (m_anim_state_buffer3_p->m_anim_hierarchy_rot_index[joint] != -1 && m_anim_state_buffer4_p->m_anim_hierarchy_rot_index[joint] != -1) {
                m_anim_state_buffer3_p->m_anim_frame_rot_p[m_anim_state_buffer3_p->m_anim_hierarchy_rot_index[joint]].quat_slerp(
                        &m_anim_state_buffer4_p->m_anim_frame_rot_p[m_anim_state_buffer4_p->m_anim_hierarchy_rot_index[joint]], m_blend_weight2,
                        joint_rot_pp3);
            }
            joint_rot_pp3++;
            if (m_anim_state_buffer3_p->m_anim_hierarchy_trans_index[joint] != -1 &&
                    m_anim_state_buffer4_p->m_anim_hierarchy_trans_index[joint] != -1) {
                m_anim_state_buffer3_p->m_anim_frame_trans_p[m_anim_state_buffer3_p->m_anim_hierarchy_trans_index[joint]].lerp3(
                        &m_anim_state_buffer4_p->m_anim_frame_trans_p[m_anim_state_buffer4_p->m_anim_hierarchy_trans_index[joint]], m_blend_weight2,
                        joint_trans_pp3);
            }
            joint_trans_pp3++;
        }

        joint_rot_pp = m_display_rotations_p;
        joint_rot_pp2 = m_display_rotations2_p;
        joint_rot_pp3 = m_display_rotations3_p;
        joint_trans_pp = m_display_translations_p;
        joint_trans_pp2 = m_display_translations2_p;
        joint_trans_pp3 = m_display_translations3_p;
        for (joint = 0; joint < get_num_limbs(); joint++) {
            if (m_anim_state_p->m_anim_hierarchy_rot_index[joint] != -1) {
                joint_rot_pp2->quat_slerp(joint_rot_pp3, m_blend_weight, joint_rot_pp);
            }
            joint_rot_pp++;
            joint_rot_pp2++;
            joint_rot_pp3++;
            if (m_anim_state_p->m_anim_hierarchy_trans_index[joint] != -1) {
                joint_trans_pp2->lerp3(joint_trans_pp3, m_blend_weight, joint_trans_pp);
            }
            joint_trans_pp++;
            joint_trans_pp2++;
            joint_trans_pp3++;
        }

        m_body_velocity.x = m_anim_state_p->m_rel_move_vector.x;
        m_body_velocity.y = m_anim_state_p->m_rel_move_vector.y;
        m_body_velocity.z = m_anim_state_p->m_rel_move_vector.z;
        break;
    }
    case NO_BLEND: {
        Quat *joint_rot_pp;
        Quat *anim_rot_pp;
        Vec4 *joint_trans_pp;
        Vec4 *anim_trans_pp;

        m_anim_state_p->animate_state(this);
        joint_rot_pp = m_display_rotations_p;
        anim_rot_pp = m_anim_state_p->m_anim_frame_rot_p;
        joint_trans_pp = m_display_translations_p;
        anim_trans_pp = m_anim_state_p->m_anim_frame_trans_p;
        for (joint = 0; joint < get_num_limbs(); joint++) {
            *joint_rot_pp = *anim_rot_pp;
            anim_rot_pp++;
            joint_rot_pp++;
            *joint_trans_pp = *anim_trans_pp;
            joint_trans_pp++;
            anim_trans_pp++;
        }

        m_body_velocity.x = m_anim_state_p->m_rel_move_vector.x;
        m_body_velocity.y = m_anim_state_p->m_rel_move_vector.y;
        m_body_velocity.z = m_anim_state_p->m_rel_move_vector.z;
        break;
    }
    }
}

/*
================
BaseBody::calculate_body_joint_positions

The matrices of all limbs for these rotations and places, and of them the skin matrices for drawing: those of the frame before
go to the VU1 copy first
================
*/
void BaseBody::calculate_body_joint_positions(Quat *rotations_p, Vec4 *translations_p)
{
    Quat quat;                                            // never used
    Matrix *skeleton_matrix_p;
    Matrix *root_p;
    Matrix *skin_matrix_p;
    slong i;

    if (get_num_limbs()) {
        memcpy(m_vu1_skin_matrix_p, m_skin_matrix_p, get_num_limbs() * sizeof(Matrix));

        Matrix chr_matrix;

        chr_matrix = get_matrix();
        chr_matrix.m_elements.m_4x4[3][0] += m_pivot_point.x;
        chr_matrix.m_elements.m_4x4[3][1] += m_pivot_point.y;
        chr_matrix.m_elements.m_4x4[3][2] += m_pivot_point.z;

        Matrix scale_matrix;

        scale_matrix.do_glLoadIdentity();
        scale_matrix.m_elements.m_4x4[0][0] = scale_matrix.m_elements.m_4x4[1][1] = scale_matrix.m_elements.m_4x4[2][2] = get_scale();
        chr_matrix = chr_matrix * scale_matrix;
        calc_limbs(0, &chr_matrix, rotations_p, translations_p);

        skeleton_matrix_p = m_skeleton_matrix_p;
        root_p = m_root_matrix_p;
        skin_matrix_p = m_skin_matrix_p;
        for (i = 0; i < get_num_limbs(); i++) {
            skin_matrix_p[i] = skeleton_matrix_p[i] * root_p[i];
        }
    } else {
        m_skeleton_matrix_p[0] = m_matrix;
    }
}

/*
================
BaseBody::calc_limbs

The matrix of a limb, from that of the limb it hangs on, and then those of all the limbs that hang on it
================
*/
void BaseBody::calc_limbs(slong limb, Matrix *current_matrix_p, Quat *rotations_p, Vec4 *translations_p)
{
    if (limb) {
        if (limb >= get_num_limbs()) {
            SHUT_DOWN_WITH(2156, "No of limbs %d exceeds limbs in body of %d", limb, get_num_limbs());
        }
    }

    float temp_matrix[16];
    skeleton_s *skel_p;
    int i;
    Matrix *mat_p;
    int *i_p;

    rotations_p[limb].get_rotation_matrix(*(Matrix *) temp_matrix);
    if (limb == 0) {
        // the whole body has its place in current_matrix_p already
        temp_matrix[12] = 0.0f;
        temp_matrix[13] = 0.0f;
        temp_matrix[14] = 0.0f;
    } else {
        temp_matrix[12] = translations_p[limb].x;
        temp_matrix[13] = translations_p[limb].y;
        temp_matrix[14] = translations_p[limb].z;
        temp_matrix[15] = 1.0f;
    }
    m_skeleton_matrix_p[limb] = *current_matrix_p * *(Matrix *) temp_matrix;

    skel_p = &get_skel_p()[limb];
    i = skel_p->num_children;
    mat_p = &m_skeleton_matrix_p[limb];
    i_p = &get_child_list_index_p()[skel_p->child_list_index];
    while (i--) {
        calc_limbs(*i_p++, mat_p, rotations_p, translations_p);
    }
}

/*
================
BaseBody::find_limb

-1 when there is no limb of this name
================
*/
slong BaseBody::find_limb(char *limb_name_p)
{
    slong i;

    for (i = 0; i < get_num_limbs(); i++) {
        if (!strcasecmp(get_skel_p()[i].joint_name.name, limb_name_p)) {
            return i;
        }
    }
    return -1;
}

/*
================
BaseBody::set_flash

The body gets this colour, and loses it again over flash_count frames
================
*/
void BaseBody::set_flash(int flash_count, float red, float green, float blue)
{
    m_flash_count = flash_count;
    m_flash_r = red;
    m_flash_g = green;
    m_flash_b = blue;
    if (m_flash_r != 0.0f) {
        m_flash_rstep = m_flash_r / m_flash_count;
    } else {
        m_flash_rstep = 0.0f;
    }
    if (m_flash_g != 0.0f) {
        m_flash_gstep = m_flash_g / m_flash_count;
    } else {
        m_flash_gstep = 0.0f;
    }
    if (m_flash_b != 0.0f) {
        m_flash_bstep = m_flash_b / m_flash_count;
    } else {
        m_flash_bstep = 0.0f;
    }
}

/*
================
BaseBody::change_hp

Adds hp, which is negative for a blow. false when nothing is left
================
*/
bool BaseBody::change_hp(int hp)
{
    m_hp += hp;
    if (m_hp > m_max_hp) {
        m_hp = m_max_hp;
    }
    if (m_hp < 0) {
        m_hp = 0;
        return false;
    }
    return true;
}

/*
================
BaseBody::set_bar_drawing
================
*/
void BaseBody::set_bar_drawing(int set)
{
    m_bar_drawing = set;
}

/*
================
BaseBody::create_shadow
================
*/
void BaseBody::create_shadow(shadow_type_e type)
{
    global_new_name_p = "Shadow";
    m_shadow_p = new Shadow;
    global_new_name_p = NULL;
    m_shadow_p->create(this, type);
}

/*
================
BaseBody::kill_shadow
================
*/
void BaseBody::kill_shadow()
{
    delete m_shadow_p;
    m_shadow_p = NULL;
}

/*
================
BaseBody::attach_body_to_body

Puts this body into the hand, or onto another limb, of attach_to_body_p. Returns 0 when that one has no such limb
================
*/
lbool BaseBody::attach_body_to_body(BaseBody *attach_to_body_p, char *limb_name_p)
{
    int limb = attach_to_body_p->find_limb(limb_name_p);

    if (limb == -1) {
        return 0;
    }
    m_attached_to_body_handle = attach_to_body_p->get_handle();
    m_attached_to_limb = limb;
    return 1;
}

/*
================
BaseBody::detach_body
================
*/
void BaseBody::detach_body()
{
    m_attached_to_body_handle = NULL_OBJ_HANDLE;
    m_attached_to_limb = 0;
}

/*
================
BaseBody::free_shapes

Always returns 1
================
*/
lbool BaseBody::free_shapes()
{
    Shape3d *shape_p = get_shapes_p();

    for (int i = 0; i < get_num_shapes(); i++) {
        shape_p->free_data();
        shape_p++;
    }
    return 1;
}

/*
================
BaseBody::check_anim_finished

How often the animation has come to its end. With BLEND_INTO it is the new one that counts
================
*/
lbool BaseBody::check_anim_finished()
{
    switch (m_blend_style) {
    case NO_BLEND:
    case BLEND_BOTH:
    case BLEND_QUAD:
        return m_anim_state_p->m_anim_has_looped;
    case BLEND_INTO:
        return m_anim_state_buffer_p->m_anim_has_looped;
    }
    return 0;
}

/*
================
BaseBody::check_non_looped_anim_finished

The same, but always 0 for an animation that starts again by itself
================
*/
lbool BaseBody::check_non_looped_anim_finished()
{
    m_last_anim_finished = 0;
    switch (m_blend_style) {
    case NO_BLEND:
    case BLEND_BOTH:
    case BLEND_QUAD:
        if (m_anim_state_p->m_anim_p) {
            if (!m_anim_state_p->m_anim_p->m_looped) {
                m_last_anim_finished = m_anim_state_p->m_anim_has_looped;
                if (m_anim_state_p->m_anim_p->m_backward && m_last_anim_finished) {
                    printf("Anim %s has stopped\n", m_anim_state_p->m_anim_p->m_name);
                }
            }
        }
        break;
    case BLEND_INTO:
        if (m_anim_state_buffer_p->m_anim_p) {
            if (!m_anim_state_buffer_p->m_anim_p->m_looped) {
                m_last_anim_finished = m_anim_state_buffer_p->m_anim_has_looped;
            }
        }
        break;
    }
    return m_last_anim_finished;
}

/*
================
BaseBody::get_anim_state_p

The animation that counts: with BLEND_INTO the new one
================
*/
AnimState *BaseBody::get_anim_state_p()
{
    switch (m_blend_style) {
    case NO_BLEND:
    case BLEND_BOTH:
    case BLEND_QUAD:
        return m_anim_state_p;
    case BLEND_INTO:
        return m_anim_state_buffer_p;
    }
    SHUT_DOWN("Unknown blend_style in BaseBody::get_anim_state_p()!", 2443);
    return NULL;
}

/*
================
BaseGibLimb::~BaseGibLimb
================
*/
BaseGibLimb::~BaseGibLimb()
{
    m_shape.free_data();
    body_resources.free(m_resource_p);
    m_resource_p = NULL;
}

/*
================
BaseGibLimb::kill_me
================
*/
void BaseGibLimb::kill_me()
{
    object_mgr.remove_object(get_handle(), __FILE__, 2479, 0);
}

/*
================
BaseGibLimb::execute

Falls and turns for m_bounce_life frames, and goes through everything
================
*/
void BaseGibLimb::execute()
{
    m_velocity_vector.y -= 0.095f;

    Vec3 pos = get_pos();
    Vec3 new_pos = pos + m_velocity_vector;
    Vec3 intersection;                                    // nothing sets these two
    Vec3 normal;

    m_rendered_centre = new_pos;
    m_rendered_radius = 10.0f;

    if (0) {
        // guess: the bounce off the level, which was switched off
        Vec3 n = normal * m_velocity_vector.length();

        m_velocity_vector += n * 0.5f;
        new_pos = intersection + normal * 0.1f;
    }

    if (--m_bounce_life == -1) {
        kill_me();
        return;
    }

    move_by(new_pos - pos);

    Matrix rot;

    rot.do_glRotatef(m_rotation.x, Vec3(1.0f, 0.0f, 0.0f));
    rot.do_glRotatef(m_rotation.y, Vec3(0.0f, 1.0f, 0.0f));
    rot.do_glRotatef(m_rotation.z, Vec3(0.0f, 0.0f, 1.0f));
    m_matrix = m_matrix * rot;
}

/*
================
BaseGibLimb::init

The limb flies off along direction, by chance up to half of angular_variance degrees to either side
================
*/
void BaseGibLimb::init(Matrix &matrix, Resource *resource_p, Shape3d *shape_p, Vec4 &direction, float angular_variance,
        float velocity, float velocity_variance)
{
    float theta;
    float sin_theta;
    float cos_theta;

    Entity::init("GibLimb", matrix);
    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);

    m_resource_p = (BodyResource *) body_resources.load(resource_p->get_filename()).get_address();
    shape_p->clone_me(m_shape);
    m_limb_index = shape_p->get_limb_index();

    angular_variance *= 0.5f;
    theta = get_frandom_number(-angular_variance, angular_variance) * geom3d::PI / 180.0f;
    sin_theta = sinf(theta);
    cos_theta = cosf(theta);

    Vec4 dir(direction.x * cos_theta - direction.z * sin_theta, direction.y, direction.z * cos_theta + direction.x * sin_theta);

    velocity += get_frandom_number(0.0f, velocity_variance);
    m_velocity_vector = dir * velocity;
    m_centre = (shape_p->get_bbox().top0 + shape_p->get_bbox().btm2) * 0.5f;
    m_rotation.x = get_frandom_number(1.0f, 8.0f);
    m_rotation.y = get_frandom_number(1.0f, 8.0f);
    m_rotation.z = get_frandom_number(1.0f, 8.0f);
    m_num_collisions = 0;
    m_bounce_life = 120;
}

/*
================
BaseBody::gib_me

Tears the body to pieces: every other shape that belongs to a single limb flies off along direction, and the body itself goes.
Always returns 1
================
*/
lbool BaseBody::gib_me(Vec4 &direction, float angular_variance, float velocity, float velocity_variance)
{
    Shape3d *shape_p = get_shapes_p();
    Resource *resource_p = body_resources.find_resource_by_address(m_resource_p);

    for (int i = 0; i < get_num_shapes(); i += 2, shape_p += 2) {
        if (!shape_p->is_skinned()) {
            GibLimb *limb_p = new GibLimb;                // our name

            limb_p->set_name("Gib Limb");
            object_mgr.add_object(limb_p);
            limb_p->init(m_skeleton_matrix_p[shape_p->get_limb_index()], resource_p, shape_p, direction, angular_variance, velocity,
                    velocity_variance);
        }
    }
    object_mgr.remove_object(get_handle(), __FILE__, 2678, 0);
    return 1;
}

/*
================
BodyResourceSet::load_file

The file has a head with the numbers of things, and then parts with a header_s in front of each. The BodyResource in front of it
all gets the pointers to them
================
*/
void *BodyResourceSet::load_file(char *filename_p, Resource *resource_p)
{
    data_check_s data_check;
    int handle;
    char *data_p;
    char absolute_filename[256];
    BodyResource *body_resource_p;

    sprintf(absolute_filename, "%s%s\\%s%s", "CHARS\\", filename_p, filename_p, ".CHR");
    strupr(absolute_filename);
    handle = file_mgr.open_file(absolute_filename, FM_READ_ONLY);
    if (handle < 0) {
        char error[256];

        sprintf(error, "Error opening %s body file\n", absolute_filename);
        shut_down_game(error);
    }

    file_mgr.read_file(handle, &data_check, sizeof(data_check_s));
    body_resource_p = (BodyResource *) dbg_malloc(0, data_check.size + sizeof(BodyResource), 2730, __FILE__, "SoftBody");
    file_mgr.read_file(handle, body_resource_p + 1, data_check.size);
    file_mgr.close_file(handle);
    resource_p->set_address(body_resource_p);
    resource_p->set_size(data_check.size + sizeof(BodyResource));
    body_resource_p->preprocessed = 0;
    body_resource_p->base_skin_matrix_p = NULL;

    body_resource_p->m_num_shapes = ((int *) (body_resource_p + 1))[4];
    body_resource_p->m_num_textures = ((int *) (body_resource_p + 1))[5];
    body_resource_p->m_num_limbs = ((int *) (body_resource_p + 1))[6];
    body_resource_p->m_num_weights = ((int *) (body_resource_p + 1))[7];
    body_resource_p->m_num_weights4 = ((int *) (body_resource_p + 1))[8];
    body_resource_p->m_num_weights3 = ((int *) (body_resource_p + 1))[9];
    body_resource_p->m_num_weights2 = ((int *) (body_resource_p + 1))[10];
    body_resource_p->m_num_weights1 = ((int *) (body_resource_p + 1))[11];
    body_resource_p->m_num_children = ((int *) (body_resource_p + 1))[12];
    memcpy(&body_resource_p->m_min, (int *) (body_resource_p + 1) + 13, sizeof(Vec4));
    memcpy(&body_resource_p->m_max, (int *) (body_resource_p + 1) + 17, sizeof(Vec4));
    data_p = (char *) (body_resource_p + 1) + 0x60;

    body_resource_p->m_skeleton_p = (skeleton_s *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_child_list_index_p = (int *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_resource_shapes_p = (shape_s *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_texture_list_p = (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_base_rotation_p = (Quat *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_base_translation_p = (Vec4 *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_weight4_p = (int *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_weight3_p = (int *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_weight2_p = (int *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_weight1_p = (int *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_limb_boxes_p = (bounding_box_s *) (data_p + sizeof(header_s));
    data_p += ((header_s *) data_p)->bytes + sizeof(header_s);
    body_resource_p->m_header_p = (header_s *) data_p;
    data_p += sizeof(header_s);
    body_resource_p->m_gif_packets_p = (int *) data_p;

    if (zero_anim_resource_count) {
        int num_shapes = body_resource_p->m_num_shapes;
        shape_s *shape_p = body_resource_p->m_resource_shapes_p;

        for (int i = 0; i < num_shapes; i++) {
            if (shape_p->texture_name[0]) {
                char absolute_name[256];

                sprintf(absolute_name, "%s%s\\%s", "CHARS\\", resource_p->get_filename(), shape_p->texture_name);
                texture_mgr.load_texture(absolute_name, TEXTURE_PRELOADED, false, NULL);
            }
            shape_p++;
        }
    }
    return resource_p->get_address();
}

/*
================
BodyResourceSet::free_file
================
*/
void BodyResourceSet::free_file(void *address_p)
{
    dbg_free(address_p);
}

/*
================
Shape3d::init
================
*/
void Shape3d::init(Resource *resource_p, shape_s *resource_shape_p, int **gif_packet_buf0_pp, int **gif_packet_buf1_pp)
{
    m_resource_shape_p = resource_shape_p;
    m_trans_ratio = 1.0f;
    m_flags = 0;
    m_draw_gif_packet_pp[0] = gif_packet_buf0_pp;
    m_draw_gif_packet_pp[1] = gif_packet_buf1_pp;
    m_resource_p = resource_p;
    if (get_texture_name()[0]) {
        char absolute_name[256];

        sprintf(absolute_name, "%s%s\\%s", "CHARS\\", m_resource_p->get_filename(), get_texture_name());
        set_texture_id(texture_mgr.load_texture(absolute_name, 0, false, NULL));
    } else {
        set_texture_id(0);
    }
}

/*
================
Shape3d::clone_me

Does nothing
================
*/
void Shape3d::clone_me(Shape3d &new_shape)
{
}

/*
================
Shape3d::free_data

Flag 8: the shape has packets of its own
================
*/
void Shape3d::free_data()
{
    if (test_flag(8)) {
        dbg_free(*m_draw_gif_packet_pp[0]);
        dbg_free(*m_draw_gif_packet_pp[1]);
        m_draw_gif_packet_pp[0] = m_draw_gif_packet_pp[1] = NULL;
    }
    texture_mgr.free_texture(get_texture_id());
}

/*
================
gib_all_enemies

For testing
================
*/
void gib_all_enemies()
{
    Vec4 dir(0.0f, 1.0f, 0.0f);
    List<unsigned int>::Element *actor_node_p;

    actor_node_p = enemy_list.Head();
    while (!enemy_list.IsEnd(actor_node_p)) {
        Enemy *enemy_p = (Enemy *) object_mgr.get_object_ptr(actor_node_p->Item);    // our name

        enemy_p->gib_me(dir, 45.0f, 1.0f, 3.0f);
        actor_node_p = actor_node_p->Next;
    }
}
