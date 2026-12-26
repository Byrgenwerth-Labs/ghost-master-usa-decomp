// Light.h -- a light that moves
#ifndef LIGHT_H
#define LIGHT_H

#include "types.h"
#include "entity.h"
#include "Vector.h"

inline Vec4 &DynamicLight::get_colour()
{
    return m_colour;
}

inline void DynamicLight::set_colour(Vec4 &new_colour)
{
    m_colour = new_colour;
}

inline float DynamicLight::get_radius()
{
    return m_radius;
}

inline float DynamicLight::get_radius2()
{
    return m_radius2;
}

inline float DynamicLight::get_one_over_radius2()
{
    return m_one_over_radius2;
}

inline void DynamicLight::set_type(int type)
{
    m_type = type;
}

inline int DynamicLight::get_type()
{
    return m_type;
}

inline lbool DynamicLight::test_light_flag(ulong flg)
{
    return (m_light_flags & flg) != 0;
}

inline void DynamicLight::set_radius(float rad)
{
    m_radius = rad; m_radius2 = rad * rad; m_one_over_radius2 = 1.0f / (rad * rad);
}

inline int DynamicLight::get_floor_restriction()
{
    return m_restrict_floor;
}

inline int DynamicLight::get_room_restriction()
{
    return m_restrict_room;
}

// Restricts the light to one room. A negative floor or room means all of them
inline void DynamicLight::set_room_restriction(int floor, int room)
{
    m_restrict_floor = floor;
    m_restrict_room = room;
}

// Does the light reach this room?
inline lbool DynamicLight::allowed_in_room(int floor, int room)
{
    int res_floor = get_floor_restriction();
    int res_room = get_room_restriction();

    if (res_floor < 0) {
        return 1;
    }
    return res_floor == floor && (res_room < 0 || res_room == room);
}

#endif
