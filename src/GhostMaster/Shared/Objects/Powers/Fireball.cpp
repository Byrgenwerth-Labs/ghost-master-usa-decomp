// Fireball.cpp -- the power that burns the people of a room, one after the other

#include "library.h"
#include "names.h"
#include "functions.h"
#include "globals.h"
#include "Object.h"
#include "entity.h"
#include "FileMgr.h"
#include "Actor.h"
#include "ParticleSystem.h"
#include "GhostPower.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "Vector.h"
#include "geom3d.h"

PowerFireball *g_power_fireball_p;                        // the one at work, for fireball_callback

/*
================
PowerFireball::init

Counts as a hit for everybody in the ghost's room, and notes where the ghost's head and the point of its spell are
================
*/
lbool PowerFireball::init(Actor *parent_p, power_e power_type, int floor, int room)
{
    Actor *actor_p;
    int limb;

    if (!current_scene_p) {
        return 0;
    }
    g_power_fireball_p = this;

    m_type = power_type;
    m_floor = floor;
    m_room = room;
    m_sector_p = current_scene_p->floors_p[floor].rooms_p[room].sector_p;
    m_parent_handle = parent_p->get_handle();

    m_num_target_actors = 0;

    parent_p->get_ai_p()->power_hit_humans_in_room(ghosts[parent_p->m_panel_index].floor, ghosts[parent_p->m_panel_index].room,
            power_type);

    m_fetter_p = find_first_fetter(FETTER_LIGHT_SWITCH, m_sector_p, m_fetter_handle);

    set_state(0);

    m_timer2 = 0;

    actor_p = (Actor *) object_mgr.get_object_ptr(m_parent_handle);
    limb = actor_p->find_limb("MDL-jnt-HEADBONE");
    m_ghost_head_bone_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
    limb = actor_p->find_limb("MDL-SpellPoint1");
    m_spell_point_pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

    return 1;
}

/*
================
PowerFireball::execute

State 0 sends a spell from the ghost's head to the head of one person each frame. In state 1 the fires that fireball_callback
has lit fly to these people and burn there with a light, and the power ends when the last fire is out
================
*/
void PowerFireball::execute()
{
    switch (get_state()) {
    case 0:
        {
            Actor *target_actor_p;

            if (m_timer2 == 0) {                          // counts the people that were found
                target_actor_p = find_first_human(m_room, m_floor, 1);
            } else {
                target_actor_p = find_next_human(1);
            }
            if (target_actor_p) {
                add_child(target_actor_p->get_handle());

                trigger_generic_effect(m_ghost_head_bone_pos, *target_actor_p, target_actor_p->find_limb("MDL-jnt-HEADBONE"),
                        GFX_MESSAGE_NOTIFY, 0);
                m_timer2++;
            } else {
                m_timer2 = 0;

                sound_mgr.play_sfx(SFX_POWERCAST_INSIDE_TARGET1, 1.0f, false, m_spell_point_pos);

                sound_mgr.play_sfx(SFX_HAUNTER_FIREBALL, 1.0f, false, m_spell_point_pos);

                set_state(1);
            }
        }
        break;
    case 1:
        {
            bool all_particle_systems_dead;

            all_particle_systems_dead = true;
            for (int i = 0; i < m_num_target_actors; i++) {
                if (m_target_actors[i].effect_handle) {
                    if (!object_mgr.get_object_ptr(m_target_actors[i].effect_handle)) {
                        m_target_actors[i].effect_handle = 0;
                        if (m_target_actors[i].effect2_handle) {
                            object_mgr.remove_object(m_target_actors[i].effect2_handle, __FILE__, 188, 0);
                        }
                        m_target_actors[i].actor_p->set_fade_data(0.1f, 0.3f, 1.0f);
                    } else {
                        all_particle_systems_dead = false;

                        if (m_target_actors[i].state == 0) {        // still on its way
                            ParticleSystem *ps_p;

                            ps_p = (ParticleSystem *) object_mgr.get_object_ptr(m_target_actors[i].effect_handle);

                            Vec4 pos = ps_p->get_pos();
                            Vec4 end_pos = m_target_actors[i].actor_p->get_pos();

                            end_pos.y += 30.0f;

                            Vec4 delta = end_pos - pos;

                            pos += delta * app_timer.get_frametime_passed_in_seconds() * 1.0f;
                            ps_p->teleport(pos);
                            if (delta.length2() < 100.0f) {
                                DynamicLight *light_p;

                                m_target_actors[i].actor_p->add_child_entity(*ps_p);
                                m_target_actors[i].state = 1;

                                Vec4 colour(0.0f, 0.0f, 128.0f, 1.0f);

                                light_p = new DynamicLight;
                                light_p->set_name("GLight1");
                                object_mgr.add_object(light_p);
                                light_p->init(7, (Vec4 &) m_target_actors[i].actor_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
                                m_target_actors[i].actor_p->add_child_entity(*light_p);
                                m_target_actors[i].effect2_handle = light_p->get_handle();

                                m_target_actors[i].actor_p->set_fade_data(-0.1f, 0.3f, 1.0f);
                            }
                        }
                    }
                }
            }

            if (all_particle_systems_dead) {
                printf("KILLED GHOST POWER!\n");
                object_mgr.remove_object(this, __FILE__, 231, 0);
                return;
            }
        }
        break;
    }
}

/*
================
fireball_callback

Somebody was hit by the spell: a fire starts at the ghost, and PowerFireball::execute takes it to them
================
*/
void fireball_callback(Actor *actor_p)
{
    Actor *ghost_actor_p = (Actor *) object_mgr.get_object_ptr(g_power_fireball_p->get_parent_handle());
    int particle_system_handle;

    Vec3 pos = ghost_actor_p->get_pos();

    pos.y += 30.0f;
    particle_system_handle = run_effect("FIRE", pos, NULL);

    AIHuman *human_ai_p = (AIHuman *) actor_p->get_ai_p();

    human_ai_p->be_scared();

    TargetActor *target_actor_p = &g_power_fireball_p->m_target_actors[g_power_fireball_p->m_num_target_actors];

    target_actor_p->actor_p = actor_p;
    target_actor_p->effect_handle = particle_system_handle;
    target_actor_p->effect2_handle = 0;
    target_actor_p->state = 0;
    g_power_fireball_p->m_num_target_actors++;
}
