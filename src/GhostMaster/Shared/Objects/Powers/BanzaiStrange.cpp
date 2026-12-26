// BanzaiStrange.cpp -- the power that lets the electrical things of a room jump up and down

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
#include "AppTimer.h"

/*
================
create_object

Makes a movable object out of a thing of the level, and puts it at pos. Returns its handle
================
*/
int create_object(char *object_name, Vec3 pos)
{
    GeomObj *go_p;

    go_p = new GeomObj;
    go_p->set_name(object_name);
    object_mgr.add_object(go_p);
    go_p->init(pos, object_name);
    return go_p->get_handle();
}

/*
================
PowerBanzaiStrange::init

Counts as a hit for everybody in the ghost's room at once, and takes the electrical things of the room. Returns 0 when no level is loaded
================
*/
lbool PowerBanzaiStrange::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    moving_object = NULL;
    m_timer0 = 0;

    if (m_sector_p) {
        m_timer2 = get_num_elec_objects_in_sector(m_sector_p);    // here how many things there are
        if (m_timer2) {
            moving_object = (power_bounce_movement_s *) dbg_malloc(0, m_timer2 * sizeof(power_bounce_movement_s), 123, __FILE__, NULL);

            for (int i = 0; i < m_timer2; i++) {
                moving_object[i].elec_object = get_elec_object_X_in_sector(i, m_sector_p);
                moving_object[i].Speed = 1.0f;
            }
        }
    }

    m_timer3 = 0;
    return 1;
}

/*
================
PowerBanzaiStrange::execute

State 0 sends a spell from the ghost's head to one person of the room each frame, then lets the things jump up and fall down until all are
back in their places. State 1 waits a second or so after each jump; the first two times they jump again, after the third one state 2 puts
everything back, and the power ends. That happens at once when the ghost is gone or the room has no such things
================
*/
void PowerBanzaiStrange::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p || !m_timer2) {
        if (moving_object) {
            if (m_timer2) {
                for (int i = 0; i < m_timer2; i++) {
                    Entity *entity_p = (Entity *) object_mgr.get_object_ptr(moving_object[i].elec_object->get_handle());    // our name

                    if (entity_p) {
                        Vec3 pos = entity_p->get_pos();

                        pos.y = moving_object[i].elec_object->orig_pos.y;
                        entity_p->set_pos(pos);
                    }
                    moving_object[i].elec_object->remove_object();
                }
            }
            dbg_free(moving_object);
        }
        object_mgr.remove_object(this, __FILE__, 175, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p;

        if (m_timer3 == 0) {                              // counts the people that were found
            target_actor_p = find_first_human(m_room, m_floor, 1);
        } else {
            target_actor_p = find_next_human(1);
        }
        if (target_actor_p) {
            trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);
            m_timer3++;
        } else {
            m_timer3 = 0;

            int ready_to_finish = 0;

            for (int i = 0; i < m_timer2; i++) {
                Entity *entity_p;

                entity_p = (Entity *) object_mgr.get_object_ptr(moving_object[i].elec_object->get_handle());
                if (entity_p) {
                    Vec3 pos = entity_p->get_pos();

                    pos.y += moving_object[i].Speed;
                    if (pos.y < moving_object[i].elec_object->orig_pos.y) {
                        pos.y = moving_object[i].elec_object->orig_pos.y;
                        ready_to_finish++;
                    }
                    entity_p->set_pos(pos);

                    moving_object[i].Speed -= 0.1f;
                }
            }
            if (ready_to_finish == m_timer2) {
                m_timer0++;                               // the jumps that are done
                m_timer1 = (int) app_timer.get_total_time();
                set_state(1);
            }
        }
        break;
    }
    case 1:
        switch (m_timer0) {
        case 1:
            if (m_timer1 + 1.0f < app_timer.get_total_time()) {
                for (int i = 0; i < m_timer2; i++) {
                    moving_object[i].Speed = 1.0f;
                }
                set_state(0);
            }
            break;
        case 2:
            if (m_timer1 + 1.2f < app_timer.get_total_time()) {
                for (int i = 0; i < m_timer2; i++) {
                    moving_object[i].Speed = 1.0f;
                }
                set_state(0);
            }
            break;
        case 3:
            if (m_timer1 + 1.1f < app_timer.get_total_time()) {
                set_state(2);
            }
            break;
        }
        break;
    case 2:
        if (moving_object) {
            for (int i = 0; i < m_timer2; i++) {
                Entity *entity_p = (Entity *) object_mgr.get_object_ptr(moving_object[i].elec_object->get_handle());    // our name

                if (entity_p) {
                    Vec3 pos = entity_p->get_pos();

                    pos.y = moving_object[i].elec_object->orig_pos.y;
                    entity_p->set_pos(pos);
                }
                moving_object[i].elec_object->remove_object();
            }
            dbg_free(moving_object);
        }
        printf("KILLED GHOST POWER!\n");
        object_mgr.remove_object(this, __FILE__, 296, 0);
        break;
    }
}
