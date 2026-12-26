// FrozenStiff.cpp -- the power that freezes the people of a room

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
PowerFrozenStiff::init

Counts as a hit for everybody in the ghost's room at once. Returns 0 when no level is loaded
================
*/
lbool PowerFrozenStiff::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    m_timer3 = -1;
    m_timer2 = 0;
    set_state(0);
    return 1;
}

/*
================
PowerFrozenStiff::execute

State 0 begins with the sound, sends a spell from the ghost's head to the head of one person each frame, and then lets off the effect
of the frost at the ghost. State 1 waits until all effects are over, then the power ends
================
*/
void PowerFrozenStiff::execute()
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
            m_timer3 = sound_mgr.play_sfx(SFX_HAUNTER_FROZENSTIFF, 1.0f, false, pos);
        }

        if (m_timer2 == 0) {                              // counts the people that were found
            target_actor_p = find_first_human(m_room, m_floor, 1);
        } else {
            target_actor_p = find_next_human(1);
        }
        if (target_actor_p) {
            trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);
            m_timer2++;
        } else {
            m_timer2 = 0;

            int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
            Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
            Vec4 dir = actor_p->get_dir();                // nothing reads it
            Matrix matm = actor_p->get_matrix();

            matm.set_translation(pos);

            add_child(init_effect("Frozen", matm));

            set_state(1);
        }
        break;
    }
    case 1:
        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 171, 0);
        }
        break;
    }
}

/*
================
frozen_stiff_callback

Somebody was hit by the spell: ice and snow around them, and they stand still
================
*/
void frozen_stiff_callback(Actor *actor_p)
{
    Vec3 pos = actor_p->get_pos();

    pos.y += 30.0f;
    run_effect("FROZENSTIFF", pos, NULL);

    pos.y += 50.0f;
    run_effect("SNOW", pos, NULL);

    actor_p->get_ai_p()->do_cando(cando_frozen_stiff);
}
