// GameEntityData.cpp -- the definitions of a level's entities and triggers. Their file has offsets from its start in place of pointers

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "GameEntityData.h"

/*
================
GameEntityData::relocate_pointers

Turns the offsets of the loaded file into pointers
================
*/
lbool GameEntityData::relocate_pointers()
{
    int i;
    ubyte *base_address_p = (ubyte *) this;               // our name

    if (m_entity_defs_p) {
        m_entity_defs_p = (EntityDef *) &base_address_p[(int) m_entity_defs_p];
    }
    if (m_trigger_defs_p) {
        m_trigger_defs_p = (TriggerDef *) &base_address_p[(int) m_trigger_defs_p];
    }

    for (i = 0; i < get_num_trigger_defs(); i++) {
        get_trigger_def(i)->relocate_pointers(base_address_p);
    }
    return 1;
}

/*
================
GameEntityData::find_sector_pointers

Gives each definition the sector whose name it has. BUG: with a level the result isn't set
================
*/
lbool GameEntityData::find_sector_pointers(Level *level_p)
{
    int i;

    if (!level_p) {
        return 0;
    }
    for (i = 0; i < get_num_entity_defs(); i++) {
        EntityDef *entity_def_p = get_entity_def(i);      // our name

        entity_def_p->set_sector_ptr(level_p->get_sector_by_name(entity_def_p->get_sector_name()));
    }
    for (i = 0; i < get_num_trigger_defs(); i++) {
        TriggerDef *trigger_def_p = get_trigger_def(i);   // our name

        trigger_def_p->set_sector_ptr(level_p->get_sector_by_name(trigger_def_p->get_sector_name()));
    }
}

/*
================
TriggerDef::relocate_pointers

Turns the offsets of the entities that belong to this trigger into pointers
================
*/
void TriggerDef::relocate_pointers(ubyte *base_address_p)
{
    if (m_linked_entities_pp) {
        m_linked_entities_pp = (EntityDef **) &base_address_p[(int) m_linked_entities_pp];

        for (int i = 0; i < m_num_links; i++) {
            m_linked_entities_pp[i] = (EntityDef *) &base_address_p[(int) m_linked_entities_pp[i]];
        }
    }
}
