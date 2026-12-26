// Brainwave.cpp -- the power that plants an idea into the people of a room, so that somebody does what the level needs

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
#include "game.h"
#include "TrapDoors.h"

int barracks_brainvave_flags = 0;

/*
================
cando_summoners_td_ready

Can Mike use the book yet? The trap doors have to be open and the book moved
================
*/
lbool cando_summoners_td_ready(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    return summoners_trap_doors.get_doors_open() && summoners_book_moved;
}

/*
================
cando_summoners_can_get_key

Can Bruce take the key yet? Task 2 of the level has to be open for that, and somebody nearer than 100 to the waypoint
================
*/
lbool cando_summoners_can_get_key(Actor *actor_p, int not_used, ai_waypoint_s *waypoint_p)
{
    if (cando_check_level_task(actor_p, 2, waypoint_p)) {
        if (cando_is_mortal_within_radius(actor_p, 100, waypoint_p)) {
            return 1;
        }
    }

    return 0;
}

/*
================
check_if_Bruce_will_open_the_trap_doors

Would the trap doors open if Bruce tried it now?
================
*/
lbool check_if_Bruce_will_open_the_trap_doors(Actor *actor_p, int not_used)
{
    return summoners_trap_doors.will_trap_doors_open() != 0;
}

// Who has which idea in a level: the person, what they do then, what ends it, and whether they can do it again. The last entry is empty
BrainWave CuckoosNest_brainwaves[2] =
        { { "Merkin", { CANDO_FIND_KEY, (int) cando_is_mortal_within_radius, 100 }, CANDO_DOOR_UNLOCKED, NULL, 0, 1 } };

BrainWave summoners_folly_brainwaves[4] = {
    { "Sarah", { CANDO_FIND_INSECTICIDE, 0, 0 }, CANDO_USE_INSECTISIDE, NULL, 0, 1 },
    { "Bruce", { CANDO_PICK_UP_KEY, (int) cando_summoners_can_get_key, 0 }, CANDO_OPEN_TD, NULL,
            (int) check_if_Bruce_will_open_the_trap_doors, 1 },
    { "Mike", { CANDO_BOOKLAND, (int) cando_summoners_td_ready, 0 }, CANDO_DWBOOK, NULL, 0, 1 }
};

BrainWave a_barracks_too_far_brainwaves[5] = {
    { "Williams", { CANDO_PICKUP_EVIDENCE_ONE, 0, 0 }, CANDO_PUTDOWN_EVIDENCE1, NULL, 0, 1 },
    { "Ermey", { CANDO_PICKUP_EVIDENCE_TWO, 0, 0 }, CANDO_PUTDOWN_EVIDENCE2, NULL, 0, 1 },
    { "Pierce", { CANDO_PICKUP_EVIDENCE_THREE, 0, 0 }, CANDO_PUTDOWN_EVIDENCE3, NULL, 0, 1 },
    { "Mulcahy", { CANDO_LOOK_AT_PHOTO, 0, 0 }, CANDO_BLESS_GRAVE, NULL, 0, 1 }
};

BrainWave free_willy_and_billy_brainwaves[6] = {
    { "Willy", { CANDO_MAP, 0, 0 }, CANDO_GO_TO_ROOM_2, NULL, 0, 0 },
    { "Billy", { CANDO_MAP, 0, 0 }, CANDO_GO_TO_ROOM_2, NULL, 0, 0 },
    { "Diane", { CANDO_PICK_UP_BOOK, 0, 0 }, CANDO_MEDITATE, NULL, 0, 0 },
    { "Officer Haid", { CANDO_PICKUP_MENU, 0, 0 }, CANDO_PHONE_FOR_PIZZA, NULL, 0, 0 },
    { "Officer Sutton", { CANDO_PICKUP_TOILET_ROLL, 0, 0 }, CANDO_USE_TOILET, NULL, 0, 0 }
};

BrainWave *all_level_brainwaves[17] = {
    NULL, NULL, NULL, NULL, summoners_folly_brainwaves, NULL, a_barracks_too_far_brainwaves,
    free_willy_and_billy_brainwaves, CuckoosNest_brainwaves, CuckoosNest_brainwaves, NULL, NULL, NULL, NULL,
    CuckoosNest_brainwaves
};

/*
================
PowerBrainwave::init

Counts as a hit for everybody in the ghost's room at once. Returns 0 when no level is loaded
================
*/
lbool PowerBrainwave::init(Actor *parent_p, power_e power_type, int floor, int room)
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
    m_timer3 = 0;
    set_state(0);

    return 1;
}

