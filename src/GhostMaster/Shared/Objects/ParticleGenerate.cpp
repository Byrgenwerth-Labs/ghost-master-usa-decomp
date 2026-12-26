// ParticleGenerate.cpp -- where a new particle begins and where it flies to: the shapes of the emitters

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "geom3d.h"

/*
================
ParticleSystem::make_ev_normal_velocity

Along the emitter's direction, turned round the y axis by up to var_angle degrees
================
*/
void ParticleSystem::make_ev_normal_velocity(Particle_s *particle_p)
{
    Vec4 dir = emitter.dir;
    Vec4 rot_dir;
    float var_theta;
    float sin_theta;
    float cos_theta;

    var_theta = get_frandom_number(-emitter.var_angle, emitter.var_angle) * geom3d::PI / 180.0f;
    get_frandom_number(-emitter.var_angle, emitter.var_angle);      // a second angle, which nobody reads in the release
    sin_theta = sinf(var_theta);
    cos_theta = cosf(var_theta);

    rot_dir.x = dir.x * cos_theta - dir.z * sin_theta;
    rot_dir.z = dir.z * cos_theta + dir.x * sin_theta;
    rot_dir.y = dir.y;

    particle_p->velocity = rot_dir * set_var_param_plusminus(emitter.mean_speed, emitter.var_speed);
}

/*
================
ParticleSystem::make_elevated_velocity

Along xz_dir, turned round the y axis by the emitter's twist and raised by its elevation (both in radians), each up to var_angle degrees more or less
================
*/
void ParticleSystem::make_elevated_velocity(Particle_s *particle_p, const Vec4 &xz_dir)
{
    Vec4 rot_xz_dir;
    float sin_theta;
    float cos_theta;
    float sin_phi;
    float cos_phi;
    float var_theta;
    float var_phi;

    var_theta = get_frandom_number(-emitter.var_angle, emitter.var_angle) * geom3d::PI / 180.0f;
    var_phi = get_frandom_number(-emitter.var_angle, emitter.var_angle) * geom3d::PI / 180.0f;

    sin_theta = sinf(emitter.twist + var_theta);
    cos_theta = cosf(emitter.twist + var_theta);
    sin_phi = sinf(emitter.elevation + var_phi);
    cos_phi = cosf(emitter.elevation + var_phi);

    rot_xz_dir.x = (xz_dir.x * cos_theta - xz_dir.z * sin_theta) * cos_phi;
    rot_xz_dir.y = sin_phi;
    rot_xz_dir.z = (xz_dir.z * cos_theta + xz_dir.x * sin_theta) * cos_phi;

    particle_p->velocity = rot_xz_dir * set_var_param_plusminus(emitter.mean_speed, emitter.var_speed);
}

/*
================
ParticleSystem::point_emitter
================
*/
void ParticleSystem::point_emitter(Particle_s *particle_p)
{
    particle_p->position = geom3d::origin;

    make_ev_normal_velocity(particle_p);
}

/*
================
ParticleSystem::circle_emitter

On the circle, near it, or anywhere inside it
================
*/
void ParticleSystem::circle_emitter(Particle_s *particle_p)
{
    float radius;
    float theta;
    Vec4 pos;
    Vec4 xz_dir;
    float radius2;
    float t;

    theta = get_frandom_number(0.0f, geom3d::TWICE_PI);

    switch (emitter.boundary) {
    case in_boundary:
        radius = emitter.radius;
        radius2 = radius * radius;
        do {
            pos.x = get_frandom_number(-radius, radius);
            pos.y = 0.0f;
            pos.z = get_frandom_number(-radius, radius);
        } while ((t = pos.dot3(pos)) > radius2);

        particle_p->position = pos;
        particle_p->radial_gen_pos = t / radius2;
        break;

    case on_boundary:
        radius = emitter.radius;
        particle_p->position.x = radius * cosf(theta);
        particle_p->position.z = radius * sinf(theta);
        particle_p->position.y = 0.0f;
        break;

    case on_fuzzy_boundary:
        radius = set_var_param_plusminus(emitter.radius, emitter.boundary_width);
        particle_p->position.x = radius * cosf(theta);
        particle_p->position.z = radius * sinf(theta);
        particle_p->position.y = 0.0f;
        break;
    }

    switch (emitter.velocity_type) {
    case ev_normal:
        make_ev_normal_velocity(particle_p);
        break;

    case ev_elevated:
        // away from the middle
        xz_dir = particle_p->position;
        xz_dir.y = 0.0f;
        xz_dir.normalize();
        make_elevated_velocity(particle_p, xz_dir);
        break;
    }
}

/*
================
ParticleSystem::line_emitter

On a line along the x axis, with the emitter's radius to both sides
================
*/
void ParticleSystem::line_emitter(Particle_s *particle_p)
{
    Vec4 xz_dir(0.0f, 0.0f, 1.0f);

    particle_p->position = geom3d::origin;
    particle_p->radial_gen_pos = get_frandom_number(0.0f, 1.0f);
    particle_p->position.x += emitter.radius - particle_p->radial_gen_pos * emitter.radius * 2.0f;

    switch (emitter.velocity_type) {
    case ev_normal:
        make_ev_normal_velocity(particle_p);
        break;

    case ev_elevated:
        make_elevated_velocity(particle_p, xz_dir);
        break;
    }
}

/*
================
ParticleSystem::rectangle_emitter

In a rectangle on the ground, as wide as the emitter's radius says to both sides, and always 200 deep
================
*/
void ParticleSystem::rectangle_emitter(Particle_s *particle_p)
{
    Vec4 xz_dir(0.0f, 0.0f, 1.0f);

    emitter.radius2 = 100.0f;

    particle_p->position.y = 0.0f;
    particle_p->position.x = emitter.radius * get_frandom_number(-1.0f, 1.0f);
    particle_p->position.z = emitter.radius2 * get_frandom_number(-1.0f, 1.0f);

    switch (emitter.velocity_type) {
    case ev_normal:
        make_ev_normal_velocity(particle_p);
        break;

    case ev_elevated:
        make_elevated_velocity(particle_p, xz_dir);
        break;
    }
}

/*
================
ParticleSystem::sphere_emitter

On the sphere, near it, or inside it, and away from the middle. With bit 0 of the emitter's flags only in its upper half
================
*/
void ParticleSystem::sphere_emitter(Particle_s *particle_p)
{
    float radius;
    float t;
    Vec4 p;

    switch (emitter.boundary) {
    case on_boundary:
        radius = emitter.radius;
        break;

    case on_fuzzy_boundary:
        radius = set_var_param_plusminus(emitter.radius, emitter.boundary_width);
        break;

    case in_boundary:
        radius = sinf(get_frandom_number(0.0f, geom3d::HALF_PI));
        radius *= emitter.radius;
        break;
    }

    // a random place on a sphere of radius 1: each height is as likely as the others
    p.z = get_frandom_number(-1.0f, 1.0f);
    t = get_frandom_number(0.0f, geom3d::TWICE_PI);
    const float w = sqrtf(1.0f - p.z * p.z);            // our name
    p.x = w * cosf(t);
    p.y = w * sinf(t);
    p.w = 1.0f;

    if (emitter.flags & 1) {
        p.y = ABS(p.y);
    }

    particle_p->position = radius * p;
    particle_p->velocity = set_var_param_plusminus(emitter.mean_speed, emitter.var_speed) * p;
}
