// particle_actions.cpp -- what a particle system can do with its particles: forces, walls, colours. It follows David McAllister's Particle System API,
// and was written with that library in mind, from memory

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "AppTimer.h"
#include "fncurve.h"
#include "BaseTextureMgr.h"
#include "ParticleSystem.h"
#include "geom3d.h"

char *PActionStr[18] = {
    "Avoid", "Appearance", "Bounce", "Damping", "Wind", "Explosion", "Follow", "Gravitate", "Jet",
    "Match Velocity", "Orbit Line", "Orbit Point", "Random Acceleration", "Restore", "Speed Limit",
    "Target Velocity", "Vortex", "Turbulence"
};
static Vec3 vHalf(0.5f, 0.5f, 0.5f);

/*
================
fsqr
================
*/
static inline float fsqr(float f)                       // our name
{
    return f * f;
}

/*
================
rand_vec

x, y and z from 0 to 1
================
*/
static inline Vec3 rand_vec()                           // our name
{
    return Vec3((float) rand() / RAND_MAX, (float) rand() / RAND_MAX, (float) rand() / RAND_MAX);
}

/*
================
nrand

A random number with a normal distribution round 0. sigma is about its standard deviation.
It takes one with an exponential distribution, and throws away as many of those as are too many
================
*/
static inline float nrand(float sigma)                  // our name
{
    float y;

    if (sigma == 0.0f) {
        return 0.0f;
    }

    do {
        y = -logf((float) rand() / RAND_MAX);
    } while ((float) rand() / RAND_MAX > expf(-fsqr(y - 1.0f) * 0.5f));

    if (rand() & 1) {
        return y * sigma * 1.25391853f;                 // 1 / 0.7975
    } else {
        return -y * sigma * 1.25391853f;
    }
}

