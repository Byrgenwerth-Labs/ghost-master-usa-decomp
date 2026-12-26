// WitchPower.cpp -- what the witches and the Ghostbreakers do to the ghosts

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
#include "GFXSystem.h"
#include "SplineEffect.h"
#include "Target.h"

ulong invulnerable_flags = 0;

/*
================
PowerWitch::init

Notes who attacks: 4 is a Ghostbreaker, 6 one who is after StayKold, the others are witches. Returns 0 when no level is loaded
================
*/
lbool PowerWitch::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    if (!current_scene_p) {
        return 0;
    }

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    mortal_type = humans[parent_p->m_panel_index].witch;

    m_timer2 = 0;

    set_state(0);

    return 1;
}

/*
================
PowerWitch::execute

Goes on with the attack that belongs to the attacker
================
*/
void PowerWitch::execute()
{
    switch (mortal_type) {
    case 1:
    case 2:
    case 3:
    case 5:
        witch();
        break;

    case 4:
        ghost_breaker();
        break;

    case 6:
        ghost_breaker_staykold();
        break;
    }
}

/*
================
PowerWitch::witch

The spell of a witch. State 0 begins with bats and a sound, and sends a spell and a light from the witch's head to one ghost of the room each
frame. In state 1 each spell that arrives takes 10 to 75 from the ghost's life, as the witch is strong; when all effects are over, the
attack ends
================
*/
void PowerWitch::witch()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        printf("KILLED WITCH POWER!\n");
        object_mgr.remove_object(this, __FILE__, 145, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-jnt-HEADBONE");    // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        DynamicLight *light_p;

        if (m_timer2 == 0) {
            Vec4 dir = actor_p->get_dir();                // nothing reads it
            Matrix matm = actor_p->get_matrix();

            matm.set_translation(pos);
            add_child(init_effect("BatHit", matm));

            sound_mgr.play_sfx(SFX_HAUNTER_THUNDER_3, 1.0f, false, pos);
        }

        Vec4 colour(200.0f, 32.0f, 200.0f, 1.0f);

        light_p = new DynamicLight;
        light_p->set_name("Light");
        object_mgr.add_object(light_p);
        light_p->init(5, (Vec4 &) pos, 180.0f, colour, 0);

        Actor *target_actor_p;

        if (m_timer2 == 0) {                              // counts the ghosts that were found
            target_actor_p = find_first_ghost(m_room, m_floor);
        } else {
            target_actor_p = find_next_ghost();
        }

        if (target_actor_p) {
            generic_effect_s ed;

            ed.pos_p = &pos;
            ed.target_actor_p = target_actor_p;
            ed.r = 200;
            ed.g = 40;
            ed.b = 200;
            ed.a = 255;
            ed.limb = target_actor_p->find_limb("MDL-jnt-HEADBONE");
            ed.velocity = 2.0f;
            ed.max_segs = 16.0f;
            ed.max_ribbons = 4.0f;
            trigger_generic_effect(ed, GFX_MESSAGE_NOTIFY, 1);

            m_timer2++;
        }
        if (!target_actor_p) {
            set_state(1);
        }
        break;
    }
    case 1:
        if (m_power > 0) {
            Target *target_p;
            gfx_message_e message = get_message((void **) &target_p);    // our name

            if (message == GFX_MESSAGE_NOTIFY) {
                Actor *actor_p;
                int panel_slot;

                actor_p = target_p->get_actor();
                panel_slot = actor_p->m_panel_index;

                switch (mortal_type) {
                case 1:
                    deduct_life_off_ghost(panel_slot, 10.0f);
                    break;
                case 2:
                case 4:
                    deduct_life_off_ghost(panel_slot, 25.0f);
                    break;
                case 3:
                    deduct_life_off_ghost(panel_slot, 50.0f);
                    break;
                case 5:
                    deduct_life_off_ghost(panel_slot, 75.0f);
                    break;
                }

                ghosts[panel_slot].calm = 1.0f;
            }
        }

        if (all_child_handles_finished()) {
            printf("KILLED WITCH POWER!\n");
            object_mgr.remove_object(this, __FILE__, 274, 0);
        }
        break;
    }
}

