// SceneGraph.h -- the level as a tree of sectors
#ifndef SCENEGRAPH_H
#define SCENEGRAPH_H

#include "types.h"

inline SceneGraph::SceneGraph()
{
    m_num_sectors = 0;
    m_level_p = NULL;
}

inline Level *SceneGraph::get_level_p()
{
    return m_level_p;
}

inline Sector *Tracker::get_current_sector()
{
    return m_in_sector_p;
}

inline u_int Tracker::get_clip_code()
{
    return m_clip_code;
}

inline void Tracker::set_clip_code(u_int code)
{
    m_clip_code = code;
}

inline FindpathGraph *SceneGraph::get_findpath_p()
{
    return m_level_p ? m_level_p->m_findpath_p : NULL;
}

inline void Tracker::set_current_sector(Sector *new_sec_p)
{
    m_in_sector_p = new_sec_p;
}

#endif
