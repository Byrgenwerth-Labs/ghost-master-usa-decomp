// Blackout.cpp -- the power that switches off all lights of the level for a while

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
#include "GFXSystem.h"
#include "SplineEffect.h"
#include "Target.h"
#include "AppTimer.h"
#include "game.h"
#include "Objective.h"

/*
================
PowerBlackout::init

Looks for the light switch of the room, and makes the table with which rooms have light. m_timer3 is the most rooms that a floor has.
Returns 0 when no level is loaded
================
*/
lbool PowerBlackout::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    int max_rooms;

    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_timer0 = 0;
    m_timer1 = 0;
    m_timer2 = 0;
    m_timer3 = 0;
    set_state(0);

    power_start_time = 0.0f;
    power_length = 0.0f;

    m_fetter_p = find_first_fetter(FETTER_LIGHT_SWITCH, m_sector_p, m_fetter_handle);

    max_rooms = 0;
    for (int f = 0; f < current_scene_p->num_floors; f++) {
        if (current_scene_p->floors_p[f].num_rooms > max_rooms) {
            max_rooms = current_scene_p->floors_p[f].num_rooms;
        }
    }
    m_timer3 = max_rooms;

    lights_on_off = (int *) dbg_malloc(0, current_scene_p->num_floors * max_rooms * sizeof(int), 107, __FILE__, "LightSettings");

    return 1;
}

/*
================
PowerBlackout::switch_off_lights

Notes which rooms have light, switches it off, and sets how long it stays dark: 30 seconds and what the level adds, but at least 20. In the
level Ghost Breakers each time is 10 seconds shorter than the last one
================
*/
void PowerBlackout::switch_off_lights()
{
    if (current_scene_p) {
        for (int f = 0; f < current_scene_p->num_floors; f++) {
            for (int r = 0; r < current_scene_p->floors_p[f].num_rooms; r++) {
                lights_on_off[f * m_timer3 + r] = current_scene_p->floors_p[f].rooms_p[r].light_on;
                if (current_scene_p->floors_p[f].rooms_p[r].light_on) {
                    current_scene_p->floors_p[f].rooms_p[r].set_light_state(0);
                    current_scene_p->floors_p[f].rooms_p[r].light_on = false;
                }
            }
        }
    }

    power_start_time = app_timer.get_total_time();
    power_length = game.objective()->get_blackout_time_level_adjust() + 30.0f;
    if (power_length < 20.0f) {
        power_length = 20.0f;
    }

    if (game.get_level_number() == LEVEL_GHOST_BREAKERS) {
        game.objective()->set_blackout_time_level_adjust(game.objective()->get_blackout_time_level_adjust() - 10.0f);
    }
}