/*
================
check_cando_is_in_same_sector

Has the room where human_p stands a free waypoint for this action?
================
*/
lbool check_cando_is_in_same_sector(int can_do, Actor *human_p)
{
    Room *current_room_p;
    int floor;
    int room;
    FindpathStatus *fp_p = human_p->get_findpath_p();     // our name

    floor = fp_p->get_face_on_floor();
    room = fp_p->get_face_on_room();

    if (floor == -1) {
        return 0;
    }

    current_room_p = &current_scene_p->floors_p[floor].rooms_p[room];

    for (int i2 = 0; i2 < current_room_p->num_things_todo; i2++) {
        if (current_room_p->ai_waypoint_p[i2].anim_info == can_do) {
            if (current_room_p->ai_waypoint_p[i2].in_use_by == 0) {
                return 1;
            }
        }
    }

    return 0;
}

/*
================
PowerBrainwave::execute

State 0 begins with the sound, and sends a spell from the ghost's head to one person of the room each frame. State 1 waits until all effects
are over, then the power ends. What an idea does is in brainwave_callback
================
*/
void PowerBrainwave::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        object_mgr.remove_object(this, __FILE__, 250, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p;

        if (m_timer3 == 0) {                              // set when the sound has begun
            m_timer3 = 1;
            sound_mgr.play_sfx(SFX_HAUNTER_BRAINWAVE, 1.0f, false, pos);
        }

        if (m_timer2 == 0) {                              // counts the people that were found
            target_actor_p = find_first_human(m_room, m_floor, 1);
        } else {
            target_actor_p = find_next_human(1);
        }

        if (target_actor_p) {
            trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"),
                    GFX_MESSAGE_NOTIFY, 0);
            m_timer2++;
        } else {
            m_timer2 = 0;
            set_state(1);
        }
        break;
    }
    case 1:
        if (all_child_handles_finished()) {
            printf("KILLED GHOST POWER!\n");
            object_mgr.remove_object(this, __FILE__, 303, 0);
        }
        break;
    }
}

/*
================
brainwave_callback

Gives a person who was hit an idea: the first of the level's table that has their name and whose condition holds. They leave what they are
doing, and what they are to do stands in a bubble above them. The others only get a crossed out bubble
================
*/
void brainwave_callback(Actor *actor_p)
{
    int panel_index;
    BrainWave *brainwave_p;

    actor_p->get_ai_p()->do_cando(cando_curious_one);

    panel_index = actor_p->m_panel_index;

    if (humans[panel_index].thought_bubble_mission_complete) {
        humans[panel_index].display_thought_bubble = 1;
        actor_p->bubble_enable(cross_id, BUBBLE_BRAINWAVE, -1.0f);
        return;
    }

    brainwave_p = all_level_brainwaves[game.get_level_number()];
    if (brainwave_p) {
        for (; brainwave_p->m_actor_name_p; brainwave_p++) {
            if (strcmp(humans[panel_index].name, brainwave_p->m_actor_name_p) == 0) {
                if (!brainwave_p->m_condition_func || brainwave_p->m_condition_func()) {
                    AIHuman *human_ai_p = (AIHuman *) actor_p->get_ai_p();    // our name

                    human_ai_p->actor_stop_findpath();
                    human_ai_p->clear_waypoint_in_use();
                    human_ai_p->m_decision_p = human_ai_p->m_waypoint_p;
                    cando_reset_speech(actor_p, 0);

                    humans[panel_index].mind_control_first_todo_p = &brainwave_p->m_mind_control_cando;
                    humans[panel_index].thought_bubble_clear_cando.cando = brainwave_p->m_mind_control_done_cando;
                    humans[panel_index].thought_bubble_clear_cando.can_do_again = brainwave_p->can_do_again;
                    humans[panel_index].thought_bubble_clear_cando.check_complete_func = brainwave_p->m_check_complete_func;

                    actor_p->bubble_enable(humans[panel_index].thought_bubble_id, BUBBLE_BRAINWAVE, -1.0f);
                    humans[panel_index].display_thought_bubble = 1;

                    humans[panel_index].display_highlight = 1;
                    return;
                }
            }
        }
    }

    humans[panel_index].display_thought_bubble = 1;
    actor_p->bubble_enable(cross_id, BUBBLE_BRAINWAVE, -1.0f);
}