/*
================
PAAvoid_t::Execute

Steers a particle round position before it gets there: a way out is added to its direction, the more of it the nearer it is. Its speed stays
================
*/
void PAAvoid_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    float magdt = magnitude * dt;
    Particle_s &m = *particle_p;                        // our name

    switch (position.type) {
    case PDPlane: {
        if (look_ahead < 1.0e16f) {
            float dist = m.position.dot(position.p2) + position.radius1;

            if (dist < look_ahead) {
                float vm = m.velocity.length();         // our name
                Vec3 Vn = m.velocity / vm;
                Vec3 tmp = position.p2 * (magdt / (dist * dist + epsilon)) + Vn;

                m.velocity = tmp * (vm / tmp.length());
            }
        } else {
            float dist = m.position.dot(position.p2) + position.radius1;
            float vm = m.velocity.length();             // our name
            Vec3 Vn = m.velocity / vm;
            Vec3 tmp = position.p2 * (magdt / (dist * dist + epsilon)) + Vn;

            m.velocity = tmp * (vm / tmp.length());
        }
        break;
    }

    case PDRectangle: {
        Vec3 &u = position.u;                           // our name
        Vec3 &v = position.v;                           // our name
        Vec3 un = u / position.radius1Sqr;
        Vec3 vn = v / position.radius2Sqr;

        // as in PABounce_t::Execute()
        float wx = u.y * v.z - u.z * v.y;
        float wy = u.z * v.x - u.x * v.z;
        float wz = u.x * v.y - u.y * v.x;
        float det = 1.0f / (wz * u.x * v.y - wz * u.y * v.x - u.z * wx * v.y    // our name
                - u.x * v.z * wy + v.z * wx * u.y + u.z * v.x * wy);

        Vec3 s1(v.y * wz - v.z * wy, v.z * wx - v.x * wz, v.x * wy - v.y * wx);
        s1 *= det;
        Vec3 s2(u.y * wz - u.z * wy, u.z * wx - u.x * wz, u.x * wy - u.y * wx);
        s2 *= -det;

        // does it come through the plane within look_ahead frames?
        Vec3 pnext = m.position + m.velocity * dt * look_ahead;
        float distold = m.position.dot(position.p2) + position.radius1;
        float distnew = pnext.dot(position.p2) + position.radius1;

        if (distold * distnew >= 0.0f) {
            break;
        }

        float nv = position.p2.dot(m.velocity);         // our name
        float t = -distold / nv;                        // our name
        Vec3 phit = m.position + m.velocity * t;
        Vec3 offset = phit - position.p1;
        float upos = offset.dot(s1);                    // our name
        float vpos = offset.dot(s2);                    // our name

        if (upos < 0.0f || vpos < 0.0f || upos > 1.0f || vpos > 1.0f) {
            break;
        }

        // from the point to each of the four edges. BUG: un * offset multiplies x, y and z each for itself. It should be the dot product.
        // And the last edge goes by un, too, where it should be vn
        Vec3 uofs = un * (un * offset) - offset;
        float udistSqr = uofs.length2();                // our name
        Vec3 vofs = vn * (vn * offset) - offset;
        float vdistSqr = vofs.length2();                // our name
        Vec3 foffset = u + v - offset;
        Vec3 fofs = un * (un * foffset) - foffset;
        float fdistSqr = fofs.length2();                // our name
        Vec3 gofs = un * (un * foffset) - foffset;
        float gdistSqr = gofs.length2();                // our name

        // S leads to the nearest edge
        Vec3 S;

        if (udistSqr <= vdistSqr && udistSqr <= fdistSqr && udistSqr <= gdistSqr) {
            S = uofs;
        } else if (vdistSqr <= fdistSqr && vdistSqr <= gdistSqr) {
            S = vofs;
        } else if (fdistSqr <= gdistSqr) {
            S = fofs;
        } else {
            S = gofs;
        }
        S.normalize();

        float vm = m.velocity.length();                 // our name
        Vec3 Vn = m.velocity / vm;
        Vec3 tmp = S * (magdt / (t * t + epsilon)) + Vn;

        m.velocity = tmp * (vm / tmp.length());
        break;
    }

    case PDTriangle: {
        Vec3 &u = position.u;
        Vec3 &v = position.v;
        Vec3 un = u / position.radius1Sqr;
        Vec3 vn = v / position.radius2Sqr;

        // the third side
        Vec3 f = v - u;
        Vec3 fn = f;
        fn.normalize();

        // as in PABounce_t::Execute()
        float wx = u.y * v.z - u.z * v.y;
        float wy = u.z * v.x - u.x * v.z;
        float wz = u.x * v.y - u.y * v.x;
        float det = 1.0f / (wz * u.x * v.y - wz * u.y * v.x - u.z * wx * v.y    // our name
                - u.x * v.z * wy + v.z * wx * u.y + u.z * v.x * wy);

        Vec3 s1(v.y * wz - v.z * wy, v.z * wx - v.x * wz, v.x * wy - v.y * wx);
        s1 *= det;
        Vec3 s2(u.y * wz - u.z * wy, u.z * wx - u.x * wz, u.x * wy - u.y * wx);
        s2 *= -det;

        // does it come through the plane within look_ahead frames?
        Vec3 pnext = m.position + m.velocity * dt * look_ahead;
        float distold = m.position.dot(position.p2) + position.radius1;
        float distnew = pnext.dot(position.p2) + position.radius1;

        if (distold * distnew >= 0.0f) {
            break;
        }

        float nv = position.p2.dot(m.velocity);         // our name
        float t = -distold / nv;                        // our name
        Vec3 phit = m.position + m.velocity * t;
        Vec3 offset = phit - position.p1;
        float upos = offset.dot(s1);                    // our name
        float vpos = offset.dot(s2);                    // our name

        if (upos < 0.0f || vpos < 0.0f || upos + vpos > 1.0f) {
            break;
        }

        Vec3 uofs = un * (un * offset) - offset;        // BUG: as above
        float udistSqr = uofs.length2();                // our name
        Vec3 vofs = vn * (vn * offset) - offset;
        float vdistSqr = vofs.length2();                // our name
        Vec3 foffset = offset - u;
        Vec3 fofs = fn * (fn * foffset) - foffset;
        float fdistSqr = fofs.length2();                // our name
        Vec3 S;

        if (udistSqr <= vdistSqr && udistSqr <= fdistSqr) {
            S = uofs;
        } else if (vdistSqr <= fdistSqr) {
            S = vofs;
        } else {
            S = fofs;
        }
        S.normalize();

        float vm = m.velocity.length();                 // our name
        Vec3 Vn = m.velocity / vm;
        Vec3 tmp = S * (magdt / (t * t + epsilon)) + Vn;

        m.velocity = tmp * (vm / tmp.length());
        break;
    }

    case PDDisc: {
        float r1Sqr = fsqr(position.radius1);           // our name
        float r2Sqr = fsqr(position.radius2);           // our name

        // does it come through the plane within look_ahead frames?
        Vec3 pnext = m.position + m.velocity * dt * look_ahead;
        float distold = m.position.dot(position.p2) + position.radius1Sqr;
        float distnew = pnext.dot(position.p2) + position.radius1Sqr;

        if (distold * distnew >= 0.0f) {
            break;
        }

        float nv = position.p2.dot(m.velocity);         // our name
        float t = -distold / nv;                        // our name
        Vec3 phit = m.position + m.velocity * t;
        Vec3 offset = phit - position.p1;
        float rad = offset.length2();                   // our name

        if (rad > r1Sqr || rad < r2Sqr) {
            break;
        }

        // away from the middle
        Vec3 S = offset;
        S.normalize();

        float vm = m.velocity.length();                 // our name
        Vec3 Vn = m.velocity / vm;
        Vec3 tmp = S * (magdt / (t * t + epsilon)) + Vn;

        m.velocity = tmp * (vm / tmp.length());
        break;
    }

    case PDSphere: {
        float rSqr = position.radius1 * position.radius1;

        // where does the line that it flies along meet the sphere?
        float vm = m.velocity.length();                 // our name
        Vec3 Vn = m.velocity / vm;
        Vec3 L = position.p1 - m.position;
        float v = L.dot(Vn);
        float disc = rSqr - L.length2() + v * v;

        if (disc < 0.0f) {
            break;
        }

        float t = v - sqrtf(disc);

        if (t < 0.0f || t > vm * look_ahead) {
            break;
        }

        // upright on the direction of flight, and away from the middle
        Vec3 C = Vn.cross(L);
        C.normalize();
        Vec3 S = Vn.cross(C);
        Vec3 tmp = S * (magdt / (t * t + epsilon)) + Vn;

        m.velocity = tmp * (vm / tmp.length());
        break;
    }
    }
}

