// BodyAnim.cpp -- the animations of the bodies: loading them, and playing one of them on the joints

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "BaseBody.h"
#include "Vector.h"
#include "AppTimer.h"
#include "ResourceMgr.h"
#include "Quat.h"
#include "logging.h"

BodyAnimResourceSet body_anim_resources;

BodyAnim anim_table[384];

/*
================
init_anims
================
*/
void init_anims()
{
    memset(anim_table, 0, sizeof(anim_table));
}

/*
================
load_all_anims

Doesn't load any: they come with the people and the weapons that use them
================
*/
void load_all_anims()
{
    free_all_anims();
}

/*
================
free_all_anims

Frees an animation as often as somebody has loaded it: free_body_anim() only clears the pointer when the last user is gone
================
*/
void free_all_anims()
{
    for (int i = 0; i < 384; i++) {
        while (anim_table[i].m_allocated_memory_p) {
            anim_table[i].free_body_anim();
        }
    }
    memset(anim_table, 0, sizeof(anim_table));
}

/*
================
lookup_anim_name

The game ends when no animation in memory has this name; upper and lower case are the same
================
*/
BodyAnim *lookup_anim_name(char *anim_name_p)
{
    char err[256];
    int i;                                                // our name

    for (i = 0; i < 384; i++) {
        if (anim_table[i].m_allocated_memory_p && strcasecmp(anim_table[i].m_name, anim_name_p) == 0) {
            return &anim_table[i];
        }
    }

    sprintf(err, "ERROR: Tried to lookup a non existant Anim %s", anim_name_p);
    SHUT_DOWN(err, 612);
}

/*
================
BodyAnim::BodyAnim
================
*/
BodyAnim::BodyAnim()
{
    m_allocated_memory_p = NULL;
}

/*
================
BodyAnim::~BodyAnim
================
*/
BodyAnim::~BodyAnim()
{
}

/*
================
BodyAnim::free_body_anim

The file stays in memory as long as somebody else uses it, and the animation keeps its pointer then
================
*/
void BodyAnim::free_body_anim()
{
    Resource *res_p = body_anim_resources.find_resource_by_address(m_allocated_memory_p);

    res_p->free();
    if (res_p->get_used_count() == 0) {
        m_allocated_memory_p = NULL;
    }
}

/*
================
is_anim_loaded
================
*/
lbool is_anim_loaded(char *anim_name_p)
{
    int i;                                                // our name

    for (i = 0; i < 384; i++) {
        if (anim_table[i].m_allocated_memory_p && strcasecmp(anim_table[i].m_name, anim_name_p) == 0) {
            return 1;
        }
    }
    return 0;
}

