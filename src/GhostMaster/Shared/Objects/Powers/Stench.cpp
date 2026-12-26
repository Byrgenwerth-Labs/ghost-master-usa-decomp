// Stench.cpp -- the power that lures people with a smell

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

/*
================
PowerStench::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerStench::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    target_handle = NULL;
    effect_handle = NULL;
    num_mortals = 0;
    m_timer1 = 0;
    m_timer2 = 0;
    set_state(2);
    return 1;
}

/*
================
PowerStench::execute

Begins in state 2, with the sound. State 0 lets the smell rise at the ghost, and sends a spell from there to the head of one person of
the level each frame. In state 1 the first four people that it reaches and who can be lured are hit, then the spells fade. When all
effects are over, the power ends
================
*/
void PowerStench::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        if (target_handle) {
            dbg_free(target_handle);
        }
        if (effect_handle) {
            dbg_free(effect_handle);
        }
        object_mgr.remove_object(this, __FILE__, 115, 0);
        return;
    }

    switch (get_state()) {
    case 2:
        sound_mgr.play_sfx(SFX_HAUNTER_STENCH, 1.0f, false, actor_p->get_pos());
        set_state(0);
        // and on with state 0
    case 0: {
        Vec3 pos = actor_p->get_pos();
        Actor *target_actor_p;

        pos.y += 6.0f;

        if (m_timer1 == 0) {
            add_child(run_effect("STENCH", pos, NULL));
            m_timer1 = 1;
        }

        if (m_timer2 == 0) {                              // counts the people that were found
            target_actor_p = find_first_human_in_scene();
        } else {
            target_actor_p = find_next_human_in_scene();
        }
        if (target_actor_p) {
            generic_effect_s ed;

            ed.pos_p = &pos;
            ed.target_actor_p = target_actor_p;
            ed.r = 40;
            ed.g = 40;
            ed.b = 200;
            ed.a = 255;
            ed.limb = target_actor_p->find_limb("MDL-jnt-HEADBONE");
            ed.velocity = 0.8f;
            ed.max_segs = 32.0f;
            ed.max_ribbons = 8.0f;
            trigger_generic_effect(ed, GFX_MESSAGE_NOTIFY, 1);

            printf("Stench Targetting '%s'\n", target_actor_p->get_name());

            m_timer2++;
        } else {
            set_state(1);
            m_power = 4;                                  // so many people can still be lured
        }
        break;
    }
    case 1:
        if (m_power > 0) {
            Target *target_p;
            gfx_message_e message = get_message((void **) &target_p);    // our name

            if (message == GFX_MESSAGE_NOTIFY && humans[target_p->get_actor()->m_panel_index].attractable) {
                target_p->get_actor()->get_findpath_p();  // the result isn't read

                actor_p->get_ai_p()->power_hit_human((Npc *) target_p->get_actor(), -1, -1, m_type);
                m_power--;

                if (m_power <= 0) {                       // enough: the ribbons fade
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
            if (target_handle) {
                dbg_free(target_handle);
            }
            if (effect_handle) {
                dbg_free(effect_handle);
            }
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 235, 0);
        }
        break;
    }
}

/*
================
stench_callback

Somebody was hit by the spell: they get curious, with a bubble that shows the smell
================
*/
void stench_callback(Actor *actor_p)
{
    actor_p->get_ai_p()->do_cando(cando_curious_one);

    actor_p->bubble_enable(bubble_stench_id, BUBBLE_ATTRACT, -1.0f);
}