/*
================
PABounce_t::Execute

Throws a particle back that would come through the surface of position within this frame
================
*/
void PABounce_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Particle_s &m = *particle_p;                        // our name

    switch (position.type) {
    case PDTriangle: {
        // the inverse of the matrix that u, v and their cross product w make: s1 and s2 give a point's place along u and v
        Vec3 &u = position.u;                           // our name
        Vec3 &v = position.v;                           // our name
        float wx = u.y * v.z - u.z * v.y;
        float wy = u.z * v.x - u.x * v.z;
        float wz = u.x * v.y - u.y * v.x;
        float det = 1.0f / (wz * u.x * v.y - wz * u.y * v.x - u.z * wx * v.y    // our name
                - u.x * v.z * wy + v.z * wx * u.y + u.z * v.x * wy);

        Vec3 s1(v.y * wz - v.z * wy, v.z * wx - v.x * wz, v.x * wy - v.y * wx);
        s1 *= det;
        Vec3 s2(u.y * wz - u.z * wy, u.z * wx - u.x * wz, u.x * wy - u.y * wx);
        s2 *= -det;

        // where it is after this frame. It comes through only if the two distances have different signs
        Vec3 pnext = m.position + m.velocity * dt;
        float distold = m.position.dot(position.p2) + position.radius1;
        float distnew = pnext.dot(position.p2) + position.radius1;

        if (distold * distnew >= 0.0f) {
            break;
        }

        // the point where it hits the plane
        float nv = position.p2.dot(m.velocity);         // our name
        float t = -distold / nv;                        // our name
        Vec3 phit = m.position + m.velocity * t;
        Vec3 offset = phit - position.p1;
        float upos = offset.dot(s1);                    // our name
        float vpos = offset.dot(s2);                    // our name

        // beside the triangle?
        if (upos < 0.0f || vpos < 0.0f || upos + vpos > 1.0f) {
            break;
        }

        // the parts of the velocity upright on the plane and along it. A slow one isn't slowed down by the friction
        Vec3 vn = position.p2 * nv;
        Vec3 vt = m.velocity - vn;

        if (vt.length2() <= cutoffSqr) {
            m.velocity = vt - vn * resilience;
        } else {
            m.velocity = vt * oneMinusFriction - vn * resilience;
        }
        break;
    }

    case PDDisc: {
        float r1Sqr = fsqr(position.radius1);           // our name
        float r2Sqr = fsqr(position.radius2);           // our name

        // where it is after this frame. It comes through only if the two distances have different signs
        Vec3 pnext = m.position + m.velocity * dt;
        float distold = m.position.dot(position.p2) + position.radius1Sqr;
        float distnew = pnext.dot(position.p2) + position.radius1Sqr;

        if (distold * distnew >= 0.0f) {
            break;
        }

        // the point where it hits the plane
        float nv = position.p2.dot(m.velocity);         // our name
        float t = -distold / nv;                        // our name
        Vec3 phit = m.position + m.velocity * t;
        Vec3 offset = phit - position.p1;
        float rad = offset.length2();                   // our name

        // beside the disc, or through the hole in its middle?
        if (rad > r1Sqr || rad < r2Sqr) {
            break;
        }

        // the parts of the velocity upright on the plane and along it. A slow one isn't slowed down by the friction
        Vec3 vn = position.p2 * nv;
        Vec3 vt = m.velocity - vn;

        if (vt.length2() <= cutoffSqr) {
            m.velocity = vt - vn * resilience;
        } else {
            m.velocity = vt * oneMinusFriction - vn * resilience;
        }
        break;
    }

    case PDPlane: {
        // where it is after this frame. It comes through only if the two distances have different signs
        Vec3 pnext = m.position + m.velocity * dt;
        float distold = m.position.dot(position.p2) + position.radius1;
        float distnew = pnext.dot(position.p2) + position.radius1;

        if (distold * distnew >= 0.0f) {
            break;
        }

        float nmag = m.velocity.dot(position.p2);       // our name
        Vec3 vn = position.p2 * nmag;
        Vec3 vt = m.velocity - vn;

        if (vt.length2() <= cutoffSqr) {
            m.velocity = vt - vn * resilience;
        } else {
            m.velocity = vt * oneMinusFriction - vn * resilience;
        }
        break;
    }

    case PDRectangle: {
        // the inverse of the matrix that u, v and their cross product w make: s1 and s2 give a point's place along u and v
        Vec3 &u = position.u;                           // our name
        Vec3 &v = position.v;                           // our name
        float wx = u.y * v.z - u.z * v.y;
        float wy = u.z * v.x - u.x * v.z;
        float wz = u.x * v.y - u.y * v.x;
        float det = 1.0f / (wz * u.x * v.y - wz * u.y * v.x - u.z * wx * v.y    // our name
                - u.x * v.z * wy + v.z * wx * u.y + u.z * v.x * wy);

        Vec3 s1(v.y * wz - v.z * wy, v.z * wx - v.x * wz, v.x * wy - v.y * wx);
        s1 *= det;
        Vec3 s2(u.y * wz - u.z * wy, u.z * wx - u.x * wz, u.x * wy - u.y * wx);
        s2 *= -det;

        // where it is after this frame. It comes through only if the two distances have different signs
        Vec3 pnext = m.position + m.velocity * dt;
        float distold = m.position.dot(position.p2) + position.radius1;
        float distnew = pnext.dot(position.p2) + position.radius1;

        if (distold * distnew >= 0.0f) {
            break;
        }

        // the point where it hits the plane
        float t = -distold / position.p2.dot(m.velocity);    // our name
        Vec3 phit = m.position + m.velocity * t;
        Vec3 offset = phit - position.p1;
        float upos = offset.dot(s1);                    // our name
        float vpos = offset.dot(s2);                    // our name

        // beside the rectangle?
        if (upos < 0.0f || upos > 1.0f || vpos < 0.0f || vpos > 1.0f) {
            break;
        }

        float nmag = m.velocity.dot(position.p2);       // our name
        Vec3 vn = position.p2 * nmag;
        Vec3 vt = m.velocity - vn;

        if (vt.length2() <= cutoffSqr) {
            m.velocity = vt - vn * resilience;
        } else {
            m.velocity = vt * oneMinusFriction - vn * resilience;
        }
        break;
    }

    case PDSphere: {
        Vec3 pnext = m.position + m.velocity * dt;

        if (position.Within(pnext)) {
            bool pinside = position.Within(m.position);

            // the direction away from the middle, taken where the particle is and not where it hits
            Vec3 n = m.position - position.p1;
            n.normalize();

            float nmag = m.velocity.dot(n);             // our name
            Vec3 vn = n * nmag;
            Vec3 vt = m.velocity - vn;

            if (pinside) {
                // it was inside before: turn it round only if it flies further in, so that it comes out
                if (nmag < 0.0f) {
                    m.velocity = vt - vn;
                }
            } else {
                if (vt.length2() <= cutoffSqr) {
                    m.velocity = vt - vn * resilience;
                } else {
                    m.velocity = vt * oneMinusFriction - vn * resilience;
                }
            }
        }
        break;
    }
    }
}

