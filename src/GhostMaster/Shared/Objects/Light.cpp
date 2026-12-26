// Light.cpp -- lights that move, flicker and fade, and the data that the vector unit needs of a light

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Light.h"
#include "AppTimer.h"
#include "entity.h"
#include "Vector.h"
#include "objectmgr.h"
#include "List.h"
#include "geom3d.h"

Runtimeinfo DynamicLight::m_classDynamicLight = { "DynamicLight", &Entity::m_classEntity };

List<DynamicLight *> light_list;

/*
================
DynamicLight::get_runtime_info
================
*/
Runtimeinfo *DynamicLight::get_runtime_info() const
{
    return &m_classDynamicLight;
}

sceVu0FVECTOR ambient = { 0.0f };

/*
================
set_vu1_light_matrix

Adds light number count to a matrix of directional lights: light_dir says from where, colour in which colour
================
*/
void set_vu1_light_matrix(vu1_light_matrix_s *lm_p, long count, Vec4 &light_dir, Vec4 &colour)
{
    lm_p->type = (ulong) &char_light_strips >> 3;

    lm_p->info.sony.light_color[count][0] = colour.x;
    lm_p->info.sony.light_color[count][1] = colour.y;
    lm_p->info.sony.light_color[count][2] = colour.z;
    lm_p->info.sony.light_color[count][3] = 1.0f;

    lm_p->info.sony.local_light[0][count] = light_dir.x;
    lm_p->info.sony.local_light[1][count] = light_dir.y;
    lm_p->info.sony.local_light[2][count] = light_dir.z;
    lm_p->info.sony.local_light[3][count] = 1.0f;
}

/*
================
set_vu1_light_matrix

Adds light number count to a matrix of lights that have a place. radius2 is the square of how far it reaches
================
*/
void set_vu1_light_matrix(vu1_light_matrix_s *lm_p, long count, Vec4 &light_pos, Vec4 &light_colour, float radius2,
        float one_over_radius2)
{
    lm_p->type = (ulong) &bg_light_strips >> 3;

    lm_p->info.omni.light_colours[count].x = light_colour.x;
    lm_p->info.omni.light_colours[count].y = light_colour.y;
    lm_p->info.omni.light_colours[count].z = light_colour.z;
    lm_p->info.omni.light_colours[count].w = radius2;

    lm_p->info.omni.light_positions[count].x = light_pos.x;
    lm_p->info.omni.light_positions[count].y = light_pos.y;
    lm_p->info.omni.light_positions[count].z = light_pos.z;
    lm_p->info.omni.light_positions[count].w = one_over_radius2;
}

/*
================
set_vu1_light_matrix

The same with the radius itself
================
*/
void set_vu1_light_matrix(vu1_light_matrix_s *lm_p, long count, Vec4 &light_pos, Vec4 &light_colour, float radius)
{
    float r2 = radius * radius;

    set_vu1_light_matrix(lm_p, count, light_pos, light_colour, r2, 1.0f / r2);
}

