// Chillout.cpp -- the power that calms one person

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
#include "BaseBody.h"
#include "game.h"

/*
================
PowerChillout::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerChillout::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_timer0 = 0;
    m_timer1 = 0;
    m_timer3 = -1;
    m_timer2 = 0;
    set_state(0);
    return 1;
}

/*
================
PowerChillout::execute

State 0 looks for the person of the room that is nearest to the ghost, one each frame, and then sends a spell to their head. State 1
is the hit: they get health back, 10 points for each point that the power costs. State 2 waits until all effects are over, then the
power ends. The sound plays all the time
================
*/
void PowerChillout::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 106, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p;

        if (m_timer3 == -1) {                             // the sound that is playing
            m_timer3 = sound_mgr.play_sfx(SFX_HAUNTER_CHILLOUT, 1.0f, true, pos);
        }

        if (m_timer2 == 0) {                              // counts the people that were looked at
            target_actor_p = find_first_human(m_room, m_floor, 0);
        } else {
            target_actor_p = find_next_human(0);
        }
        if (target_actor_p) {
            Vec3 actor_pos = actor_p->get_pos();
            Vec3 target_actor_pos = (Vec3 &) target_actor_p->get_rendered_centre();
            const float dist = actor_pos.distance(target_actor_pos);    // our name

            if (m_timer2 == 0) {
                m_timer1 = (int) dist;
                m_timer0 = target_actor_p->get_handle();
            } else {
                if (dist < m_timer1) {
                    m_timer1 = (int) dist;
                    m_timer0 = target_actor_p->get_handle();
                }
            }
            m_timer2++;
        } else {
            if (m_timer2 != 0) {
                target_actor_p = (Actor *) object_mgr.get_object_ptr(m_timer0);
                m_timer2 = 0;
                trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);
                set_state(1);
            } else {
                set_state(2);
            }
        }
        break;
    }
    case 1: {
        Npc *human_p = (Npc *) object_mgr.get_object_ptr(m_timer0);
        Actor *human_actor_p = (Actor *) object_mgr.get_object_ptr(m_timer0);    // our name

        if (!human_actor_p->get_ai_p()->m_cando_uninterruptable) {
            float health_add;
            float freaked_out_check;

            actor_p->get_ai_p()->power_hit_human(human_p, m_floor, m_room, m_type);

            health_add = ghost_power_table[ghosts[ghost_panel_slot].power_p[ghosts[ghost_panel_slot].power_place].power_type].power * 10.0f;
            humans[human_p->m_panel_index].health += health_add;
            if (humans[human_p->m_panel_index].health > 100.0f) {
                humans[human_p->m_panel_index].health = 100.0f;
            }

            freaked_out_check = humans[human_p->m_panel_index].health > freaked_out_max ? humans[human_p->m_panel_index].health :
                    freaked_out_max;
            humans[human_p->m_panel_index].freaked_out = freaked_out_check;
        }

        set_state(2);
        break;
    }
    case 2:
        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 225, 0);

            if (m_timer3 != -1) {
                sound_mgr.platform_stop_looped_sfx(m_timer3);
            }
        }
        break;
    }
}

/*
================
chillout_callback

Somebody was hit by the spell: they calm down
================
*/
void chillout_callback(Actor *actor_p)
{
    actor_p->get_ai_p()->do_cando(cando_calm_effect);
}
