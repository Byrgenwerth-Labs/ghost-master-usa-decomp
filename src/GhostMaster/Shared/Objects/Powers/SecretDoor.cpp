// SecretDoor.cpp -- the power that sends the people of a room through one door and lets them come out of another one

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
#include "LevelData.h"
#include "AppTimer.h"
#include "GFXSystem.h"
#include "LightRay.h"

/*
================
PowerSecretDoor::init

Counts as a hit for everybody in the ghost's room at once, and sends each of them to one of its doors. Returns 0 when nobody can go to one,
or when no level is loaded
================
*/
lbool PowerSecretDoor::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    Room *room_p;
    int num_doors_found;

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

    m_timer0 = 0;
    m_timer1 = 0;
    m_timer2 = 0;
    m_timer3 = 0;

    m_num_doors_to_exclude = 0;

    room_p = &current_scene_p->floors_p[floor].rooms_p[room];
    m_num_target_actors = find_humans_in_room(room_p, m_target_actors);

    num_doors_found = 0;
    for (int i = 0; i < m_num_target_actors; i++) {
        Actor *human_actor_p;
        BaseAI *base_ai_p;

        human_actor_p = m_target_actors[i].actor_p;
        base_ai_p = human_actor_p->get_ai_p();

        DoorData doors[16];
        int num_doors;

        num_doors = find_doors_in_room(room_p, doors, human_actor_p);
        if (num_doors) {
            base_ai_p->actor_stop_findpath();
            ((AIHuman *) base_ai_p)->clear_waypoint_in_use();
            cando_reset_speech(human_actor_p, 0);

            base_ai_p->m_cando_uninterruptable = 1;

            Vec4 door_pos = doors[rand() % num_doors].centre_pos;

            base_ai_p->actor_set_waypoint_target(door_pos, 25.0f);
            m_target_actors[i].state = 0;
            m_target_actors[i].effect_timer = app_timer.get_total_time();
            if (num_doors_found) {
                m_target_actors[i].effect_timer += i * 2;     // one after the other
            }
            num_doors_found++;
        } else {
            m_target_actors[i].state = 5;                 // nothing happens to this one
        }
    }

    return num_doors_found != 0;
}

