// GhostBreakers.cpp -- the objective of the level Ghostbreakers: machines protect the rooms with auras, which take life off the ghosts

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Matrix.h"
#include "List.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "MiniFindpath.h"
#include "LevelData.h"
#include "AppTimer.h"
#include "Panel.h"
#include "Objective.h"

aura_anim_s aura_anim_data[3][16];

/*
================
ObjectiveGhostBreakers::ObjectiveGhostBreakers

Looks for the auras in the level, whose colour is a letter of the object's name, and sets up the machines that make them
================
*/
ObjectiveGhostBreakers::ObjectiveGhostBreakers()
{
    had_time_warning = 0;
    set_blackout_time_level_adjust(30.0f);

    for (int f = 0; f < 3; f++) {
        for (int r = 0; r < 16; r++) {
            room_details[f][r].aura_destroyed = 0;
            room_details[f][r].damage_done_in_room = 0;
            room_details[f][r].aura_type = AURA_NONE;
            room_details[f][r].aura_on = 0;
            room_details[f][r].aura_object_number = -1;
            room_details[f][r].aura_object_p = NULL;

            Sector *sector_p = get_sector_from_floor_and_room(f, r);

            if (sector_p) {
                for (int i = 0; i < sector_p->m_num_objects; i++) {
                    GeometryObject &object = sector_p->m_objects_p[i];

                    if (stristr(object.m_name, "MIST")) {
                        switch (object.m_name[13]) {
                        case 'R':
                            room_details[f][r].aura_type = AURA_RED;
                            break;
                        case 'G':
                            room_details[f][r].aura_type = AURA_GREEN;
                            break;
                        case 'B':
                            room_details[f][r].aura_type = AURA_BLUE;
                            break;
                        }

                        room_details[f][r].aura_on = 1;
                        room_details[f][r].aura_object_number = i;
                        room_details[f][r].aura_object_p = &object;

                        aura_anim_data[f][r].dir.set(get_frandom_number(1.0f, 100.0f), get_frandom_number(1.0f, 100.0f),
                                get_frandom_number(1.0f, 100.0f));
                        aura_anim_data[f][r].pos = aura_anim_data[f][r].dest = object.m_centre;
                        aura_anim_data[f][r].dest.x += get_frandom_number(10.0f, 50.0f);
                        aura_anim_data[f][r].dest.z += get_frandom_number(10.0f, 50.0f);
                        aura_anim_data[f][r].velocity = get_frandom_number(1.0f, 4.0f);
                        aura_anim_data[f][r].terminal_velocity = get_frandom_number(2.0f, 6.0f);
                        aura_anim_data[f][r].acceleration = 0.1f;
                        aura_anim_data[f][r].counter0 = 0.0f;
                    }
                }
            }
        }
    }

    strange_power_already_active = 0;
    sparks_power_already_active = 0;

    // floor, room, strength, destroyed, effects, destroyable, effect_start_time, effect_length
    device_stuff_t green_auration = { 1, 11, 5, 0, AURA_GREEN, 1, 0.0f, 0.0f };
    device_stuff_t blue_auration = { 1, 2, 7, 0, AURA_BLUE, 1, 0.0f, 0.0f };
    device_stuff_t red_auration = { 0, 1, 9, 0, AURA_RED, 1, 0.0f, 0.0f };
    device_stuff_t blue_auration_power = { 0, 5, 7, 0, AURA_BLUE, 0, 0.0f, 30.0f };
    device_stuff_t red_auration_power = { 0, 1, 9, 0, AURA_RED, 0, 0.0f, 10.0f };
    device_stuff_t alarm_system = { 1, 3, 4, 0, AURA_NONE, 1, 0.0f, 0.0f };

    device[0] = green_auration;
    device[1] = blue_auration;
    device[2] = red_auration;
    device[3] = blue_auration_power;
    device[4] = red_auration_power;
    device[5] = alarm_system;

    bob_in_game = 0;
    cheryl_in_game = 0;
    marion_in_game = 0;
    alan_in_game = 0;
    keiron_in_game = 0;
    sam_in_game = 0;
    lindsay_in_game = 0;

    level_task = 1;

    sparks_room = -1;
    sparks_floor = -1;

    strange_room = -1;
    strange_floor = -1;

    had_green_destroyed_narration = 0;
    had_green_and_blue_destroyed_narration = 0;

    for (int i = 0; i < 5; i++) {
        ghost_caught_under_aura[i] = 0;
    }

    power_down_timer = 0.0f;

    set_door_angle(0);
    set_door_handle(0);

    played_level_task_speech = 0;
}