/*
================
BodyAnim::load_body_anim

The file's name says how the animation is played: "_l" at its end makes it start again at the end, "_b" plays it backwards.
The file has tables of numbers where the animation needs pointers; they are changed when the file is loaded for the first time
================
*/
void BodyAnim::load_body_anim(char *filename_p)
{
    slong i;
    char absolute_name[512];
    void *mem_ref_p;
    char *anim_check_p = &filename_p[strlen(filename_p) - 2];
    char new_name[32];
    lbool set_ptr_tabs;

    m_looped = m_backward = 0;
    sprintf(new_name, filename_p);
    if (strcasecmp(anim_check_p, "_l") == 0) {
        m_looped = 1;
        new_name[strlen(filename_p) - 2] = '\0';
    } else if (strcasecmp(anim_check_p, "_b") == 0) {
        m_backward = 1;
        new_name[strlen(filename_p) - 2] = '\0';
    }

    strcpy(absolute_name, "CHARS\\ANIMS\\");
    strcat(absolute_name, new_name);
    strcat(absolute_name, ".ANM");
    strupr(&absolute_name[7]);

    if (body_anim_resources.resource_exists(absolute_name)) {
        set_ptr_tabs = 0;
    } else {
        set_ptr_tabs = 1;
    }
    m_allocated_memory_p = body_anim_resources.load(absolute_name).get_address();
    strcpy(m_name, filename_p);

    m_rotate_angle = *(float *) m_allocated_memory_p;
    mem_ref_p = (float *) m_allocated_memory_p + 1;
    m_num_frames = ((int *) mem_ref_p)[0];
    m_num_rot_joints = ((int *) mem_ref_p)[1];
    m_num_rot_keys = ((int *) mem_ref_p)[2];
    m_num_trans_joints = ((int *) mem_ref_p)[3];
    m_num_trans_keys = ((int *) mem_ref_p)[4];
    m_framerate = ((float *) mem_ref_p)[5];
    m_frames_per_second = (int) (1.0f / m_framerate);
    m_time_length = m_num_frames * m_framerate;

    m_rot_key_pp = (rot_key_s **) ((int *) mem_ref_p + 6);
    m_rot_key_p = (rot_key_s *) (m_rot_key_pp + m_num_rot_joints);
    m_trans_key_pp = (trans_key_s **) (m_rot_key_p + m_num_rot_keys);
    m_trans_key_p = (trans_key_s *) (m_trans_key_pp + m_num_trans_joints);
    m_rot_hashs_p = (unsigned int *) (m_trans_key_p + m_num_trans_keys);
    m_trans_hashs_p = m_rot_hashs_p + m_num_rot_joints;
    m_num_base_pose_bones = *(m_trans_hashs_p + m_num_trans_joints);
    m_base_pose_bones_p = (base_bone_s *) (m_trans_hashs_p + m_num_trans_joints + 1);

    if (set_ptr_tabs) {
        for (i = 0; i < m_num_rot_joints; i++) {
            m_rot_key_pp[i] = &m_rot_key_p[(int) m_rot_key_pp[i]];
        }
        for (i = 0; i < m_num_trans_joints; i++) {
            m_trans_key_pp[i] = &m_trans_key_p[(int) m_trans_key_pp[i]];
        }
    }
    m_anim_velocity_vector.x = m_anim_velocity_vector.z = 0.0f;
}

/*
================
AnimState::start_animation

Begins with start_frame, or with the last one if there aren't so many. force and blend aren't used
================
*/
void AnimState::start_animation(slong start_frame, lbool force, lbool blend, float play_speed)
{
    BodyAnim *anim_p = m_anim_p;
    float start_time;

    if (start_frame + 1 >= anim_p->m_num_frames) {
        start_frame = anim_p->m_num_frames - 1;
    }
    m_anim_has_looped = 0;
    m_play_speed = play_speed;
    start_time = start_frame * anim_p->m_framerate;
    if (anim_p->m_backward) {
        m_start_time = 0.0f;
        m_position = anim_p->m_time_length - start_time;
        m_anim_time = start_time;
    } else {
        m_start_time = 0.0f;
        m_position = start_time;
        m_anim_time = start_time;
    }
    m_last_frame = start_frame;
    m_anim_frame = start_frame;
    m_start_joint = 0;
    m_pause = 0;
    m_rel_move_vector.x = m_rel_move_vector.y = m_rel_move_vector.z = 0.0f;
    m_feet_diff.x = m_feet_diff.y = m_feet_diff.z = 0.0f;
    m_print_frame = start_frame;
    m_literal_anim_time = 0.0f;
    m_total_move_distance = 0.0f;
}

