// npc.cpp -- the people and ghosts of a level that the computer moves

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
#include "npc.h"

Runtimeinfo Npc::m_classNpc = { "Npc", &Actor::m_classActor };

List<unsigned int> npc_list;

/*
================
Npc::get_runtime_info
================
*/
Runtimeinfo *Npc::get_runtime_info() const
{
    return &m_classNpc;
}

/*
================
Npc::Npc
================
*/
Npc::Npc()
{
    m_turn_to_world_dir = 1;
    m_turn_rate = 0.01f;
}

/*
================
Npc::~Npc

Takes the npc out of npc_list
================
*/
Npc::~Npc()
{
    m_list_node_p->Remove();
}

/*
================
Npc::init

Loads the model and finds the npc's place in the panel: among the people by name or icon, otherwise among the ghosts.
name_p is the name to look for, icon_name_p if it is NULL. Without ai_name_p the npc does nothing by itself
================
*/
void Npc::init(char *icon_name_p, const Vec4 &pos, lbool animates, float col_radius, char *ai_name_p, lbool findpath, char *name_p)
{
    bool found_npc = false;

    Actor::init(icon_name_p, pos, animates, col_radius, findpath);

    npc_list.AddToTail(get_handle());
    m_list_node_p = npc_list.Tail();
    m_enemy_list_p = &npc_list;

    m_attack_delay = 200.0f;
    m_hop_delay = 10.0f;
    m_bored_timer = 500.0f;

    set_flag(BODY_LIT);
    m_ghost_or_human = 1;

    if (!name_p) {
        name_p = icon_name_p;
    }

    for (int i = 0; !found_npc && i < num_humans; i++) {
        if (strcasecmp(name_p, humans[i].name) == 0) {
            m_copy_index = m_panel_index = i;
            printf("Found %s in Panel at index %d...\n", name_p, i);
            m_ghost_or_human = 1;
            set_bar_drawing(2);
            found_npc = true;
            i = num_humans;
            set_human_voice(m_panel_index, name_p);
        } else if (strcasecmp(name_p, humans[i].icon_name) == 0) {
            m_copy_index = m_panel_index = i;
            printf("Found %s in Panel at index %d...\n", name_p, i);
            m_ghost_or_human = 1;
            set_bar_drawing(2);
            found_npc = true;
            i = num_humans;
            set_human_voice(m_panel_index, name_p);
        }
    }

    for (int i = 0; !found_npc && i < num_ghosts; i++) {
        if (strcasecmp(name_p, ghosts[i].name) == 0) {
            m_copy_index = m_panel_index = i;
            printf("Found %s in Panel at index %d...\n", name_p, i);
            m_ghost_or_human = 0;
            found_npc = true;
        }
    }

    if (ai_name_p) {
        set_ai(ai_name_p);
    }
}

/*
================
Npc::execute

Tells the actor to look bored when it has stood still for 500 frames
================
*/
void Npc::execute()
{
    Actor::execute();

    if (m_general_state == STANDING) {
        m_bored_timer -= 1.0f;
        if (m_bored_timer < 0.0f) {
            tell_actor_to_bored();
            m_bored_timer = 500.0f;
        }
    } else {
        m_bored_timer = 500.0f;
    }
}

/*
================
Npc::kill_actor

An npc can't die
================
*/
void Npc::kill_actor()
{
}