/*
================
ObjectiveGhostBreakers::~ObjectiveGhostBreakers
================
*/
ObjectiveGhostBreakers::~ObjectiveGhostBreakers()
{
}

/*
================
ObjectiveGhostBreakers::room_available

Whether a ghost can go into a room: there is no aura in it, or it is off or destroyed
================
*/
lbool ObjectiveGhostBreakers::room_available(int floor, int room)
{
    if (room_details[floor][room].aura_destroyed) {
        return 1;
    }
    if (room_details[floor][room].aura_type == AURA_NONE || !room_details[floor][room].aura_on) {
        return 1;
    }
    return 0;
}

/*
================
ObjectiveGhostBreakers::update_auras

Switches those auras on again whose machine was without power long enough, and draws the ones that are on
================
*/
void ObjectiveGhostBreakers::update_auras()
{
    for (int device_number = 0; device_number < 6; device_number++) {
        if (!device[device_number].destroyed && !device[device_number].destroyable && device[device_number].effect_start_time != 0.0f) {
            if (app_timer.get_total_time() - device[device_number].effect_start_time >= device[device_number].effect_length) {
                device[device_number].effect_start_time = 0.0f;
                switch_aura(device[device_number].effects, 1, 0);
            }
        }
    }

    for (int f = 0; f < 3; f++) {
        for (int r = 0; r < 16; r++) {
            Sector *sector_p = get_sector_from_floor_and_room(f, r);

            if (sector_p) {
                GeometryObject &object = sector_p->m_objects_p[room_details[f][r].aura_object_number];

                if ((object.m_flags & GEOM_HIDDEN) && !room_details[f][r].aura_destroyed && room_details[f][r].aura_on == 1) {
                    object.m_flags &= ~GEOM_HIDDEN;
                } else if (!(object.m_flags & GEOM_HIDDEN) && (!room_details[f][r].aura_on || room_details[f][r].aura_destroyed == 1)) {
                    object.m_flags |= GEOM_HIDDEN;
                }
            }
        }
    }
}

/*
================
ObjectiveGhostBreakers::switch_aura

Switches all auras of a colour on or off, or destroys them
================
*/
void ObjectiveGhostBreakers::switch_aura(aura_type_e aura_type, lbool flag, lbool destroy)
{
    for (int f = 0; f < 3; f++) {
        for (int r = 0; r < 16; r++) {
            if (room_details[f][r].aura_type == aura_type && !room_details[f][r].aura_destroyed) {
                room_details[f][r].aura_on = flag;
                if (destroy && !flag) {
                    room_details[f][r].aura_destroyed = 1;
                }
            }
        }
    }
}

/*
================
ObjectiveGhostBreakers::check_actor_under_aura

The colour of the aura in the room where somebody is, or AURA_NONE when they are safe there
================
*/
aura_type_e ObjectiveGhostBreakers::check_actor_under_aura(Actor *actor_p)
{
    if (actor_p) {
        Vec4 pos = actor_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 10.0f;
        pos2.y -= 10.0f;

        FindpathStatus *findpath_p = actor_p->get_findpath_p();    // our name
        if (findpath_p) {
            FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);

            if (fpface) {
                zone_polygon_s *zone_poly_p = fpface->zone_poly_p;
                int room = zone_poly_p->room;
                int floor = zone_poly_p->floor;

                if (!room_available(floor, room)) {
                    return room_details[floor][room].aura_type;
                }
            }
        }
    }
    return AURA_NONE;
}

/*
================
ObjectiveGhostBreakers::check_powers_room_by_room

Adds the damage that Strange and Sparks do to the room where they go off, once for each time
================
*/
void ObjectiveGhostBreakers::check_powers_room_by_room()
{
    for (int floor = 0; floor < 3; floor++) {
        for (int room = 0; room < 16; room++) {
            if (!strange_power_already_active && is_power_going_off_in_room(POWER_STRANGE, floor, room)) {
                strange_room = room;
                strange_floor = floor;
                room_details[floor][room].damage_done_in_room += ghost_power_table[POWER_STRANGE].power;
                strange_power_already_active = 1;
                check_for_destroyed_stuff(floor, room, POWER_STRANGE);
            }

            if (!sparks_power_already_active && is_power_going_off_in_room(POWER_SPARKS, floor, room)) {
                sparks_room = room;
                sparks_floor = floor;
                room_details[floor][room].damage_done_in_room += ghost_power_table[POWER_SPARKS].power;
                sparks_power_already_active = 1;
                check_for_destroyed_stuff(floor, room, POWER_SPARKS);
            }
        }
    }
}

