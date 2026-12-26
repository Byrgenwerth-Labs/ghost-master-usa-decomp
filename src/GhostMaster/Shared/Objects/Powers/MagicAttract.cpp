// MagicAttract.cpp -- the power that takes somebody who walks through a door to the ghost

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
#include "GhostPower.h"
#include "MiniFindpath.h"
#include "objectmgr.h"

/*
================
PowerMagicAttract::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerMagicAttract::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_timer0 = 1800;

    m_timer2 = 0;
    set_state(0);
    return 1;
}

/*
================
PowerMagicAttract::~PowerMagicAttract

Takes the light away from the doors
================
*/
PowerMagicAttract::~PowerMagicAttract()
{
    kill_all_children();
}

/*
================
PowerMagicAttract::execute

State 0 puts a ray of light into each open door of the floor. State 1 waits until somebody comes near one of them: they appear at the
ghost, which is the hit, and the power ends. It also ends when m_timer0 has run down
================
*/
void PowerMagicAttract::execute()
{
    if (!object_mgr.get_object_ptr(m_parent_handle)) {
        object_mgr.remove_object(this, __FILE__, 112, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int check_floor;

        check_floor = m_floor;

        Floor &floor = current_scene_p->floors_p[check_floor];

        for (int check_room = 0; check_room < floor.num_rooms; check_room++) {
            Room &room = floor.rooms_p[check_room];

            for (int d = 0; d < room.num_adj_rooms; d++) {
                if (room.door_info[d].door_p && !(room.door_info[d].door_p->m_flags & GEOM_LOCKED)) {    // a door that isn't locked
                    Vec3 pos = room.door_info[d].door_vert;
                    LightRay *lr_p;

                    pos.y += 30.0f;

                    lr_p = new LightRay;
                    lr_p->set_name("LightRay");
                    object_mgr.add_object(lr_p);
                    lr_p->init(pos, 64, LIGHTRAY_B_DORMANT);

                    add_child(lr_p->get_handle());
                }
            }
        }

        set_state(1);
        break;
    }
    case 1: {
        m_timer0 -= (int) get_frametime();
        if (m_timer0 <= 0.0f) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 163, 0);
            return;
        }

        for (int i = 0; i < num_humans; i++) {
            Actor *human_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);

            if (human_p) {
                Vec3 human_pos = human_p->get_pos();

                human_pos.y += 30.0f;
                for (int d = 0; d < m_num_child_handles; d++) {
                    LightRay *lr_p = (LightRay *) object_mgr.get_object_ptr(m_child_handles[d]);    // our name

                    if (lr_p) {
                        const float dist = human_pos.distance(lr_p->get_pos());    // our name

                        if (dist < 30.0f) {
                            printf("Teleport Actor '%s' !\n", human_p->get_name());

                            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);    // our name
                            Vec3 dest_pos = actor_p->get_pos();
                            Vec3 source_pos = human_p->get_pos();
                            Vec3 delta = dest_pos - source_pos;

                            human_p->move_by(delta);

                            trigger_disappear_effect(source_pos);
                            trigger_appear_effect(dest_pos);

                            actor_p->get_ai_p()->power_hit_human((Npc *) human_p, -1, -1, m_type, NULL);

                            printf("KILLED GHOST POWER!\n");
                            object_mgr.remove_object(this, __FILE__, 204, 0);
                            return;
                        }
                    }
                }
            }
        }
        break;
    }
    }
}

/*
================
magic_attract_callback

Somebody was hit by the power: they come to the ghost
================
*/
void magic_attract_callback(Actor *actor_p)
{
    actor_p->get_ai_p()->do_cando(cando_magic_attract);
}
