// hero.cpp -- the actor that a player moves with the pad. Only a level's template file can create one: the game itself is played with ghosts

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "List.h"
#include "Actor.h"
#include "Object.h"
#include "BaseBody.h"
#include "MiniFindpath.h"

int test_anim_bank_index = 0;
Runtimeinfo Hero::m_classHero = { "Hero", &Actor::m_classActor };

List<unsigned int> hero_list;

/*
================
Hero::get_runtime_info
================
*/
Runtimeinfo *Hero::get_runtime_info() const
{
    return &m_classHero;
}

/*
================
Hero::Hero
================
*/
Hero::Hero()
{
    m_joy_pos.set(0.0f, 0.0f);
    m_input_handle = -1;
    m_world_dir.set(0.0f, 0.0f, 0.0f);
    m_vibrate = 0;
    m_bored_timer = 500.0f;
}

/*
================
Hero::~Hero

Takes the hero out of hero_list
================
*/
Hero::~Hero()
{
    m_list_node_p->Remove();
}

/*
================
Hero::init

Loads the model. The hero fights the enemies, and has hit points for ever
================
*/
void Hero::init(char *name_p, const Vec4 &pos, float col_radius)
{
    Actor::init(name_p, pos, 1, col_radius, 1);

    hero_list.AddToTail(get_handle());
    m_list_node_p = hero_list.Tail();

    set_hp(9999999);
    set_max_hp(9999999);
    set_flag(BODY_LIT);
    m_enemy_list_p = &enemy_list;
}

/*
================
Hero::execute
================
*/
void Hero::execute()
{
}

/*
================
Hero::kill_actor
================
*/
void Hero::kill_actor()
{
}
