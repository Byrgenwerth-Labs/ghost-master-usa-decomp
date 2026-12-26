// StayKold_Power.cpp -- the power of StayKold, who lets ice fall on the darkling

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
#include "FxScript.h"
#include "ShockWave.h"

/*
================
PowerStayKold::init

Notes the room and the ghost. Returns 0 when no level is loaded
================
*/
lbool PowerStayKold::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_timer1 = 0;
    m_timer2 = 0;
    m_timer3 = 0;
    set_state(0);

    for (int i = 0; i < 8; i++) {
        ice_handle[i] = 0;
    }

    return 1;
}

/*
================
PowerStayKold::execute

The fight with the darkling, who is the ghost number 5. State 0 lets a ring of ice begin high above its head, a little to one side. In
state 1 the ring sinks until it reaches the floor: ice breaks out there, and the darkling loses some of its life. State 2 ends the
power
================
*/
void PowerStayKold::execute()
{
    if (!object_mgr.get_object_ptr(m_parent_handle)) {
        object_mgr.remove_object(this, __FILE__, 112, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[5].npc_handle);    // our name

        if (actor_p) {
            int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
            Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

            pos.y += 300.0f;

            Vec3 temp_pos = pos;

            temp_pos.x += get_frandom_number(-100.0f, 100.0f);
            temp_pos.z += get_frandom_number(-100.0f, 100.0f);

            m_timer1 = init_effect("IceRing", temp_pos, NULL);    // the handle of the ring
            add_child(m_timer1);

            set_state(1);
        } else {
            set_state(2);
        }
        break;
    }
    case 1:
        if (m_timer1) {
            FxScript *fx_script_p = (FxScript *) object_mgr.get_object_ptr(m_timer1);    // our name

            if (fx_script_p) {
                Shockwave *wave_p = (Shockwave *) object_mgr.get_object_ptr(fx_script_p->get_child_handle(0));

                if (wave_p) {
                    Vec3 pos = wave_p->get_pos();

                    pos.y -= 20.0f;

                    Vec4 face_pos = current_scene_p->floors_p[m_floor].rooms_p[m_room].zone_poly_p->centroid;

                    if (face_pos.y < pos.y) {
                        wave_p->set_pos(pos);
                    } else {
                        if (wave_p->test_shockwave_flag(4)) {
                            pos.y = face_pos.y;
                            wave_p->clear_shockwave_flag(4);
                            init_effect("IceEffect", pos, NULL);
                            run_effect("ICE", pos, NULL);

                            set_state(2);

                            ghosts[5].life -= 2.0f;

                            ghosts[5].hand_flags |= DARKLING_HIT;    // hit by the ice: AIDarkling::check_scared looks at it
                        }
                    }
                }
            }
        }
        break;
    case 2:
        printf("KILLED GHOST POWER!\n");
        object_mgr.remove_object(this, __FILE__, 215, 0);
        break;
    }
}
