// Sparks.cpp -- the power that lets sparks leap from the ghost to the electrical things of a room

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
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
PowerSparks::init

Looks for the first electrical thing of the room. Returns 0 when it has none, or when no level is loaded
================
*/
lbool PowerSparks::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_fetter_p = find_first_fetter(FETTER_ELECTRICAL, m_sector_p, m_fetter_handle);
    if (!m_fetter_p) {
        return 0;
    }

    m_timer0 = 1;
    m_timer1 = 0;
    m_timer2 = 0;

    set_state(0);

    return 1;
}

/*
================
PowerSparks::execute

State 0 sends a spell from the ghost's head to one electrical thing of the room after the other, but not to a hidden one, and to no more
than four. In state 1 each spell that arrives lets an arc leap between the head and the thing, with sparks, a light and a bang, and counts
as a hit for everybody in the ghost's room. State 2 waits until all effects are over, then the power ends
================
*/
void PowerSparks::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 112, 0);
        return;
    }

    switch (get_state()) {
    case 0:
        if (m_timer0-- == 0) {                            // the frames until something happens again
            if (!(m_fetter_p->object_p->m_flags & GEOM_HIDDEN)) {
                if (!fetter_has_locator(m_fetter_p)) {
                    set_state(1);
                    m_timer0 = 1;
                    break;
                }

                int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
                Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
                Vec3 &fetter_pos = (Vec3 &) m_fetter_p->locator_p->m_position;    // our name

                trigger_generic_effect(actor_pos, fetter_pos, GFX_MESSAGE_NOTIFY, 0);
                m_timer1++;                               // the spells that are under way

                sound_mgr.play_sfx(SFX_POWERCAST_INSIDE_TARGET1, 1.0f, false, actor_pos);
            }

            m_fetter_p = find_next_fetter(m_fetter_handle);

            if (!m_fetter_p || m_timer1 >= 4) {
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
                Vec4 pos = target_p->get_pos();
                Matrix matm;                              // nothing reads it

                matm.m_elements.m_4x4[3][0] = pos.x;
                matm.m_elements.m_4x4[3][1] = pos.y + 5.0f;
                matm.m_elements.m_4x4[3][2] = pos.z;

                run_effect("Spark", pos, NULL);

                sound_mgr.play_sfx(SFX_HAUNTER_NOISE_SHOCK, 1.0f, false, pos);

                add_child(run_effect("Elec_Point", actor_pos, NULL));
                add_child(run_effect("Elec_Point", (Vec3 &) pos, NULL));

                DynamicLight *light_p;
                Vec4 colour(255.0f, 255.0f, 255.0f, 1.0f);

                light_p = new DynamicLight;
                light_p->set_name("Light");
                object_mgr.add_object(light_p);
                light_p->init(6, pos, 100.0f, colour, 0);

                actor_p->get_ai_p()->power_hit_humans_in_room(ghosts[actor_p->m_panel_index].floor,
                        ghosts[actor_p->m_panel_index].room, m_type);

                Vec4 n = actor_pos;                       // the places of the arc, from the head to the thing
                Vec4 dir = pos - n;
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
                se_p->load_texture("StandAloneTex\\ChainLink.tga", 0);
                se_p->set_colour(100, 100, 255, 255);
                add_child(se_p->get_handle());

                se_p = new SplineEffect;
                se_p->set_name("SplineEffect");
                object_mgr.add_object(se_p);
                se_p->init((Vec3 &) nodes[0], 6, nodes, 0);
                se_p->set_min_max_width(16.0f, 16.0f);
                se_p->set_life(80);
                se_p->set_fade_in_life(25);
                se_p->set_fade_out_life(25);
                se_p->set_behaviour(SPLINE_B_TWISTER);
                se_p->set_uv_delta(0.0f, 0.05f);
                se_p->set_uv_scale(1.0f, 0.04f);
                se_p->load_texture("StandAloneTex\\FetterTether.tga", 0);
                add_child(se_p->get_handle());

                sound_mgr.play_sfx(SFX_HAUNTER_SPARKS, 1.0f, false, pos);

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
            object_mgr.remove_object(this, __FILE__, 283, 0);
        }
        break;
    }
}
