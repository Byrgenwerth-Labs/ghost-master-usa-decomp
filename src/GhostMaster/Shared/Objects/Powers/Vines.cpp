// Vines.cpp -- the power that lets vines grow out of the floor of a room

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
#include "Findpath.h"
#include "GFXSystem.h"
#include "SplineEffect.h"

/*
================
PowerVines::init

Counts as a hit for everybody in the ghost's room at once. Returns 0 when no level is loaded
================
*/
lbool PowerVines::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_timer0 = 1;
    m_timer1 = 20;

    parent_p->get_ai_p()->power_hit_humans_in_room(ghosts[parent_p->m_panel_index].floor, ghosts[parent_p->m_panel_index].room,
            power_type);

    m_timer2 = 0;
    m_timer3 = 0;

    set_state(0);

    return 1;
}

/*
================
PowerVines::execute

State 0 begins with the sound, and sends a spell from the ghost to one person of the room each frame. Then a vine grows out of the floor at 21
random places around the ghost, one every few frames. State 1 waits until all effects are over, then the power ends
================
*/
void PowerVines::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 109, 0);
        return;
    }

    switch (get_state()) {
    case 0:
        if (m_timer0-- == 0) {                            // the frames until something happens again
            Vec3 pos = actor_p->get_pos();
            Actor *target_actor_p;

            if (m_timer3 == 0) {                          // set when the sound has begun
                sound_mgr.play_sfx(SFX_HAUNTER_VINES, 1.0f, false, pos);
                m_timer3 = 1;
            }

            if (m_timer2 == 0) {                          // counts the people that were found
                target_actor_p = find_first_human(m_room, m_floor, 1);
            } else {
                target_actor_p = find_next_human(1);
            }
            if (target_actor_p) {
                m_timer0 = 1;

                trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);
                m_timer2++;
            }
            if (!target_actor_p) {
                Vec4 intersection;
                float rad = 100.0f;
                Vec4 rnd(get_frandom_number(-rad, rad), 20.0f, get_frandom_number(-rad, rad));
                Vec4 vine_pos = actor_p->get_pos() + rnd;
                Vec4 vine_pos2 = vine_pos;
                FpFace *face_p;

                vine_pos2.y -= 60.0f;

                if ((face_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(vine_pos, vine_pos2, &intersection)) != NULL &&
                        face_p->zone_poly_p->floor == m_floor && face_p->zone_poly_p->room == m_room) {
                    intersection.y += 1.0f;
                    run_effect("Spark", intersection, NULL);

                    Vec4 bottom = intersection;
                    Vec4 top = intersection;

                    top.y += 80.0f;
                    top.y -= 80.0f;
                    bottom.y -= 80.0f;

                    Vec4 dir = top - bottom;
                    float len = dir.length();             // our name

                    dir *= 1.0f / len;
                    dir *= len / 2.0f;

                    Vec4 nodes[3];                        // the vine, from below the floor upwards

                    for (int i = 0; i < 3; i++) {
                        nodes[i] = bottom;
                        bottom += dir;
                    }

                    SplineEffect *se_p;

                    se_p = new SplineEffect;
                    se_p->set_name("SplineEffect");
                    object_mgr.add_object(se_p);
                    se_p->set_num_segments(16);
                    se_p->init((Vec3 &) intersection, 3, nodes, 0);
                    se_p->set_min_max_width(16.0f, 16.0f);
                    se_p->set_life(500);
                    se_p->set_behaviour(SPLINE_B_VINES);
                    se_p->load_texture("StandAloneTex\\Vines.tga", 2);
                    se_p->set_colour(128, 128, 128, 128);
                    se_p->set_blend_mode(BLEND_MODE_ALPHA);
                    add_child(se_p->get_handle());

                    if (m_timer1-- == 0) {                // the vines that are still to come
                        set_state(1);
                    } else {
                        m_timer0 = 2;
                    }
                } else {
                    m_timer0 = 15;                        // outside of the room: another one, but not at once
                }
            }
        }
        break;
    case 1:
        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 255, 0);
        }
        break;
    }
}
