// SwapPlaces.cpp -- the power that lets a ghost and a person change places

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
start_ghost_moving

Sends a ghost to pos. It flies there as a ray of light, with a trail and a light around it
================
*/
void start_ghost_moving(Actor *ghost_p, Vec3 &pos)
{
    LightRay *lr_p;
    DynamicLight *light_p;

    AIGhost *ai_ghost_p = (AIGhost *) ghost_p->get_ai_p();    // our name

    ai_ghost_p->actor_set_waypoint_target((Vec4 &) pos, 25.0f);
    ai_ghost_p->m_state_fp = &AIGhost::init_move_to_target;

    lr_p = new LightRay;
    lr_p->set_name("LightRay");
    object_mgr.add_object(lr_p);
    lr_p->init(pos, 64, LIGHTRAY_B_GHOST_MOVE);

    ghosts[ghost_p->m_panel_index].move_particle_handle = lr_p->get_handle();

    trigger_appear_effect((Vec3 &) ghost_p->get_rendered_centre());

    obj_handle handle = run_effect("LightTrail", ghost_p->get_pos(), NULL);    // our name
    Entity *trail_p = (Entity *) object_mgr.get_object_ptr(handle);    // our name

    if (trail_p) {
        lr_p->add_child_entity(*trail_p);
    }

    Vec4 colour3(32.0f, 32.0f, 128.0f, 1.0f);

    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(0, (Vec4 &) ghost_p->get_pos(), 180.0f, colour3, 0);
    lr_p->add_child_entity(*light_p);

    ghost_p->set_bar_drawing(0);
    ghosts[ghost_p->m_panel_index].moving = 1;
}

/*
================
start_human_moving

Sends a person to pos. With the urgency 3 they fly there as a ray of light, as the ghost does, and target_human_p gets the handle of
the ray. With any other they walk
================
*/
void start_human_moving(TargetActor *target_human_p, Vec3 &pos, int urgency)
{
    Actor *human_p = target_human_p->actor_p;
    LightRay *lr_p;
    DynamicLight *light_p;

    AIHuman *ai_human_p = (AIHuman *) human_p->get_ai_p();    // our name

    ai_human_p->actor_set_waypoint_target((Vec4 &) pos, 25.0f);
    ai_human_p->m_state_fp = &AIHuman::init_move_to_target;

    humans[human_p->m_panel_index].urgency = urgency;

    if (urgency != 3) {
        target_human_p->effect_handle = 0;
        return;
    }

    lr_p = new LightRay;
    lr_p->set_name("LightRay");
    object_mgr.add_object(lr_p);
    lr_p->init(pos, 64, LIGHTRAY_B_GHOST_MOVE);

    target_human_p->effect_handle = lr_p->get_handle();

    trigger_appear_effect((Vec3 &) human_p->get_rendered_centre());

    obj_handle handle = run_effect("LightTrail", human_p->get_pos(), NULL);    // our name
    Entity *trail_p = (Entity *) object_mgr.get_object_ptr(handle);    // our name

    if (trail_p) {
        lr_p->add_child_entity(*trail_p);
    }

    Vec4 colour3(32.0f, 32.0f, 128.0f, 1.0f);

    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(0, (Vec4 &) human_p->get_pos(), 180.0f, colour3, 0);
    lr_p->add_child_entity(*light_p);

    human_p->set_bar_drawing(0);
}

/*
================
PowerSwapPlaces::init

The person is the one that the player has chosen in the panel. They stop what they are doing, and wait. Returns 0 when no level is
loaded, when they are on another floor, or when they are a witch who notices the ghost
================
*/
lbool PowerSwapPlaces::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    if (humans[target_actor.actor_p->m_panel_index].witch && (humans[target_actor.actor_p->m_panel_index].witch_detect_count > 0.00001 ||
            humans[target_actor.actor_p->m_panel_index].witch_attack_count < 0.00001)) {
        Vec4 pos = parent_p->get_pos();

        target_actor.actor_p->get_ai_p()->actor_set_witch_defend(1, &pos);
        return 0;
    }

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

    target_actor.effect2_handle = humans[target_actor.actor_p->m_panel_index].urgency;    // put back at the end

    if (target_actor.actor_p->m_bubble_handle) {
        Entity *bubble_p = (Entity *) object_mgr.get_object_ptr(target_actor.actor_p->m_bubble_handle);    // our name

        if (bubble_p) {
            bubble_p->set_flag(ENT_FLAG_ENT_HIDDEN);
        }
    }

    return 1;
}

/*
================
PowerSwapPlaces::execute

Waits for a second, then ghost and person can't be seen and set off for each other's place (state 4). When the person has arrived, they
go on with what people do, and the power ends
================
*/
void PowerSwapPlaces::execute()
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

            actor_p->set_render_body(false);
            target_actor.actor_p->set_render_body(false);

            if (m_timer3 == 0) {
                ai_human_p->actor_stop_findpath();
                ai_human_p->clear_waypoint_in_use();
                cando_reset_speech(target_actor.actor_p, 0);

                Vec3 actor_pos = actor_p->get_pos();
                Vec3 target_pos = target_actor.actor_p->get_pos();

                start_human_moving(&target_actor, actor_pos, 3);
                start_ghost_moving(actor_p, target_pos);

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
            object_mgr.remove_object(target_actor.effect_handle, __FILE__, 383, 0);
            target_actor.effect_handle = 0;

            Vec3 pos = target_actor.actor_p->get_pos();

            trigger_appear_effect(pos);
            target_actor.actor_p->set_render_body(true);
            target_actor.actor_p->set_bar_drawing(2);
            ai_human_p->m_cando_uninterruptable = 0;
            ai_human_p->clear_waypoint_in_use();
            ai_human_p->m_waypoint_p = ai_human_p->m_decision_p = NULL;
            ai_human_p->m_state_fp = &AIHuman::init_ai_decision;
        }

        if (!target_actor.effect_handle) {
            humans[target_actor.actor_p->m_panel_index].urgency = target_actor.effect2_handle;

            if (is_a_witch_doing_witchy_thing(target_actor.actor_p)) {
                target_actor.actor_p->get_ai_p()->actor_set_witch_defend(0, NULL);

                humans[target_actor.actor_p->m_panel_index].witch_defend_delay =
                        humans[target_actor.actor_p->m_panel_index].witch_detect_count =
                        humans[target_actor.actor_p->m_panel_index].witch_defend_count =
                        humans[target_actor.actor_p->m_panel_index].witch_attack_count = 0.0f;
            } else {
                if (target_actor.actor_p->m_bubble_handle) {
                    Entity *bubble_p = (Entity *) object_mgr.get_object_ptr(target_actor.actor_p->m_bubble_handle);    // our name

                    if (bubble_p) {
                        bubble_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
                    }
                }
            }

            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 427, 0);
        }
        break;
    }
}