/*
================
AnimState::create_anim_hierarchy_lookup

Finds the limb of the body for each joint of the animation; hashes of their names tell which belong together. A limb that the
animation doesn't move gets its place in the body, or that in the animation's base pose. joint_start_name_p isn't used
================
*/
void AnimState::create_anim_hierarchy_lookup(BaseBody *body_p, char *joint_start_name_p)
{
    for (int i = 0; i < body_p->get_num_limbs(); i++) {
        body_p->m_body_hierarchy_rot_usage_p[i] = -1;
    }

    for (int i = 0; i < m_anim_p->m_num_rot_joints; i++) {
        int i2;
        lbool found = 0;

        for (i2 = 0; i2 < body_p->get_num_limbs(); i2++) {
            if (m_anim_p->m_rot_hashs_p[i] == body_p->m_hashs_p[i2]) {
                found = 1;
                break;
            }
        }
        if (found) {
            m_anim_hierarchy_rot_index[i] = i2;
        } else {
            m_anim_hierarchy_rot_index[i] = -1;
        }
    }

    for (int anim_joint = 0; anim_joint < m_anim_p->m_num_rot_joints; anim_joint++) {
        int body_joint = m_anim_hierarchy_rot_index[anim_joint];

        if (body_joint != -1) {
            body_p->m_body_hierarchy_rot_usage_p[body_joint] = 0;
        }
    }

    for (int i = 0; i < body_p->get_num_limbs(); i++) {
        if (body_p->m_body_hierarchy_rot_usage_p[i]) {
            m_anim_frame_rot_p[i] = body_p->get_base_rot_p()[i];
        }
    }

    for (int i = 0; i < body_p->get_num_limbs(); i++) {
        body_p->m_body_hierarchy_trans_usage_p[i] = -1;
    }

    for (int i = 0; i < m_anim_p->m_num_trans_joints; i++) {
        int i2;
        lbool found = 0;

        for (i2 = 0; i2 < body_p->get_num_limbs(); i2++) {
            if (m_anim_p->m_trans_hashs_p[i] == body_p->m_hashs_p[i2]) {
                found = 1;
                break;
            }
        }
        if (found) {
            m_anim_hierarchy_trans_index[i] = i2;
        } else {
            m_anim_hierarchy_trans_index[i] = -1;
        }
    }

    for (int anim_joint = 0; anim_joint < m_anim_p->m_num_trans_joints; anim_joint++) {
        int body_joint = m_anim_hierarchy_trans_index[anim_joint];

        if (body_joint != -1) {
            body_p->m_body_hierarchy_trans_usage_p[body_joint] = 0;
        }
    }

    for (int i = 0; i < body_p->get_num_limbs(); i++) {
        if (body_p->m_body_hierarchy_trans_usage_p[i]) {
            m_anim_frame_trans_p[i] = body_p->get_base_trans_p()[i];
        }
    }

    for (int i = 0; i < m_anim_p->m_num_base_pose_bones; i++) {
        for (int i2 = 0; i2 < body_p->get_num_limbs(); i2++) {
            if (m_anim_p->m_base_pose_bones_p[i].boneHash == body_p->m_hashs_p[i2]) {
                m_anim_frame_rot_p[i2] = m_anim_p->m_base_pose_bones_p[i].rot;
                m_anim_frame_trans_p[i2].x = m_anim_p->m_base_pose_bones_p[i].trans.z;
                m_anim_frame_trans_p[i2].y = m_anim_p->m_base_pose_bones_p[i].trans.y;
                m_anim_frame_trans_p[i2].z = m_anim_p->m_base_pose_bones_p[i].trans.x;
                m_anim_frame_trans_p[i2].w = 1.0f;
            }
        }
    }
}

/*
================
find_rot_key

The key in force at time t, or -1 before the first one; td is how far it is from there to the next, 0 to 1.
hint is a key near it, or -1
================
*/
static inline int find_rot_key(int hint, float t, float *td, int nKeys, rot_key_s *rot_key_p)    // our name
{
    int lo_bound;
    int hi_bound;
    int key;

    *td = 0.0f;
    // mostly it is the key of the hint or a neighbour
    key = hint;
    if (key >= 0) {
        if (rot_key_p[key].timestamp <= t) {
            if (key + 1 >= nKeys) {
                return key;
            }
            if (t < rot_key_p[key + 1].timestamp) {
                goto found;
            }
            key++;
            if (key + 1 >= nKeys) {
                return key;
            }
            if (t < rot_key_p[key + 1].timestamp) {
                goto found;
            }
        } else {
            if (key == 0) {
                return -1;
            }
            key--;
            if (rot_key_p[key].timestamp <= t) {
                goto found;
            }
        }
    }

    // otherwise halve the range until it is found
    lo_bound = 0;
    hi_bound = nKeys;
    key = nKeys / 2;
    while (true) {
        if (rot_key_p[key].timestamp <= t) {
            if (key + 1 >= nKeys) {
                return key;
            }
            if (t < rot_key_p[key + 1].timestamp) {
                goto found;
            }
            lo_bound = key + 1;
        } else {
            if (key == 0) {
                return -1;
            }
            hi_bound = key;
        }
        key = lo_bound + (hi_bound - lo_bound) / 2;
    }

found:
    *td = (t - rot_key_p[key].timestamp) / (rot_key_p[key + 1].timestamp - rot_key_p[key].timestamp);
    return key;
}

