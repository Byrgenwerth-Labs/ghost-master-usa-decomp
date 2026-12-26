// Leak.cpp -- the power that lures people with a fountain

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
PowerLeak::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerLeak::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    last_add = 0.0f;
    acceleration = 0.0f;

    m_timer1 = 0;
    m_timer3 = -1;
    m_timer2 = 0;
    set_state(0);
    return 1;
}

/*
================
PowerLeak::execute

State 0 begins with a fountain at the ghost and its sound, and sends a spell from there to the head of one person of the level each
frame. In state 1 the first two people that it reaches and who can be lured are hit, then the spells fade. The power ends when all
effects are over, or when the ghost moves
================
*/
void PowerLeak::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 109, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        Actor *target_actor_p;

        orig_pos = actor_p->get_pos();

        Vec3 pos = actor_p->get_pos();

        pos.y += 6.0f;

        if (m_timer1 == 0) {
            handle_num = run_effect("FOUNTAIN", orig_pos, NULL);
            add_child(handle_num);

            m_timer1 = 1;
        }

        if (m_timer3 == -1) {                             // the sound that is playing
            m_timer3 = sound_mgr.play_sfx(SFX_HAUNTER_LEAK, 1.0f, true, orig_pos);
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

            m_timer2++;
        } else {
            set_state(1);
            m_power = 2;                                  // so many people can still be lured
        }
        break;
    }
    case 1:
        if (m_power > 0) {
            Target *target_p;
            gfx_message_e message = get_message((void **) &target_p);    // our name

            if (message == GFX_MESSAGE_NOTIFY && humans[target_p->get_actor()->m_panel_index].attractable) {
                target_p->get_actor()->get_findpath_p();  // the result isn't read
                orig_pos = actor_p->get_pos();

                actor_p->get_ai_p()->power_hit_human((Npc *) target_p->get_actor(), -1, -1, m_type, (Vec4 *) &orig_pos);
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

        if (all_child_handles_finished() || actor_p->m_moving) {
            actor_p->set_pos(orig_pos);
            printf("KILLED GHOST POWER!\n");

            if (m_timer3 != -1) {
                sound_mgr.platform_stop_looped_sfx(m_timer3);
            }
            object_mgr.remove_object(this, __FILE__, 234, 0);
        }
        break;
    }
}

/*
================
leak_callback

Somebody was hit by the spell: they get curious, with a bubble that shows water
================
*/
void leak_callback(Actor *actor_p)
{
    actor_p->get_ai_p()->do_cando(cando_curious_one);

    actor_p->bubble_enable(bubble_leak_id, BUBBLE_ATTRACT, -1.0f);
}
