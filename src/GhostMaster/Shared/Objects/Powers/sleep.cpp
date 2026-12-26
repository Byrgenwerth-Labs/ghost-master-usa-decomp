// sleep.cpp -- the power that sends one person to sleep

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
PowerSleep::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerSleep::init(Actor *parent_p, power_e power_type, int floor, int room)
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
    m_timer2 = 0;
    m_timer3 = 0;

    set_state(0);
    return 1;
}

/*
================
PowerSleep::execute

State 0 looks for the person of the room that is nearest to the ghost and awake, one each frame. The power hits them at once, and a
spell flies to their head. State 2 waits until all effects are over, then the power ends
================
*/
void PowerSleep::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 111, 0);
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
                if (dist < m_timer1 && humans[target_actor_p->m_panel_index].sleep < 0.00001f) {
                    m_timer1 = (int) dist;
                    m_timer0 = target_actor_p->get_handle();
                }
            }
            m_timer2++;
        } else {
            if (m_timer2 != 0) {
                target_actor_p = (Actor *) object_mgr.get_object_ptr(m_timer0);

                actor_p->get_ai_p()->power_hit_human((Npc *) target_actor_p, m_floor, m_room, m_type);

                m_timer2 = 0;

                trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);

                set_state(1);
            } else {
                set_state(2);
            }
        }
        break;
    }
    case 1:
        set_state(2);
        break;
    case 2:
        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 199, 0);
        }
        break;
    }
}

/*
================
sleep_kill_current_cando

Takes somebody away from what they are doing, so that they can go to a bed
================
*/
void sleep_kill_current_cando(Actor *actor_p, AIHuman *ai_actor_p)
{
    actor_p->bubble_enable(bubble_sleep_id, BUBBLE_SLEEP, -1.0f);

    ai_actor_p->actor_stop_findpath();
    ai_actor_p->clear_waypoint_in_use();

    ai_actor_p->m_decision_p = ai_actor_p->m_waypoint_p;
    cando_reset_speech(actor_p, 0);
}

/*
================
sleep_callback

Somebody was hit by the spell. On a level with beds they go to a free one on their floor and sleep there. ce_bed_free is only used
in Circumstantial Evidence
================
*/
void sleep_callback(Actor *actor_p)
{
    AIHuman *ai_actor_p = (AIHuman *) actor_p->get_ai_p();    // our name

    if (game.get_level_number() == LEVEL_CUCKOOS_NEST) {
        sleep_kill_current_cando(actor_p, ai_actor_p);
        humans[actor_p->m_panel_index].sleep = 20.0f;
        humans[actor_p->m_panel_index].mind_control_cando = CANDO_SLEEP_LEFT;
    } else if (game.get_level_number() == LEVEL_CIRCUMSTANTIAL_EVIDENCE) {
        ce_bed_free = 1;

        if (ai_actor_p->find_cando_on_current_floor(CANDO_SLEEP_LEFT)) {
            sleep_kill_current_cando(actor_p, ai_actor_p);
            humans[actor_p->m_panel_index].sleep = 20.0f;
            humans[actor_p->m_panel_index].mind_control_cando = CANDO_SLEEP_LEFT;
        } else if (ai_actor_p->find_cando_on_current_floor(CANDO_SLEEP_RIGHT)) {
            sleep_kill_current_cando(actor_p, ai_actor_p);
            humans[actor_p->m_panel_index].sleep = 20.0f;
            humans[actor_p->m_panel_index].mind_control_cando = CANDO_SLEEP_RIGHT;
        } else {
            ce_bed_free = 0;
        }
    } else {
        if (ai_actor_p->find_cando_on_current_floor(CANDO_SLEEP_LEFT)) {
            sleep_kill_current_cando(actor_p, ai_actor_p);
            humans[actor_p->m_panel_index].sleep = 20.0f;
            humans[actor_p->m_panel_index].mind_control_cando = CANDO_SLEEP_LEFT;
        } else if (ai_actor_p->find_cando_on_current_floor(CANDO_SLEEP_RIGHT)) {
            sleep_kill_current_cando(actor_p, ai_actor_p);
            humans[actor_p->m_panel_index].sleep = 20.0f;
            humans[actor_p->m_panel_index].mind_control_cando = CANDO_SLEEP_RIGHT;
        }
    }

    actor_p->get_ai_p()->do_cando(cando_curious_one);
}
