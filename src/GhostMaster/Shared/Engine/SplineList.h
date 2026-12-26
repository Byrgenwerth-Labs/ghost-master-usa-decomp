// SplineList.h -- a path of nodes with control points between them
#ifndef SPLINELIST_H
#define SPLINELIST_H

#include "types.h"

inline int SplineList::get_num_nodes()
{
    return m_num_nodes;
}

inline SplineNode *SplineList::get_node(int index)
{
    return &m_nodes_p[index];
}

#endif
