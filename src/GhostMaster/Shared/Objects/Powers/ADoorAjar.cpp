// ADoorAjar.cpp -- the power that lets a door appear in a room and swing to and fro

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
#include "geomobj.h"

/*
================
PowerADoorAjar::init

Counts as a hit for everybody in the room at once, and puts copies of the door and its frame, which hide_a_door_ajar_door_and_frame has
hidden, into the middle of the room. Returns 0 when the room has no green fetter for its inside, or the level no such door
================
*/
lbool PowerADoorAjar::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    parent_p->get_ai_p()->power_hit_humans_in_room(floor, room, power_type);

    m_timer0 = 0;
    m_timer1 = 0;
    m_timer2 = 0;
    m_timer3 = 0;
    set_state(0);

    m_door_angle = 0.0f;
    m_door_angle_adder = 4.0f;

    door_handle = 0;
    frame_handle = 0;

    m_fetter_p = find_first_fetter(FETTER_INSIDE_GREEN, m_sector_p, m_fetter_handle);
    if (!m_fetter_p) {
        return 0;
    }

    Vec3 fetter_pos;

    fetter_pos = (Vec3) m_fetter_p->object_p->m_centre;

    Vec3 face_pos = current_scene_p->floors_p[m_floor].rooms_p[m_room].zone_poly_p->centroid;

    fetter_pos.y = face_pos.y;                            // down to the floor

    for (int i = 0; i < g_scene_graph.m_num_sectors; i++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[i];

        for (int j = 0; j < sector_p->m_num_objects; j++) {
            GeometryObject &object = sector_p->m_objects_p[j];

            if (strcmp(object.m_name, "LOD0_13O_DOOR_ALP") == 0) {
                if (!door_handle) {
                    GeomObj *go_p;
                    Vec3 pos = fetter_pos;

                    pos.y += 48.65f;
                    pos.z += 22.5f;

                    go_p = new GeomObj;
                    go_p->set_name("Door_alp");
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);

                    go_p->get_geometry_object_p()->m_flags |= GEOM_DEPTH_FIRST;

                    Vec4 pivot(0.0f, 0.0f, 22.5f, 1.0f);  // it turns around its edge

                    pivot += object.m_centre;
                    go_p->set_pivot(pivot);

                    door_handle = go_p->get_handle();
                }
            } else if (strcmp(object.m_name, "LOD0_13O_FRAME_ALP") == 0) {
                if (!frame_handle) {
                    GeomObj *go_p;
                    Vec3 pos = fetter_pos;

                    pos.y += 48.65f;
                    pos.y += 9.8f;
                    pos.z += 6.8f;

                    go_p = new GeomObj;
                    go_p->set_name("Frame_alp");
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);

                    go_p->get_geometry_object_p()->m_flags |= GEOM_DEPTH_FIRST;

                    frame_handle = go_p->get_handle();
                }
            }
        }
    }

    if (!door_handle || !frame_handle) {
        return 0;
    }
    return 1;
}

/*
================
PowerADoorAjar::execute

State 0 swings the door open to 90 degrees and lets it fall shut again, a bit faster, with a sound. The sixth time state 1 follows, which
takes the door and its frame away, and the power ends
================
*/
void PowerADoorAjar::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 212, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        GeomObj *door_obj_p;

        door_obj_p = (GeomObj *) object_mgr.get_object_ptr(door_handle);
        if (door_obj_p) {
            m_door_angle += m_door_angle_adder;
            if (m_door_angle > 90.0f) {
                m_door_angle = 90.0f;
                m_door_angle_adder = -6.0f;
            } else if (m_door_angle < 0.0f) {
                m_door_angle = 0.0f;
                m_door_angle_adder = 4.0f;

                int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
                Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

                sound_mgr.play_sfx(SFX_HAUNTER_DOORAJAR, 1.0f, false, pos);
                m_timer3++;                               // how often it has fallen shut
            }

            Matrix temp_matrix = door_obj_p->get_matrix();

            temp_matrix.do_glRotatef(m_door_angle_adder, Vec3(0.0f, 1.0f, 0.0f));
            door_obj_p->set_matrix(temp_matrix);
        }

        if (m_timer3 == 6) {
            set_state(1);
        }
        break;
    }
    case 1:
        object_mgr.remove_object(door_handle, __FILE__, 260, 0);
        object_mgr.remove_object(frame_handle, __FILE__, 261, 0);
        printf("KILLED GHOST POWER!\n");
        object_mgr.remove_object(this, __FILE__, 263, 0);
        break;
    }
}