/*
================
find_trans_key

The same for the places
================
*/
static inline int find_trans_key(int hint, float t, float *td, int nKeys, trans_key_s *trans_key_p)    // our name
{
    int lo_bound;
    int hi_bound;
    int key;

    *td = 0.0f;
    // mostly it is the key of the hint or a neighbour
    key = hint;
    if (key >= 0) {
        if (trans_key_p[key].timestamp <= t) {
            if (key + 1 >= nKeys) {
                return key;
            }
            if (t < trans_key_p[key + 1].timestamp) {
                goto found;
            }
            key++;
            if (key + 1 >= nKeys) {
                return key;
            }
            if (t < trans_key_p[key + 1].timestamp) {
                goto found;
            }
        } else {
            if (key == 0) {
                return -1;
            }
            key--;
            if (trans_key_p[key].timestamp <= t) {
                goto found;
            }
        }
    }

    // otherwise halve the range until it is found
    lo_bound = 0;
    hi_bound = nKeys;
    key = nKeys / 2;
    while (true) {
        if (trans_key_p[key].timestamp <= t) {
            if (key + 1 >= nKeys) {
                return key;
            }
            if (t < trans_key_p[key + 1].timestamp) {
                goto found;
            }
            lo_bound = key + 1;
        } else {
            if (key == 0) {
                return -1;
            }
            hi_bound = key;
        }
        key = lo_bound + (hi_bound - lo_bound) / 2;
    }

found:
    *td = (t - trans_key_p[key].timestamp) / (trans_key_p[key + 1].timestamp - trans_key_p[key].timestamp);
    return key;
}

/*
================
float_mod

What is left of a when b has been taken away from it as often as it goes
================
*/
static inline float float_mod(float a, float b)           // our name
{
    int quotient = (int) (a / b);

    return a - b * quotient;
}

