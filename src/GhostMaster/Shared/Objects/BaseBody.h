// BaseBody.h -- what all bodies made of limbs share: props, weapons, people
#ifndef BASEBODY_H
#define BASEBODY_H

#include "types.h"
#include "Object.h"
#include "entity.h"
#include "Vector.h"

inline lbool Shape3d::is_skinned()
{
    return m_resource_shape_p->skinned;
}

inline lbool Shape3d::is_transparent()
{
    return test_flag(1);
}

inline void Shape3d::set_clipped(int clipped)
{
    if (clipped) {
        set_flag(2);
    } else {
        clear_flag(2);
    }
}

inline void Shape3d::set_transparent(int transparent, float ratio)
{
    m_trans_ratio = ratio;
    if (transparent) {
        set_flag(1);
    } else {
        clear_flag(1);
    }
}

inline char *Shape3d::get_texture_name()
{
    return m_resource_shape_p->texture_name;
}

inline bounding_box_s &Shape3d::get_bbox()
{
    return m_resource_shape_p->bbox;
}

inline int Shape3d::get_texture_id()
{
    return m_resource_shape_p->texture_id;
}

inline int Shape3d::get_gif_packet_offset()
{
    return m_resource_shape_p->gif_packet_offset;
}

inline int Shape3d::get_limb_index()
{
    return m_resource_shape_p->limb;
}

inline int *Shape3d::get_draw_gif_packet()
{
    return *m_draw_gif_packet_pp[0];
}

inline void Shape3d::set_flag(ulong flag)
{
    m_flags |= flag;
}

inline void Shape3d::clear_flag(ulong flag)
{
    m_flags &= ~flag;
}

inline lbool Shape3d::test_flag(ulong flag)
{
    return (m_flags & flag) != 0;
}

inline void Shape3d::set_texture_id(int texture_id)
{
    m_resource_shape_p->texture_id = texture_id;
}

inline void BaseBody::set_body_velocity(const Vec3 &vel)
{
    m_body_velocity = vel;
}

inline Vec4 BaseBody::get_body_velocity()
{
    return m_body_velocity;
}

inline bool BaseBody::test_flag(u_int flag)
{
    return (m_flags & flag) != 0;
}

inline void BaseBody::set_flag(u_int flag)
{
    m_flags |= flag;
}

inline void BaseBody::clear_flag(u_int flag)
{
    m_flags &= ~flag;
}

inline void BaseBody::set_trans_ratio(float ratio)
{
    m_trans_ratio = ratio;
}

inline float BaseBody::get_trans_ratio()
{
    return m_trans_ratio;
}

inline int BaseBody::attached_to()
{
    return m_attached_to_limb;
}

inline obj_handle BaseBody::get_attached_to_handle()
{
    return m_attached_to_body_handle;
}

inline float BaseBody::get_blend_weight()
{
    return m_blend_weight;
}

inline void BaseBody::set_blend_weight(float weight, float weight2)
{
    m_blend_weight = weight;
    m_blend_weight2 = weight2;
}

inline void BaseBody::set_hp(int hp)
{
    m_hp = hp;
}

inline void BaseBody::set_max_hp(int hp)
{
    m_max_hp = hp;
}

inline int BaseBody::get_hp()
{
    return m_hp;
}

inline int BaseBody::get_max_hp()
{
    return m_max_hp;
}

inline void BaseBody::update_fade()
{
    m_fade += m_fade_step;
    if (m_fade > m_fade_max) {
        m_fade = m_fade_max;
    }
    if (m_fade < m_fade_min) {
        m_fade = m_fade_min;
    }
}

inline void BaseBody::set_fade(float fade)
{
    m_fade = fade;
}

inline float BaseBody::get_fade()
{
    return m_fade;
}

inline void BaseBody::set_fade_data(float fade_step, float min, float max)
{
    m_fade_step = fade_step;
    m_fade_min = min;
    m_fade_max = max;
}

inline void BaseBody::set_ambience(int ambience)
{
    m_ambience = ambience;
}

inline int BaseBody::get_ambience()
{
    return m_ambience;
}

inline void BaseBody::set_display_ambience(int ambience)
{
    m_display_ambience = ambience;
}

inline int BaseBody::get_display_ambience()
{
    return m_display_ambience;
}

inline int BaseBody::get_anim_frame()
{
    return get_anim_state_p()->m_anim_frame;
}

inline lbool BaseBody::passed_anim_frame(int frame)
{
    return get_anim_frame() >= frame;
}

inline bounding_box_s *BaseBody::get_limb_boxes_p()
{
    return m_resource_p->m_limb_boxes_p;
}

inline int BaseBody::get_num_limbs()
{
    return m_resource_p->m_num_limbs;
}

inline int BaseBody::get_num_shapes()
{
    return m_resource_p->m_num_shapes;
}

inline shape_s *BaseBody::get_resource_shape(int index)
{
    return &m_resource_p->m_resource_shapes_p[index];
}

inline Shape3d *BaseBody::get_shape(int index)
{
    return &m_shapes_p[index];
}

inline lbool BaseBody::get_limb_bbox_active(int index)
{
    return m_resource_p->m_limb_boxes_p[index].active;
}

inline int BaseBody::get_number_of_limbs()
{
    return m_resource_p->m_num_limbs;
}

inline lbool BaseBody::get_shape_bbox_active(int index)
{
    return m_shapes_p[index].get_bbox().active;
}

inline void BaseBody::set_render_body(bool flage)
{
    m_render_body = flage;
}

inline bool BaseBody::get_render_body() const
{
    return m_render_body;
}

inline void BaseBody::set_pivot_point(Vec4 pivot_point)
{
    m_pivot_point = pivot_point;
}

inline skeleton_s *BaseBody::get_skel_p()
{
    return m_resource_p->m_skeleton_p;
}

inline int *BaseBody::get_child_list_index_p()
{
    return m_resource_p->m_child_list_index_p;
}

inline int *BaseBody::get_weight1()
{
    return m_resource_p->m_weight1_p;
}

inline int *BaseBody::get_weight2()
{
    return m_resource_p->m_weight2_p;
}

inline int *BaseBody::get_weight3()
{
    return m_resource_p->m_weight3_p;
}

inline int *BaseBody::get_weight4()
{
    return m_resource_p->m_weight4_p;
}

inline Quat *BaseBody::get_base_rot_p()
{
    return m_resource_p->m_base_rotation_p;
}

inline Vec4 *BaseBody::get_base_trans_p()
{
    return m_resource_p->m_base_translation_p;
}

inline Vec4 &BaseBody::get_min()
{
    return m_resource_p->m_min;
}

inline Vec4 &BaseBody::get_max()
{
    return m_resource_p->m_max;
}

inline int *BaseBody::get_gif_packets_from_resource()
{
    return m_resource_p->m_gif_packets_p;
}

inline int BaseBody::get_size_of_gif_packet()
{
    return m_resource_p->m_header_p->bytes;
}

inline shape_s *BaseBody::get_resource_shapes_p()
{
    return m_resource_p->m_resource_shapes_p;
}

inline Shape3d *BaseBody::get_shapes_p()
{
    return m_shapes_p;
}

inline int BaseBody::get_num_weights()
{
    return m_resource_p->m_num_weights;
}

#endif