/*
================
PADamping_t::Execute

Slows a particle down, by a factor for each axis, while its speed is between two limits
================
*/
void PADamping_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Vec3 one(1.0f, 1.0f, 1.0f);
    Vec3 scale = one - ((one - damping) * dt);
    float v2 = particle_p->velocity.length2();          // our name

    if (v2 >= vlowSqr && v2 <= vhighSqr) {
        particle_p->velocity.x *= scale.x;
        particle_p->velocity.y *= scale.y;
        particle_p->velocity.z *= scale.z;
    }
}

/*
================
PAWind_t::Execute

Brings the velocity of a particle nearer to that of the wind
================
*/
void PAWind_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Vec3 accel;

    accel = (wind - particle_p->velocity) * strength;
    particle_p->velocity += accel * dt;
}

/*
================
PAExplosion_t::Execute

Pushes a particle away from the centre. The push is strongest where the blast has got to by now, and falls off before and behind it
as the normal distribution does
================
*/
void PAExplosion_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Particle_s &m = *particle_p;                        // our name
    float radius = velocity * age;
    float magdt = magnitude * dt;
    float oneOverSigma = 1.0f / stdev;
    float inexp = -0.5f * fsqr(oneOverSigma);
    float outexp = 0.39894228f * oneOverSigma;          // 1 / sqrt(2 * pi)

    Vec3 dir = m.position - center;
    float rSqr = dir.length2();                         // our name
    float r = sqrtf(rSqr);                              // our name
    float expval = exp(fsqr(radius - r) * inexp) * outexp;    // our name

    m.velocity += dir * (expval * magdt / (r * (rSqr + epsilon)));

    age += dt;
}

/*
================
PAFollow_t::Execute

Empty. In McAllister's library the particles act on one another here
================
*/
void PAFollow_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
}

/*
================
PAGravitate_t::Execute

Empty. In McAllister's library the particles act on one another here
================
*/
void PAGravitate_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
}

/*
================
PAJet_t::Execute

A push out of the domain acc, the weaker the further away from the centre the particle is
================
*/
void PAJet_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Particle_s &m = *particle_p;                        // our name
    float magdt = magnitude * dt;
    float max_radiusSqr = max_radius * max_radius;

    if (max_radiusSqr < 1.0e16f) {
        Vec3 dir = m.position - center;
        float rSqr = dir.length2();                     // our name

        if (rSqr < max_radiusSqr) {
            Vec3 accel;

            acc.Generate(accel);
            m.velocity += accel * (magdt / (rSqr + epsilon));
        }
    } else {
        Vec3 dir = m.position - center;
        float rSqr = dir.length2();                     // our name
        Vec3 accel;

        acc.Generate(accel);
        m.velocity += accel * (magdt / (rSqr + epsilon));
    }
}

/*
================
PAMatchVelocity_t::Execute

Empty. In McAllister's library the particles act on one another here
================
*/
void PAMatchVelocity_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
}

