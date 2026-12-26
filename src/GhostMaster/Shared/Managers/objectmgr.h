// objectmgr.h -- takes objects into the game and out of it
#ifndef OBJECTMGR_H
#define OBJECTMGR_H

#include "types.h"

inline void ObjectMgr::set_paused(int paused)
{
    m_paused = paused;
}

inline lbool ObjectMgr::get_paused()
{
    return m_paused;
}

inline void ObjectMgr::remove_object(Object *obj_p, const char *file_str_p, ulong line_number, ulong game_loops)
{
    remove_object(obj_p->m_handle, file_str_p, line_number, game_loops);
}

#endif
