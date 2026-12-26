// Kinesis.cpp -- the power that lets the things of a room fly around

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
#include "geom3d.h"
#include "LevelData.h"
#include "geomobj.h"
#include "AppTimer.h"
#include "Target.h"

/*
================
PowerKinesis::init

Returns 0 when no level is loaded
================
*/
lbool PowerKinesis::init(Actor *parent_p, power_e power_type, int floor, int room)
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
    m_timer1 = 0;
    m_timer2 = 0;
    m_timer3 = 0;
    set_state(0);
    m_num_kin_objects = 0;

    return 1;
}

/*
================
PowerKinesis::execute

State 0 makes movable objects out of the things of the room that can fly, at most 32, and sends a spell from the ghost's head to each. In
state 1 each thing begins to fly when its spell arrives; the first one counts as a hit for everybody in the ghost's room. State 2 lets them
fly until all are back in their places, then the power ends
================
*/
void PowerKinesis::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);

    switch (get_state()) {
    case 0:
        if (m_timer0-- == 0) {                            // the frames until something happens again
            if (actor_p) {
                int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
                Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

                sound_mgr.play_sfx(SFX_HAUNTER_KINESIS, 1.0f, false, pos);

                if (m_timer2 == 0) {
                    Sector *sector_p;

                    m_num_kin_objects = 0;
                    memset(m_kin_data, 0, sizeof(m_kin_data));

                    sector_p = get_sector_from_floor_and_room(m_floor, m_room);

                    if (sector_p) {
                        for (int i = 0; i < sector_p->m_num_objects; i++) {
                            GeometryObject &object = sector_p->m_objects_p[i];

                            if (!(object.m_flags & GEOM_HIDDEN) && !object.has_matrix()) {
                                if (m_num_kin_objects == 32) {
                                    break;
                                }

                                if (object.m_flags & GEOM_KINETIC) {         // it can fly: Scenes.cpp sets it
                                    GeomObj *go_p;
                                    Vec3 pos(0.0f, 0.0f, 0.0f);

                                    go_p = new GeomObj;
                                    go_p->set_name("Kinesis");
                                    object_mgr.add_object(go_p);

                                    if (!go_p->init(pos, object.m_name)) {
                                        object_mgr.remove_object(go_p, __FILE__, 169, 0);
                                    } else {
                                        go_p->move_back_to_origin();

                                        m_kin_data[m_num_kin_objects].m_dest_delta_rotation.set(0.0f, get_frandom_number(1.0f, 8.0f), 0.0f);
                                        m_kin_data[m_num_kin_objects].m_base_pos = go_p->get_pos();
                                        m_kin_data[m_num_kin_objects].m_dest_pos = go_p->get_pos();

                                        m_kin_data[m_num_kin_objects].m_velocity = get_frandom_number(3.0f, 12.0f);

                                        m_kin_data[m_num_kin_objects].m_dest_pos.y += go_p->get_geometry_object_p()->m_radius;

                                        m_num_kin_objects++;

                                        add_child(go_p->get_handle());
                                    }
                                }
                            }
                        }

                        for (int i = 0; i < m_num_kin_objects; i++) {
                            GeomObj *go_p = (GeomObj *) object_mgr.get_object_ptr(m_child_handles[i]);    // our name

                            if (go_p) {
                                Vec3 go_pos = go_p->get_geometry_object_p()->m_centre;

                                trigger_generic_effect(pos, go_pos, GFX_MESSAGE_NOTIFY, 0);
                                m_timer1++;               // the spells that are under way
                            }
                        }
                    }
                }

                m_timer0 = 2;
                set_state(1);

                m_timer2++;
            }
        }
        break;
    case 1:
        if (m_timer0-- == 0) {
            Target *target_p;
            gfx_message_e message = get_message((void **) &target_p);    // our name

            if (message == GFX_MESSAGE_NOTIFY) {
                Vec4 pos = target_p->get_pos();
                int index = -1;                           // BUG: if the spell is at no thing, it stands in front of the table

                for (int i = 0; i < m_num_kin_objects; i++) {
                    GeomObj *go_p = (GeomObj *) object_mgr.get_object_ptr(m_child_handles[i]);    // our name

                    if (go_p) {
                        Vec3 go_pos = go_p->get_pos();

                        if (go_pos.nearlyEquals(pos, 1.0f)) {
                            index = i;
                            break;
                        }
                    }
                }

                m_kin_data[index].m_mode = 1;

                if (m_timer3 == 0) {
                    if (actor_p) {
                        actor_p->get_ai_p()->power_hit_humans_in_room(ghosts[actor_p->m_panel_index].floor,
                                ghosts[actor_p->m_panel_index].room, m_type);
                    }
                    m_timer3++;
                }

                m_timer1--;
            } else {
                if (m_timer1 == 0) {
                    m_timer0 = (int) app_timer.get_total_time();      // from now on the time when all began to fly
                    set_state(2);
                    break;
                }
            }

            m_timer0 = 2;
        }
        break;
    case 2:
        animate_objects();

        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 299, 0);
        }
        break;
    }
}