/*
================
PAOrbitLine_t::Execute

Pulls a particle towards a line through p in the direction of axis
================
*/
void PAOrbitLine_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Particle_s &m = *particle_p;                        // our name
    float magdt = magnitude * dt;
    float max_radiusSqr = max_radius * max_radius;

    if (max_radiusSqr < 1.0e16f) {
        Vec3 f = m.position - p;
        Vec3 w = axis * (f * axis);                     // BUG: f * axis multiplies x, y and z each for itself. It should be the dot product
        Vec3 into = w - f;
        float rSqr = into.length2();                    // our name

        if (rSqr < max_radiusSqr) {
            m.velocity += into * (magdt / (sqrtf(rSqr) + (rSqr + epsilon)));
        }
    } else {
        Vec3 f = m.position - p;
        Vec3 w = axis * (f * axis);                     // BUG: as above
        Vec3 into = w - f;
        float rSqr = into.length2();                    // our name

        m.velocity += into * (magdt / (sqrtf(rSqr) + (rSqr + epsilon)));
    }
}

/*
================
PAOrbitPoint_t::Execute

Pulls a particle towards a point
================
*/
void PAOrbitPoint_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Particle_s &m = *particle_p;                        // our name
    float magdt = magnitude * dt;
    float max_radiusSqr = max_radius * max_radius;

    if (max_radiusSqr < 1.0e16f) {
        Vec3 dir = (center + psys_p->get_pos()) - m.position;
        float rSqr = dir.length2();                     // our name

        if (rSqr < max_radiusSqr) {
            m.velocity += dir * (magdt / (sqrtf(rSqr) + (rSqr + epsilon)));
        }
    } else {
        // BUG: here the centre is one of the world, above it is one of the system
        Vec3 dir = center - m.position;
        float rSqr = dir.length2();                     // our name

        m.velocity += dir * (magdt / (sqrtf(rSqr) + (rSqr + epsilon)));
    }
}

/*
================
PARandomAccel_t::Execute

A push out of the domain gen_acc
================
*/
void PARandomAccel_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Vec3 acceleration;

    gen_acc.Generate(acceleration);
    particle_p->velocity += acceleration * dt;
}

/*
================
PARestore_t::Execute

Empty. In McAllister's library it brings a particle back to its first place
================
*/
void PARestore_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
}

/*
================
PASpeedLimit_t::Execute

Keeps the speed of a particle between two limits. One that stands still has no direction, and stays
================
*/
void PASpeedLimit_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    float min_sqr = min_speed * min_speed;
    float max_sqr = max_speed * max_speed;
    float sSqr = particle_p->velocity.length2();        // our name

    if (sSqr < min_sqr && sSqr != 0.0f) {
        float speed = sqrtf(sSqr);                      // our name

        particle_p->velocity *= min_speed / speed;
    } else if (sSqr > max_sqr) {
        float speed = sqrtf(sSqr);                      // our name

        particle_p->velocity *= max_speed / speed;
    }
}

/*
================
PATargetVelocity_t::Execute

Brings the velocity of a particle nearer to the one that is asked for
================
*/
void PATargetVelocity_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    float scaleDT = scale * dt;                         // our name

    particle_p->velocity += (velocity - particle_p->velocity) * scaleDT;
}

/*
================
PAVortex_t::Execute

Turns a particle round an axis through the centre, the faster the nearer it is
================
*/
void PAVortex_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    Particle_s &m = *particle_p;                        // our name
    float magdt = magnitude * dt;
    float max_radiusSqr = max_radius * max_radius;

    if (max_radiusSqr < 1.0e16f) {
        Vec3 offset = m.position - center;
        float rSqr = offset.length2();                  // our name

        if (rSqr > max_radiusSqr) {
            return;
        } else {
            float r = sqrtf(rSqr);                      // our name
            Vec3 offnorm = offset / r;
            Vec3 w = axis * offnorm.dot(axis);
            Vec3 u = offnorm - w;
            Vec3 v = axis.cross(u);

            float theta = magdt / (rSqr + epsilon);
            float s = sinf(theta);
            float c = cosf(theta);

            offset = (u * c + v * s + w) * r;
            m.position = offset + center;
        }
    } else {
        Vec3 offset = m.position - center;
        float rSqr = offset.length2();                  // our name
        float r = sqrtf(rSqr);                          // our name
        Vec3 offnorm = offset / r;
        Vec3 w = axis * offnorm.dot(axis);
        Vec3 u = offnorm - w;
        Vec3 v = axis.cross(u);

        float theta = magdt / (rSqr + epsilon);
        float s = sinf(theta);
        float c = cosf(theta);

        offset = (u * c + v * s + w) * r;
        m.position = offset + center;
    }
}

