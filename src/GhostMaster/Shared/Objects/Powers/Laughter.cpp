// Laughter.cpp -- the power that makes the people of a room laugh

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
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
PowerLaughter::init

Counts as a hit for everybody in the ghost's room at once. Returns 0 when no level is loaded
================
*/
lbool PowerLaughter::init(Actor *parent_p, power_e power_type, int floor, int room)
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
PowerLaughter::execute

Only plays the sound of the spell at the ghost's head, and ends
================
*/
void PowerLaughter::execute()
{
    Actor *actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);    // our name
    int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
    Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

    sound_mgr.play_sfx(SFX_POWERCAST_INSIDE_TARGET1, 1.0f, false, pos);

    printf("KILLED GHOST POWER!\n");
    object_mgr.remove_object(this, __FILE__, 106, 0);
}
