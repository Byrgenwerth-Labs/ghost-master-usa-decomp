// Apparition.cpp -- the power that lets the ghost itself appear to one person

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
PowerApparition::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerApparition::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    set_state(0);
    return 1;
}

/*
================
PowerApparition::execute

State 0 looks for the person of the room that is nearest to the ghost, one each frame, and then sends a spell to their head while the
ghost fades. The spell is a hit when it arrives, in state 1. State 2 waits until all effects are over, then the power ends
================
*/
void PowerApparition::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 103, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p;

        if (m_timer2 == 0) {                              // counts the people that were looked at
            target_actor_p = find_first_human(m_room, m_floor, 1);
        } else {
            target_actor_p = find_next_human(1);
        }
        if (target_actor_p) {
            Vec3 actor_pos = actor_p->get_pos();
            Vec3 target_actor_pos = target_actor_p->get_pos();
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
                actor_p->set_fade_data(0.1f, 0.6f, 1.0f);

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
        Target *target_p;
        gfx_message_e message = get_message((void **) &target_p);    // our name

        if (message == GFX_MESSAGE_NOTIFY) {
            Npc *human_p = (Npc *) object_mgr.get_object_ptr(m_timer0);    // our name

            actor_p->get_ai_p()->power_hit_human(human_p, m_floor, m_room, m_type);

            set_state(2);
        }
        break;
    }
    case 2:
        if (all_child_handles_finished()) {
            actor_p->set_fade_data(-0.1f, 0.6f, 1.0f);

            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 199, 0);
        }
        break;
    }
}

/*
================
apparition_callback

Somebody was hit by the spell: they are scared
================
*/
void apparition_callback(Actor *actor_p)
{
    actor_p->get_ai_p()->do_cando(cando_scared);
}