/*
================
PowerKinesis::animate_objects

Moves the flying things: each turns faster and faster and follows m_dest_pos, which in mode 1 circles above its old place. After 12 seconds
all get mode 4: they go back and turn upright, and one that stands still in its place becomes a part of the level again. Returns 0 when no
thing is left
================
*/
lbool PowerKinesis::animate_objects()
{
    int num_processed = 0;
    float frames_passed = app_timer.get_frames_passed();  // our name

    for (int i = 0; i < m_num_kin_objects; i++) {
        GeomObj *go_p;

        go_p = (GeomObj *) object_mgr.get_object_ptr(m_child_handles[i]);
        if (go_p) {
            kin_data_s &data = m_kin_data[i];

            if (data.m_mode != 0) {
                Vec3 pos = go_p->get_pos();

                if (!data.m_delta_rotation.nearlyEquals(data.m_dest_delta_rotation, 1.0f)) {
                    Vec3 delta = (data.m_dest_delta_rotation - data.m_delta_rotation) * 0.1f;

                    // at least 1
                    if (delta.x != 0.0f && fabsf(delta.x) < 1.0f) {
                        delta.x = delta.x >= 0.0f ? 1.0f : -1.0f;
                    }
                    if (delta.y != 0.0f && fabsf(delta.y) < 1.0f) {
                        delta.y = delta.y >= 0.0f ? 1.0f : -1.0f;
                    }
                    if (delta.z != 0.0f && fabsf(delta.z) < 1.0f) {
                        delta.z = delta.z >= 0.0f ? 1.0f : -1.0f;
                    }

                    data.m_delta_rotation += delta;
                } else {
                    data.m_delta_rotation.set(data.m_dest_delta_rotation);
                }

                data.m_rotation += data.m_delta_rotation * frames_passed;

                Matrix &matrix = go_p->get_matrix();
                Vec3 &rotation = data.m_rotation;         // our name

                if (rotation.x >= 360.0f) {
                    rotation.x -= 360.0f;
                }
                if (rotation.x < 0.0f) {
                    rotation.x += 360.0f;
                }

                if (rotation.y >= 360.0f) {
                    rotation.y -= 360.0f;
                }
                if (rotation.y < 0.0f) {
                    rotation.y += 360.0f;
                }

                if (rotation.z >= 360.0f) {
                    rotation.z -= 360.0f;
                }
                if (rotation.z < 0.0f) {
                    rotation.z += 360.0f;
                }

                matrix.do_glLoadIdentity();
                matrix.do_glRotatef(rotation.x, Vec3(1.0f, 0.0f, 0.0f));
                matrix.do_glRotatef(rotation.y, Vec3(0.0f, 1.0f, 0.0f));
                matrix.do_glRotatef(rotation.z, Vec3(0.0f, 0.0f, 1.0f));

                if (data.m_dest_pos != pos) {
                    pos += (data.m_dest_pos - pos) * 0.1f;
                }
                matrix.set_translation(pos);
            }

            if (data.m_mode != 4 && app_timer.get_total_time() - m_timer0 > 12.0f) {
                data.m_mode = 4;
                data.m_dest_pos = data.m_base_pos;
                data.m_dest_delta_rotation.set(0.0f, 3.0f, 0.0f);
            }

            switch (data.m_mode) {
            case 0:
                break;                                    // it stands in its place
            case 1: {
                float rad;

                rad = go_p->get_geometry_object_p()->m_radius;

                Vec3 pos = go_p->get_pos();               // nothing reads it

                data.m_dest_pos = data.m_base_pos;
                data.m_dest_pos.y += rad;

                data.m_time += data.m_velocity * frames_passed;

                data.m_dest_pos.x += sinf((data.m_time * 0.7f + 45.0f) * geom3d::PI / 180.0f) * (rad * 0.2f);
                data.m_dest_pos.y += cosf(data.m_time * geom3d::PI / 180.0f) * (rad * 0.5f);
                data.m_dest_pos.z += sinf(data.m_time * geom3d::PI / 180.0f) * (rad * 0.6f) +
                        cosf((data.m_time + 38.0f) * geom3d::PI / 180.0f) * (rad * 0.5f);
                break;
            }
            case 2:
            case 3:
                break;                                    // no thing gets these
            case 4:
                go_p->get_matrix();                       // nobody uses it

                if (data.m_rotation.nearlyEquals(Vec3(0.0f, 0.0f, 0.0f), 16.0f)) {
                    if (data.m_delta_rotation == data.m_dest_delta_rotation && go_p->get_pos().nearlyEquals(data.m_base_pos, 0.5f)) {
                        data.m_mode = 0;

                        go_p->get_geometry_object_p()->m_flags &= ~GEOM_HIDDEN;
                        object_mgr.remove_object(go_p, __FILE__, 452, 0);
                    }
                }
                break;
            }

            num_processed++;
        }
    }
    return num_processed != 0;
}