/*
================
ObjectiveGhostBreakers::check_powers_ended

Lets the powers count again when they are over. The second half was copied from the first: it asks for Strange instead of
Sparks and so never lets Sparks count again
================
*/
void ObjectiveGhostBreakers::check_powers_ended()
{
    if (strange_room != -1 && strange_floor != -1 && !is_power_going_off_in_room(POWER_STRANGE, strange_floor, strange_room)) {
        strange_power_already_active = 0;
        strange_room = -1;
        strange_floor = -1;
    }

    if (sparks_room != -1 && sparks_floor != -1 && !is_power_going_off_in_room(POWER_STRANGE, sparks_floor, sparks_room)) {
        strange_power_already_active = 0;
        sparks_room = -1;
        sparks_floor = -1;
    }
}

/*
================
ObjectiveGhostBreakers::check_for_destroyed_stuff

What the damage in a room does to the machines in it: some are destroyed, others only have no power for some time. A narrator
tells when it wasn't enough
================
*/
void ObjectiveGhostBreakers::check_for_destroyed_stuff(int floor, int room, int power)
{
    for (int device_number = 0; device_number < 6; device_number++) {
        if (device[device_number].floor == floor && device[device_number].room == room) {
            if (!device[device_number].destroyed && device[device_number].destroyable == 1
                    && room_details[floor][room].damage_done_in_room >= device[device_number].device_strength) {
                device[device_number].destroyed = 1;
                if (device[device_number].effects != AURA_NONE) {
                    switch_aura(device[device_number].effects, 0, 1);
                }
            } else if (!device[device_number].destroyed && !device[device_number].destroyable
                    && room_details[floor][room].damage_done_in_room >= device[device_number].device_strength) {
                if (device[device_number].effect_start_time == 0.0f) {
                    device[device_number].effect_start_time = app_timer.get_total_time();
                    room_details[floor][room].damage_done_in_room = 0;
                    switch_aura(device[device_number].effects, 0, 0);
                }
            } else if (!device[device_number].destroyed && room_details[floor][room].damage_done_in_room <= device[device_number].device_strength) {
                if (power == POWER_STRANGE) {
                    play_speech("gb_hit_by_strange", 0);
                } else if (power == POWER_SPARKS) {
                    play_speech("gb_hit_by_sparks", 0);
                }
            }
        }
    }
}

/*
================
ObjectiveGhostBreakers::check_for_ghost_caught_under_aura

An aura takes life off a ghost in its room, after four seconds, two or one: green is the weakest, red the strongest
================
*/
void ObjectiveGhostBreakers::check_for_ghost_caught_under_aura()
{
    for (int ghost_num = 0; ghost_num < 5; ghost_num++) {
        if (ghosts[ghost_num].npc_handle) {
            Actor *actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[ghost_num].npc_handle);

            if (!ghost_caught_under_aura[ghost_num]) {
                if (check_actor_under_aura(actor_p) != AURA_NONE) {
                    time_ghost_caught_under_aura[ghost_num] = app_timer.get_total_time();
                    play_speech("gb_caught_under_aura", 0);
                    ghost_caught_under_aura[ghost_num] = 1;
                }
            } else {
                aura_type_e aura_type = check_actor_under_aura(actor_p);

                if (aura_type == AURA_NONE) {
                    ghost_caught_under_aura[ghost_num] = 0;
                    time_ghost_caught_under_aura[ghost_num] = 0.0f;
                } else {
                    switch (aura_type) {
                    case AURA_GREEN:
                        if (time_ghost_caught_under_aura[ghost_num] != 0.0f
                                && time_ghost_caught_under_aura[ghost_num] + 4.0f < app_timer.get_total_time()) {
                            time_ghost_caught_under_aura[ghost_num] = app_timer.get_total_time();
                            deduct_life_off_ghost(ghost_num, 10.0f);
                        }
                        break;
                    case AURA_BLUE:
                        if (time_ghost_caught_under_aura[ghost_num] != 0.0f
                                && time_ghost_caught_under_aura[ghost_num] + 2.0f < app_timer.get_total_time()) {
                            time_ghost_caught_under_aura[ghost_num] = app_timer.get_total_time();
                            deduct_life_off_ghost(ghost_num, 10.0f);
                        }
                        break;
                    case AURA_RED:
                        if (time_ghost_caught_under_aura[ghost_num] != 0.0f
                                && time_ghost_caught_under_aura[ghost_num] + 1.0f < app_timer.get_total_time()) {
                            time_ghost_caught_under_aura[ghost_num] = app_timer.get_total_time();
                            deduct_life_off_ghost(ghost_num, 10.0f);
                        }
                        break;
                    }
                }
            }
        }
    }
}

