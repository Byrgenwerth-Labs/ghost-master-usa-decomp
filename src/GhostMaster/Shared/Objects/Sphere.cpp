// Sphere.cpp -- a sphere, or the upper half of one, drawn as a line that runs round it in rings

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Sphere.h"
#include "geom3d.h"

Vec4 *static_sphere_verts_p = NULL;
Runtimeinfo Sphere::m_classSphere = { "Sphere", &GFXSystem::m_classGFXSystem };

/*
================
Sphere::get_runtime_info
================
*/
Runtimeinfo *Sphere::get_runtime_info() const
{
    return &m_classSphere;
}

/*
================
gfx_init

Takes the memory for the corners of a sphere of 20 times 20. Nothing in the game reads it
================
*/
lbool gfx_init()
{
    static_sphere_verts_p = (Vec4 *) dbg_malloc(0, 20 * 20 * sizeof(Vec4), 65, __FILE__, NULL);

    return 0;
}

/*
================
init_sphere
================
*/
void init_sphere(Vec3 &pos)
{
    Sphere *sphere_p;

    sphere_p = new Sphere;
    sphere_p->set_name("Sphere");
    object_mgr.add_object(sphere_p);
    sphere_p->init(pos);
}

/*
================
Sphere::Sphere
================
*/
Sphere::Sphere()
{
    m_start_radius = 100.0f;
    m_end_radius = 100.0f;
    m_delta_radius = 0.0f;

    m_num_segments = 10;
    m_num_slices = 10;

    m_verts_p = NULL;

    m_is_hemisphere = 0;
}

/*
================
Sphere::init

BUG: the corners are counted as segments * segments, but there are as many rings as slices
================
*/
void Sphere::init(Vec3 &pos)
{
    Entity::init("Sphere", pos);

    m_radius = m_start_radius;

    m_num_verts = m_num_segments * m_num_segments;
    if (!m_is_hemisphere) {
        m_num_verts *= 2;
    }

    m_verts_p = (Vec4 *) dbg_malloc(0, m_num_verts * sizeof(Vec4), 132, __FILE__, NULL);

    create_verts();
}

/*
================
Sphere::create_verts

Works out the corners ring by ring. All spheres turn a little further with each call
================
*/
void Sphere::create_verts()
{
    static float rot = 0.0f;
    float theta;
    float delta_theta;
    float phi;
    float delta_phi;
    float seg_radius;
    Vec4 v;
    Vec4 *vertex_p;
    int num_slices;

    delta_theta = 360.0f / m_num_segments * geom3d::PI / 180.0f;

    if (!m_is_hemisphere) {
        delta_phi = 180.0f / m_num_slices * geom3d::PI / 180.0f;
    } else {
        delta_phi = 90.0f / m_num_slices * geom3d::PI / 180.0f;
    }

    vertex_p = m_verts_p;
    seg_radius = m_radius;
    phi = 0.0f;

    num_slices = m_num_slices;
    if (!m_is_hemisphere) {
        num_slices *= 2;
    }

    for (int j = 0; j < num_slices; j++) {
        theta = rot * geom3d::PI / 180.0f;

        for (int i = 0; i < m_num_segments; i++) {
            v.x = cosf(phi) * cosf(theta);
            v.y = sinf(phi);
            v.z = cosf(phi) * sinf(theta);

            vertex_p->x = seg_radius * v.x;
            vertex_p->y = seg_radius * v.y;
            vertex_p->z = seg_radius * v.z;
            vertex_p++;

            theta += delta_theta;
        }

        phi += delta_phi;
    }

    rot += 0.1;
}

/*
================
Sphere::maintain

Draws the line from corner to corner
================
*/
lbool Sphere::maintain()
{
    create_verts();

    Vec4 centre = get_pos();
    Vec4 p1;
    Vec4 p2;
    int i;

    for (i = 0; i < m_num_verts - 1; i++) {
        p1 = centre + m_verts_p[i];
        p2 = centre + m_verts_p[i + 1];
        draw_world_space_line(p1, p2, 0xFF00, 0xFF00);
    }

    return 1;
}

/*
================
Sphere::is_finished
================
*/
lbool Sphere::is_finished()
{
    return 0;
}
