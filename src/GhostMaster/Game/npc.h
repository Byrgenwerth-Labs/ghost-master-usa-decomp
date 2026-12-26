// npc.h -- what the people and ghosts of a level like to do, and where they like to be
#ifndef NPC_H
#define NPC_H

#include "types.h"
#include "Actor.h"

// The places that the npc goes to, with how likely each is
inline void Npc::set_affinity_table(affinity_s *aff_p, int num_affs)
{
    get_ai_p()->m_num_affinities = num_affs;
    get_ai_p()->m_affinity_table_p = aff_p;
}

// What the npc does of its own accord
inline void Npc::set_like_todo_table(can_dos_e *like_todo_p, int num_cans)
{
    get_ai_p()->m_num_like_todos = num_cans;
    get_ai_p()->m_like_todo_table_p = get_ai_p()->m_like_todo_p = like_todo_p;
}

// What the npc does before anything else
inline void Npc::set_like_todo_first_table(can_dos_first_s *like_todo_p, int num_cans)
{
    get_ai_p()->m_num_like_first_todos = num_cans;
    get_ai_p()->m_like_todo_first_table_p = get_ai_p()->m_like_todo_first_p = like_todo_p;
}

#endif