/*
================
PowerSecretDoor::execute

Each person has a state of their own. 0: they begin to walk when it is their turn. 1: they arrive at the door, and rays of light appear.
2: after a second they vanish, a second later they stand at a door of another room and shrug. 3: a second later they can be seen again,
with new rays. 4: the rays are over. 5: done. When all are done, the power ends
================
*/
void PowerSecretDoor::execute()
{
    int num_actors_finished;
    float time;

    if (!object_mgr.get_object_ptr(m_parent_handle)) {
        object_mgr.remove_object(this, __FILE__, 168, 0);
        return;
    }

    time = app_timer.get_total_time();

    num_actors_finished = 0;
    for (int i = 0; i < m_num_target_actors; i++) {
        TargetActor *target_actor_p;
        Actor *human_actor_p;
        BaseAI *base_ai_p;

        target_actor_p = &m_target_actors[i];
        human_actor_p = target_actor_p->actor_p;
        base_ai_p = human_actor_p->get_ai_p();

        if (target_actor_p->state == 0) {
            if (target_actor_p->effect_timer <= time) {
                ((AIHuman *) base_ai_p)->m_state_fp = &AIHuman::init_move_to_target;
                target_actor_p->state = 1;
            }
        } else if (target_actor_p->state == 1) {
            if (base_ai_p->is_actor_at_end_of_findpath()) {
                target_actor_p->state = 2;

                Vec3 pos = human_actor_p->get_pos();
                LightRay *lr_p;

                lr_p = new LightRay;
                lr_p->set_name("LightRay");
                object_mgr.add_object(lr_p);
                lr_p->init(pos, 64, LIGHTRAY_B_GHOST_MOVE);
                target_actor_p->effect_handle = lr_p->get_handle();
                target_actor_p->effect_timer = app_timer.get_total_time();
            }
        } else if (target_actor_p->state == 2) {
            if (target_actor_p->effect_timer + 1.0f < time) {
                if (time < target_actor_p->effect_timer + 2.0f) {
                    target_actor_p->actor_p->set_render_body(false);

                    Vec3 target_pos = human_actor_p->get_pos();

                    human_actor_p->teleport(target_pos);
                } else {
                    DoorData doors[16];
                    int num_doors;
                    Room *room_p;
                    int num_tries;
                    DoorData *door_p;
                    int num_doors_to_exclude = m_num_doors_to_exclude;    // our name

                    num_tries = 0;
                    do {
                        if (++num_tries == 5) {
                            m_num_doors_to_exclude = 0;   // then a door that somebody else has used will do
                        }

                        room_p = find_random_room();
                        num_doors = find_doors_in_room(room_p, doors, human_actor_p);
                    } while (num_doors == 0);

                    m_num_doors_to_exclude = num_doors_to_exclude;
                    door_p = &doors[rand() % num_doors];
                    m_doors_to_exclude[m_num_doors_to_exclude++] = door_p->geom_obj_p;

                    Vec4 door_pos = door_p->centre_pos;

                    human_actor_p->teleport(door_pos);

                    // look into the room: an X in the name of the door tells that it lies along x
                    char *name_p;

                    name_p = door_p->geom_obj_p->m_name;

                    Vec4 room_centre_pos = calc_room_centre_xz(room_p);
                    Vec3 dir;

                    if (name_p[13] == 'X') {
                        dir.set(0.0f, 0.0f, 1.0f);
                        if (room_centre_pos.z > door_pos.z) {
                            dir.z = -dir.z;
                        }
                    } else {
                        dir.set(1.0f, 0.0f, 0.0f);
                        if (room_centre_pos.x > door_pos.x) {
                            dir.x = -dir.x;
                        }
                    }
                    human_actor_p->set_dir(dir);

                    AIHuman *human_ai_p = (AIHuman *) human_actor_p->get_ai_p();    // our name

                    human_ai_p->actor_stop_findpath();
                    human_ai_p->clear_waypoint_in_use();
                    cando_reset_speech(human_actor_p, 0);
                    human_ai_p->do_cando(cando_react_look_and_shrug);

                    target_actor_p->state = 3;
                }
            }
        } else if (target_actor_p->state == 3) {
            if (time < target_actor_p->effect_timer + 3.0f) {
                human_actor_p->get_ai_p()->m_cando_uninterruptable = 0;
            } else {
                object_mgr.remove_object(target_actor_p->effect_handle, __FILE__, 285, 0);

                Vec3 pos = human_actor_p->get_pos();
                LightRay *lr_p;

                lr_p = new LightRay;
                lr_p->set_name("LightRay");
                object_mgr.add_object(lr_p);
                lr_p->init(pos, 64, LIGHTRAY_B_GHOST_MOVE);
                target_actor_p->effect_handle = lr_p->get_handle();

                target_actor_p->actor_p->set_render_body(true);
                target_actor_p->state = 4;
            }
        } else if (target_actor_p->state == 4) {
            if (target_actor_p->effect_timer + 3.0f + 3.0f < time) {
                object_mgr.remove_object(target_actor_p->effect_handle, __FILE__, 302, 0);
                target_actor_p->state = 5;
            }
        } else if (target_actor_p->state == 5) {
            num_actors_finished++;
        }
    }

    if (num_actors_finished == m_num_target_actors) {
        printf("KILLED GHOST POWER!\n");
        object_mgr.remove_object(this, __FILE__, 315, 0);
    }
}

/*
================
PowerSecretDoor::find_random_room

Any room of the level, but not the one where the power began
================
*/
Room *PowerSecretDoor::find_random_room()
{
    int floor;                                            // our name
    int room;                                             // our name

    do {
        floor = rand() % current_scene_p->num_floors;
        room = rand() % current_scene_p->floors_p[floor].num_rooms;
    } while (floor == m_floor && room == m_room);

    return &current_scene_p->floors_p[floor].rooms_p[room];
}

