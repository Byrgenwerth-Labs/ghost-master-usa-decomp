// actor.cpp -- the people and the ghosts of a level: their states, how they move, what stops them, and the doors that they open

#include "library.h"
#include "names.h"
#include "functions.h"
#include "globals.h"
#include "geom3d.h"
#include "List.h"
#include "MiniFindpath.h"
#include "Vector.h"
#include "Findpath.h"
#include "CollisionMesh.h"
#include "bodyanim.h"
#include "Target.h"
#include "AppTimer.h"
#include "Actor.h"
#include "SceneGraph.h"
#include "game.h"
#include "logging.h"

// How each state begins and what it does in every frame, by the animation: general_anim_e, up to 39
states_t actor_state_table[40] = {
    { &Actor::init_stand, &Actor::stand },
    { &Actor::init_stand, &Actor::stand },                // ANIM_STAND
    { &Actor::init_walk, &Actor::walk },
    { &Actor::init_walk_backwards, &Actor::walk_backwards },
    { &Actor::init_run, &Actor::run },
    { &Actor::init_bored, &Actor::stand },                // ANIM_BORED1
    { &Actor::init_bored, &Actor::stand },
    { &Actor::init_bored, &Actor::stand },
    { &Actor::init_bored, &Actor::stand },
    { &Actor::init_bored, &Actor::stand },
    { &Actor::check_turn, &Actor::wait_end_of_turn },     // ANIM_TURN_90_CLOCKWISE
    { &Actor::check_turn, &Actor::wait_end_of_turn },
    { &Actor::check_turn, &Actor::wait_end_of_turn },
    { &Actor::check_turn, &Actor::wait_end_of_turn },
    { &Actor::init_cando_anim, &Actor::cando_anim },      // ANIM_LIGHT_ON_OFF, for all things to do
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_cando_anim, &Actor::cando_anim },
    { &Actor::init_cando_anim, &Actor::cando_anim },
    { &Actor::init_cando_anim, &Actor::cando_anim },
    { &Actor::init_cando_anim, &Actor::cando_anim },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand },
    { &Actor::init_stand, &Actor::common_stand }
};

float close1 = 180.0f;                                    // nothing reads these two
float close2 = 60.0f;

// The voice of each person, as an offset in Hz, and which of its screams comes next
int human_voice_freq[20];
int scream_tab[20];

// What people scream, by how they walk: from uneasy to running away. For a man the same number of SFX_MORTAL_MALE_ is played
int scream_list0[3] = { SFX_MORTAL_FEMALE_SCREAM_1, SFX_MORTAL_FEMALE_SCREAM_2, SFX_MORTAL_FEMALE_CRY_2 };
int scream_list1[3] = { SFX_MORTAL_FEMALE_SCREAM_1, SFX_MORTAL_FEMALE_SCREAM_2, SFX_MORTAL_FEMALE_CRY_3 };
int scream_list2[3] = { SFX_MORTAL_FEMALE_SCREAM_1, SFX_MORTAL_FEMALE_SCREAM_2, SFX_MORTAL_FEMALE_SCREAM_3 };
int scream_list3[3] = { SFX_MORTAL_FEMALE_SCREAM_3, SFX_MORTAL_FEMALE_SCREAM_4, SFX_MORTAL_FEMALE_SCREAM_5 };
int scream_list4[3] = { SFX_MORTAL_FEMALE_SCREAM_6, SFX_MORTAL_FEMALE_SCREAM_7, SFX_MORTAL_FEMALE_SCREAM_8 };

Runtimeinfo Actor::m_classActor = { "Actor", &Body::m_classBody };

/*
================
Actor::get_runtime_info
================
*/
Runtimeinfo *Actor::get_runtime_info() const
{
    return &m_classActor;
}

/*
================
ApplyMatrix

Turns vec by mat, moves it by the last row of mat, and puts it into result.
================
*/
void ApplyMatrix(Matrix &mat, Vec4 &vec, Vec4 &result)
{
    result.x = mat.m_elements.m_4x4[0][0] * vec.x + mat.m_elements.m_4x4[0][1] * vec.y
            + mat.m_elements.m_4x4[0][2] * vec.z + mat.m_elements.m_4x4[3][0];

    result.y = mat.m_elements.m_4x4[1][0] * vec.x + mat.m_elements.m_4x4[1][1] * vec.y
            + mat.m_elements.m_4x4[1][2] * vec.z + mat.m_elements.m_4x4[3][1];

    result.z = mat.m_elements.m_4x4[2][0] * vec.x + mat.m_elements.m_4x4[2][1] * vec.y
            + mat.m_elements.m_4x4[2][2] * vec.z + mat.m_elements.m_4x4[3][2];

    result.w = 1.0f;
}

// How somebody walks and how fast, by what is left of the nerves (freaked_out, 100 is calm, in tens) and by the urgency
int walk_table[10][4] = {
    { ANIM_RUN_SCARED, ANIM_RUN_SCARED, ANIM_RUN_SCARED, ANIM_RUN_SCARED },
    { ANIM_RUN_SCARED, ANIM_RUN_SCARED, ANIM_RUN_SCARED, ANIM_RUN_SCARED },
    { ANIM_RUN_SCARED, ANIM_RUN_SCARED, ANIM_RUN_SCARED, ANIM_RUN_SCARED },
    { ANIM_WALK9, ANIM_JOG, ANIM_RUN_SCARED, ANIM_RUN_SCARED },
    { ANIM_WALK8, ANIM_JOG, ANIM_RUN_SCARED, ANIM_RUN_SCARED },
    { ANIM_WALK7, ANIM_JOG, ANIM_RUN_NORMAL, ANIM_RUN_NORMAL },
    { ANIM_WALK6, ANIM_JOG, ANIM_RUN_NORMAL, ANIM_RUN_NORMAL },
    { ANIM_WALK5, ANIM_JOG, ANIM_RUN_NORMAL, ANIM_RUN_NORMAL },
    { ANIM_WALK, ANIM_JOG, ANIM_RUN_NORMAL, ANIM_RUN_NORMAL },
    { ANIM_WALK2, ANIM_JOG, ANIM_RUN_NORMAL, ANIM_RUN_NORMAL }
};

float move_table_rate[10][4] = {
    { 1.2f, 1.2f, 1.2f, 1.6f },
    { 1.2f, 1.2f, 1.2f, 1.6f },
    { 1.2f, 1.2f, 1.2f, 1.6f },
    { 0.8f, 1.0f, 1.2f, 1.6f },
    { 0.8f, 1.0f, 1.2f, 1.6f },
    { 0.7f, 1.0f, 1.4f, 1.6f },
    { 0.7f, 1.0f, 1.4f, 1.6f },
    { 0.7f, 1.0f, 1.4f, 1.6f },
    { 0.8f, 1.0f, 1.4f, 1.6f },
    { 0.8f, 1.0f, 1.4f, 1.6f }
};

/*
================
Actor::Actor
================
*/
Actor::Actor() : m_swish(-1)
{
    m_execute_priority = OBJ_EX_PRIORITY_ACTOR;
    m_ai_p = NULL;
    m_additional_move_vec.set(0.0f, 0.0f, 0.0f, 1.0f);
    m_turn_to_world_dir = 0;
    m_turn_rate = 1.0f;

    m_talking_handshake = 0;
    m_can_unlock_door_callback = NULL;
    m_bubble_handle = 0;
    m_at_target = 0;
    reset_y_offsets();

    for (int i = 0; i < 20; i++) {
        scream_tab[i] = 0;
    }
}

/*
================
Actor::init

Loads the body and the animations of name_p and puts the actor at pos, standing. The animations are those of general_anim_bank, except where
anim_bank_table has other ones for this name. Without findpath the actor can't look for a way.
================
*/
void Actor::init(char *name_p, const Vec4 &pos, lbool animates, float col_radius, lbool findpath)
{
    int i;
    float radius;                                         // set, and not used
    float height;                                         // the same

    m_input_control_flags = 0;

    radius = 20.0f;
    height = 40.0f;

    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);

    Entity::init(name_p, pos);

    if (findpath) {
        m_findpath_p = new FindpathStatus(this, FP_COST_TYPE_GENERIC);

        if (m_findpath_p) {
            m_findpath_p->set_process_navigation_fp(process_actor_findpath_navigation);
        }
    }
    set_collision_radius(col_radius);
    set_findpath_radius(col_radius);

    load_soft_body(name_p);

    for (i = 0; i < NUM_GENERAL_ANIMS; i++) {
        m_anim_table_p[i] = &general_anim_bank[i];
    }
    {
        anim_bank_table_s *anim_bank_table_p;

        anim_bank_table_p = anim_bank_table;

        while (anim_bank_table_p->char_name_p) {
            if (!strcasecmp(anim_bank_table_p->char_name_p, get_name())) {
                anim_bank_s *anim_bank_p;

                anim_bank_p = anim_bank_table_p->anim_bank_p;

                while (anim_bank_p->anim != NUM_GENERAL_ANIMS) {
                    load_anim_into_anim_table(anim_bank_p->filename_p);

                    m_anim_table_p[anim_bank_p->anim] = anim_bank_p;

                    anim_bank_p++;
                }

                break;
            }

            anim_bank_table_p++;
        }
    }

    m_anim_blend = 0.05f;

    m_gravity = -5.0f;

    m_gravity_on = 0;
    m_fall_delay = 0.0f;

    m_anim_state_id = game.get_unique_id();
    m_hit_state_id = 0;

    m_attack_anim = 0;

    m_hit_force = 0.0f;

    m_hit_event = 0;

    m_left_foot_sfx = 0;
    m_right_foot_sfx = 0;

    m_weapon_handle = 0;

    m_energy = 5;

    m_animates = animates;
    {
        AnimData anim_data;

        anim_data.m_name_p = m_anim_table_p[ANIM_STAND]->filename_p;
        anim_data.m_blend_rate = 0.0f;
        anim_data.m_blend_style = NO_BLEND;

        new_animation(anim_data);
        animate_body();
    }

    m_state_fp = actor_state_table[ANIM_STAND].state_control_fp;

    m_general_state = STANDING;

    m_holding_prop_p = NULL;

    m_play_anim = 0;
    m_playing_anim = 0;

    m_floor_y = pos.y;

    m_moving = 0;

    m_shoot_dir = get_dir();

    init_all_attack_effects();

    combat_collision_on();

    m_bored_on = 1;

    m_panel_index = 0;

    m_move_rate = 0.8f;

    m_hit_by_frame[0] = m_hit_by_frame[1] = m_hit_by_frame[2] = m_hit_by_frame[3] =
            m_hit_by_frame[4] = m_hit_by_frame[5] = m_hit_by_frame[6] = m_hit_by_frame[7] = 0;

    m_hit_which_frame = 0;

    m_hit_dir.x = m_hit_dir.y = m_hit_dir.z = 0.0f;

    m_dangle = 0;

    m_use_telephone = 0;

    m_collision_on = 1;

    m_not_moved_count = 0;
    m_dont_char_collide_count = 0.0f;

    m_speech_channel = -1;

    set_bubble_type(BUBBLE_NONE);
}

