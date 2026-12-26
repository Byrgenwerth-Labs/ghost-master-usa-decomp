// enemy.cpp -- opponents of the hero that the computer moves. Template files and ScriptObject::create_enemy create them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "BaseBody.h"
#include "List.h"
#include "Actor.h"
#include "Object.h"
#include "SceneGraph.h"
#include "Matrix.h"
#include "MiniFindpath.h"

Runtimeinfo Enemy::m_classEnemy = { "Enemy", &Actor::m_classActor };

List<unsigned int> enemy_list;

/*
================
Enemy::get_runtime_info
================
*/
Runtimeinfo *Enemy::get_runtime_info() const
{
    return &m_classEnemy;
}

/*
================
Enemy::Enemy
================
*/
Enemy::Enemy()
{
    m_turn_to_world_dir = 1;
    m_turn_rate = 2.0f;
    set_hp(40);
    set_max_hp(40);
}

/*
================
Enemy::~Enemy

Takes the enemy out of enemy_list
================
*/
Enemy::~Enemy()
{
    delete m_findpath_p;
    m_list_node_p->Remove();
}

/*
================
Enemy::init

Loads the model. The enemy finds its own way and fights the heroes
================
*/
void Enemy::init(char *name_p, const Vec4 &pos, lbool animates, float col_radius)
{
    Actor::init(name_p, pos, animates, col_radius, 1);

    enemy_list.AddToTail(get_handle());
    m_list_node_p = enemy_list.Tail();
    m_enemy_list_p = &hero_list;

    m_attack_delay = 200.0f;
    m_hop_delay = 10.0f;
    m_bored_timer = 100.0f;
    m_ai_state = FIND_ENEMY_AIS;

    m_findpath_p = new FindpathStatus(this, FP_COST_TYPE_GENERIC);

    set_flag(BODY_LIT);
    create_shadow(SHADOW_TYPE_DISC);
}

/*
================
Enemy::execute
================
*/
void Enemy::execute()
{
    Actor::execute();

    if (m_findpath_p && g_scene_graph.get_findpath_p()) {
        m_findpath_p->execute();
    }
}

/*
================
Enemy::explode_enemy

Shows an explosion at every sixteenth limb below this one. count goes on over all calls
================
*/
void Enemy::explode_enemy(int limb, int &count)
{
    slong i;
    Vec4 point;
    Matrix chr_matrix = get_matrix();                       // never read

    count++;
    if (!(count & 0xF)) {
        point = *(Vec4 *) m_skeleton_matrix_p[limb].m_elements.m_4x4[3];
        run_effect("kevdeath", point, NULL);
    }

    for (i = 0; i < get_skel_p()[limb].num_children; i++) {
        explode_enemy(get_child_list_index_p()[get_skel_p()[limb].child_list_index + i], count);
    }
}

/*
================
Enemy::kill_actor

Tells the scripts that the enemy is dead, and tears its body to pieces
================
*/
void Enemy::kill_actor()
{
    Vec4 pos = get_pos();                                   // never read

    script_mgr.send_immediate_game_message_to_all_scripts(MSG_GAME_EnemyKilled);
    gib_me((Vec4 &) m_hit_dir, 60.0f, m_hit_force * 0.5f, 2.0f);
}