/*
================
PowerSecretDoor::find_doors_in_room

Puts the doors of a room into doors_p, at most 16, and returns how many there are. Leaves out those that are excluded and, if there is an
actor_p, the locked ones that this person can't open
================
*/
int PowerSecretDoor::find_doors_in_room(Room *room_p, PowerSecretDoor::DoorData *doors_p, Actor *actor_p)
{
    int num_doors;

    if (!room_p->sector_p) {
        return 0;
    }

    num_doors = 0;

    for (int i = 0; i < room_p->num_adj_rooms; i++) {
        int adj_floor;
        int adj_room;
        GeometryObject *door_geom_obj_p;
        int j;
        Room *adj_room_p;                                 // our name
        Vec4 *door_vert_p;                                // our name

        adj_floor = room_p->door_info[i].adj_rooms[0];
        adj_room = room_p->door_info[i].adj_rooms[1];
        adj_room_p = &current_scene_p->floors_p[adj_floor].rooms_p[adj_room];
        door_vert_p = &room_p->door_info[i].door_vert;

        door_geom_obj_p = find_door_from_pos(*door_vert_p, room_p, adj_room_p);
        if (!door_geom_obj_p) {
            continue;
        }

        if (actor_p) {
            if ((door_geom_obj_p->m_flags & GEOM_LOCKED) && (!actor_p->m_can_unlock_door_callback ||
                    !actor_p->m_can_unlock_door_callback(actor_p, door_geom_obj_p))) {
                continue;
            }
        }

        for (j = 0; j < m_num_doors_to_exclude; j++) {
            if (door_geom_obj_p == m_doors_to_exclude[j]) {
                break;
            }
        }
        if (j == m_num_doors_to_exclude) {                // it isn't among them
            doors_p[num_doors].centre_pos = *door_vert_p;
            doors_p[num_doors].geom_obj_p = door_geom_obj_p;
            if (++num_doors == 16) {
                break;
            }
        }
    }

    return num_doors;
}

/*
================
PowerSecretDoor::find_door_from_pos

Looks in both rooms for the door that stands less than 35 from door_pos, whatever its height. NULL when there is none. The eighth letter of
a door's name is a D, and how it opens stands behind it, as in D_L+90X
================
*/
GeometryObject *PowerSecretDoor::find_door_from_pos(Vec4 &door_pos, Room *room_p, Room *adj_room_p)
{
    for (int room = 0; room < 2; room++) {
        Room *curr_room_p = room ? room_p : adj_room_p;
        GeometryObject *geom_obj_p = curr_room_p->sector_p->m_objects_p;

        for (int i = 0; i < curr_room_p->sector_p->m_num_objects; i++, geom_obj_p++) {
            char *name_p = geom_obj_p->m_name;            // our name

            if (name_p[7] == 'D') {
                if (door_pos.distance_xz2(*geom_obj_p->get_centre_ptr()) < 35.0f * 35.0f) {
                    return geom_obj_p;
                }
            }
        }
    }

    return NULL;
}

/*
================
PowerSecretDoor::find_humans_in_room

Puts the people of a room into human_actors_p, at most 10, and returns how many there are
================
*/
int PowerSecretDoor::find_humans_in_room(Room *room_p, TargetActor *human_actors_p)
{
    int num_humans_in_room = 0;

    for (int i = 0; i < num_humans; i++) {
        if (!humans[i].busted) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

            if (actor_p) {
                int floor2;
                int room2;                                // our name
                Room *room2_p;

                floor2 = actor_p->get_floor();
                room2 = actor_p->get_room();
                room2_p = &current_scene_p->floors_p[floor2].rooms_p[room2];

                if (room2_p == room_p) {
                    human_actors_p[num_humans_in_room++].actor_p = actor_p;
                    if (num_humans_in_room == 10) {
                        break;
                    }
                }
            }
        }
    }

    return num_humans_in_room;
}

/*
================
PowerSecretDoor::calc_room_centre_xz

The place of the red fetter that stands for the inside of the room, or of the green one. All 0 when the room has neither
================
*/
Vec4 PowerSecretDoor::calc_room_centre_xz(Room *room_p)
{
    find_fetter_s fetter_handle;
    fetter_s *fetter_p;

    fetter_p = find_first_fetter(FETTER_INSIDE_RED, room_p->sector_p, fetter_handle);
    if (!fetter_p) {
        fetter_p = find_first_fetter(FETTER_INSIDE_GREEN, room_p->sector_p, fetter_handle);
    }
    if (!fetter_p) {
        printf("SecretDoor Didn't Find Room Fetter!\n");
        return Vec4(0.0f, 0.0f, 0.0f, 0.0f);
    }

    return fetter_p->object_p->m_centre;
}