/*
================
Actor::shutdown

Takes away the actor's AI, its animations and the bubble over its head.
================
*/
void Actor::shutdown()
{
    remove_ai();
    free_char_anim_bank(get_name());
    bubble_disable();
}

float dangle_rate = 0.1f;
float how_heavy = 0.4f;                                   // how fast a ghost falls that the player lets go
float floor_adjust = 20.0f;

/*
================
Actor::set_human_voice

Makes up a voice for somebody from the letters of the name: the average letter decides how many semitones it lies below or above 11000 Hz.
human_voice_freq[idx] gets the difference in Hz.
================
*/
void Actor::set_human_voice(int idx, char *name)
{
    float hi_freq = 11000.0f;
    float low_freq = hi_freq;
    float freq = 0.0f;
    int i;
    char namestr[64];
    int n;
    int len;

    n = 0;

    strcpy(namestr, name);
    strupr(namestr);

    len = strlen(namestr);
    for (i = 0; i < len; i++) {
        n += namestr[i] - 'A';
    }

    n /= len;
    if (n > 88) {
        n = 88;
    }
    n >>= 2;

    if (n >= 3) {
        n -= 3;
        for (i = 0; i < n; i++) {
            hi_freq *= 1.0594631f;                        // a semitone up
        }
        freq = hi_freq - 11000.0f;
    } else {
        for (i = 0; i < n; i++) {
            low_freq /= 1.0594631f;                       // a semitone down
        }
        freq = -(11000.0f - low_freq);
    }

    human_voice_freq[idx] = (int) freq;
}

/*
================
Actor::play_human_sfx

Lets a person say or scream something, with its own voice. sfx_id is the sound of a woman, SFX_MORTAL_FEMALE_...: a man has the same ones 42 numbers
further on.
================
*/
void Actor::play_human_sfx(int sfx_id, float vol, lbool loop)
{
    Vec4 pos = get_pos();
    int freq = 0;

    if (human_voice_freq[m_panel_index] == -1) {
        printf("Human: %s has no voice frequency?\n", humans[m_panel_index].name);
        set_human_voice(m_panel_index, humans[m_panel_index].name);
    }

    freq = human_voice_freq[m_panel_index];

    if (humans[m_panel_index].gender == 2) {              // a woman
        m_speech_channel = sound_mgr.play_sfx(sfx_id, vol, freq, loop != 0, pos);
    } else if (humans[m_panel_index].gender == 1) {       // a man
        m_speech_channel = sound_mgr.play_sfx(sfx_id + 42, vol, freq, loop != 0, pos);
    } else {
        printf("Actor %s not Male or Female? Playing Female scream.\n", humans[m_panel_index].icon_name);
        m_speech_channel = sound_mgr.play_sfx(sfx_id, vol, freq, loop != 0, pos);
    }
}

/*
================
Actor::choose_scream

The scream of somebody who walks like this, one after the other of the list for it. m_timer gets the time until the next one: 1 to 2 seconds.
================
*/
int Actor::choose_scream(int walk_idx)
{
    Vec4 pos = get_pos();                                 // not used
    int scream_idx;
    int time;
    int scr;

    time = rand();

    scr = scream_tab[m_panel_index];

    switch (walk_idx) {
    case ANIM_WALK4:
    case ANIM_WALK5:
        scream_idx = scream_list0[scr];
        m_timer = (time % 10 + 10) / 10.0f;
        break;
    case ANIM_WALK6:
        scream_idx = scream_list1[scr];
        m_timer = (time % 5 + 10) / 10.0f;
        break;
    case ANIM_WALK7:
    case ANIM_WALK8:
        scream_idx = scream_list2[scr];
        m_timer = (time % 10 + 10) / 10.0f;
        break;
    case ANIM_WALK9:
        scream_idx = scream_list3[scr];
        m_timer = (time % 5 + 10) / 10.0f;
        break;
    case ANIM_RUN_SCARED:
        scream_idx = scream_list4[scr];
        m_timer = (time % 5 + 10) / 10.0f;
        break;
    }
    scream_tab[m_panel_index]++;
    if (scream_tab[m_panel_index] >= 3) {
        scream_tab[m_panel_index] = 0;
    }
    return scream_idx;
}

/*
================
Actor::check_y_offset

Lets an actor float up to m_max_y_offset, bob there, and sink again. Its pivot moves, not its place.
================
*/
void Actor::check_y_offset()
{
    float time_sinf_value = sinf(app_timer.get_total_time() * 2.0f) * 3.0f;

    switch (m_y_offset_state) {
    case 1:                                               // up
        if (m_max_y_offset + time_sinf_value > m_current_y_offset) {
            m_current_y_offset += 0.5f;
            set_pivot_point(Vec4(0.0f, m_current_y_offset, 0.0f, 1.0f));
        } else {
            m_y_offset_state = 2;
        }
        break;
    case 2:                                               // stays there
        m_current_y_offset = m_max_y_offset;
        m_current_y_offset += time_sinf_value;
        set_pivot_point(Vec4(0.0f, m_current_y_offset, 0.0f, 1.0f));
        break;
    case 3:                                               // down
        if (m_current_y_offset > m_max_y_offset) {
            m_current_y_offset -= 0.8f;
            set_pivot_point(Vec4(0.0f, m_current_y_offset, 0.0f, 1.0f));
        } else {
            m_y_offset_state = -1;
        }
        break;
    default:                                              // on the floor
        set_pivot_point(Vec4(0.0f, 0.0f, 0.0f, 1.0f));
        return;
    }
}

// A ghost that comes out of a chest: how fast, how far and how long it bobs over it (degrees, seconds), and how far in front of it it lands
float bounce_from_chest_rate = 0.05f;
float bounce_from_chest_y_dist = 10.0f;
float bounce_from_chest_cycle = 180.0f;
float bounce_from_chest_cycle_rate = 4.0f;
float bounce_from_chest_wait = 0.0f;
float bounce_from_chest_wait_count = 6.0f;
float bounce_from_chest_clear_distance = 60.0f;

/*
================
Actor::execute

Everything that an actor does in a frame: think, take the next step of its state, move, find out on which floor it is and whether it is to be seen
there, and open doors. m_dangle says what happens to a ghost that the player has picked up: 0 nothing, 1 it hangs from the hand, 2 it falls, 3 to 5 it
comes out of a chest: up to m_accel_to_point, bobs there for a while, and then goes in front of the chest and falls. Meanwhile the ghost has no state
of its own.
================
*/
void Actor::execute()
{
    float frames;
    FindpathStatus *fp_p;
    int floor;                                            // not used
    int room;                                             // not used

    check_y_offset();

    frames = app_timer.get_frames_passed();

    if (m_ai_p) {
        m_ai_p->process();
    }

    m_velocity_vector.x = m_velocity_vector.y = m_velocity_vector.z = 0.0f;

    m_init_state_flag = 0;

    fp_p = get_findpath_p();
    if (fp_p) {
        int floor;
        int room;
        Sector *sector_p;

        floor = fp_p->get_face_on_floor();
        room = fp_p->get_face_on_room();

        sector_p = get_sector_from_floor_and_room(floor, room);

        if (sector_p) {
            get_tracker().set_current_sector(sector_p);
        }
    }

    switch (m_dangle) {
    case 1:
        {
            m_animates = 0;
            Vec3 fingers_pos;
            attatch_hand(get_matrix(), ghosts[ghost_panel_slot].dangle_y_offset, fingers_pos);
            teleport(fingers_pos);
        }
        break;
    case 2:
        {
            Vec4 pos = get_pos();
            Vec4 intersection;

            if (m_gravity >= 0.0f && get_findpath_p()->find_findpath_face_below_point_i(&pos, &intersection)) {
                m_dangle = 0;
                m_gravity = -5.0f;

                Vec3 dir = get_dir();
                dir.y = 0.0f;
                dir.normalize();
                set_dir(dir);

                FindpathStatus *fp_p = get_findpath_p();
                if (fp_p) {
                    ghosts[m_panel_index].floor = fp_p->get_face_on_floor();
                    ghosts[m_panel_index].room = fp_p->get_face_on_room();
                }

                if (!get_ai_p()) {
                    set_ai(get_name());

                    m_animates = 1;
                    detatch_hand();
                }

                set_bar_drawing(1);
            } else {
                m_gravity += frames * how_heavy;

                Vec3 pos2 = get_pos();
                pos2.y -= m_gravity;
                teleport(pos2);
            }
        }
        break;
    case 3:
        {
            Vec3 pos2 = get_pos();

            pos2 += (m_accel_to_point - pos2) * (bounce_from_chest_rate * frames);

            teleport(pos2);

            if (pos2.nearlyEquals(m_accel_to_point, 2.0f)) {
                m_dangle = 4;
            }
        }
        break;
    case 4:
        {
            Vec3 pos2 = get_pos();

            pos2.y = m_accel_to_point.y + sinf(bounce_from_chest_cycle * geom3d::PI / 180.0f) * bounce_from_chest_y_dist;

            bounce_from_chest_cycle += bounce_from_chest_cycle_rate * frames;

            teleport(pos2);

            bounce_from_chest_wait += app_timer.get_frametime_passed_in_seconds();

            if (bounce_from_chest_wait > bounce_from_chest_wait_count) {
                m_gravity = -5.0f;
                m_dangle = 5;

                Vec3 dir = get_dir();

                m_accel_to_point.x = pos2.x + dir.x * bounce_from_chest_clear_distance;
                m_accel_to_point.z = pos2.z + dir.z * bounce_from_chest_clear_distance;
            }
        }
        break;
    case 5:
        {
            Vec3 pos2 = get_pos();
            Vec4 pos = pos2;
            Vec4 intersection;

            if (m_gravity >= 0.0f && get_findpath_p()->find_findpath_face_below_point_i(&pos, &intersection)) {
                m_dangle = 0;
                m_gravity = -5.0f;

                Vec3 dir = get_dir();
                dir.y = 0.0f;
                dir.normalize();
                set_dir(dir);

                FindpathStatus *fp_p = get_findpath_p();
                if (fp_p) {
                    ghosts[m_panel_index].floor = fp_p->get_face_on_floor();
                    ghosts[m_panel_index].room = fp_p->get_face_on_room();
                }

                num_ghosts++;
            } else {
                pos2.x += (m_accel_to_point.x - pos2.x) * (bounce_from_chest_rate * frames);
                pos2.z += (m_accel_to_point.z - pos2.z) * (bounce_from_chest_rate * frames);

                m_gravity += how_heavy * 0.5f * frames;

                pos2.y -= m_gravity * frames;

                teleport(pos2);
            }
        }
        break;
    default:
        if (m_state_fp) {
            (this->*m_state_fp)();
        }
        break;
    }

    Body::execute();

    // Which floor? A ghost in the hand has no place on the findpath, so its height decides
    {
        Vec3 pos = get_pos();

        if (am_i_human() || m_dangle == 0) {
            m_current_floor = get_floor();
        } else if (pos.y < floor_y[0] - floor_adjust) {
            m_current_floor = 0;
        } else if (pos.y < floor_y[1] - floor_adjust) {
            m_current_floor = 1;
        } else if (pos.y < floor_y[2] - floor_adjust) {
            m_current_floor = 2;
        } else if (pos.y < floor_y[3] - floor_adjust) {
            m_current_floor = 3;
        } else {
            m_current_floor = 4;
        }

        // The player sees one floor at a time, and whoever is outside from every floor but the lowest
        if (m_dangle == 0 && m_current_floor != -1) {
            lbool am_outside = current_floor != 0 && current_scene_p->floors_p[get_floor()].rooms_p[get_room()].is_outside != 0;

            if (am_outside == 0 && m_current_floor != current_floor) {
                m_render_on_off = 0;
            } else {
                m_render_on_off = 1;
            }
        } else {
            m_render_on_off = 1;
        }
    }

    {
        Vec3 pos = get_pos();
        Vec3 offset(0.0f, -42.0f, 0.0f);                  // from the middle of a door to the floor
        check_near_door(pos, 80.0f, offset, this);
    }

    bubble_execute();

    if (fp_p) {
        fp_p->execute();
    }
}