/*
================
PATurbulence_t::Execute

Gives a particle a push that depends on where it is: three noises, one for each axis, each at two scales. With scale.w they change with the time
================
*/
void PATurbulence_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    float time;

    Vec4 p1 = particle_p->position;
    Vec4 p2 = particle_p->position + Vec4(13513.0f, -12345.0f, 1239.0f);
    Vec4 p3 = particle_p->position + Vec4(393149.0f, 1124124.0f, -14189.0f);

    p1 *= scale.x;
    p2 *= scale.y;
    p3 *= scale.z;

    if (scale.w != 0.0f) {
        time = app_timer.get_total_time();
        time *= scale.w;
        p1.z += time;
        p2.z += time;
        p3.z += time;
    }

    Vec4 v;
    Vec4 p1x2 = 2.0f * p1;
    Vec4 p2x2 = 2.0f * p2;
    Vec4 p3x2 = 2.0f * p3;

    if (scale.x != 0.0f) {
        v.x = noise_mgr.noise3(p1) + noise_mgr.noise3(p1x2) * 0.5f;
    } else {
        v.x = 0.0f;
    }

    if (scale.y != 0.0f) {
        v.y = noise_mgr.noise3(p2) + noise_mgr.noise3(p2x2) * 0.5f;
    } else {
        v.y = 0.0f;
    }

    if (scale.z != 0.0f) {
        v.z = noise_mgr.noise3(p3) + noise_mgr.noise3(p3x2) * 0.5f;
    } else {
        v.z = 0.0f;
    }

    v *= strength;
    particle_p->velocity += v * dt;
}

/*
================
pDomain::pDomain

A part of space, from up to nine numbers whose meaning depends on dtype. What the other functions would have to work out for each particle
is worked out here: p2 is the direction of a line, a cylinder or a cone, or the normal of a plane, and u and v stand upright on it
================
*/
pDomain::pDomain(PDomainEnum dtype, float a0, float a1, float a2, float a3, float a4, float a5, float a6, float a7, float a8)
{
    type = dtype;

    switch (type) {
    case PDPoint:
        p1 = Vec3(a0, a1, a2);
        break;

    case PDLine: {
        p1 = Vec3(a0, a1, a2);
        Vec3 tmp(a3, a4, a5);

        p2 = tmp - p1;
        break;
    }

    case PDBox:
        // p1 is the corner with the smaller numbers
        if (a0 < a3) {
            p1.x = a0;
            p2.x = a3;
        } else {
            p1.x = a3;
            p2.x = a0;
        }
        if (a1 < a4) {
            p1.y = a1;
            p2.y = a4;
        } else {
            p1.y = a4;
            p2.y = a1;
        }
        if (a2 < a5) {
            p1.z = a2;
            p2.z = a5;
        } else {
            p1.z = a5;
            p2.z = a2;
        }
        break;

    case PDTriangle: {
        p1 = Vec3(a0, a1, a2);
        Vec3 tp2(a3, a4, a5);
        Vec3 tp3(a6, a7, a8);

        u = tp2 - p1;
        v = tp3 - p1;

        // for PABounce and PAAvoid: the lengths of the sides, the normal, and how far the plane is from the origin
        radius1Sqr = u.length();
        Vec3 tu = u / radius1Sqr;
        radius2Sqr = v.length();
        Vec3 tv = v / radius2Sqr;

        p2 = tu.cross(tv);
        p2.normalize();
        radius1 = -p1.dot(p2);
        break;
    }

    case PDRectangle: {
        p1 = Vec3(a0, a1, a2);
        u = Vec3(a3, a4, a5);
        v = Vec3(a6, a7, a8);

        radius1Sqr = u.length();
        Vec3 tu = u / radius1Sqr;
        radius2Sqr = v.length();
        Vec3 tv = v / radius2Sqr;

        p2 = tu.cross(tv);
        p2.normalize();
        radius1 = -p1.dot(p2);
        break;
    }

    case PDPlane:
        p1 = Vec3(a0, a1, a2);
        p2 = Vec3(a3, a4, a5);
        p2.normalize();
        radius1 = -p1.dot(p2);
        break;

    case PDSphere:
        // radius1 is the outer one
        p1 = Vec3(a0, a1, a2);
        if (a3 > a4) {
            radius1 = a3;
            radius2 = a4;
        } else {
            radius1 = a4;
            radius2 = a3;
        }
        radius1Sqr = radius1 * radius1;
        radius2Sqr = radius2 * radius2;
        break;

    case PDCone:
    case PDCylinder: {
        p1 = Vec3(a0, a1, a2);
        Vec3 tmp(a3, a4, a5);

        p2 = tmp - p1;
        if (a6 > a7) {
            radius1 = a6;
            radius2 = a7;
        } else {
            radius1 = a7;
            radius2 = a6;
        }
        radius1Sqr = fsqr(radius1);

        Vec3 n = p2;
        float p2l2 = n.length2();                       // our name

        n.normalize();
        radius2Sqr = p2l2 != 0.0f ? 1.0f / p2l2 : 0.0f;

        Vec3 basis(1.0f, 0.0f, 0.0f);

        if (ABS(basis.dot(n)) > 0.999) {
            basis = Vec3(0.0f, 1.0f, 0.0f);
        }

        // BUG: basis * n multiplies x, y and z each for itself. It should be the dot product, so u is upright on n only if n has the direction
        // of an axis
        u = basis - n * (basis * n);
        u.normalize();
        v = n.cross(u);
        break;
    }

    case PDBlob: {
        // radius1 is the standard deviation. The others are the parts of the normal distribution
        p1 = Vec3(a0, a1, a2);
        radius1 = a3;
        float tmp = 1.0f / radius1;

        radius2Sqr = -0.5f * fsqr(tmp);
        radius2 = 0.39894228f * tmp;                    // 1 / sqrt(2 * pi)
        break;
    }

    case PDDisc: {
        p1 = Vec3(a0, a1, a2);
        p2 = Vec3(a3, a4, a5);
        p2.normalize();
        if (a6 > a7) {
            radius1 = a6;
            radius2 = a7;
        } else {
            radius1 = a7;
            radius2 = a6;
        }

        Vec3 basis(1.0f, 0.0f, 0.0f);

        if (ABS(basis.dot(p2)) > 0.999f) {
            basis = Vec3(0.0f, 1.0f, 0.0f);
        }

        u = basis - p2 * (basis * p2);                  // BUG: as above
        u.normalize();
        v = p2.cross(u);
        radius1Sqr = -p1.dot(p2);
        break;
    }
    }
}

