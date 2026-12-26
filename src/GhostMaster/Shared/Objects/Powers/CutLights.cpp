// CutLights.cpp -- the power that switches off the lights of the ghost's room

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
PowerCutLights::init

Looks for the light switch of the room. Returns 0 when it has none, when it is dark already, or when no level is loaded
================
*/
lbool PowerCutLights::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    m_fetter_p = find_first_fetter(FETTER_LIGHT_SWITCH, m_sector_p, m_fetter_handle);
    if (!m_fetter_p) {
        return 0;
    }

    Vec4 pos = parent_p->get_pos();                       // nothing reads it

    m_timer0 = 1;
    m_timer1 = 0;
    m_timer2 = 0;

    set_state(0);

    return 1;
}

/*
================
PowerCutLights::execute

State 0 sends a spell from the ghost's head to the light switch. In state 1, when it arrives, an arc leaps between the head and the switch,
the light goes out, and that counts as a hit for everybody in the ghost's room. State 2 waits until all effects are over, then the power ends
================
*/
void PowerCutLights::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 123, 0);
        return;
    }

    switch (get_state()) {
    case 0:
        if (m_timer0-- == 0) {                            // the frames until something happens again
            if (!fetter_has_locator(m_fetter_p)) {
                set_state(1);
                m_timer0 = 1;
                break;
            }

            int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
            Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
            Vec3 &fetter_pos = (Vec3 &) m_fetter_p->locator_p->m_position;    // our name

            trigger_generic_effect(actor_pos, fetter_pos, GFX_MESSAGE_NOTIFY, 0);
            m_timer1++;                                   // the spells that are under way

            m_fetter_p = find_next_fetter(m_fetter_handle);

            sound_mgr.play_sfx(SFX_POWERCAST_INSIDE_TARGET1, 1.0f, false, actor_pos);

            if (!m_fetter_p) {
                set_state(1);
                m_timer0 = 1;
                break;
            }
            m_timer0 = 2;
        }
        break;
    case 1:
        if (m_timer0-- == 0) {
            Target *target_p;
            gfx_message_e message = get_message((void **) &target_p);    // our name

            if (message == GFX_MESSAGE_NOTIFY) {
                int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
                Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
                Vec4 switch_pos = target_p->get_pos();

                add_child(run_effect("Spark", (Vec3 &) switch_pos, NULL));

                add_child(run_effect("Elec_Point", actor_pos, NULL));
                add_child(run_effect("Elec_Point", (Vec3 &) switch_pos, NULL));

                DynamicLight *light_p;
                Vec4 colour(255.0f, 255.0f, 255.0f, 1.0f);

                light_p = new DynamicLight;
                light_p->set_name("Light");
                object_mgr.add_object(light_p);
                light_p->init(6, switch_pos, 100.0f, colour, 0);

                sound_mgr.play_sfx(SFX_HAUNTER_NOISE_SHOCK, 1.0f, false, switch_pos);

                if (current_scene_p->floors_p[m_floor].rooms_p[m_room].light_on) {
                    current_scene_p->floors_p[m_floor].rooms_p[m_room].set_light_state(0);
                    current_scene_p->floors_p[m_floor].rooms_p[m_room].light_on = false;

                    actor_p->get_ai_p()->power_hit_humans_in_room(ghosts[actor_p->m_panel_index].floor,
                            ghosts[actor_p->m_panel_index].room, m_type);
                }

                Vec4 n = actor_pos;                       // the places of the arc, from the head to the switch
                Vec4 dir = switch_pos - n;
                float len = dir.length();                 // our name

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

                m_timer1--;
            } else {
                if (m_timer1 == 0) {
                    set_state(2);
                }
            }

            m_timer0 = 2;
        }
        break;
    case 2:
        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 276, 0);
        }
        break;
    }
}
