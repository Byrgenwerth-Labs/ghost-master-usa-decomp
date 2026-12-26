// BlowFuse.cpp -- the power that blows the fuse, so that all lights of the level go out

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
#include "GFXSystem.h"
#include "SplineEffect.h"
#include "Target.h"

/*
================
PowerBlowFuse::init

Looks for the first electrical thing of the level. Returns 0 when there is none, when the room is dark already, or when no level is
loaded
================
*/
lbool PowerBlowFuse::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    if (!current_scene_p->floors_p[floor].rooms_p[room].light_on) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_fetter_p = find_first_fetter(FETTER_ELECTRICAL, NULL, m_fetter_handle);
    if (!m_fetter_p) {
        return 0;
    }

    Vec4 pos = parent_p->get_pos();

    sound_mgr.play_sfx(SFX_HAUNTER_NOISE_SHOCK, 1.0f, false, pos);

    m_timer0 = 1;
    m_timer1 = 0;
    m_timer2 = 0;

    set_state(0);

    return 1;
}

/*
================
PowerBlowFuse::execute

State 0 sends a spell from the ghost's head to one person of the room each frame, then sparks begin to fly from the head. State 1 lets them
follow the head until all effects are over. State 2 lets an arc leap from the head to the electrical thing. When it is over, state 3 switches
off the lights in all rooms, which counts as a hit for everybody in the ghost's room, and the power ends
================
*/
void PowerBlowFuse::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);

    char limb_name[] = "MDL-jnt-HEADBONE";

    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 125, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p;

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

            int limb = actor_p->find_limb(limb_name);     // our name
            Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

            actor_pos.y += 5.0f;

            add_child(m_timer3 = run_effect("EARSPARKS", actor_pos, NULL));    // here the handle of the effect

            set_state(1);
        }
        break;
    }
    case 1: {
        if (all_child_handles_finished()) {
            set_state(2);
            break;
        }

        int limb = actor_p->find_limb(limb_name);         // our name
        Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Entity *effect_p = (Entity *) object_mgr.get_object_ptr(m_timer3);    // our name

        actor_pos.y += 5.0f;
        effect_p->set_pos(actor_pos);
        break;
    }
    case 2: {
        int limb = actor_p->find_limb(limb_name);         // our name
        Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Vec3 &fetter_pos = (Vec3 &) m_fetter_p->locator_p->m_position;    // our name

        add_child(run_effect("Spark", fetter_pos, NULL));

        add_child(run_effect("Elec_Point", actor_pos, NULL));
        add_child(run_effect("Elec_Point", fetter_pos, NULL));

        Vec4 n = actor_pos;                               // the places of the arc, from the head to the thing
        Vec4 dir = fetter_pos - n;
        float len = dir.length();                         // our name

        dir *= 1.0f / len;
        dir *= len / 5.0f;

        Vec4 nodes[6];

        for (int i = 0; i < 6; i++) {
            nodes[i] = n;
            n += dir;
        }

        SplineEffect *se_p;

        se_p = new SplineEffect;
        se_p->set_name("SplineEffect");
        object_mgr.add_object(se_p);
        se_p->init((Vec3 &) nodes[0], 6, nodes, 0);
        se_p->set_min_max_width(8.0f, 8.0f);
        se_p->set_life(100);
        se_p->set_fade_in_life(40);
        se_p->set_fade_out_life(40);
        se_p->set_behaviour(SPLINE_B_SPARKS);
        se_p->load_texture("StandAloneTex\\FetterTether.tga", 0);
        se_p->set_colour(100, 100, 255, 255);
        add_child(se_p->get_handle());

        m_timer0 = 0;
        set_state(3);
        break;
    }
    case 3:
        if (all_child_handles_finished()) {
            for (int check_floor = 0; check_floor < current_scene_p->num_floors; check_floor++) {
                for (int check_room = 0; check_room < current_scene_p->floors_p[check_floor].num_rooms; check_room++) {
                    current_scene_p->floors_p[check_floor].rooms_p[check_room].set_light_state(0);
                    current_scene_p->floors_p[check_floor].rooms_p[check_room].light_on = false;
                }
            }

            actor_p->get_ai_p()->power_hit_humans_in_room(ghosts[actor_p->m_panel_index].floor, ghosts[actor_p->m_panel_index].room,
                    m_type);

            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 271, 0);
        }
        break;
    }
}