/*
================
AnimState::animate_joints

Gives each joint its rotation and its place for the time m_position. joint isn't used
================
*/
void AnimState::animate_joints(slong joint)
{
    float td = 0.0f;

    for (int anim_joint = 0; anim_joint < m_anim_p->m_num_rot_joints; anim_joint++) {
        int body_joint = m_anim_hierarchy_rot_index[anim_joint];

        if (body_joint != -1) {
            rot_key_s *rot_key_p = m_anim_p->m_rot_key_pp[anim_joint];
            int nkeys = 0;
            int rot_hint = -1;

            // the time 10000 stands behind the last key
            while (rot_key_p[nkeys].timestamp != 10000.0f) {
                if (rot_key_p[nkeys].timestamp < m_position) {
                    rot_hint = nkeys;
                }
                nkeys++;
            }
            if (nkeys) {
                Quat *anim_rot_p = &m_anim_frame_rot_p[body_joint];
                int rot_key = find_rot_key(rot_hint, m_position, &td, nkeys, rot_key_p);

                if (rot_key < 0) {
                    *anim_rot_p = rot_key_p[0].quant_rot;
                } else if (rot_key >= nkeys - 1) {
                    if (m_anim_p->m_looped && rot_key == nkeys - 1) {
                        // from the last key back to the first
                        td = (m_position - rot_key_p[rot_key].timestamp) / (m_anim_p->m_time_length - rot_key_p[rot_key].timestamp);

                        Quat from;
                        Quat to;

                        from = rot_key_p[rot_key].quant_rot;
                        to = rot_key_p[0].quant_rot;
                        from.quat_slerp(&to, td, anim_rot_p);
                    } else {
                        *anim_rot_p = rot_key_p[nkeys - 1].quant_rot;
                    }
                } else {
                    Quat from;
                    Quat to;

                    from = rot_key_p[rot_key].quant_rot;
                    to = rot_key_p[rot_key + 1].quant_rot;
                    from.quat_slerp(&to, td, anim_rot_p);
                }
            }
        }
    }

    for (int anim_joint = 0; anim_joint < m_anim_p->m_num_trans_joints; anim_joint++) {
        int body_joint = m_anim_hierarchy_trans_index[anim_joint];

        if (body_joint != -1) {
            trans_key_s *trans_key_p = m_anim_p->m_trans_key_pp[anim_joint];
            int nkeys = 0;
            int trans_hint = -1;

            // the time 10000 stands behind the last key
            while (trans_key_p[nkeys].timestamp != 10000.0f) {
                if (trans_key_p[nkeys].timestamp < m_position) {
                    trans_hint = nkeys;
                }
                nkeys++;
            }
            if (nkeys) {
                Vec4 *anim_trans_p = &m_anim_frame_trans_p[body_joint];
                int trans_key = find_trans_key(trans_hint, m_position, &td, nkeys, trans_key_p);

                if (trans_key < 0) {
                    *anim_trans_p = trans_key_p[0].trans;
                } else if (trans_key >= nkeys - 1) {
                    if (m_anim_p->m_looped && trans_key == nkeys - 1) {
                        td = (m_position - trans_key_p[trans_key].timestamp) / (m_anim_p->m_time_length - trans_key_p[trans_key].timestamp);
                        trans_key_p[trans_key].trans.lerp3(&trans_key_p[0].trans, td, anim_trans_p);
                    } else {
                        *anim_trans_p = trans_key_p[nkeys - 1].trans;
                    }
                } else {
                    trans_key_p[trans_key].trans.lerp3(&trans_key_p[trans_key + 1].trans, td, anim_trans_p);
                }
            }
        }
    }
}

/*
================
AnimState::animate_state

The next moment of the animation. m_position is the place in it, m_anim_time the time since its beginning: a backward one
has m_position run down
================
*/
void AnimState::animate_state(BaseBody *body_p)
{
    float t;

    m_last_time = m_anim_time;
    if (!m_anim_p->m_looped && m_anim_has_looped) {
        return;
    }

    if (!m_pause) {
        t = app_timer.get_frametime_passed_in_seconds() * m_play_speed;
        m_anim_time += t;
        if (m_anim_p->m_backward) {
            m_position -= t;
        } else {
            m_position += t;
        }
    }
    if (m_anim_time - m_start_time >= m_anim_p->m_time_length) {
        m_anim_has_looped++;
        if (!m_anim_p->m_looped) {
            m_pause = 1;
        }
    }
    m_literal_anim_time = m_anim_time - m_start_time;
    if (m_anim_p->m_looped) {
        if (m_anim_time > m_anim_p->m_time_length) {
            m_anim_time = m_start_time + float_mod(m_anim_time - m_anim_p->m_time_length, m_anim_p->m_time_length - m_start_time);
        }
        if (m_anim_p->m_backward) {
            if (m_position < m_start_time) {
                m_position = m_anim_p->m_time_length - float_mod(m_start_time - m_position, m_anim_p->m_time_length - m_start_time);
            }
        } else {
            if (m_position > m_anim_p->m_time_length) {
                m_position = m_start_time + float_mod(m_position - m_anim_p->m_time_length, m_anim_p->m_time_length - m_start_time);
            }
        }
    }
    animate_joints(0);
}

lbool zero_anim_resource_count = 0;

/*
================
preload_character_resources

Loads what a person needs before the level begins. Nobody uses it yet, so the counts of the users stay 0. A ghost also has a
texture of its own
================
*/
void preload_character_resources(char *name_p, lbool is_ghost)
{
    zero_anim_resource_count = 1;
    body_resources.load(name_p).zero_used_count();
    load_char_anim_bank(name_p);
    if (is_ghost) {
        char filename[64];

        sprintf(filename, "StandAloneTex\\%s.tex", name_p);
        texture_mgr.load_texture(filename, TEXTURE_PRELOADED, false, NULL);
    }
    zero_anim_resource_count = 0;
}

