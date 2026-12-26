// Howl.cpp -- the power that howls at the people of a room

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "geom3d.h"
#include "Matrix.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "GhostPower.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "game.h"

/*
================
PowerHowl::init

Counts as a hit for everybody in the ghost's room at once. Returns 0 when no level is loaded
================
*/
lbool PowerHowl::init(Actor *parent_p, power_e power_type, int floor, int room)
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

    m_timer2 = 0;
    set_state(0);
    return 1;
}

/*
================
PowerHowl::execute

State 0 lets the effect of the howl off at the ghost's head, in the direction that the ghost looks in, and sends a spell from there to
the head of one person each frame, with a light. State 1 waits until all effects are over, then the power ends
================
*/
void PowerHowl::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 104, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        DynamicLight *light_p;

        if (m_timer2 == 0) {                              // counts the people that were found
            Vec4 y_axis = actor_p->get_dir();
            Vec4 x_axis = y_axis.cross(geom3d::up);
            Vec4 z_axis = -x_axis.cross(y_axis);
            Matrix howl_mat;

            howl_mat.set_x_axis(x_axis);
            howl_mat.set_y_axis(y_axis);
            howl_mat.set_z_axis(z_axis);
            howl_mat.set_translation(pos);

            add_child(init_effect("Howl", howl_mat));

            sound_mgr.play_sfx(SFX_HAUNTER_HOWL, 1.0f, false, pos);
        }

        Vec4 colour(32.0f, 32.0f, 200.0f, 1.0f);

        light_p = new DynamicLight;
        light_p->set_name("Light");
        object_mgr.add_object(light_p);
        light_p->init(5, (Vec4 &) pos, 180.0f, colour, 0);

        Actor *target_actor_p;

        if (m_timer2 == 0) {
            target_actor_p = find_first_human(m_room, m_floor, 1);
        } else {
            target_actor_p = find_next_human(1);
        }
        if (target_actor_p) {
            trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);
            m_timer2++;
        }
        if (!target_actor_p) {                            // that was the last one
            set_state(1);
        }
        break;
    }
    case 1:
        if (all_child_handles_finished()) {
            if (game.get_level_number() == LEVEL_GHOULROOM) {
                if (tutorial_stage == TUTORIAL_STAGE_8) {
                    tutorial_start_time = app_timer.get_total_time();
                }
            }
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 186, 0);
        }
        break;
    }
}