/*
================
ObjectiveGhostBreakers::check_aura_on_off

The green aura is off as long as a Blackout is going on
================
*/
void ObjectiveGhostBreakers::check_aura_on_off()
{
    if (is_power_going_off_in_scene(POWER_BLACKOUT)) {
        switch_aura(AURA_GREEN, 0, 0);
    } else {
        switch_aura(AURA_GREEN, 1, 0);
    }
}

/*
================
adjust_actor_busted_if_needed

A visitor who has fled doesn't count for the player: 2 instead of 1
================
*/
void adjust_actor_busted_if_needed(Actor *actor_p)
{
    if (actor_p) {
        if (humans[actor_p->m_panel_index].busted == 1) {
            humans[actor_p->m_panel_index].busted = 2;
        }
    }
}

/*
================
ObjectiveGhostBreakers::check_num_normal_humans

How many of the eight who work here are still there
================
*/
int ObjectiveGhostBreakers::check_num_normal_humans()
{
    int num_normal_humans = 0;

    if (get_human_by_name("Haid")) {
        num_normal_humans++;
    }
    if (get_human_by_name("Sutton")) {
        num_normal_humans++;
    }
    if (get_human_by_name("Ralph")) {
        num_normal_humans++;
    }
    if (get_human_by_name("Gerhard")) {
        num_normal_humans++;
    }
    if (get_human_by_name("Michael")) {
        num_normal_humans++;
    }
    if (get_human_by_name("Tomas")) {
        num_normal_humans++;
    }
    if (get_human_by_name("Sally")) {
        num_normal_humans++;
    }
    if (get_human_by_name("Harry")) {
        num_normal_humans++;
    }
    return num_normal_humans;
}

/*
================
ObjectiveGhostBreakers::check_and_update_extras

How many of the visitors are there
================
*/
int ObjectiveGhostBreakers::check_and_update_extras()
{
    int num_extras_left = 0;

    Actor *bob_p = get_human_by_name("Bob");
    if (bob_p) {
        num_extras_left++;
    }
    Actor *cheryl_p = get_human_by_name("Cheryl");
    if (cheryl_p) {
        num_extras_left++;
    }
    Actor *marion_p = get_human_by_name("Marion");
    if (marion_p) {
        num_extras_left++;
    }
    Actor *alan_p = get_human_by_name("Alan");
    if (alan_p) {
        num_extras_left++;
    }
    Actor *keiron_p = get_human_by_name("Keiron");
    if (keiron_p) {
        num_extras_left++;
    }
    Actor *sam_p = get_human_by_name("Sam");
    if (sam_p) {
        num_extras_left++;
    }
    Actor *lindsay_p = get_human_by_name("Lindsay");
    if (lindsay_p) {
        num_extras_left++;
    }

    adjust_actor_busted_if_needed(bob_p);
    adjust_actor_busted_if_needed(cheryl_p);
    adjust_actor_busted_if_needed(marion_p);
    adjust_actor_busted_if_needed(alan_p);
    adjust_actor_busted_if_needed(keiron_p);
    adjust_actor_busted_if_needed(sam_p);
    adjust_actor_busted_if_needed(lindsay_p);

    return num_extras_left;
}

