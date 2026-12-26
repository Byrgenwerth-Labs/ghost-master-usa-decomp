// Generator.cpp -- a pod that opens and spits out creatures, wave after wave

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "entity.h"
#include "bodyanim.h"
#include "List.h"
#include "BaseBody.h"
#include "Generator.h"

Runtimeinfo Generator::m_classGenerator = { "Generator", &Body::m_classBody };

/*
================
Generator::get_runtime_info
================
*/
Runtimeinfo *Generator::get_runtime_info() const
{
    return &m_classGenerator;
}

/*
================
Generator::init

list_pp has the names of the templates that are made one after the other, with a NULL behind the last one. The pod doesn't copy it
================
*/
void Generator::init(char *name_p, Vec4 &pos, char **list_pp)
{
    Entity::init(name_p, pos);

    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);
    set_attrib(ENT_ATTRIB_DO_ENT_COLLISION);

    load_soft_body(name_p);

    set_collision_radius(30.0f);
    create_shadow(SHADOW_TYPE_TOP_DOWN);

    m_data.list_pp = list_pp;
    m_data.m_gen_flags = 0;
    m_data.m_num_per_wave = 2;
    m_data.m_num_waves = 100;
    m_data.m_list_size = 0;
    while (m_data.list_pp[m_data.m_list_size]) {
        m_data.m_list_size++;
    }

    m_spawn_index = 0;
    m_wave_count = 0;

    m_data.m_gen_offset.x = m_data.m_gen_offset.z = 0.0f;
    m_data.m_gen_offset.y = 30.0f;

    m_data.m_min_gen_time = 60;
    m_data.m_max_gen_time = 180;
}

/*
================
Generator::execute

The pod waits for its time and opens, spits out the creatures of a wave one by one, and closes.
With m_num_per_wave creatures alive it stays closed
================
*/
void Generator::execute()
{
    Body::execute();

    switch (m_gen_state) {
    case GEN_STATE_INIT: {
        AnimData anim_data;

        anim_data.m_name_p = "pod_idle_l";
        anim_data.m_blend_rate = 0.2f;
        anim_data.m_blend_style = BLEND_INTO;
        anim_data.m_start_frame = 0;
        new_animation(anim_data);

        m_gen_state = GEN_STATE_IDLE;
        m_timer = get_random_number(m_data.m_min_gen_time, m_data.m_max_gen_time);
    } break;

    case GEN_STATE_IDLE:
        if (m_wave_count == m_data.m_num_per_wave) {
            // all creatures of the wave are there: look for those that have gone since
            List<unsigned int>::Element *node_p = m_spawned_list.Head();

            while (!m_spawned_list.IsEnd(node_p)) {
                List<unsigned int>::Element *next_p = node_p->Next;

                if (!object_mgr.get_object_ptr(node_p->Item)) {
                    node_p->Remove();
                    if (m_wave_count) {
                        m_wave_count--;
                    }
                }
                node_p = next_p;
            }
            break;
        }

        if (m_timer-- == 0) {
            AnimData anim_data;

            anim_data.m_name_p = "pod_open";
            anim_data.m_blend_rate = 0.2f;
            anim_data.m_blend_style = BLEND_INTO;
            anim_data.m_start_frame = 0;
            new_animation(anim_data);

            m_gen_state = GEN_STATE_OPENING;
        }
        break;

    case GEN_STATE_OPENING:
        if (check_non_looped_anim_finished()) {
            m_gen_state = GEN_STATE_SPAWNING;
        }
        break;

    case GEN_STATE_SPAWNING:
        if (check_non_looped_anim_finished()) {
            if (m_wave_count == m_data.m_num_per_wave) {
                AnimData anim_data;

                anim_data.m_name_p = "pod_close";
                anim_data.m_blend_rate = 0.2f;
                anim_data.m_blend_style = BLEND_INTO;
                anim_data.m_start_frame = 0;
                new_animation(anim_data);

                m_gen_state = GEN_STATE_CLOSING;
            } else {
                AnimData anim_data;

                anim_data.m_name_p = "pod_spit";
                anim_data.m_blend_rate = 0.2f;
                anim_data.m_blend_style = BLEND_INTO;
                anim_data.m_start_frame = 0;
                new_animation(anim_data);

                m_gen_state = GEN_STATE_SPITTING;
            }
        }
        break;

    case GEN_STATE_SPITTING:
        if (check_non_looped_anim_finished()) {
            m_gen_state = GEN_STATE_SPAWNING;
        } else {
            if (passed_anim_frame(12)) {
                Vec4 pos = get_pos() + m_data.m_gen_offset;

                m_spawned_list.AddToHead(init_template(m_data.list_pp[m_spawn_index], &pos, NULL));
                m_spawn_index++;
                if (m_spawn_index == m_data.m_list_size) {
                    m_spawn_index = 0;
                }

                m_wave_count++;
                m_gen_state = GEN_STATE_SPAWNING;
            }
        }
        break;

    case GEN_STATE_CLOSING:
        if (check_non_looped_anim_finished()) {
            m_gen_state = GEN_STATE_INIT;
        }
        break;
    }
}

/*
================
Generator::display_debug_info
================
*/
int Generator::display_debug_info()
{
    Entity::display_debug_info();

    dbg_printf("State      = %d\n", m_gen_state);
    dbg_printf("Wave Count = %d\n", m_wave_count);

    return 0;
}
