// Faint.cpp -- the power that makes one person faint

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
PowerFaint::init

Notes the room and the ghost. Witches in the room turn to the ghost to defend themselves, unless they are attacking at the moment.
Returns 0 when no level is loaded
================
*/
lbool PowerFaint::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    for (int i = 0; i < num_humans; i++) {
        if (humans[i].witch) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

            if (actor_p) {
                FindpathStatus *fp_p = actor_p->get_findpath_p();    // our name

                if (fp_p) {
                    if (fp_p->get_face_on_floor() == floor && fp_p->get_face_on_room() == room) {
                        if (humans[i].witch_attack_count < 0.00001f) {
                            Vec4 pos = parent_p->get_pos();

                            actor_p->get_ai_p()->actor_set_witch_defend(1, &pos);

                            actor_p->m_hit_by_frame[actor_p->m_hit_which_frame] = parent_p->get_ai_p()->m_hit_by_frame;

                            actor_p->m_hit_which_frame++;
                            if (actor_p->m_hit_which_frame >= 8) {
                                actor_p->m_hit_which_frame = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    return 1;
}

/*
================
PowerFaint::execute

State 0 begins with the sound and looks for the person of the room that is nearest to the ghost, one each frame. Then it sends a spell
to their head. State 1 is the hit, and state 2 waits until all effects are over, then the power ends
================
*/
void PowerFaint::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 141, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p;

        if (m_timer3 == 0) {                              // set when the sound has begun
            sound_mgr.play_sfx(SFX_HAUNTER_APPARITION, 1.0f, false, pos);
            m_timer3 = 1;
        }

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
        Npc *human_p = (Npc *) object_mgr.get_object_ptr(m_timer0);    // our name

        actor_p->get_ai_p()->power_hit_human(human_p, ghosts[actor_p->m_panel_index].floor, ghosts[actor_p->m_panel_index].room, m_type);

        set_state(2);
        break;
    }
    case 2:
        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 234, 0);
        }
        break;
    }
}

/*
================
faint_callback

Somebody was hit by the spell: they faint
================
*/
void faint_callback(Actor *actor_p)
{
    actor_p->get_ai_p()->do_cando(cando_faint);
}