/*
================
pDomain::Within

Is a point inside? What has no volume holds none. With a blob it is a matter of chance, the more likely the nearer to the middle
================
*/
bool pDomain::Within(const Vec3 &pos) const
{
    switch (type) {
    case PDBox:
        return !(pos.x < p1.x || pos.x > p2.x
                || pos.y < p1.y || pos.y > p2.y
                || pos.z < p1.z || pos.z > p2.z);

    case PDPlane:
        return pos.dot(p2) >= -radius1;

    case PDSphere: {
        Vec3 rvec = pos - p1;
        float rSqr = rvec.length2();                    // our name

        return rSqr <= radius1Sqr && rSqr >= radius2Sqr;
    }

    case PDCylinder:
    case PDCone: {
        Vec3 x = pos - p1;
        float r = p2.dot(x) * radius2Sqr;               // our name

        if (r < 0.0f || r > 1.0f) {
            return false;
        }

        Vec3 xrad = x - p2 * r;
        float rSqr = xrad.length2();                    // our name

        if (type == PDCone) {
            return rSqr <= fsqr(r * radius1) && rSqr >= fsqr(r * radius2);
        } else {
            return rSqr <= radius1Sqr && rSqr >= fsqr(radius2);
        }
    }

    case PDBlob: {
        Vec3 x = pos - p1;
        float Gx = expf(x.length2() * radius2Sqr) * radius2;

        return ((float) rand() / RAND_MAX) < Gx;
    }

    case PDPoint:
    case PDLine:
    case PDTriangle:
    case PDRectangle:
    case PDDisc:
    default:
        return false;
    }
}

/*
================
pDomain::Generate

A random point inside. For a plane, which has no end, it is always p1
================
*/
void pDomain::Generate(Vec3 &pos) const
{
    switch (type) {
    case PDPoint:
        pos = p1;
        break;

    case PDLine:
        pos = p1 + p2 * ((float) rand() / RAND_MAX);
        break;

    case PDBox:
        pos.x = p1.x + (p2.x - p1.x) * ((float) rand() / RAND_MAX);
        pos.y = p1.y + (p2.y - p1.y) * ((float) rand() / RAND_MAX);
        pos.z = p1.z + (p2.z - p1.z) * ((float) rand() / RAND_MAX);
        break;

    case PDTriangle: {
        float r1 = (float) rand() / RAND_MAX;           // our name
        float r2 = (float) rand() / RAND_MAX;           // our name

        if (r1 + r2 < 1.0f) {
            pos = p1 + u * r1 + v * r2;
        } else {
            pos = p1 + u * (1.0f - r1) + v * (1.0f - r2);
        }
        break;
    }

    case PDRectangle:
        pos = p1 + u * ((float) rand() / RAND_MAX) + v * ((float) rand() / RAND_MAX);
        break;

    case PDPlane:
        pos = p1;
        break;

    case PDSphere:
        // a direction, and then a distance between the two radii
        pos = rand_vec() - vHalf;
        pos.normalize();
        if (radius1 == radius2) {
            pos = p1 + pos * radius1;
        } else {
            pos = p1 + pos * (radius2 + ((float) rand() / RAND_MAX) * (radius1 - radius2));
        }
        break;

    case PDCylinder:
    case PDCone: {
        float h = (float) rand() / RAND_MAX;            // our name
        float theta = (float) rand() / RAND_MAX * 2.0f * geom3d::PI;
        float r = radius2 + ((float) rand() / RAND_MAX) * (radius1 - radius2);
        float x = r * cosf(theta);
        float y = r * sinf(theta);

        if (type == PDCone) {
            x *= h;
            y *= h;
        }

        pos = p1 + p2 * h + u * x + v * y;
        break;
    }

    case PDBlob:
        pos.x = p1.x + nrand(radius1);
        pos.y = p1.y + nrand(radius1);
        pos.z = p1.z + nrand(radius1);
        break;

    case PDDisc: {
        float theta = (float) rand() / RAND_MAX * 2.0f * geom3d::PI;
        float r = radius2 + ((float) rand() / RAND_MAX) * (radius1 - radius2);
        float x = r * cosf(theta);                      // our name
        float y = r * sinf(theta);                      // our name

        pos = p1 + u * x + v * y;
        break;
    }

    default:
        pos = Vec3(0.0f, 0.0f, 0.0f);
        break;
    }
}