/*
================
Actor::collide

Actors never collide in this way: apply_movement keeps them apart.
================
*/
lbool Actor::collide(obj_handle entity_handle, float &dist, Vec3 &actor_delta_pos, Vec3 &result_normal, Vec3 &intersection)
{
    return 0;
}

/*
================
Actor::change_state

Goes over to the state of this animation in actor_state_table.
================
*/
void Actor::change_state(general_anim_e new_state)
{
    remove_all_attack_effects();

    m_anim_state_id = game.get_unique_id();

    m_init_state_flag = 1;

    (this->*actor_state_table[new_state].state_init_fp)();
}

/*
================
Actor::init_stand
================
*/
void Actor::init_stand()
{
    m_general_state = STANDING;
    {
        AnimData anim_data;

        anim_data.m_name_p = m_anim_table_p[ANIM_STAND]->filename_p;
        anim_data.m_blend_rate = m_anim_blend;
        anim_data.m_blend_style = BLEND_INTO;

        new_animation(anim_data);
    }

    if (m_playing_anim == m_play_anim) {
        m_play_anim = 0;
        m_playing_anim = 0;
    }
    m_fall_delay = 0.0f;

    m_state_fp = actor_state_table[ANIM_STAND].state_control_fp;

    stand();
}

/*
================
Actor::stand

What a standing actor does in each frame: somebody who is bored gets one of five animations for that, and stands again when it is over.
================
*/
void Actor::stand()
{
    if (m_bored_on) {
        if (m_input_control_flags & ACTOR_BORED_INPUT) {
            m_input_control_flags &= ~ACTOR_BORED_INPUT;
            {
                int bored;

                bored = app_timer.get_num_gameloops() % 5;

                switch (bored) {
                case 0:
                    m_play_anim = ANIM_BORED1;
                    break;
                case 1:
                    m_play_anim = ANIM_BORED2;
                    break;
                case 2:
                    m_play_anim = ANIM_BORED3;
                    break;
                case 3:
                    m_play_anim = ANIM_BORED4;
                    break;
                case 4:
                    m_play_anim = ANIM_BORED5;
                    break;
                }
            }
        }
    }

    if (check_non_looped_anim_finished()) {
        AnimData anim_data;

        m_play_anim = 0;
        m_playing_anim = 0;

        anim_data.m_name_p = m_anim_table_p[ANIM_STAND]->filename_p;
        anim_data.m_blend_rate = m_anim_blend;
        anim_data.m_blend_style = BLEND_INTO;

        new_animation(anim_data);
    }

    common_stand();
}

/*
================
Actor::common_stand

What all kinds of standing share: goes over to an animation, a turn, walking or running when the AI has asked for it.
================
*/
void Actor::common_stand()
{
    m_target.reset();

    if (m_play_anim != m_playing_anim) {
        change_state(ANIM_LIGHT_ON_OFF);
        return;
    }

    if (m_input_control_flags & ACTOR_TURN_INPUT) {
        m_input_control_flags &= ~ACTOR_TURN_INPUT;
        check_turn();
        return;
    }

    if (m_input_control_flags & ACTOR_WALK_INPUT) {
        change_state(ANIM_WALK);
        return;
    }

    if (m_input_control_flags & ACTOR_RUN_INPUT) {
        change_state(ANIM_RUN_SCARED);
        return;
    }

    apply_movement();
}

/*
================
Actor::init_cando_anim

Starts the animation m_play_anim of something to do.
================
*/
void Actor::init_cando_anim()
{
    m_general_state = STANDING;
    {
        AnimData anim_data;

        anim_data.m_name_p = m_anim_table_p[m_play_anim]->filename_p;
        anim_data.m_blend_rate = m_anim_blend;
        anim_data.m_blend_style = BLEND_INTO;

        new_animation(anim_data);
    }

    m_playing_anim = m_play_anim;

    m_fall_delay = 0.0f;

    m_state_fp = actor_state_table[ANIM_LIGHT_ON_OFF].state_control_fp;

    cando_anim();
}

/*
================
Actor::cando_anim

What an actor does in each frame that has something to do. m_play_anim can be another animation by now, and the AI can break it off.
================
*/
void Actor::cando_anim()
{
    m_target.reset();

    if (m_play_anim != m_playing_anim) {
        AnimData anim_data;

        anim_data.m_name_p = m_anim_table_p[m_play_anim]->filename_p;
        anim_data.m_blend_rate = m_anim_blend;
        anim_data.m_blend_style = BLEND_INTO;

        new_animation(anim_data);

        m_play_anim = 0;
        m_playing_anim = 0;
    }

    if (m_input_control_flags & ACTOR_TURN_INPUT) {
        m_input_control_flags &= ~ACTOR_TURN_INPUT;
        check_turn();
        return;
    }

    if (m_input_control_flags & ACTOR_WALK_INPUT) {
        change_state(ANIM_WALK);
        return;
    }

    if (m_input_control_flags & ACTOR_RUN_INPUT) {
        change_state(ANIM_RUN_SCARED);
        return;
    }

    if (m_input_control_flags & ACTOR_FORCE_STAND_INPUT) {
        change_state(ANIM_STAND);
        return;
    }

    apply_movement();
}

lbool test_walk = 0;                                      // for the programmers: everybody walks as line test_walk_index of walk_table says
int test_walk_index = 0;

/*
================
Actor::init_walk

Starts to walk. How a person walks and how fast depends on its fear and its hurry; all ghosts walk alike.
================
*/
void Actor::init_walk()
{
    int terror_walk;

    m_general_state = RUNNING;

    if (test_walk) {
        terror_walk = walk_table[test_walk_index][humans[m_panel_index].urgency];
        m_move_rate = move_table_rate[test_walk_index][humans[m_panel_index].urgency];
    } else {
        if (m_ghost_or_human) {
            int index;

            if (humans[m_panel_index].freaked_out >= 100.0f) {
                index = 9;
            } else {
                index = (int) (humans[m_panel_index].freaked_out / 10.0f);
            }

            terror_walk = walk_table[index][humans[m_panel_index].urgency];
            m_move_rate = move_table_rate[index][humans[m_panel_index].urgency];
            {
                AnimData anim_data;

                anim_data.m_name_p = m_anim_table_p[terror_walk]->filename_p;
                anim_data.m_blend_rate = m_anim_blend;
                anim_data.m_blend_style = BLEND_INTO;

                new_animation(anim_data);
            }
        } else {
            m_move_rate = 2.0f;
            {
                AnimData anim_data;

                anim_data.m_name_p = m_anim_table_p[ANIM_WALK]->filename_p;
                anim_data.m_blend_rate = m_anim_blend;
                anim_data.m_blend_style = BLEND_INTO;

                new_animation(anim_data);
            }
        }
    }

    m_left_foot_sfx = 0;
    m_right_foot_sfx = 0;

    m_state_fp = actor_state_table[ANIM_WALK].state_control_fp;

    walk();
}

/*
================
Actor::walk

What a walking actor does in each frame.
================
*/
void Actor::walk()
{
    common_walk();
}

/*
================
Actor::common_walk

Walks on straight ahead, unless the AI wants it to run or to stand. People who are afraid scream now and then.
================
*/
void Actor::common_walk()
{
    int walk_type;
    int idx;
    AnimState *anim_state_p;                              // set, and not used
    float frames;

    if (m_input_control_flags & ACTOR_RUN_INPUT) {
        change_state(ANIM_RUN_SCARED);

        m_timer = 0.0f;

        return;
    }

    if (m_input_control_flags & ACTOR_STAND_INPUT) {
        m_anim_blend = 0.05f;
        change_state(ANIM_STAND);

        m_timer = 0.0f;

        return;
    }

    if (m_ghost_or_human) {
        if (humans[m_panel_index].freaked_out >= 100.0f) {
            idx = 9;
        } else {
            idx = (int) (humans[m_panel_index].freaked_out / 10.0f);
        }
        walk_type = walk_table[idx][humans[m_panel_index].urgency];

        if (walk_type == ANIM_RUN_SCARED || (walk_type >= ANIM_WALK4 && walk_type <= ANIM_WALK9)) {
            if (m_speech_channel == -1 || sound_mgr.has_sfx_channel_finished(m_speech_channel)) {
                if (m_timer > 0.0f) {
                    m_timer -= app_timer.get_frametime_passed_in_seconds();
                } else {
                    play_human_sfx(choose_scream(walk_type), 1.0f, 0);
                }
            }
        } else {
            m_timer = 0.0f;
        }
    }
    anim_state_p = get_anim_state_p();

    frames = app_timer.get_frames_passed();

    Vec3 dir = get_dir();
    m_velocity_vector.x += m_move_rate * frames * dir.x;
    m_velocity_vector.z += m_move_rate * frames * dir.z;

    apply_movement();
}

