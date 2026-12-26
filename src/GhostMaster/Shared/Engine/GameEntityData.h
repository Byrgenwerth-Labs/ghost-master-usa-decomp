// GameEntityData.h -- what stands in a level besides its geometry: definitions of entities and triggers, as they come from the disc
#ifndef GAMEENTITYDATA_H
#define GAMEENTITYDATA_H

#include "types.h"

// ---------------------------------------------------------------- BaseDef: what both kinds have

inline char *BaseDef::get_name()
{
    return m_name;
}

inline Matrix *BaseDef::get_world_matrix()
{
    return &m_world_matrix;
}

inline char *BaseDef::get_sector_name()
{
    return m_sector_name;
}

inline void BaseDef::set_sector_ptr(Sector *sector_p)
{
    m_sector_p = sector_p;
}

// ---------------------------------------------------------------- EntityDef

inline char *EntityDef::get_template_name()
{
    return m_template_name;
}

// ---------------------------------------------------------------- TriggerDef

inline trigger_def_type_e TriggerDef::get_type()
{
    return m_type;
}

inline trigger_def_shape_e TriggerDef::get_shape()
{
    return m_shape;
}

inline float TriggerDef::get_retrigger_time()
{
    return m_retrigger_time;
}

inline void TriggerDef::get_size(float &width, float &height, float &depth)
{
    width = m_size[0];
    height = m_size[1];
    depth = m_size[2];
}

// ---------------------------------------------------------------- GameEntityData

inline int GameEntityData::get_num_entity_defs()
{
    return m_num_entity_defs;
}

inline int GameEntityData::get_num_trigger_defs()
{
    return m_num_trigger_defs;
}

inline EntityDef *GameEntityData::get_entity_def(int i)
{
    return &m_entity_defs_p[i];
}

inline TriggerDef *GameEntityData::get_trigger_def(int i)
{
    return &m_trigger_defs_p[i];
}

#endif