/*
================
PowerBlackout::execute

State 0 sends a spell from the ghost's head to the light switch, and one to a person of the room each frame. A room without a switch gets
dark at once. In state 2, when the spell arrives, an arc leaps between the head and the switch, all lights go out, and that counts as a hit
for everybody in the room. State 1 waits. In the last 10 seconds the lights flicker, then they are as before, and in state 3 the power
ends
================
*/
void PowerBlackout::execute()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        dbg_free(lights_on_off);
        object_mgr.remove_object(this, __FILE__, 165, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[actor_p->find_limb("MDL-jnt-HEADBONE")].m_elements.m_4x4[3];
        Actor *target_actor_p;

        if (m_timer2 == 0) {                              // counts the people that were found
            int limb;

            target_actor_p = find_first_human(m_room, m_floor, 1);

            limb = actor_p->find_limb("MDL-jnt-HEADBONE");

            if (!m_fetter_p) {
                switch_off_lights();
                set_state(1);
                break;
            }

            Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

            trigger_generic_effect(actor_pos, (Vec3 &) m_fetter_p->locator_p->m_position, GFX_MESSAGE_BLACKOUT, 0);

            sound_mgr.play_sfx(SFX_POWERCAST_INSIDE_TARGET1, 1.0f, false, actor_pos);
        } else {
            target_actor_p = find_next_human(1);
        }

        if (target_actor_p) {
            trigger_generic_effect(pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"), GFX_MESSAGE_NOTIFY, 0);
            m_timer2++;
        } else {
            set_state(2);
        }
        break;
    }
    case 2: {
        Target *target_p;
        gfx_message_e message = get_message((void **) &target_p);    // our name

        if (message == GFX_MESSAGE_BLACKOUT) {
            actor_p->get_ai_p()->power_hit_humans_in_room(m_floor, m_room, m_type);

            int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
            Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
            Vec4 switch_pos = target_p->get_pos();

            add_child(run_effect("Spark", (Vec3 &) switch_pos, NULL));

            add_child(run_effect("Elec_Point", actor_pos, NULL));
            add_child(run_effect("Elec_Point", (Vec3 &) switch_pos, NULL));

            DynamicLight *light_p;
            Vec4 colour(255.0f, 255.0f, 255.0f, 1.0f);

            light_p = new DynamicLight;
            light_p->set_name("Light");
            object_mgr.add_object(light_p);
            light_p->init(6, switch_pos, 100.0f, colour, 0);

            sound_mgr.play_sfx(SFX_HAUNTER_NOISE_SHOCK, 1.0f, false, switch_pos);

            switch_off_lights();

            Vec4 n = actor_pos;                       // the places of the arc, from the head to the switch
            Vec4 dir = switch_pos - n;
            float len = dir.length();                     // our name

            dir *= 1.0f / len;
            dir *= len / 5.0f;

            Vec4 nodes[6];

            for (int i = 0; i < 6; i++) {
                nodes[i] = n;
                n += dir;
            }

            SplineEffect *se_p;

            se_p = new SplineEffect;
            se_p->set_name("SplineEffect");
            object_mgr.add_object(se_p);
            se_p->init((Vec3 &) nodes[0], 6, nodes, 0);
            se_p->set_min_max_width(8.0f, 8.0f);
            se_p->set_life(100);
            se_p->set_fade_in_life(40);
            se_p->set_fade_out_life(40);
            se_p->set_behaviour(SPLINE_B_SPARKS);
            se_p->load_texture("StandAloneTex\\FetterTether.tga", 0);
            se_p->set_colour(100, 100, 255, 255);
            add_child(se_p->get_handle());

            set_state(1);
        }
        break;
    }
    case 1:
        if (power_start_time != 0.0f && power_start_time + power_length < app_timer.get_total_time()) {
            if (current_scene_p) {
                for (int f = 0; f < current_scene_p->num_floors; f++) {
                    for (int r = 0; r < current_scene_p->floors_p[f].num_rooms; r++) {
                        if (lights_on_off[f * m_timer3 + r]) {
                            if (!current_scene_p->floors_p[f].rooms_p[r].light_on) {
                                current_scene_p->floors_p[f].rooms_p[r].set_light_state(1);
                                current_scene_p->floors_p[f].rooms_p[r].light_on = true;
                            }
                        }
                    }
                }
            }
            set_state(3);
        } else if (power_start_time != 0.0f && power_start_time + power_length - 10.0f < app_timer.get_total_time()) {
            if (get_frandom_number(0.0f, 50.0f) < 20.0f) {
                int light_state = 0;

                if (get_frandom_number(0.0f, 50.0f) < 20.0f) {
                    light_state = 1;
                }

                if (current_scene_p) {
                    for (int f = 0; f < current_scene_p->num_floors; f++) {
                        for (int r = 0; r < current_scene_p->floors_p[f].num_rooms; r++) {
                            if (lights_on_off[f * m_timer3 + r]) {
                                if (current_scene_p->floors_p[f].rooms_p[r].light_on != light_state) {
                                    current_scene_p->floors_p[f].rooms_p[r].set_light_state(light_state);
                                    current_scene_p->floors_p[f].rooms_p[r].light_on = light_state != 0;
                                }
                            }
                        }
                    }
                }
            }
        }
        break;
    case 3:
        dbg_free(lights_on_off);
        printf("KILLED GHOST POWER!\n");
        object_mgr.remove_object(this, __FILE__, 372, 0);
        break;
    }
}
