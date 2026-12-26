// Charm.cpp -- the power that calms the people of a room

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Matrix.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "GhostPower.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "GFXSystem.h"
#include "Ribbon.h"
#include "Target.h"
#include "geom3d.h"

/*
================
PowerCharm::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerCharm::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_timer2 = 0;
    m_power = 0;
    set_state(0);
    return 1;
}

// The colour of the spell
int calmr = 255;
int calmg = 0;
int calmb = 200;

/*
================
PowerCharm::execute

State 0 lets the effect of the howl off at the ghost's head, and sends a spell from there to the head of one person each frame, with a
light. In state 1 each spell that arrives is a hit. When all effects are over, the power ends
================
*/
void PowerCharm::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 109, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        DynamicLight *light_p;

        if (m_timer2 == 0) {                              // counts the people that were found
            Vec4 y_axis = actor_p->get_dir();
            Vec4 x_axis = y_axis.cross(geom3d::up);
            Vec4 z_axis = -x_axis.cross(y_axis);
            Matrix howl_mat;

            howl_mat.set_x_axis(x_axis);
            howl_mat.set_y_axis(y_axis);
            howl_mat.set_z_axis(z_axis);
            howl_mat.set_translation(pos);

            add_child(init_effect("Howl", howl_mat));

            sound_mgr.play_sfx(SFX_HAUNTER_CHARM, 1.0f, false, pos);
        }

        Vec4 colour(32.0f, 32.0f, 200.0f, 1.0f);

        light_p = new DynamicLight;
        light_p->set_name("Light");
        object_mgr.add_object(light_p);
        light_p->init(5, (Vec4 &) pos, 180.0f, colour, 0);

        Actor *target_actor_p;

        if (m_timer2 == 0) {
            target_actor_p = find_first_human(m_room, m_floor, 0);
            m_power = 1;                                  // counts the hits that are still to come
        } else {
            m_power++;
            target_actor_p = find_next_human(0);
        }
        if (target_actor_p) {
            generic_effect_s ed;

            ed.pos_p = &pos;
            ed.target_actor_p = target_actor_p;
            ed.r = calmr;
            ed.g = calmg;
            ed.b = calmb;
            ed.a = 255;
            ed.limb = target_actor_p->find_limb("MDL-jnt-HEADBONE");
            ed.velocity = 2.4f;
            ed.max_segs = 16.0f;
            ed.max_ribbons = 16.0f;
            trigger_generic_effect(ed, GFX_MESSAGE_NOTIFY, 0);

            m_timer2++;
        }
        if (!target_actor_p) {                            // that was the last one
            set_state(1);
        }
        break;
    }
    case 1:
        if (m_power > 0) {
            Target *target_p;
            gfx_message_e message = get_message((void **) &target_p);    // our name

            if (message == GFX_MESSAGE_NOTIFY) {
                FindpathStatus *fp_p = target_p->get_actor()->get_findpath_p();

                actor_p->get_ai_p()->power_hit_human((Npc *) target_p->get_actor(), ghosts[actor_p->m_panel_index].floor,
                        fp_p->get_face_on_room(), m_type);
                m_power--;

                if (m_power <= 0) {                       // everybody was hit: the ribbons fade
                    for (int i = 0; i < m_num_child_handles; i++) {
                        RibbonEffect *re_p = (RibbonEffect *) object_mgr.get_object_ptr(m_child_handles[i]);    // our name

                        if (re_p) {
                            if (re_p->is_kind_of(&RibbonEffect::m_classRibbonEffect)) {
                                if (!(re_p->get_flags() & 1)) {
                                    re_p->set_flags(1);
                                    re_p->set_life(150);
                                    re_p->set_fade_out_life(150);
                                }
                            }
                        }
                    }
                }
            }
        }

        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 241, 0);
        }
        break;
    }
}

/*
================
charm_callback

Somebody was hit by the spell: they get 10 points of health back, up to 100. charmed_life keeps how much they had, less one
================
*/
void charm_callback(Actor *actor_p)
{
    int panel_index = actor_p->m_panel_index;

    if (!humans[panel_index].busted) {
        humans[panel_index].charmed_life = humans[panel_index].health - 1.0f;

        humans[panel_index].health += 10.0f;
        if (humans[panel_index].health > 100.0f) {
            humans[panel_index].health = 100.0f;
        }
    }
}