/*
================
load_anim_into_anim_table

One that is there already only gets one more user. While preload_character_resources() is at work a new one gets none.
Returns 0 when the table is full
================
*/
lbool load_anim_into_anim_table(char *name_p)
{
    for (int i = 0; i < 384; i++) {                       // our name
        if (strcasecmp(anim_table[i].m_name, name_p) == 0) {
            anim_table[i].m_load_count++;
            return 1;
        }
    }

    for (int i = 0; i < 384; i++) {                       // our name
        if (!anim_table[i].m_allocated_memory_p) {
            anim_table[i].load_body_anim(name_p);
            anim_table[i].m_load_count++;
            if (zero_anim_resource_count) {
                body_anim_resources.find_resource_by_address(anim_table[i].m_allocated_memory_p)->zero_used_count();
                anim_table[i].m_load_count = 0;
            }
            return 1;
        }
    }
    return 0;
}

/*
================
free_anim_from_anim_table

One user less. Returns 0 when there is no such animation. BUG: the last user doesn't free it: a count that isn't 0 can't
become -1
================
*/
lbool free_anim_from_anim_table(char *name_p)
{
    for (int i = 0; i < 384; i++) {                       // our name
        if (strcasecmp(anim_table[i].m_name, name_p) == 0) {
            if (anim_table[i].m_load_count != 0) {
                if (--anim_table[i].m_load_count == -1) {
                    anim_table[i].free_body_anim();
                }
            }
            return 1;
        }
    }
    return 0;
}

/*
================
load_char_anim_bank

Loads the animations of a person. Returns 0 when there is no list for this name
================
*/
lbool load_char_anim_bank(char *character_name_p)
{
    anim_bank_table_s *tab_p = anim_bank_table;

    while (tab_p->char_name_p) {
        if (strcasecmp(character_name_p, tab_p->char_name_p) == 0) {
            anim_bank_s *bank_p = tab_p->anim_bank_p;

            while (bank_p->anim != NUM_GENERAL_ANIMS) {
                load_anim_into_anim_table(bank_p->filename_p);
                bank_p++;
            }
            return 1;
        }
        tab_p++;
    }
    return 0;
}

/*
================
free_char_anim_bank
================
*/
lbool free_char_anim_bank(char *character_name_p)
{
    anim_bank_table_s *tab_p = anim_bank_table;

    while (tab_p->char_name_p) {
        if (strcasecmp(character_name_p, tab_p->char_name_p) == 0) {
            anim_bank_s *bank_p = tab_p->anim_bank_p;

            while (bank_p->anim != NUM_GENERAL_ANIMS) {
                free_anim_from_anim_table(bank_p->filename_p);
                bank_p++;
            }
            return 1;
        }
        tab_p++;
    }
    return 0;
}

int total_anim_size = 0;

/*
================
BodyAnimResourceSet::load_file

The first 12 bytes of the file tell how long the rest is
================
*/
void *BodyAnimResourceSet::load_file(char *filename_p, Resource *resource_p)
{
    old_data_check_s data_check;
    header_s header;                                      // never used
    int handle;
    void *mem_p;

    handle = file_mgr.open_file(filename_p, FM_READ_ONLY);
    if (handle == -1) {
        char err[256];

        sprintf(err, "ERROR: Loading Animation %s", filename_p);
        SHUT_DOWN(err, 1795);
    }

    file_mgr.read_file(handle, &data_check, sizeof(old_data_check_s));
    mem_p = dbg_malloc(0, data_check.size, 1801, __FILE__, filename_p);
    file_mgr.read_file(handle, mem_p, data_check.size);
    file_mgr.close_file(handle);
    total_anim_size += data_check.size;
    resource_p->set_address(mem_p);
    resource_p->set_size(data_check.size);
    return mem_p;
}

/*
================
BodyAnimResourceSet::free_file
================
*/
void BodyAnimResourceSet::free_file(void *address_p)
{
    dbg_free(address_p);
}
