// Swarm.cpp -- the power that sends a swarm of insects at the people of a room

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

/*
================
PowerSwarm::init

Counts as a hit for everybody in the ghost's room at once. Returns 0 when no level is loaded
================
*/
lbool PowerSwarm::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    m_timer2 = 0;
    set_state(0);
    return 1;
}

/*
================
PowerSwarm::execute

State 0 lets the swarm out, and sends a spell from the ghost to the head of one person each frame. State 1 waits until all effects
are over, then the power ends
================
*/
void PowerSwarm::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 103, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        Vec3 pos = actor_p->get_pos();
        Actor *target_actor_p;

        pos.y += 2.0f;

        if (m_timer2 == 0) {                              // counts the people that were found
            add_child(run_effect("Swarm", pos, NULL));

            sound_mgr.play_sfx(SFX_HAUNTER_THUNDER_3, 1.0f, false, pos);
        }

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
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 155, 0);
        }
        break;
    }
}