/*
================
set_sprite_colour

The colour from the palette of the system, and how much of the particle is seen
================
*/
static inline void set_sprite_colour(Particle_s *particle_p)    // our name
{
    ParticleSystem *psys_p = particle_p->parent_system_p;
    ubyte *colour_triple_p;
    int colour_index;
    slong masked_flags;

    // with pal_rnd it keeps the colour that init_particle() gave it
    if (psys_p->palette_type != pal_rnd) {
        if (psys_p->palette_type == pal_forwards) {
            colour_index = (int) (255.999f * (1.0f - particle_p->normalised_life));
        } else {
            colour_index = (int) (255.999f * particle_p->normalised_life);
        }
        colour_index &= 0xFF;
        colour_index *= 4;
        colour_triple_p = &psys_p->palette[colour_index];

        particle_p->sprite.colour.r = *colour_triple_p++;
        particle_p->sprite.colour.g = *colour_triple_p++;
        particle_p->sprite.colour.b = *colour_triple_p++;
    }

    particle_p->sprite.colour.a = (int) (psys_p->p_alpha_fn.Query(particle_p->life, particle_p->normalised_life) * psys_p->lod_alpha);

    masked_flags = particle_p->sprite.flags & SPRITE_KIND_MASK;

    // the longer the trace that motion blur draws, the paler
    if ((masked_flags == SPRITE_KIND_BLUR_1 || masked_flags == SPRITE_KIND_BLUR_2) && (psys_p->attrib_flags & PSYS_ATTRIB_SPRITE_MOTIONBLUR_ALPHA)) {
        Vec3 xformp1 = particle_p->sprite.xformed_pos;
        Vec3 xformp2 = particle_p->sprite.xformed_prev_pos;
        float ratio;

        xformp1.z = 0.0f;
        xformp2.z = 0.0f;
        xformp1 -= xformp2;
        ratio = particle_p->sprite.width / (xformp1.length() + particle_p->sprite.width);
        particle_p->sprite.colour.a = (int) (particle_p->sprite.colour.a * ratio);
    }

    // it fades away close to the planes that cut the picture off in front and behind
    if (particle_p->nearfar_clipplane_dist < PARTICLE_CLIP_FADE) {
        float ratio = particle_p->nearfar_clipplane_dist / PARTICLE_CLIP_FADE;

        particle_p->sprite.colour.a = (int) (particle_p->sprite.colour.a * ratio);
    }
}

/*
================
PAAppearance_t::Execute

How the sprite of a particle looks at its age: its colour, size, angle and picture
================
*/
void PAAppearance_t::Execute(ParticleSystem *psys_p, Particle_s *particle_p)
{
    float reversed_particle_life;
    float psys_frame_time = dt;
    lbool update_radius;
    lbool update_animate;

    // the others don't change with the time
    update_radius = psys_p->p_radius_fn.get_type() == fncurve_linear || psys_p->p_radius_fn.get_type() == fncurve_curve;
    update_animate = texture_mgr.get_nelly(psys_p->sprite_id).num_frames > 1;

    nelly_s &the_nelly = texture_mgr.get_nelly(particle_p->sprite.nelly_id);

    reversed_particle_life = particle_p->initial_life - particle_p->life;
    particle_p->normalised_life = 1.0f - particle_p->life / particle_p->initial_life;

    set_sprite_colour(particle_p);

    if (update_radius) {
        particle_p->sprite.width = psys_p->p_radius_fn.Query(reversed_particle_life + particle_p->radius_curve_offset, particle_p->normalised_life);
        particle_p->sprite.height = particle_p->sprite.width * psys_p->sprite_aspect;
    }

    if (psys_p->p_spriterot_fn.get_type() != fncurve_rnd_value) {
        if (particle_p->flags & PARTICLE_FLAG_FLIP_ROT_CURVE) {
            particle_p->sprite.rotate -= psys_p->p_spriterot_fn.Query(reversed_particle_life, particle_p->normalised_life) * psys_frame_time;
        } else {
            particle_p->sprite.rotate += psys_p->p_spriterot_fn.Query(reversed_particle_life, particle_p->normalised_life) * psys_frame_time;
        }
    } else {
        particle_p->sprite.rotate += particle_p->sprite.d_rotate * psys_frame_time;
    }

    if (update_animate) {
        if (psys_p->attrib_flags & PSYS_ATTRIB_ANIM_OVER_LIFE) {
            particle_p->frame = particle_p->normalised_life * (the_nelly.num_frames - 0.01f);
        } else {
            particle_p->frame += psys_p->p_spriteanim_fn.Query(reversed_particle_life, particle_p->normalised_life) * psys_frame_time;
            if (particle_p->frame >= (slong) the_nelly.num_frames) {
                particle_p->frame -= (slong) the_nelly.num_frames;
            }
        }

        // with PSYS_ATTRIB_CROSSFADE_FRAMES two pictures are mixed
        if (psys_p->attrib_flags & PSYS_ATTRIB_CROSSFADE_FRAMES) {
            particle_p->sprite.frame_num = particle_p->frame;
        } else {
            particle_p->sprite.frame_num = floor(particle_p->frame);
        }
    }
}
