// TheCalling.cpp -- the power that calls one person to the ghost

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
#include "Findpath.h"
#include "AppTimer.h"

/*
================
PowerTheCalling::init

The person is the one that the player has chosen in the panel. They stop what they are doing, and wait. Returns 0 when no level is
loaded, or when they are on another floor
================
*/
lbool PowerTheCalling::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    target_actor.actor_p = (Actor *) object_mgr.get_object_ptr(humans[human_panel_slot].npc_handle);

    FindpathStatus *fp_p = target_actor.actor_p->get_findpath_p();    // our name

    if (!fp_p || fp_p->get_face_on_floor() != floor) {
        return 0;
    }
    parent_p->get_ai_p()->power_hit_humans_in_room(ghosts[parent_p->m_panel_index].floor, ghosts[parent_p->m_panel_index].room,
            power_type);

    m_timer0 = 0;
    m_timer1 = 0;
    m_timer2 = 0;
    m_timer3 = 0;
    set_state(0);

    AIHuman *ai_human_p = (AIHuman *) target_actor.actor_p->get_ai_p();    // our name

    ai_human_p->actor_stop_findpath();
    ai_human_p->clear_waypoint_in_use();
    if (ai_human_p->m_state_fp == &AIHuman::sleep) {
        ai_human_p->stop_sleeping();
    }
    cando_reset_speech(target_actor.actor_p, 0);
    ai_human_p->do_cando(cando_stand_bewildered);
    target_actor.current_cando_p = ai_human_p->m_present_cando_p;
    ai_human_p->m_cando_uninterruptable = 1;
    return 1;
}

/*
================
PowerTheCalling::execute

Waits for a second, then the person sets off for the ghost (state 4). When they have arrived, they go on with what people do, and the
power ends
================
*/
void PowerTheCalling::execute()
{
    AIHuman *ai_human_p;

    ai_human_p = (AIHuman *) target_actor.actor_p->get_ai_p();

    switch (get_state()) {
    case 0:
        set_state(1);
        break;
    case 1:
        if (target_actor.actor_p) {
            m_timer2 = (int) app_timer.get_total_time();
        }
        set_state(2);
        break;
    case 2:
        if (m_timer2 != 0 && m_timer2 + 1.0f < app_timer.get_total_time()) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);    // our name

            if (m_timer3 == 0) {
                ai_human_p->actor_stop_findpath();
                ai_human_p->clear_waypoint_in_use();
                cando_reset_speech(target_actor.actor_p, 0);

                Vec3 actor_pos = actor_p->get_pos();

                start_human_moving(&target_actor, actor_pos, 1);

                m_timer3 = 1;
                set_state(4);
            }
        }
        break;
    case 4:
        navigate_status_e nav_state;
        findpath_status_e fp_state;

        if (target_actor.effect_handle) {
            Entity *effect_p = (Entity *) object_mgr.get_object_ptr(target_actor.effect_handle);    // our name
            Vec3 pos = target_actor.actor_p->get_pos();

            pos.y += 30.0f;
            effect_p->teleport(pos);
        }

        FindpathStatus *fp_p = target_actor.actor_p->get_findpath_p();    // our name

        nav_state = fp_p->get_navigation_state();
        fp_state = fp_p->get_findpath_state();
        if (ai_human_p->m_state_fp != &AIHuman::move_to_target || (nav_state == WAITING && fp_state == IDLE)) {
            object_mgr.remove_object(target_actor.effect_handle, __FILE__, 263, 0);
            target_actor.effect_handle = 0;

            Vec3 pos = target_actor.actor_p->get_pos();

            trigger_appear_effect(pos);

            target_actor.actor_p->set_bar_drawing(2);
            ai_human_p->m_cando_uninterruptable = 0;
            ai_human_p->clear_waypoint_in_use();
            ai_human_p->m_waypoint_p = ai_human_p->m_decision_p = NULL;
            ai_human_p->m_state_fp = &AIHuman::init_ai_decision;
        }

        if (!target_actor.effect_handle) {
            humans[target_actor.actor_p->m_panel_index].urgency = 0;

            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 283, 0);
        }
        break;
    }
}
