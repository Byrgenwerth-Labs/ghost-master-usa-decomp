// AIHuman.cpp -- examples for tools/places.py: it must find these places at these addresses, and no others. Only what stands in front of a place has to be the original's
#include "library.h"
#include "functions.h"
#include "globals.h"

//! PLACE AIHuman::move_to_target,empty,1,"switch: 0x194030 b 0x194038"
/*
================
AIHuman::move_to_target

Up to the switch.
================
*/
void AIHuman::move_to_target()
{
    lbool is_leader;                                      // never read
    int num_attacking;                                    // never read
    float near_radius;                                    // never used
    Actor *actor_p;

    if (m_too_close == 0) {
        actor_walk_to_target();

        if (actor_findpath_complete()) {
            actor_init_move_to_target();
        }
    }

    is_leader = is_group_leader();
    num_attacking = group_get_num_attacking();

    actor_p = get_parent_actor();

    if (m_waypoint_p) {
        FindpathStatus *fp_p;

        fp_p = actor_p->get_findpath_p();
        if (fp_p) {
            int floor;
            int room;
            Sector *sector_p;

            floor = fp_p->get_face_on_floor();
            room = fp_p->get_face_on_room();

            sector_p = get_sector_from_floor_and_room(floor, room);

            if (sector_p) {
                actor_p->get_tracker().set_current_sector(sector_p);
            }

            if (floor != m_last_floor || room != m_last_room) {
                if (m_last_floor != -1) {
                    current_scene_p->floors_p[m_last_floor].rooms_p[m_last_room].num_people_in_room--;
                }
                m_last_floor = floor;
                m_last_room = room;

                if (m_moving_to_floor == floor && m_moving_to_room == room) {
                    if (current_scene_p->floors_p[m_last_floor].rooms_p[m_last_room].num_active_powers) {
                        printf("Walking into the room when powers going off\n");
                    }

                    if (humans[actor_p->m_panel_index].sleep < 0.00001f) {
                        if (current_scene_p->floors_p[floor].rooms_p[room].num_people_in_room <= 0) {
                            if (!current_scene_p->floors_p[floor].rooms_p[room].light_on) {
                                Room *room_p;

                                actor_stop_findpath();

                                room_p = &current_scene_p->floors_p[floor].rooms_p[room];

                                for (int i = 0; i < current_scene_p->floors_p[floor].rooms_p[room].num_things_todo; i++) {
                                    if (room_p->ai_waypoint_p[i].anim_info == CANDO_LIGHT) {
                                        set_waypoint_p(&room_p->ai_waypoint_p[i]);
                                        current_scene_p->floors_p[floor].rooms_p[room].num_people_in_room++;
                                        return;
                                    }
                                }
                            }
                        }
                    }

                    switch (m_waypoint_p->anim_info) {    // nothing under these cases in the release
                    case CANDO_SIT_WATCH_TV:
                        break;
                    default:
                        break;
                    }
                }
            }
        }
    }
}

//! PLACE AIHuman::sleep,empty,1,"if: 0x195B5C bc1f 0x195B6C"
/*
================
AIHuman::sleep
================
*/
void AIHuman::sleep()
{
    if (get_ai_callback()) {
        get_ai_callback()(this, AICallbackData(0, 0));
    }

    if (sleep_timer_finished()) {
        m_wakeup = 0;

        stop_sleeping();
        return;
    } else {
        update_sleep_timer();
    }
    if (m_wakeup == 2) {
        m_wakeup = 1;

        stop_sleeping();
        return;
    }

    Actor *actor_p = get_parent_actor();

    humans[actor_p->m_panel_index].display_sleep = humans[actor_p->m_panel_index].sleep;

    if (timer_finished()) {
        Vec3 pos;
        int limb;

        limb = actor_p->find_limb("MDL-jnt-HEADBONE");

        pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

        pos.y += z_offset;

        if (humans[actor_p->m_panel_index].sleep < 0.0001f) {
            // nothing under this test in the release
        } else {
            if (humans[actor_p->m_panel_index].sleep > 90.0f) {
                z_particle_handle = run_effect("MediumZeds", Vec4(pos), NULL);
                z_delay = 100;
            } else {
                if (humans[actor_p->m_panel_index].sleep > 40.0f) {
                    z_particle_handle = run_effect("MediumZeds", Vec4(pos), NULL);
                    z_delay = 200;
                } else {
                    z_particle_handle = run_effect("MediumZeds", Vec4(pos), NULL);
                    z_delay = 300;
                }
            }
        }

        start_timer(z_delay);
    }

    if (humans[get_parent_actor()->m_panel_index].sleep < 0.0001f) {
        m_wakeup = 0;

        if (m_misc_flags & 2) {
            do_cando(cando_wakeup_upright_scared);
        } else if (m_misc_flags & 1) {
            do_cando(cando_wakeup_right_scared);
        } else {
            do_cando(cando_wakeup_left_scared);
        }
        stop_sleeping();
        return;
    }
}