/*
================
Actor::init_walk_backwards

Does nothing.
================
*/
void Actor::init_walk_backwards()
{
}

/*
================
Actor::walk_backwards

Does nothing.
================
*/
void Actor::walk_backwards()
{
}

/*
================
Actor::init_run
================
*/
void Actor::init_run()
{
    m_general_state = RUNNING;
    {
        AnimData anim_data;

        anim_data.m_name_p = m_anim_table_p[ANIM_RUN_SCARED]->filename_p;
        anim_data.m_blend_rate = m_anim_blend;
        anim_data.m_blend_style = BLEND_INTO;

        new_animation(anim_data);
    }

    m_left_foot_sfx = 0;
    m_right_foot_sfx = 0;
    {
        Vec3 current_dir = get_dir();
        Vec3 force_vector = m_findpath_p->get_force_vector();
        float angle = force_vector.signed_xz_angle_between(current_dir) * geom3d::TO_DEG;     // not used
    }

    m_state_fp = actor_state_table[ANIM_RUN_SCARED].state_control_fp;

    run();
}

/*
================
Actor::run

What a running actor does in each frame.
================
*/
void Actor::run()
{
    common_run();
}

/*
================
Actor::common_run

Runs on straight ahead, unless the AI wants it to stand or to turn.
================
*/
void Actor::common_run()
{
    AnimState *anim_state_p;                              // set, and not used
    float frames;

    if (m_input_control_flags & ACTOR_STAND_INPUT) {
        m_anim_blend = 0.05f;
        change_state(ANIM_STAND);
        return;
    }

    if (m_input_control_flags & ACTOR_TURN_INPUT) {
        m_input_control_flags &= ~ACTOR_TURN_INPUT;
        check_turn();
        return;
    }

    anim_state_p = get_anim_state_p();

    frames = app_timer.get_frames_passed();

    Vec3 dir = get_dir();
    m_velocity_vector.x += m_move_rate * frames * dir.x;
    m_velocity_vector.z += m_move_rate * frames * dir.z;

    apply_movement();
}

/*
================
Actor::init_bored

Does nothing: stand() has the animations for somebody who is bored.
================
*/
void Actor::init_bored()
{
}

/*
================
Actor::check_turn

Turns the actor to m_world_dir: at once when it is less than 45 degrees away, else with one of the animations for 90 and 180 degrees.
================
*/
void Actor::check_turn()
{
    AnimData anim_data;
    Vec3 dir = get_dir();
    float angle = m_world_dir.signed_xz_angle_between(dir) * geom3d::TO_DEG;

    m_playing_anim = m_play_anim = 0;
    anim_data.m_blend_rate = m_anim_blend;
    anim_data.m_blend_style = BLEND_INTO;

    if (fabsf(angle) < 45.0f) {
        if (m_general_state != STANDING) {
            m_general_state = STANDING;

            anim_data.m_name_p = m_anim_table_p[ANIM_STAND]->filename_p;
            new_animation(anim_data);

            m_state_fp = actor_state_table[ANIM_STAND].state_control_fp;
        }

        set_dir(m_world_dir);
    } else {
        m_general_state = TURNING;

        m_state_fp = actor_state_table[ANIM_TURN_90_CLOCKWISE].state_control_fp;

        if (fabsf(angle) < 135.0f) {
            if (angle < 0.0f) {
                anim_data.m_name_p = m_anim_table_p[ANIM_TURN_90_ANTICLOCKWISE]->filename_p;
            } else {
                anim_data.m_name_p = m_anim_table_p[ANIM_TURN_90_CLOCKWISE]->filename_p;
            }
        } else {
            if (angle < 0.0f) {
                anim_data.m_name_p = m_anim_table_p[ANIM_TURN_180_ANTICLOCKWISE]->filename_p;
            } else {
                anim_data.m_name_p = m_anim_table_p[ANIM_TURN_180_CLOCKWISE]->filename_p;
            }
        }

        new_animation(anim_data);

        m_counter_turn = angle;
        m_counter_turn_step = angle / (get_anim_state_p()->m_anim_p->m_num_frames * 2.0f);
    }
}

/*
================
Actor::wait_end_of_turn

Turns on in each frame, by as much as the animation of check_turn needs for the whole angle, and stands again when it is over.
================
*/
void Actor::wait_end_of_turn()
{
    if (fabsf(m_counter_turn) > 0.001f) {
        float frames;
        float turn_amount;

        frames = app_timer.get_frames_passed();
        turn_amount = m_counter_turn_step * frames;
        Vec3 dir = get_dir();

        if (m_counter_turn < 0.0f) {
            if (m_counter_turn - turn_amount > 0.0f) {
                turn_amount = m_counter_turn;
            }
        } else {
            if (m_counter_turn - turn_amount < 0.0f) {
                turn_amount = m_counter_turn;
            }
        }

        m_counter_turn -= turn_amount;

        dir.rotate(turn_amount, Vec4(0.0f, 1.0f, 0.0f, 0.0f));           // about the upright axis
        set_dir(dir);
    }

    if (check_non_looped_anim_finished()) {
        AnimData anim_data;

        m_general_state = STANDING;

        m_play_anim = 0;
        m_playing_anim = 0;

        anim_data.m_name_p = m_anim_table_p[ANIM_STAND]->filename_p;
        anim_data.m_blend_rate = m_anim_blend;
        anim_data.m_blend_style = BLEND_INTO;

        new_animation(anim_data);

        m_state_fp = actor_state_table[ANIM_STAND].state_control_fp;
    }
}

/*
================
Actor::apply_gravity

Does nothing.
================
*/
void Actor::apply_gravity()
{
}

float extra_push = 0.025f;                                // people are pushed this much farther apart than needed
float adjust_mag = 2.0f;                                  // nothing reads it

// The walls that are near an actor while it moves, and the polygons of the findpath that were searched for them
wall_edge_s *wall_edge_array_p[256];
float wall_edge_distances[256];
zone_polygon_s *checked_zp_p[256];
int num_wall_edges = 0;
int num_checked_zps = 0;
int col_recurse;                                          // how often collide_with_wall_edges has called itself

int not_moved_count_amount = 5;                           // so many frames without getting on, and people may walk through each other
float dont_char_collide_for_seconds = 0.5f;