/*
================
ObjectiveGhostBreakers::do_execute

From ten in the evening until four in the morning a visitor comes every hour, unless one is still there
================
*/
lbool ObjectiveGhostBreakers::do_execute()
{
    int num_normal_humans;
    int num_extras_left;

    check_humans_for_cleanup(1);

    animate_aura();

    if (get_todo_after_speech_and_cut_camera_finished()) {
        return 1;
    }

    num_normal_humans = check_num_normal_humans();
    num_extras_left = check_and_update_extras();

    if (get_flyby_camera_p()) {
        return 1;
    }

    update_music();

    if (!num_normal_humans && !(level_task & 2)) {
        play_speech("gb_failed_blue_murder", 0);
        g_panel_p->roll_out();
        set_state(OBJECTIVE_FAILED);
        return 1;
    }

    if ((level_task & 1) && !(played_level_task_speech & 1)) {
        play_speech("gb_task_01", 0);
        played_level_task_speech |= 1;
    }

    if ((level_task & 2) && !(played_level_task_speech & 2)) {
        play_speech("gb_task_02", 0);
        played_level_task_speech |= 2;
    }

    if ((level_task & 4) && !(played_level_task_speech & 4)) {
        play_speech("gb_task_03", 0);
        played_level_task_speech |= 4;
    }

    // the visitors
    if (!bob_in_game && g_panel_p->its_past_the_hour(10, 0)) {
        if (!num_extras_left) {
            gb_add_new_mortal(8);
        }
        bob_in_game = 1;
    }

    if (!cheryl_in_game && g_panel_p->its_past_the_hour(11, 0)) {
        if (!num_extras_left) {
            gb_add_new_mortal(9);
        }
        cheryl_in_game = 1;
    }

    if (!marion_in_game && g_panel_p->its_past_the_hour(12, 0)) {
        if (!num_extras_left) {
            gb_add_new_mortal(10);
        }
        marion_in_game = 1;
    }

    if (!alan_in_game && g_panel_p->its_past_the_hour(1, 1)) {
        if (!num_extras_left) {
            gb_add_new_mortal(11);
        }
        alan_in_game = 1;
    }

    if (!keiron_in_game && g_panel_p->its_past_the_hour(2, 1)) {
        if (!num_extras_left) {
            gb_add_new_mortal(12);
        }
        keiron_in_game = 1;
    }

    if (!sam_in_game && g_panel_p->its_past_the_hour(3, 1)) {
        if (!num_extras_left) {
            gb_add_new_mortal(13);
        }
        sam_in_game = 1;
    }

    if (!lindsay_in_game && g_panel_p->its_past_the_hour(4, 1)) {
        if (!num_extras_left) {
            gb_add_new_mortal(14);
        }
        lindsay_in_game = 1;
    }

    check_aura_on_off();
    check_powers_room_by_room();
    check_powers_ended();
    update_auras();
    check_for_ghost_caught_under_aura();

    if (!had_green_destroyed_narration && device[0].destroyed) {
        had_green_destroyed_narration = 1;
        play_speech("gb_green_destroyed", 0);
    }

    if (!had_green_and_blue_destroyed_narration && device[0].destroyed && device[1].destroyed) {
        had_green_and_blue_destroyed_narration = 1;
        play_speech("gb_red_no_recover", 0);
    }

    Check_Toilet_Door();
    return 1;
}

float a_scale = 0.004f;

/*
================
ObjectiveGhostBreakers::animate_aura

Moves the pictures of the auras: each wanders about its destination, now and then in another direction
================
*/
void ObjectiveGhostBreakers::animate_aura()
{
    const float frames_passed = app_timer.get_frames_passed();    // our name
    float yr = app_timer.get_frames_passed();                     // guess: this value. Set to 0 before it is read

    for (int f = 0; f < 3; f++) {
        for (int r = 0; r < 16; r++) {
            GeometryObject *object_p = room_details[f][r].aura_object_p;

            if (object_p && !(object_p->m_flags & GEOM_HIDDEN)) {
                aura_anim_s &anim = aura_anim_data[f][r];
                Vec3 heading = anim.dest - anim.pos;

                heading.normalize();

                // slower away from the destination, faster towards it
                float dot = heading.dot(anim.dir);    // our name
                if (dot < 0.0f) {
                    anim.velocity -= anim.acceleration * frames_passed;
                    if (anim.velocity < 0.0f) {
                        anim.velocity = 0.0f;
                    }
                } else {
                    anim.velocity += anim.acceleration * frames_passed;
                    if (anim.velocity > anim.terminal_velocity) {
                        anim.velocity = anim.terminal_velocity;
                    }
                }

                float dist = anim.pos.distance(anim.dest);    // our name
                Vec4 h;

                if (dist < 30.0f) {
                    h = heading * (((30.0f - dist) / 30.0f * 2.0f + 1.0f) * 0.15f);
                } else {
                    h = heading * 0.15f;
                }

                anim.dir += h * frames_passed;
                anim.dir.normalize();

                Vec4 delta = anim.dir * anim.velocity;
                anim.pos += delta * frames_passed;

                anim.counter0 -= frames_passed;
                if (anim.counter0 < 0.0f) {
                    anim.counter0 = 0.0f;
                }
                if (anim.counter0 == 0.0f) {
                    anim.dir = anim.dir.rotated(get_frandom_number(-80.0f, 80.0f), Vec3(0.0f, 1.0f, 0.0f));
                    anim.counter0 = get_frandom_number(12.0f, 27.0f);
                }

                Matrix matrix;

                yr = 0.0f;
                matrix.do_glRotatef(yr, Vec3(0.0f, 1.0f, 0.0f));
                matrix.do_glScalef(Vec3(a_scale, a_scale, a_scale));
                object_p->apply_uv_matrix(matrix, anim.pos);
            }
        }
    }
}
