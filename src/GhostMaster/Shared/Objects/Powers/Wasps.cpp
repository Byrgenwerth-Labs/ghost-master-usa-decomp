// Wasps.cpp -- the wasps, one swarm for each person, who follow the people of a room and go back to their hive

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Matrix.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "BaseBody.h"
#include "GhostPower.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "game.h"
#include "Objective.h"

int wasp_loop_sfx_handle = -1;

/*
================
PowerWasps::init

Begins with a swarm at the hive, and makes the table with a swarm for each person. Returns 0 when no level is loaded
================
*/
lbool PowerWasps::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    add_child(m_timer0 = run_effect("WASPS", parent_p->get_pos(), NULL));  // here the handle of the first swarm

    wasps_p = (following_wasps_t *) dbg_malloc(0, num_humans * sizeof(following_wasps_t), 90, __FILE__, NULL);

    for (int counter = 0; counter < num_humans; counter++) {
        wasps_p[counter].m_wasps_handle = wasps_p[counter].m_mortal_handle = 0;
        wasps_p[counter].return_to_hive = 0;
    }

    wasp_idle_waypoint = find_cando(CANDO_END, floor);

    m_timer1 = 0;
    m_timer2 = 0;
    m_timer3 = 0;

    set_state(0);
    done_wasp_camera = 0;

    wasp_loop_sfx_handle = -1;

    return 1;
}