/*
================
Actor::apply_movement

Moves the actor by m_velocity_vector, which the states and the push of a hit have put together for this frame. People push each other away, unless one
of them sleeps, and walls stop everybody. Somebody who can't get on for a while may walk through the others for a moment. Always returns 0.
================
*/
lbool Actor::apply_movement()
{
    m_hit_force -= app_timer.get_frames_passed() * 0.2f;

    if (m_hit_force < 0.0f) {
        m_hit_force = 0.0f;
    } else {
        m_velocity_vector.x += m_hit_dir.x * m_hit_force * app_timer.get_frames_passed();
        m_velocity_vector.y += m_hit_dir.y * m_hit_force * app_timer.get_frames_passed();
        m_velocity_vector.z += m_hit_dir.z * m_hit_force * app_timer.get_frames_passed();
    }

    m_velocity_vector += m_additional_move_vec * app_timer.get_frames_passed();

    Vec3 last_pos = get_pos();                            // set, and not used, like the next two
    Vec4 floor_normal = get_floor_normal();
    Vec4 floor_plane = get_floor_plane();

    if (m_collision_on && m_velocity_vector.length() > 0.0001f) {
        u_int col;                                        // set, and not used: the colour of a drawing for the programmers

        col = 0xFF00FF00;

        if (m_ghost_or_human) {
            if (m_dont_char_collide_count < 0.0001f) {
                Vec4 old_pos = get_pos();
                Vec4 new_pos = old_pos + m_velocity_vector;

                if (humans[m_panel_index].sleep < 0.00001f) {
                    for (int i = 0; i < num_humans; i++) {
                        Actor *target_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);

                        if (target_p && target_p != this) {
                            if (humans[target_p->m_panel_index].sleep < 0.00001f && target_p->get_collision_off_on()) {
                                float double_actor_radius = get_collision_radius() + target_p->get_collision_radius();
                                Vec4 target_pos = target_p->get_pos();
                                float diff = fabsf(target_pos.y - new_pos.y);

                                if (diff < 15.0f) {
                                    diff = target_pos.distance_xz(new_pos);

                                    if (diff != 0.0f && diff < double_actor_radius) {
                                        col = 0xFFFF0000;

                                        // Away from the other one, so far that the two circles no longer touch
                                        Vec4 vec_away = old_pos - target_pos;

                                        vec_away.y = 0.0f;

                                        if (vec_away.x + vec_away.y + vec_away.z != 0.0f) {
                                            vec_away.normalize3();
                                        }
                                        float push_away_dist = double_actor_radius - diff;

                                        vec_away *= push_away_dist + extra_push;

                                        m_velocity_vector = m_velocity_vector + vec_away;
                                        m_velocity_vector.w = 1.0f;
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                m_dont_char_collide_count -= app_timer.get_frametime_passed_in_seconds();

                if (m_dont_char_collide_count < 0.0f) {
                    m_dont_char_collide_count = 0.0f;
                }
            }
        }

        FindpathStatus *fp_p = get_findpath_p();
        if (fp_p && m_velocity_vector.length() > 0.00000001f) {
            num_wall_edges = 0;
            num_checked_zps = 0;
            col_recurse = 0;

            if (fp_p->get_face_on_p()) {
                zone_polygon_s *zp_p = fp_p->get_face_on_p()->zone_poly_p;

                checked_zp_p[num_checked_zps] = zp_p;
                num_checked_zps++;

                Vec3 start_pos = get_pos();
                Vec3 end_pos = start_pos + m_velocity_vector;

                collect_wall_edges(zp_p, (Vec4 *) &end_pos);

                end_pos = collide_with_wall_edges(start_pos, (Vec3 &) m_velocity_vector);

                m_velocity_vector = end_pos - start_pos;
                m_velocity_vector.w = 1.0f;
            }
        }

        if (m_velocity_vector.length() < 0.0001f) {
            m_not_moved_count++;

            if (m_not_moved_count > not_moved_count_amount) {
                m_dont_char_collide_count = dont_char_collide_for_seconds;
            }
        } else {
            m_not_moved_count = 0;
        }
    } else {
        m_not_moved_count = 0;
    }

    move_by(m_velocity_vector);

    return 0;
}

/*
================
magnitude

The distance between two points.
================
*/
float magnitude(Vec3 *point1_p, Vec3 *point2_p)
{
    Vec3 vector;

    vector.x = point2_p->x - point1_p->x;
    vector.y = point2_p->y - point1_p->y;
    vector.z = point2_p->z - point1_p->z;

    return sqrt(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
}

/*
================
distance_point_to_line

The distance from a point to the stretch from line_start_p to line_end_p. 100000 when the point lies before its start or behind its end.
================
*/
float distance_point_to_line(Vec3 *point_p, Vec3 *line_start_p, Vec3 *line_end_p)
{
    float line_mag;
    float u;
    Vec3 intersection;
    float distance;

    line_mag = magnitude(line_end_p, line_start_p);

    u = ((point_p->x - line_start_p->x) * (line_end_p->x - line_start_p->x)
            + (point_p->y - line_start_p->y) * (line_end_p->y - line_start_p->y)
            + (point_p->z - line_start_p->z) * (line_end_p->z - line_start_p->z)) / (line_mag * line_mag);

    if (u < 0.0f || u > 1.0f) {
        return 100000.0f;
    }
    intersection.x = line_start_p->x + (line_end_p->x - line_start_p->x) * u;
    intersection.y = line_start_p->y + (line_end_p->y - line_start_p->y) * u;
    intersection.z = line_start_p->z + (line_end_p->z - line_start_p->z) * u;

    distance = magnitude(point_p, &intersection);

    return distance;
}

/*
================
Actor::collide_with_wall_edges

Where does the actor get to from start_pos when it wants to move by delta_pos? It is a ball with the radius of its collision. At the first of the
walls in wall_edge_array_p that it hits it goes on along the wall with what is left of the movement, which can lead to the next wall: up to five
times, then it stays where it is. Set col_recurse to 0 before the call.
================
*/
Vec3 Actor::collide_with_wall_edges(Vec3 &start_pos, Vec3 &delta_pos)
{
    Vec3 intersection;
    Vec3 result_normal;
    lbool plane_col = 0;

    for (int i = 0; i < num_wall_edges; i++) {
        Vec4 plane;
        Vec3 sphere_bottom;
        Vec3 point = *wall_edge_array_p[i]->p1;
        float len;
        float dist;
        float time;
        float infront;
        float behind;

        result_normal = wall_edge_array_p[i]->normal;

        plane.make_plane(result_normal, point);

        infront = plane.planedist(start_pos + result_normal * get_collision_radius());
        behind = plane.planedist(start_pos + delta_pos - result_normal * get_collision_radius());

        if (infront >= 0.0f && behind <= 0.0f) {
            sphere_bottom = start_pos - result_normal * get_collision_radius();

            dist = plane.planedist(sphere_bottom);

            // Does the side of the ball that is nearest to the wall come through it on the way?
            if (dist >= 0.0f) {
                len = -delta_pos.dot(result_normal);

                if (len >= dist) {
                    time = dist / len;

                    intersection = delta_pos * time + start_pos;
                    plane_col = 1;
                }
            }

            // Or does it stand in the wall already? Then back to where it only touches it
            if (plane_col == 0) {
                Vec3 new_delta_pos;

                new_delta_pos = -(result_normal * get_collision_radius());

                dist = plane.planedist(start_pos);

                if (dist >= 0.0f) {
                    len = -new_delta_pos.dot(result_normal);

                    if (len >= dist) {
                        time = dist / len;

                        intersection = new_delta_pos * time + start_pos - new_delta_pos;
                        plane_col = 1;
                    }
                }
            }

            // The plane goes on for ever, the wall doesn't
            if (plane_col) {
                Vec3 pos = start_pos + delta_pos;
                float d = distance_point_to_line(&pos, (Vec3 *) wall_edge_array_p[i]->p1, (Vec3 *) wall_edge_array_p[i]->p2);

                if (d >= get_collision_radius()) {
                    plane_col = 0;
                }
            }

            if (plane_col) {
                i = num_wall_edges;
            }
        }
    }

    if (plane_col == 0) {
        Vec3 move_ok = start_pos + delta_pos;
        return move_ok;
    }

    Vec3 new_vel;
    Vec3 npos;
    float dist;

    if (col_recurse++ >= 5) {
        return start_pos;
    }

    npos = intersection;

    npos += result_normal * 0.1f;                         // not quite up to the wall

    new_vel = delta_pos - (intersection - start_pos);

    dist = new_vel.dot(result_normal);

    if (dist < 0.0f) {
        new_vel = delta_pos - result_normal * dist;
    } else {
        new_vel = delta_pos;
    }

    new_vel = start_pos + new_vel - intersection;

    if (new_vel.length() > 0.00001f || new_vel.length() < -0.00001f) {
        return collide_with_wall_edges(npos, new_vel);
    } else {
        return npos;
    }
}

/*
================
Actor::collect_wall_edges

Puts the walls of a polygon of the findpath that are nearer to pos_p than the actor's radius into wall_edge_array_p, then those of the polygons next
to it whose edge is as near, and so on. Set num_wall_edges and num_checked_zps to 0 before the call, and put the first polygon into checked_zp_p.
BUG: a neighbour that was looked at before ends the whole search, so that the edges behind that one are left out.
================
*/
void Actor::collect_wall_edges(zone_polygon_s *zp_p, Vec4 *pos_p)
{
    zone_polygon_s *adj_zp_p;
    wall_edge_s *wall_edge_p;
    connecting_edge_s *connecting_edge_p;
    int no_of_wall_edges = zp_p->no_of_wall_edges - zp_p->no_of_step_edges;

    for (int wall_no = 0; wall_no < no_of_wall_edges; wall_no++) {
        wall_edge_p = zp_p->wall_edge_list_pp[wall_no];

        float d = distance_from_point_to_line(pos_p, wall_edge_p->p1, &wall_edge_p->normal);

        if (d < get_collision_radius()) {
            wall_edge_array_p[num_wall_edges] = wall_edge_p;
            wall_edge_distances[num_wall_edges] = d;

            num_wall_edges++;

            if (num_wall_edges > 256) {
                SHUT_DOWN("num_wall_edges exceeded 256....... BOOM!!!!\n", 2418);
            }
        }
    }

    for (int edge = 0; edge < zp_p->no_of_connecting_edges; edge++) {
        connecting_edge_p = zp_p->connecting_edge_list_pp[edge];

        if (connecting_edge_p->zone_polygon_A_p == zp_p) {
            adj_zp_p = connecting_edge_p->zone_polygon_B_p;
        } else {
            adj_zp_p = connecting_edge_p->zone_polygon_A_p;
        }
        Vec4 connecting_edge_normal;

        connecting_edge_normal.x = -connecting_edge_p->edge_vector.z;
        connecting_edge_normal.z = connecting_edge_p->edge_vector.x;

        float d = distance_from_point_to_line(pos_p, connecting_edge_p->p1, &connecting_edge_normal);

        if (d < get_collision_radius()) {
            for (int i = 0; i < num_checked_zps; i++) {
                if (checked_zp_p[i] == adj_zp_p) {
                    return;
                }
            }
            checked_zp_p[num_checked_zps] = adj_zp_p;
            num_checked_zps++;

            collect_wall_edges(adj_zp_p, pos_p);
        }
    }
}

/*
================
Actor::distance_from_point_to_line

The distance of v_p from a line through start_p that goes on for ever, seen from above. norm_p is at right angles to it and has the length 1.
================
*/
float Actor::distance_from_point_to_line(Vec4 *v_p, Vec4 *start_p, Vec4 *norm_p)
{
    Vec4 start;                                           // y of these two is z of the level
    Vec4 norm;
    float c;
    float d;

    start.x = start_p->x;
    start.y = start_p->z;
    norm.x = norm_p->x;
    norm.y = norm_p->z;

    c = -(start.x * norm.x + start.y * norm.y);
    d = v_p->x * norm.x + v_p->z * norm.y + c;

    return fabsf(d);
}

/*
================
Actor::check_joypad_centre

Shall the actor stand? The AI sets these flags where a pad would do it for a player.
================
*/
lbool Actor::check_joypad_centre()
{
    return m_input_control_flags & ACTOR_STAND_INPUT;
}

/*
================
Actor::check_joypad_moved

Shall it walk or run?
================
*/
lbool Actor::check_joypad_moved()
{
    if ((m_input_control_flags & ACTOR_WALK_INPUT) || (m_input_control_flags & ACTOR_RUN_INPUT)) {
        return 1;
    }

    return 0;
}

/*
================
Actor::check_joypad_moved_max

Shall it run?
================
*/
lbool Actor::check_joypad_moved_max()
{
    if (m_input_control_flags & ACTOR_RUN_INPUT) {
        return 1;
    }

    return 0;
}

/*
================
Actor::check_for_walk

Shall it walk?
================
*/
lbool Actor::check_for_walk()
{
    if (m_input_control_flags & ACTOR_WALK_INPUT) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
Actor::check_collision_with_props

Never finds anything.
================
*/
lbool Actor::check_collision_with_props(List<unsigned int> *actor_list_p, Vec4 &point1, Vec4 &point2, Vec4 &point3)
{
    return 0;
}

/*
================
Actor::check_sphere_to_bound_box

Does one of the corners of the box lie in the ball? A ball that only goes through a side or an edge of the box is missed.
================
*/
int Actor::check_sphere_to_bound_box(bounding_box_s *bound_box_p, Vec4 &sphere_pos, float radius)
{
    float radius2 = radius * radius;

    if (radius2 > bound_box_p->top0.distance2(sphere_pos)) {
        return 1;
    }
    if (radius2 > bound_box_p->top1.distance2(sphere_pos)) {
        return 1;
    }
    if (radius2 > bound_box_p->top2.distance2(sphere_pos)) {
        return 1;
    }
    if (radius2 > bound_box_p->top3.distance2(sphere_pos)) {
        return 1;
    }
    if (radius2 > bound_box_p->btm0.distance2(sphere_pos)) {
        return 1;
    }
    if (radius2 > bound_box_p->btm1.distance2(sphere_pos)) {
        return 1;
    }
    if (radius2 > bound_box_p->btm2.distance2(sphere_pos)) {
        return 1;
    }
    if (radius2 > bound_box_p->btm3.distance2(sphere_pos)) {
        return 1;
    }
    return 0;
}

/*
================
Actor::check_tri_to_bound_box

Does this triangle touch the box?
================
*/
int Actor::check_tri_to_bound_box(bounding_box_s *bound_box_p, Vec4 &point1, Vec4 &point2, Vec4 &point3)
{
    Vec3 box_axis[3];                                     // not used, like the next two
    Vec3 box_pos;                                         // not used
    Vec3 box_size;                                        // not used
    Box3 box;
    Vec3 *tri[3];

    // The edges of the box at one of its corners
    box.m_akAxis[0].x = bound_box_p->top0.x - bound_box_p->top3.x;
    box.m_akAxis[0].y = bound_box_p->top0.y - bound_box_p->top3.y;
    box.m_akAxis[0].z = bound_box_p->top0.z - bound_box_p->top3.z;

    box.m_akAxis[1].x = bound_box_p->top0.x - bound_box_p->btm0.x;
    box.m_akAxis[1].y = bound_box_p->top0.y - bound_box_p->btm0.y;
    box.m_akAxis[1].z = bound_box_p->top0.z - bound_box_p->btm0.z;

    box.m_akAxis[2].x = bound_box_p->top0.x - bound_box_p->top1.x;
    box.m_akAxis[2].y = bound_box_p->top0.y - bound_box_p->top1.y;
    box.m_akAxis[2].z = bound_box_p->top0.z - bound_box_p->top1.z;

    // Its middle, half way between two opposite corners
    box.m_kCenter.x = (bound_box_p->top0.x - bound_box_p->btm2.x) * 0.5f + bound_box_p->btm2.x;
    box.m_kCenter.y = (bound_box_p->top0.y - bound_box_p->btm2.y) * 0.5f + bound_box_p->btm2.y;
    box.m_kCenter.z = (bound_box_p->top0.z - bound_box_p->btm2.z) * 0.5f + bound_box_p->btm2.z;

    box.m_afExtent[0] = box.m_akAxis[0].length() * 0.5f;
    box.m_afExtent[1] = box.m_akAxis[1].length() * 0.5f;
    box.m_afExtent[2] = box.m_akAxis[2].length() * 0.5f;

    box.m_akAxis[0].normalize();
    box.m_akAxis[1].normalize();
    box.m_akAxis[2].normalize();

    tri[0] = (Vec3 *) &point1;
    tri[1] = (Vec3 *) &point2;
    tri[2] = (Vec3 *) &point3;

    if (tri_to_obb((const Vec3 **) tri, box)) {
        return 1;
    }

    return 0;
}

/*
================
Actor::get_distance_to_closest_enemy_within_viewcone

The nearest of a list, except the actor itself, that isn't farther away than distance and that it sees between two angles in degrees, seen from above;
left_viewcone is the larger one. distance and angle get those of the one found. NULL when there is none. check_floor isn't used.
================
*/
Entity *Actor::get_distance_to_closest_enemy_within_viewcone(List<unsigned int> *actor_list_p, float left_viewcone, float right_viewcone,
        float &distance, float &angle, lbool check_floor)
{
    List<unsigned int>::Element *actor_node_p;
    Entity *target_p;
    Entity *out_p = NULL;

    actor_node_p = actor_list_p->Head();

    while (!actor_list_p->IsEnd(actor_node_p)) {
        target_p = (Entity *) object_mgr.get_object_ptr(actor_node_p->Item);

        if (target_p && target_p != this) {
            if (get_distance_to_target_within_viewcone(target_p, left_viewcone, right_viewcone, distance, angle, check_floor)) {
                out_p = target_p;
            }
        }

        actor_node_p = actor_node_p->Next;
    }

    return out_p;
}

/*
================
Actor::get_distance_to_target_within_viewcone

Is target_p nearer than distance_in_out, and does the actor see it between these two angles in degrees, seen from above? Then distance_in_out gets its
distance. angle_out is set for each one that is near enough, seen or not. check_floor isn't used.
================
*/
lbool Actor::get_distance_to_target_within_viewcone(Entity *target_p, float left_viewcone, float right_viewcone,
        float &distance_in_out, float &angle_out, lbool check_floor)
{
    float to_enemy = (target_p->get_pos() - get_pos()).length();

    if (to_enemy < distance_in_out) {
        Vec3 pos;
        Vec3 dir;
        Vec3 to_target;

        pos = get_pos();
        dir = get_dir();

        to_target = target_p->get_pos() - get_pos();

        angle_out = dir.signed_xz_angle_between(to_target) * geom3d::TO_DEG;

        if (angle_out < left_viewcone && angle_out > right_viewcone) {
            distance_in_out = to_enemy;
            return 1;
        }
    }

    return 0;
}

/*
================
Actor::get_distance_to_closest_enemy_state_within_viewcone

The same as get_distance_to_closest_enemy_within_viewcone, but only for actors in the state check_state.
================
*/
Actor *Actor::get_distance_to_closest_enemy_state_within_viewcone(List<unsigned int> *actor_list_p, float left_viewcone,
        float right_viewcone, float &distance, float &angle, lbool check_floor, general_state_e check_state)
{
    List<unsigned int>::Element *actor_node_p;
    Actor *target_p;
    Actor *out_p = NULL;
    float to_enemy;

    actor_node_p = actor_list_p->Head();

    while (!actor_list_p->IsEnd(actor_node_p)) {
        target_p = (Actor *) object_mgr.get_object_ptr(actor_node_p->Item);

        if (target_p && target_p != this && target_p->m_general_state == check_state) {
            to_enemy = (target_p->get_pos() - get_pos()).length();

            if (to_enemy < distance) {
                Vec3 pos;
                Vec3 dir;
                Vec3 to_target;

                pos = get_pos();
                dir = get_dir();

                to_target = target_p->get_pos() - get_pos();

                angle = dir.signed_xz_angle_between(to_target) * geom3d::TO_DEG;

                if (angle < left_viewcone && angle > right_viewcone) {
                    distance = to_enemy;
                    out_p = target_p;
                }
            }
        }

        actor_node_p = actor_node_p->Next;
    }

    return out_p;
}

/*
================
Actor::get_distance_to_closest_enemy_within_viewcone_in_list

The same for the actor's own list of enemies. Returns a handle, 0 when there is none.
================
*/
obj_handle Actor::get_distance_to_closest_enemy_within_viewcone_in_list(float left_viewcone, float right_viewcone,
        float &distance, float &angle)
{
    Entity *entity_p = get_distance_to_closest_enemy_within_viewcone(m_enemy_list_p, left_viewcone, right_viewcone, distance, angle, 0);

    if (!entity_p) {
        return 0;
    }
    return entity_p->get_handle();
}

/*
================
Actor::get_equipped_weapon
================
*/
weapon_e Actor::get_equipped_weapon()
{
    Entity *weapon_p = (Entity *) get_attached_weapon_p();

    if (weapon_p) {
        if (!strcasecmp(weapon_p->get_name(), "CLUB")) {
            return CLUB;
        } else if (!strcasecmp(weapon_p->get_name(), "GLAIVE")) {
            return GLAIVE;
        }
    }
    return NULL_WEAPON;
}

/*
================
Actor::add_attack_psys

Starts an effect of particles for an attack. It follows the place pos_p, which has to stay valid. An actor can have five at a time.
================
*/
void Actor::add_attack_psys(const char *psys_name_p, Vec4 *pos_p)
{
    if (m_num_psys >= 5) {
        return;
    }
    if (!pos_p) {
        return;
    }
    m_psys_handle[m_num_psys].psys_handle = run_effect(psys_name_p, m_collision_limb_pos, NULL);
    m_psys_handle[m_num_psys].pos_p = pos_p;
    m_num_psys++;
}

/*
================
Actor::init_all_attack_effects

Forgets the effects without removing them.
================
*/
void Actor::init_all_attack_effects()
{
    m_num_psys = 0;
    for (int i = 0; i < 5; i++) {
        m_psys_handle[i].psys_handle = 0;
        m_psys_handle[i].pos_p = NULL;
    }
}

/*
================
Actor::update_all_attack_effects

Lets each effect follow its place.
================
*/
void Actor::update_all_attack_effects()
{
    for (int i = 0; i < m_num_psys; i++) {
        if (m_psys_handle[i].psys_handle) {
            Entity *entity_p = (Entity *) object_mgr.get_object_ptr(m_psys_handle[i].psys_handle);

            if (entity_p) {
                entity_p->set_pos((Vec3 &) *m_psys_handle[i].pos_p);
            }
        }
    }
}

/*
================
Actor::remove_all_attack_effects

Removes the effects from the game.
================
*/
void Actor::remove_all_attack_effects()
{
    for (int i = 0; i < m_num_psys; i++) {
        if (m_psys_handle[i].psys_handle) {
            object_mgr.remove_object(m_psys_handle[i].psys_handle, __FILE__, 2862, 0);
            m_psys_handle[i].psys_handle = 0;
            m_psys_handle[i].pos_p = NULL;
        }
    }

    m_num_psys = 0;
}

/*
================
get_temp_working_centre

The middle of an object: the average of the corners of all triangles that others bump into. Without any it is the stored one.
================
*/
void get_temp_working_centre(GeometryObject *geom_object_p, Vec4 &centre)
{
    CollisionMesh *collision_p = geom_object_p->m_collision_p;
    int num_verts;

    num_verts = 0;

    centre.x = centre.y = centre.z = 0.0f;

    if (collision_p) {
        for (int j = 0; j < collision_p->get_num_tris(); j++) {
            CollisionTri *tri_p = collision_p->get_collision_tri_p(j);

            centre += tri_p->m_tri_verts[0];
            centre += tri_p->m_tri_verts[1];
            centre += tri_p->m_tri_verts[2];

            num_verts += 3;
        }

        centre /= num_verts;
        centre.w = 1.0f;
    } else {
        centre = geom_object_p->m_centre;
    }
}

/*
================
ProjectTriangle

From where to where does a triangle reach in the direction rkD?
================
*/
static void ProjectTriangle(const Vec3 &rkD, const Vec3 **apkTri, float &rfMin, float &rfMax)
{
    float fDot;

    rfMin = rkD.dot(*apkTri[0]);
    rfMax = rfMin;

    fDot = rkD.dot(*apkTri[1]);

    if (fDot < rfMin) {
        rfMin = fDot;
    } else {
        if (fDot > rfMax) {
            rfMax = fDot;
        }
    }

    fDot = rkD.dot(*apkTri[2]);

    if (fDot < rfMin) {
        rfMin = fDot;
    } else {
        if (fDot > rfMax) {
            rfMax = fDot;
        }
    }
}

/*
================
ProjectBox

The same for a box.
================
*/
static void ProjectBox(const Vec3 &rkD, const Box3 &rkBox, float &rfMin, float &rfMax)
{
    float fDdC = rkD.dot(rkBox.m_kCenter);
    float fR;

    fR = rkBox.m_afExtent[0] * fabsf(rkD.dot(rkBox.m_akAxis[0]))
            + rkBox.m_afExtent[1] * fabsf(rkD.dot(rkBox.m_akAxis[1]))
            + rkBox.m_afExtent[2] * fabsf(rkD.dot(rkBox.m_akAxis[2]));

    rfMin = fDdC - fR;

    rfMax = fDdC + fR;
}

/*
================
tri_to_obb

Does a triangle touch a box that can stand at any angle? They don't when there is a direction in which one lies wholly behind the other. It is enough
to try the normal of the triangle, the three axes of the box, and what is at right angles to an edge of each.
================
*/
lbool tri_to_obb(const Vec3 **apkTri, const Box3 &rkBox)
{
    float fMin0;                                          // from where to where the triangle reaches in the direction kD
    float fMax0;
    float fMin1;                                          // and the box
    float fMax1;
    Vec3 kD;
    Vec3 akE[3];                                          // the edges of the triangle

    akE[0] = *apkTri[1] - *apkTri[0];
    akE[1] = *apkTri[2] - *apkTri[0];

    kD = akE[0].cross(akE[1]);

    fMin0 = kD.dot(*apkTri[0]);
    fMax0 = fMin0;

    ProjectBox(kD, rkBox, fMin1, fMax1);

    if (fMax1 < fMin0 || fMax0 < fMin1) {
        return 0;
    }

    for (int i = 0; i < 3; i++) {
        float fDdC;

        kD = rkBox.m_akAxis[i];

        ProjectTriangle(kD, apkTri, fMin0, fMax0);

        fDdC = kD.dot(rkBox.m_kCenter);

        fMin1 = fDdC - rkBox.m_afExtent[i];
        fMax1 = fDdC + rkBox.m_afExtent[i];

        if (fMax1 < fMin0 || fMax0 < fMin1) {
            return 0;
        }
    }

    akE[2] = akE[1] - akE[0];

    for (int i0 = 0; i0 < 3; i0++) {
        for (int i1 = 0; i1 < 3; i1++) {
            kD = akE[i0].cross(rkBox.m_akAxis[i1]);

            ProjectTriangle(kD, apkTri, fMin0, fMax0);
            ProjectBox(kD, rkBox, fMin1, fMax1);

            if (fMax1 < fMin0 || fMax0 < fMin1) {
                return 0;
            }
        }
    }

    return 1;
}

/*
================
Actor::set_ai

Gives the actor the AI of this name, in place of the one that it has. Always returns 1.
================
*/
lbool Actor::set_ai(const char *ai_name_p)
{
    if (m_ai_p) {
        printf("Warning! Actor '%s' already has AI '%s' attached. Removing it!\n", get_name(), m_ai_p->get_name());
        remove_ai();
    }

    m_ai_p = create_new_ai(ai_name_p, this);

    return 1;
}

/*
================
Actor::remove_ai

0 when the actor had none.
================
*/
lbool Actor::remove_ai()
{
    if (!m_ai_p) {
        return 0;
    }

    m_ai_p->kill();

    delete m_ai_p;
    m_ai_p = NULL;

    return 1;
}

/*
================
Actor::set_ai_group_id

Puts the actor into the group with this number, and makes the group if it is the first one. 0 when the actor has no AI.
================
*/
lbool Actor::set_ai_group_id(int id)
{
    obj_handle ai_group_list_id;

    if (!m_ai_p) {
        printf("set_ai_group_id(): Cannot set group ID as Actor '%s' has no AI!!\n", get_name());
        return 0;
    }

    ai_group_list_id = ai_group_already_exists(id);
    if (ai_group_list_id) {
        m_ai_p->add_to_existing_group(ai_group_list_id, id);
    } else {
        m_ai_p->create_ai_group(id);
    }

    return 1;
}

/*
================
Actor::ai_group_already_exists

Looks among the enemies for the group with this number. Returns its handle, 0 when there is none.
================
*/
obj_handle Actor::ai_group_already_exists(int id)
{
    List<unsigned int>::Element *actor_node_p = enemy_list.Head();

    while (!enemy_list.IsEnd(actor_node_p)) {
        Actor *enemy_p = (Actor *) object_mgr.get_object_ptr(actor_node_p->Item);
        obj_handle ai_group_handle;

        ai_group_handle = enemy_p->get_ai_group_handle();
        if (ai_group_handle) {
            AIGroupObject *group_object_p;

            group_object_p = (AIGroupObject *) object_mgr.get_object_ptr(ai_group_handle);

            if (group_object_p->get_group_id() == id) {
                return ai_group_handle;
            }
        }

        actor_node_p = actor_node_p->Next;
    }

    return 0;
}

/*
================
Actor::get_ai_group_handle

0 when the actor has no group or no AI.
================
*/
obj_handle Actor::get_ai_group_handle()
{
    if (m_ai_p) {
        return m_ai_p->get_group_object_handle();
    }

    return 0;
}

/*
================
Actor::is_ai_group_leader
================
*/
lbool Actor::is_ai_group_leader()
{
    if (!m_ai_p) {
        printf("is_ai_group_leader(): Actor '%s' has no AI!", get_name());
        return 0;
    }

    return m_ai_p->is_group_leader();
}

/*
================
Actor::set_ai_group_leader
================
*/
void Actor::set_ai_group_leader()
{
    if (!m_ai_p) {
        printf("set_ai_group_leader(): Actor '%s' has no AI!", get_name());
        return;
    }

    m_ai_p->set_group_leader();
}

/*
================
Actor::get_ai_target_distance

How far away is what the actor is after? Farther than anything can be when it has no AI.
================
*/
float Actor::get_ai_target_distance()
{
    if (!m_ai_p) {
        printf("get_ai_target_distance(): Actor '%s' has no AI!", get_name());
        return 1e11f;
    }

    return m_ai_p->get_target_distance();
}

/*
================
Actor::set_ai_nearest_buddy
================
*/
void Actor::set_ai_nearest_buddy(obj_handle buddy_handle)
{
    if (!m_ai_p) {
        printf("set_ai_nearest_buddy(): Actor '%s' has no AI!", get_name());
        return;
    }

    m_ai_p->set_nearest_buddy(buddy_handle);
}

/*
================
Actor::display_debug_info

Shows the programmers what the actor, its way and its AI are doing.
================
*/
int Actor::display_debug_info()
{
    Entity::display_debug_info();

    if (m_findpath_p) {
        m_findpath_p->display_debug_info();
    }

    if (m_ai_p) {
        m_ai_p->display_debug_info();
    }
    return 1;
}

/*
================
Actor::set_ai_cando_anim

Lets the AI start on something to do.
================
*/
void Actor::set_ai_cando_anim(can_dos_s *cando_p)
{
    if (!m_ai_p) {
        return;
    }
    m_ai_p->do_cando(cando_p);
}

/*
================
Actor::bubble_execute

Takes the bubble over the head away when its time is over. With a negative time it stays until somebody takes it away.
================
*/
void Actor::bubble_execute()
{
    if (m_bubble_handle == 0) {
        return;
    }
    if (!object_mgr.get_object_ptr(m_bubble_handle)) {
        m_bubble_handle = 0;
        return;
    }

    if (m_bubble_time >= 0.0f) {
        m_bubble_time -= app_timer.get_frames_passed();

        if (m_bubble_time < 0.0f) {
            bubble_disable();
            return;
        }
    }
}

/*
================
Actor::bubble_enable

Shows a bubble over the head for time frames, with the picture tex_id in it, or an empty one for -1. An earlier bubble goes away.
================
*/
lbool Actor::bubble_enable(int tex_id, bubble_type_e bubble_type, float time)
{
    Sprite3d *sprite_p;
    float xo;
    float yo;
    float w;
    float h;

    set_bubble_type(bubble_type);

    if (m_bubble_handle) {
        bubble_disable();
    }
    m_bubble_time = time;

    sprite_p = new_sprite3d();
    sprite_p->set_target(this, find_limb("MDL-jnt-HEADBONE"));

    sprite_p->set_offset(0.0f, bar_offset1 + 5.0f, 0.0f);

    xo = -2.0f;                                           // the bubble
    yo = -8.0f;
    w = 20.0f;
    h = 20.0f;
    sprite_p->add_layer(bubble_blank_id, xo, yo, w, h, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080);

    xo = -2.0f;                                           // and the picture
    yo = -8.0f;
    w = 20.0f;
    h = 20.0f;

    if (tex_id != -1) {
        sprite_p->add_layer(tex_id, xo, yo, w, h, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080);
    }
    set_bubble_tex_id(tex_id);

    printf("Printing %d in bubble\n", tex_id);

    m_bubble_handle = sprite_p->get_handle();

    return 1;
}

/*
================
Actor::bubble_disable

Takes the bubble over the head away. Always returns 1.
================
*/
lbool Actor::bubble_disable()
{
    if (m_bubble_handle) {
        if (object_mgr.get_object_ptr(m_bubble_handle)) {
            if (get_bubble_type() == BUBBLE_BRAINWAVE) {
                humans[m_panel_index].display_thought_bubble = 0;
            }
            object_mgr.remove_object(m_bubble_handle, __FILE__, 3455, 0);
        }
        m_bubble_handle = 0;
    }

    return 1;
}

/*
================
Actor::is_bubble_enabled
================
*/
lbool Actor::is_bubble_enabled()
{
    if (m_bubble_handle) {
        return 1;
    }
    return 0;
}

/*
================
Actor::get_floor

The findpath knows it. For a ghost that the player holds or that is falling it is the floor where it was last.
================
*/
int Actor::get_floor()
{
    if (m_ghost_or_human || m_dangle == 0) {
        return get_findpath_p()->get_face_on_floor();
    } else {
        return ghosts[m_panel_index].floor;
    }
}

/*
================
Actor::get_room

The same for the room.
================
*/
int Actor::get_room()
{
    if (m_ghost_or_human || m_dangle == 0) {
        return get_findpath_p()->get_face_on_room();
    } else {
        return ghosts[m_panel_index].room;
    }
}

float door_radius_check = 40.0f;                          // how near to a door somebody has to stand to open it

/*
================
check_near_door

Opens the door in front of an actor at pos, if its way through the findpath goes on into the room behind it. A locked one opens only when the actor
has an m_can_unlock_door_callback that allows it. door_offset goes from the middle of a door down to the floor. Returns the door, NULL when none was
opened. radius isn't used: door_radius_check says how near is near.
================
*/
GeometryObject *check_near_door(Vec3 &pos, float radius, Vec3 &door_offset, Actor *actor_who_is_checking_p)
{
    FindpathStatus *fp_p = actor_who_is_checking_p->get_findpath_p();
    int floor;
    int room;
    Room *room_p;
    GeometryObject *door_p;                               // set, and not used: the loop has its own
    GeometryObject *opened_door_p;
    float radius2;                                        // set, and not used
    ANode *anf_p;
    int dest_floor;
    int dest_room;

    if (fp_p) {
        floor = fp_p->get_face_on_floor();
        room = fp_p->get_face_on_room();

        if (floor == -1) {
            return NULL;
        }
    } else {
        return NULL;
    }

    room_p = &current_scene_p->floors_p[floor].rooms_p[room];
    door_p = NULL;
    opened_door_p = NULL;
    radius2 = radius * radius;

    anf_p = fp_p->get_current_a_node();

    if (!anf_p) {
        return NULL;
    }
    dest_floor = -1;
    dest_room = -1;

    // Does one of the next five nodes of the way lie in another room?
    for (int i2 = 0; i2 < 5; i2++) {
        anf_p = anf_p->right;

        if (!anf_p) {
            i2 = 5;
        } else {
            if (anf_p->zone_polygon_p->floor != floor || anf_p->zone_polygon_p->room != room) {
                dest_floor = anf_p->zone_polygon_p->floor;
                dest_room = anf_p->zone_polygon_p->room;
                i2 = 5;
            }
        }
    }

    for (int i = 0; i < room_p->num_adj_rooms; i++) {
        GeometryObject *door_p = room_p->door_info[i].door_p;
        lbool need_to_open_this_door;

        need_to_open_this_door = room_p->door_info[i].adj_rooms[0] == dest_floor && room_p->door_info[i].adj_rooms[1] == dest_room
                && (room_p->door_info[i].adj_rooms[0] != floor || room_p->door_info[i].adj_rooms[1] != room);

        if (door_p && need_to_open_this_door && door_p->m_behaviour_p) {
            if (door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_N90X
                    || door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_N90Z
                    || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_N90X
                    || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_N90Z
                    || door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_P90X
                    || door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_P90Z
                    || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_P90X
                    || door_p->m_behaviour_p->m_type == OBH_LCLOSE_DOOR
                    || door_p->m_behaviour_p->m_type == OBH_RCLOSE_DOOR
                    || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_P90Z) {
                Vec3 centre = door_p->m_centre;
                centre += door_offset;

                if (pos.distance_xz(centre) < door_radius_check) {
                    if (!(door_p->m_flags & GEOM_LOCKED)
                            || (actor_who_is_checking_p && actor_who_is_checking_p->m_can_unlock_door_callback
                            && actor_who_is_checking_p->m_can_unlock_door_callback(actor_who_is_checking_p, door_p))) {
                        // The side of the hinges and the angle of the closed door decide which way it opens.
                        // A door that is just closing makes no new sound
                        if (door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_N90X
                                || door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_N90Z
                                || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_N90X
                                || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_N90Z
                                || door_p->m_behaviour_p->m_type == OBH_LCLOSE_DOOR) {
                            if (door_p->m_behaviour_p->m_type != OBH_LCLOSE_DOOR) {
                                sound_mgr.play_sfx(SFX_DOOR_NORMAL_OPEN_1, 0.75f, false, pos);
                            }

                            door_p->m_behaviour_p->m_type = OBH_LOPEN_DOOR;
                            opened_door_p = door_p;
                        } else if (door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_P90X
                                || door_p->m_behaviour_p->m_type == OBH_ROPEN_DOOR_P90Z
                                || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_P90X
                                || door_p->m_behaviour_p->m_type == OBH_LOPEN_DOOR_P90Z
                                || door_p->m_behaviour_p->m_type == OBH_RCLOSE_DOOR) {
                            if (door_p->m_behaviour_p->m_type != OBH_RCLOSE_DOOR) {
                                sound_mgr.play_sfx(SFX_DOOR_NORMAL_OPEN_1, 0.75f, false, pos);
                            }

                            door_p->m_behaviour_p->m_type = OBH_ROPEN_DOOR;
                            opened_door_p = door_p;
                        }
                    }
                }
            }
        }
    }

    return opened_door_p;
}

/*
================
Actor::stop_findpath_if_needs_to_go_through_door_and_its_not_already_open

When the search for a way has come to rest (IDLE) and the way of the actor leads into the next room, it stops, unless door_p is just closing. A person
whose thing to do is CANDO_ATTRACTED_BY_POWER or CANDO_SCARED does it right there instead.
================
*/
void Actor::stop_findpath_if_needs_to_go_through_door_and_its_not_already_open(GeometryObject *door_p)
{
    FindpathStatus *fp_p = get_findpath_p();
    int floor;
    int room;
    Room *room_p;
    ANode *next_findpath_node_p;
    lbool need_to_open_this_door;

    if (fp_p) {
        floor = fp_p->get_face_on_floor();
        room = fp_p->get_face_on_room();

        if (floor == -1) {
            return;
        }
    } else {
        return;
    }
    room_p = &current_scene_p->floors_p[floor].rooms_p[room];
    next_findpath_node_p = fp_p->get_next_a_node();

    if (!next_findpath_node_p) {
        return;
    }
    need_to_open_this_door = 0;

    for (int i = 0; i < room_p->num_adj_rooms; i++) {
        int dest_floor = next_findpath_node_p->zone_polygon_p->floor;
        int dest_room = next_findpath_node_p->zone_polygon_p->room;

        if (room_p->door_info[i].adj_rooms[0] == dest_floor && room_p->door_info[i].adj_rooms[1] == dest_room
                && (room_p->door_info[i].adj_rooms[0] != floor || room_p->door_info[i].adj_rooms[1] != room)) {
            need_to_open_this_door = 1;
        }
    }

    if (need_to_open_this_door == 0) {
        return;
    }

    if (door_p->m_behaviour_p->m_type != OBH_LCLOSE_DOOR && door_p->m_behaviour_p->m_type != OBH_RCLOSE_DOOR) {
        FindpathStatus *fp_p;
        findpath_status_e fp_state;

        fp_p = get_findpath_p();
        fp_state = fp_p->get_findpath_state();
        if (fp_state == IDLE) {
            BaseAI *base_ai_p;

            base_ai_p = get_ai_p();
            base_ai_p->actor_stop_findpath();

            if (base_ai_p->m_waypoint_p) {
                if (base_ai_p->m_waypoint_p->anim_info == CANDO_ATTRACTED_BY_POWER || base_ai_p->m_waypoint_p->anim_info == CANDO_SCARED) {
                    AIHuman *ai_human_p;

                    ai_human_p = (AIHuman *) base_ai_p;
                    if (ai_human_p->m_state_fp == &AIHuman::move_to_target) {
                        if (ai_human_p->m_waypoint_p->anim_info == CANDO_SCARED) {
                            ai_human_p->m_state_fp = &AIHuman::init_cando;
                        } else {
                            ai_human_p->m_state_fp = &AIHuman::init_turn_to_cando;
                        }
                        ai_human_p->do_cando(cando_data_table[ai_human_p->m_waypoint_p->anim_info].can_dos_function);
                    }
                }
            }
        }
    }
}

/*
================
process_actor_findpath_navigation

What the findpath does with an actor in each frame: puts it onto the floor below it, except a ghost of the movement type 1 while it moves, and lets it
run along its way. At the start of a new way it is turned into the direction of the first step at once, if it looks more than 30 degrees past it.
Nothing for a ghost that comes out of a chest.
================
*/
void process_actor_findpath_navigation(Entity *entity_p)
{
    Actor *actor_p = (Actor *) entity_p;
    FindpathStatus *fp_p;

    fp_p = entity_p->get_findpath_p();

    if (!fp_p) {
        return;
    }
    if (actor_p->m_dangle >= 3) {
        return;
    }

    if (fp_p->get_face_on_p() && (actor_p->am_i_human() || ghosts[actor_p->m_panel_index].movement_type != 1
            || ghosts[actor_p->m_panel_index].moving == 0)) {
        if (fp_p->get_face_on_intersection().y < -8000.0f) {
            printf("Here!\n");
        }
        actor_p->set_pos((Vec3 &) fp_p->get_face_on_intersection());
    }

    if (!fp_p->get_face_on_p()) {
        fp_p->finish_current_findpath();

        return;
    }

    if (fp_p->check_new_findpath()) {
        fp_p->first_move_in_poly();

        fp_p->get_dest_point_line();

        actor_p->tell_actor_to_run();

        Vec4 force_vector = (Vec4 &) fp_p->get_force_vector();
        forced_action_e action = fp_p->calculate_forced_action2(force_vector);    // not used

        Vec3 dir = actor_p->get_dir();
        float angle = force_vector.signed_xz_angle_between(dir) * geom3d::TO_DEG;

        if (fabsf(angle) > 30.0f) {
            actor_p->set_dir(force_vector);
        }
    } else {
        if (actor_p->m_general_state == RUNNING) {
            if (fp_p->get_navigation_state() == NAVIGATING && actor_p->m_general_state != TURNING) {
                if (fp_p->move_actor_tight_to_point()) {
                    fp_p->turn_mid_move();
                }
            }
        }
    }
}