/*
================
DynamicLight::execute

Moves the light or changes its colour, as its type says. Those of type 5 and 6 go out and remove themselves
================
*/
void DynamicLight::execute()
{
    switch (m_type) {
    case 0:                                             // steady
        set_radius(m_radius);
        break;
    case 1: {                                           // red, slowly brighter and darker
        float scale_r = cosf(m_vec1.x * geom3d::PI / 180.0f);

        sinf(m_vec1.x * geom3d::PI / 180.0f);           // nothing reads it
        m_colour.x = scale_r * 80.0f + 100.0f;
        m_colour.y = 0.0f;
        m_colour.z = 0.0f;
        m_vec1.x += app_timer.get_frames_passed();
        break;
    }
    case 2: {                                           // green, in circles around the object that it belongs to
        static float glight_scale = 0.6f;
        Entity *parent_p;                                 // our name

        m_colour.x = glight_scale * 64.0f;
        m_colour.y = glight_scale * 255.0f;
        m_colour.z = glight_scale * 64.0f;
        parent_p = (Entity *) object_mgr.get_object_ptr(m_parent_handle);
        if (parent_p) {
            Vec3 centre = parent_p->get_rendered_centre();

            centre.x += cosf(m_vec1.x * geom3d::PI / 180.0f) * 50.0f;
            centre.z += sinf(m_vec1.x * geom3d::PI / 180.0f) * 50.0f;
            m_vec1.x -= app_timer.get_frames_passed() * 4.0f;
            centre = centre - get_pos();
            move_by(centre);
        }
        break;
    }
    case 3: {                                           // red, the same way
        static float rlight_scale = 0.5f;
        Entity *parent_p;                                 // our name

        m_colour.x = rlight_scale * 200.0f;
        m_colour.y = rlight_scale * 64.0f;
        m_colour.z = rlight_scale * 64.0f;
        parent_p = (Entity *) object_mgr.get_object_ptr(m_parent_handle);
        if (parent_p) {
            Vec3 centre = parent_p->get_rendered_centre();

            centre.x += cosf(m_vec1.x * geom3d::PI / 180.0f) * 50.0f;
            centre.z += sinf(m_vec1.x * geom3d::PI / 180.0f) * 50.0f;
            m_vec1.x -= app_timer.get_frames_passed() * 4.0f;
            centre = centre - get_pos();
            move_by(centre);
        }
        break;
    }
    case 9:                                             // another colour now and then
        if (get_frandom_number(0.0f, 50.0f) < 20.0f) {
            if (get_frandom_number(0.0f, 50.0f) < 20.0f) {
                m_colour.x = m_vec2.x = get_frandom_number(0.0f, 255.0f);
                m_colour.y = m_vec2.y = get_frandom_number(0.0f, 255.0f);
                m_colour.z = m_vec2.z = get_frandom_number(0.0f, 255.0f);
            }
        }
        break;
    case 4:                                             // on and off, at random
        if (get_frandom_number(0.0f, 50.0f) < 20.0f) {
            float scale;

            if (get_frandom_number(0.0f, 50.0f) < 20.0f) {
                scale = 1.0f;
            } else {
                scale = 0.0f;
            }
            m_colour.x = m_vec2.x * scale;
            m_colour.y = m_vec2.y * scale;
            m_colour.z = m_vec2.z * scale;
        }
        set_radius(m_radius);
        break;
    case 5: {                                           // goes out within 64 frames
        float scale;

        m_vec3.x -= app_timer.get_frames_passed();
        if (m_vec3.x < 0.0f) {
            object_mgr.remove_object(this, __FILE__, 379, 0);
            return;
        }
        scale = m_vec3.x / 64.0f;
        m_colour.x = m_vec2.x * scale;
        m_colour.y = m_vec2.y * scale;
        m_colour.z = m_vec2.z * scale;
        break;
    }
    case 6: {                                           // flickers for 64 frames
        float scale;

        m_vec3.x -= app_timer.get_frames_passed();
        if (m_vec3.x < 0.0f) {
            object_mgr.remove_object(this, __FILE__, 402, 0);
            return;
        }
        scale = 0.0f;
        if (get_frandom_number(0.0f, 2.0f) < 1.0f) {
            scale = 1.0f;
        }
        m_colour.x = m_vec2.x * scale;
        m_colour.y = m_vec2.y * scale;
        m_colour.z = m_vec2.z * scale;
        break;
    }
    case 7:                                             // on
        m_colour.x = m_vec2.x;
        m_colour.y = m_vec2.y;
        m_colour.z = m_vec2.z;
        set_radius(m_radius);
        break;
    case 8:                                             // off
        m_colour.x = 0.0f;
        m_colour.y = 0.0f;
        m_colour.z = 0.0f;
        set_radius(m_radius);
        break;
    }
    set_rendered_centre_and_radius((Vec4 &) get_pos(), m_radius);
}

/*
================
DynamicLight::init

execute has the types. The light stands in the list of the level's lights, unless flags has LIGHT_NOT_IN_LIST
================
*/
void DynamicLight::init(int type, Vec4 &pos, float radius, Vec4 &colour, ulong flags)
{
    m_temp_speed = get_frandom_number(128.0f, 256.05f);
    m_type = type;
    set_collision_radius(radius);
    m_light_flags = flags & 0xFFFFFF;
    Entity::init(get_name(), pos);
    m_colour = colour;
    set_radius(radius);
    if (!(flags & LIGHT_NOT_IN_LIST)) {
        m_list_node_p = light_list.AddToTail(this);
    }
    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);
    switch (m_type) {
    case 2:
        m_vec1.set(0.0f, 0.0f, 0.0f);
        break;
    case 3:
        m_vec1.set(90.0f, 0.0f, 0.0f);
        break;
    case 4:
        m_vec1.set(0.0f, 0.0f, 0.0f);
        m_vec2 = m_colour;
        break;
    case 1:
        m_vec1.set(0.0f, 0.0f, 0.0f);
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        m_vec1.set(0.0f, 0.0f, 0.0f);
        m_vec2 = m_colour;
        m_vec3.x = 64.0f;
        break;
    }
}

/*
================
DynamicLight::DynamicLight
================
*/
DynamicLight::DynamicLight()
{
    m_list_node_p = NULL;
    m_light_flags = 0;
    m_restrict_floor = m_restrict_room = -1;
}

/*
================
DynamicLight::~DynamicLight
================
*/
DynamicLight::~DynamicLight()
{
    if (m_list_node_p) {
        m_list_node_p->Remove();
    }
}
