// ThunderClap.cpp -- the power that frightens the people of a room with a clap of thunder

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
#include "AppTimer.h"
#include "game.h"

/*
================
PowerThunderclap::init

Counts as a hit for everybody in the ghost's room at once. Returns 0 when no level is loaded
================
*/
lbool PowerThunderclap::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    parent_p->get_ai_p()->power_hit_humans_in_room(ghosts[parent_p->m_panel_index].floor, ghosts[parent_p->m_panel_index].room,
            power_type);

    m_timer3 = 100;
    m_timer2 = 0;
    set_state(0);
    return 1;
}

/*
================
PowerThunderclap::execute

State 0 lets the effect of the thunder off at the ghost's head, and sends a spell from there to the head of one person each frame, with
a light. State 1 waits until all effects are over, then the power ends
================
*/
void PowerThunderclap::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 108, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        DynamicLight *light_p;

        if (m_timer2 == 0) {                              // counts the people that were found
            Vec4 dir = actor_p->get_dir();                // nothing reads it
            Matrix matm = actor_p->get_matrix();

            matm.set_translation(pos);

            add_child(init_effect("BatHit", matm));

            sound_mgr.play_sfx(SFX_HAUNTER_THUNDER_3, 1.0f, false, pos);
        }

        Vec4 colour(32.0f, 32.0f, 200.0f, 1.0f);

        light_p = new DynamicLight;
        light_p->set_name("Light");
        object_mgr.add_object(light_p);
        light_p->init(5, (Vec4 &) pos, 180.0f, colour, 0);

        Actor *target_actor_p;

        if (m_timer2 == 0) {
            target_actor_p = find_first_human(m_room, m_floor, 1);
        } else {
            target_actor_p = find_next_human(1);
        }
        if (target_actor_p) {
            trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);
            m_timer2++;
        }
        if (!target_actor_p) {                            // that was the last one
            set_state(1);
        }
        break;
    }
    case 1:
        if (all_child_handles_finished()) {
            if (game.get_level_number() == LEVEL_GHOULROOM) {
                if (tutorial_stage == TUTORIAL_STAGE_8) {
                    tutorial_start_time = app_timer.get_total_time();
                }
            }
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 195, 0);
        }
        break;
    }
}
