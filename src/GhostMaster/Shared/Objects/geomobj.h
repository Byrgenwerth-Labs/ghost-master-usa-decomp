// geomobj.h -- an object of the level's geometry that can be moved
#ifndef GEOMOBJ_H
#define GEOMOBJ_H

#include "types.h"
#include "entity.h"
#include "LevelData.h"
#include "Vector.h"

inline GeometryObject *GeomObj::get_geometry_object_p()
{
    return m_object_p;
}

inline void GeomObj::move_back_to_origin()
{
    if (m_object_p) {
        teleport(*m_object_p->get_centre_ptr());
    }
}

inline void GeomObj::set_geom_obj_flag(ulong geom_obj_flags)
{
    m_geom_flags |= geom_obj_flags;
}

inline void GeomObj::clear_geom_obj_flag(ulong geom_obj_flags)
{
    m_geom_flags &= ~geom_obj_flags;
}

inline lbool GeomObj::test_geom_obj_flag(ulong geom_obj_flags)
{
    return (m_geom_flags & geom_obj_flags) != 0;
}

inline void GeomObj::set_velocity(float new_velocity)
{
    m_velocity = new_velocity;
}

inline float GeomObj::get_velocity()
{
    return m_velocity;
}

#endif