/*
================
PowerWasps::execute

State 0 sends a swarm to everybody of the room who comes nearer than 80 to the hive, the actor that the power belongs to, and has something
to do there. The swarms follow their person until one is farther than 200 away, then they fly back to the hive. The first time that a person
who is lured or on the way to the toilet comes nearer than 100, there is a camera for it. State 1 lets the first swarm fly to its waypoint,
state 2 takes it away for a while, state 3 lets it come back, and state 4 fly home again
================
*/
void PowerWasps::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);

    Vec3 wasp_idle_pos(wasp_idle_waypoint->point_x, wasp_idle_waypoint->point_y, wasp_idle_waypoint->point_z);

    if (!actor_p) {
        for (int counter = 0; counter < num_humans; counter++) {
            if (wasps_p[counter].m_wasps_handle) {
                object_mgr.remove_object(wasps_p[counter].m_wasps_handle, __FILE__, 132, 0);
            }
        }
        if (wasps_p) {
            dbg_free(wasps_p);
        }
        object_mgr.remove_object(m_timer0, __FILE__, 138, 0);
        object_mgr.remove_object(this, __FILE__, 140, 0);
        if (wasp_loop_sfx_handle != -1) {
            sound_mgr.platform_stop_looped_sfx(wasp_loop_sfx_handle);
        }
        return;
    }

    if (wasp_loop_sfx_handle == -1) {
        wasp_loop_sfx_handle = sound_mgr.play_sfx(SFX_SF_BEES, 1.0f, true, actor_p->get_pos());
    }

    switch (get_state()) {
    case 0: {
        Actor *target_actor_p;

        if (m_timer2 == 0) {                              // counts the people that were found
            target_actor_p = find_first_human(m_room, m_floor, 1);
        } else {
            target_actor_p = find_next_human(1);
        }
        if (target_actor_p) {
            Vec4 pos = target_actor_p->get_pos();

            pos.y = actor_p->get_pos().y;

            if (!done_wasp_camera) {
                if (actor_p->get_pos().distance(pos) < 100.0f) {
                    if (!wasps_p[target_actor_p->m_panel_index].m_wasps_handle) {
                        if (target_actor_p->get_ai_p()->m_decision_p) {
                            if (stristr(target_actor_p->get_ai_p()->m_decision_p->waypoint_name, "CANDO_CURIOUS_ONE") ||
                                    stristr(target_actor_p->get_ai_p()->m_decision_p->waypoint_name, "CANDO_TOILET")) {
                                done_wasp_camera = 1;
                                if (!game.objective()->get_game_cams()) {
                                    game.objective()->set_game_cams(666);
                                }
                            }
                        }
                    }
                }
            }

            if (actor_p->get_pos().distance(pos) < 80.0f) {
                if (!wasps_p[target_actor_p->m_panel_index].m_wasps_handle) {
                    if (target_actor_p->get_ai_p()->m_decision_p) {
                        if (!stristr(target_actor_p->get_ai_p()->m_decision_p->waypoint_name, "CANDO_USE_INSECTISIDE")) {
                            target_actor_p->get_ai_p()->actor_set_human_scared_NO_react(1);
                            humans[target_actor_p->m_panel_index].freaked_out = 29.0f;

                            add_child(wasps_p[target_actor_p->m_panel_index].m_wasps_handle = run_effect("WASPS", actor_p->get_pos(),
                                    NULL));
                            wasps_p[target_actor_p->m_panel_index].m_mortal_handle = target_actor_p->get_handle();

                            sound_mgr.play_sfx(SFX_SF_BEES_ANGRY, 1.0f, false, target_actor_p->get_pos());
                        }
                    }
                }
            }
            m_timer2++;
        }
        if (!target_actor_p) {
            m_timer2 = 0;
        }

        for (int counter = 0; counter < num_humans; counter++) {
            Actor *wasps_actor_p;
            Actor *mortal_actor_p;

            wasps_actor_p = (Actor *) object_mgr.get_object_ptr(wasps_p[counter].m_wasps_handle);
            mortal_actor_p = (Actor *) object_mgr.get_object_ptr(wasps_p[counter].m_mortal_handle);
            if (wasps_actor_p && mortal_actor_p) {
                Vec4 pos = wasps_actor_p->get_pos();

                pos.y = actor_p->get_pos().y;

                float dist = actor_p->get_pos().distance(pos);    // our name

                if (dist < 200.0f && !wasps_p[counter].return_to_hive) {
                    Vec3 target_pos = *(Vec3 *) mortal_actor_p->m_skeleton_matrix_p[mortal_actor_p->find_limb("MDL-jnt-HEADBONE")].
                            m_elements.m_4x4[3];

                    Vec3 wasps_pos = wasps_actor_p->get_pos();
                    Vec3 dir = target_pos - wasps_pos;

                    wasps_pos += dir * 0.1f;
                    wasps_actor_p->set_pos(wasps_pos);
                } else {
                    wasps_p[counter].return_to_hive = 1;

                    Vec3 target_pos = actor_p->get_pos();
                    Vec3 wasps_pos = wasps_actor_p->get_pos();
                    Vec3 dir = target_pos - wasps_pos;

                    wasps_pos += dir * 0.1f;
                    wasps_actor_p->set_pos(wasps_pos);

                    wasps_pos.y = actor_p->get_pos().y;
                    if (actor_p->get_pos().distance(wasps_pos) < 5.0f) {
                        object_mgr.remove_object(wasps_p[counter].m_wasps_handle, __FILE__, 276, 0);
                        wasps_p[counter].m_wasps_handle = 0;
                        wasps_p[counter].m_mortal_handle = 0;
                        wasps_p[counter].return_to_hive = 0;
                    }
                }
            }
        }
        break;
    }
    case 1: {
        Actor *wasps_actor_p = (Actor *) object_mgr.get_object_ptr(m_timer0);    // our name
        Vec3 wasps_pos = wasps_actor_p->get_pos();
        Vec3 dir = wasp_idle_pos - wasps_pos;

        wasps_pos += dir * 0.01f;
        wasps_actor_p->set_pos(wasps_pos);

        if (wasps_actor_p->get_pos().distance(wasp_idle_pos) < 50.0f) {
            set_state(2);
        }
        break;
    }
    case 2:
        if (m_timer0) {
            object_mgr.remove_object(m_timer0, __FILE__, 319, 0);
            m_timer0 = 0;
        }

        if (m_timer1 && g_panel_p->check_time_passed(m_timer1, 1)) {
            set_state(3);
        }
        break;
    case 3:
        add_child(m_timer0 = run_effect("WASPS", wasp_idle_pos, NULL));
        m_timer1 = 0;

        set_state(4);
        break;
    case 4: {
        Actor *wasps_actor_p = (Actor *) object_mgr.get_object_ptr(m_timer0);    // our name
        Vec3 target_pos = actor_p->get_pos();
        Vec3 wasps_pos = wasps_actor_p->get_pos();
        Vec3 dir = target_pos - wasps_pos;

        wasps_pos += dir * 0.01f;
        wasps_actor_p->set_pos(wasps_pos);

        wasps_pos.y = actor_p->get_pos().y;
        if (actor_p->get_pos().distance(wasps_pos) < 5.0f) {
            set_state(0);
        }
        break;
    }
    }
}