/*
================
PowerWitch::ghost_breaker

The beam of a Ghostbreaker. State 0 sends a spell to the first ghost of the room and draws an electric arc from the gun to its head. In
state 1 the spell takes 1 from the ghost's life when it arrives; when all effects are over, the attack ends
================
*/
void PowerWitch::ghost_breaker()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        printf("KILLED WITCH POWER!\n");
        object_mgr.remove_object(this, __FILE__, 298, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-gun");         // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p;

        target_actor_p = find_first_ghost(m_room, m_floor);
        if (target_actor_p) {
            generic_effect_s ed;

            ed.pos_p = &pos;
            ed.target_actor_p = target_actor_p;
            ed.r = 200;
            ed.g = 40;
            ed.b = 200;
            ed.a = 255;
            ed.limb = target_actor_p->find_limb("MDL-gun");
            ed.velocity = 2.0f;
            ed.max_segs = 16.0f;
            ed.max_ribbons = 4.0f;
            trigger_generic_effect(ed, GFX_MESSAGE_NOTIFY, 1);
            m_timer2++;

            limb = actor_p->find_limb("MDL-gun");

            Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

            limb = target_actor_p->find_limb("MDL-jnt-HEADBONE");

            Vec4 switch_pos = *(Vec4 *) target_actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

            add_child(run_effect("Spark", (Vec3 &) switch_pos, NULL));

            add_child(run_effect("Elec_Point", actor_pos, NULL));
            add_child(run_effect("Elec_Point", (Vec3 &) switch_pos, NULL));

            Vec4 n = actor_pos;                           // the places of the beam, from the gun to the ghost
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
        }

        set_state(1);
        break;
    }
    case 1:
        if (m_power > 0) {
            Target *target_p;
            gfx_message_e message = get_message((void **) &target_p);    // our name

            if (message == GFX_MESSAGE_NOTIFY) {
                Actor *actor_p;
                int panel_slot;

                actor_p = target_p->get_actor();
                panel_slot = actor_p->m_panel_index;

                deduct_life_off_ghost(panel_slot, 1.0f);
                ghosts[panel_slot].calm = 1.0f;
            }
        }

        if (all_child_handles_finished()) {
            printf("KILLED WITCH POWER!\n");
            object_mgr.remove_object(this, __FILE__, 422, 0);
        }
        break;
    }
}

/*
================
PowerWitch::ghost_breaker_staykold

The beam at StayKold, ghost 6, wherever it is. It takes 15 from its life at once. Up to three beams at a time have a flag of StayKold's
each, which is set as long as their effects last; m_timer2 is the flag of this one
================
*/
void PowerWitch::ghost_breaker_staykold()
{
    Actor *actor_p;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    if (!actor_p) {
        printf("KILLED WITCH POWER!\n");
        object_mgr.remove_object(this, __FILE__, 446, 0);
        return;
    }

    switch (get_state()) {
    case 0: {
        int limb = actor_p->find_limb("MDL-gun");         // our name
        Vec3 pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        Actor *target_actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[6].npc_handle);    // our name

        if (target_actor_p) {
            generic_effect_s ed;

            ed.pos_p = &pos;
            ed.target_actor_p = target_actor_p;
            ed.r = 200;
            ed.g = 40;
            ed.b = 200;
            ed.a = 255;
            ed.limb = target_actor_p->find_limb("MDL-gun");
            ed.velocity = 2.0f;
            ed.max_segs = 16.0f;
            ed.max_ribbons = 4.0f;
            trigger_generic_effect(ed, GFX_MESSAGE_NOTIFY, 1);

            limb = actor_p->find_limb("MDL-gun");

            Vec3 actor_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

            limb = target_actor_p->find_limb("MDL-jnt-HEADBONE");

            Vec4 switch_pos = *(Vec4 *) target_actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

            add_child(run_effect("Spark", (Vec3 &) switch_pos, NULL));

            add_child(run_effect("Elec_Point", actor_pos, NULL));
            add_child(run_effect("Elec_Point", (Vec3 &) switch_pos, NULL));

            Vec4 n = actor_pos;                           // the places of the beam, from the gun to the ghost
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
            se_p->set_fade_in_life(0);
            se_p->set_fade_out_life(40);
            se_p->set_behaviour(SPLINE_B_SPARKS);
            se_p->set_flag(SPLINE_ALWAYS_DRAWN);                    // visible even when the camera looks elsewhere
            se_p->load_texture("StandAloneTex\\FetterTether.tga", 0);
            se_p->set_colour(100, 100, 255, 255);
            add_child(se_p->get_handle());

            if (!(ghosts[6].hand_flags & STAYKOLD_HIT_1)) {
                m_timer2 = STAYKOLD_HIT_1;
                ghosts[6].hand_flags |= STAYKOLD_HIT_1;
            } else if (!(ghosts[6].hand_flags & STAYKOLD_HIT_2)) {
                m_timer2 = STAYKOLD_HIT_2;
                ghosts[6].hand_flags |= STAYKOLD_HIT_2;
            } else if (!(ghosts[6].hand_flags & STAYKOLD_HIT_3)) {
                m_timer2 = STAYKOLD_HIT_3;
                ghosts[6].hand_flags |= STAYKOLD_HIT_3;
            }

            ghosts[6].life -= 15.0f;

            set_state(1);
        }
        break;
    }
    case 1:
        if (all_child_handles_finished()) {
            ghosts[6].hand_flags &= ~m_timer2;

            printf("KILLED WITCH POWER!\n");
            object_mgr.remove_object(this, __FILE__, 567, 0);
        }
        break;
    }
}
