// Findpath.h -- the ways that people look for and walk: FindpathStatus is one person's search and its result
#ifndef FINDPATH_H
#define FINDPATH_H

#include "types.h"
#include "Vector.h"

inline Vec4 &FindpathStatus::get_target_pos()
{
    return m_target;
}

inline navigate_status_e FindpathStatus::get_navigation_state()
{
    return m_nav_state;
}

inline findpath_status_e FindpathStatus::get_findpath_state()
{
    return m_status;
}

inline void FindpathStatus::set_fp_exception_flag(fp_exception_flag_e flag)
{
    m_fp_exception_flag = flag;
}

inline void FindpathStatus::set_findpath_graph_p(FindpathGraph *fpg_p)
{
    m_findpath_graph_p = fpg_p;
}

// Where the way goes on behind the current node. NULL at its end, or when there is no way
inline ANode *FindpathStatus::get_next_a_node()
{
    return m_current_A_node_p ? m_current_A_node_p->right : NULL;
}

inline ANode *FindpathStatus::get_current_a_node()
{
    return m_current_A_node_p;
}

inline Vec3 FindpathStatus::get_force_vector()
{
    return m_force_vector;
}

// proc_fp is called once each frame, by process_navigation. NULL: nobody
inline void FindpathStatus::set_process_navigation_fp(void (*proc_fp)(Entity *))
{
    m_process_navigation_fp = proc_fp;
}

inline FpFace *FindpathStatus::get_face_on_p()
{
    return m_face_on_p;
}

inline Vec4 &FindpathStatus::get_face_on_intersection()
{
    return m_face_on_intersection;
}

#endif
