// ParticleSystem.cpp -- a cloud of particles: makes them, moves them, and draws each as a sprite that faces the camera

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "entity.h"
#include "CameraMgr.h"
#include "Object.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "List.h"
#include "AppTimer.h"
#include "objectmgr.h"
#include "fncurve.h"
#include "Array.h"
#include "BaseTextureMgr.h"
#include "ParticleSystem.h"
#include "geom3d.h"

Runtimeinfo ParticleSystem::m_classParticleSystem = { "ParticleSystem", &Entity::m_classEntity };

/*
================
ParticleSystem::get_runtime_info
================
*/
Runtimeinfo *ParticleSystem::get_runtime_info() const
{
    return &m_classParticleSystem;
}

float psys_max_render_distance = 2000.0f;
float psys_render_fade_boundary = 800.0f;

ulong ParticleSystem::num_executed = 0;
ulong ParticleSystem::num_rendered = 0;
ulong ParticleSystem::num_psystems = 0;

// What the constructors and copy_particle_system() begin with. One line in the original, a macro; the name is ours
#define SET_START_VALUES() \
    birth_rate_count = 0.0f; \
    psys_frame_time = 0.0f; \
    parent_system_p = NULL; \
    parent_particle_p = NULL; \
    birth_system_p = NULL; \
    death_system_p = NULL; \
    trail_system_p = NULL; \
    bounce_system_p = NULL; \
    sprite_dlist_p = NULL; \
    velocity = Vec4(0.0f, 0.0f, 0.0f); \
    sprite_id = -1; \
    lod_alpha = 1.0f; \
    num_particles = 0; \
    work_flags = 0; \
    attrib_flags = 0; \
    set_attrib(ENT_ATTRIB_NO_BVOL_TRANSLATION); \
    emitter.origin.set(0.0f, 0.0f, 0.0f, 1.0f); \
    emitter.dir.set(0.0f, 1.0f, 0.0f, 1.0f); \
    max_render_distance = 0.0f; \
    fade_boundary = 0.0f; \
    psys_id = num_psystems; \
    num_psystems++

/*
================
ParticleSystem::ParticleSystem
================
*/
ParticleSystem::ParticleSystem()
{
    SET_START_VALUES();

    work_flags = PSYS_GENERATING;
    m_execute_priority = OBJ_EX_PRIORITY_PSYS;
}

/*
================
ParticleSystem::ParticleSystem

A system with the same settings, but without particles, and without the other systems that hang on src
================
*/
ParticleSystem::ParticleSystem(const ParticleSystem &src)
{
    SET_START_VALUES();

    work_flags = PSYS_GENERATING;

    sprite_id = src.sprite_id;
    attrib_flags = src.attrib_flags;
    life = src.life;
    emitter = src.emitter;
    max_particles = src.max_particles;
    max_collisions = src.max_collisions;
    colour = src.colour;
    particle_type = src.particle_type;
    palette_type = src.palette_type;
    blend_mode = src.blend_mode;
    memcpy(palette, src.palette, sizeof(palette));
    memcpy(sprite_filename, src.sprite_filename, sizeof(sprite_filename));
    sprite_aspect = src.sprite_aspect;
    time_multiplier = src.time_multiplier;
    trail_multiplier = src.trail_multiplier;
    death_multiplier = src.death_multiplier;
    birth_multiplier = src.birth_multiplier;
    bounce_multiplier = src.bounce_multiplier;
    p_radius_fn = src.p_radius_fn;
    p_alpha_fn = src.p_alpha_fn;
    p_spriterot_fn = src.p_spriterot_fn;
    p_spriteanim_fn = src.p_spriteanim_fn;
    p_emitterpos_fn = src.p_emitterpos_fn;
    actions = src.actions;
    param_fns = src.param_fns;
}

/*
================
ParticleSystem::copy_particle_system

The same for a system that exists already. What hung on this one before isn't deleted
================
*/
void ParticleSystem::copy_particle_system(const ParticleSystem &src)
{
    SET_START_VALUES();

    work_flags = PSYS_GENERATING;

    sprite_id = src.sprite_id;
    attrib_flags = src.attrib_flags;
    life = src.life;
    emitter = src.emitter;
    max_particles = src.max_particles;
    max_collisions = src.max_collisions;
    colour = src.colour;
    particle_type = src.particle_type;
    palette_type = src.palette_type;
    blend_mode = src.blend_mode;
    memcpy(palette, src.palette, sizeof(palette));
    memcpy(sprite_filename, src.sprite_filename, sizeof(sprite_filename));
    sprite_aspect = src.sprite_aspect;
    time_multiplier = src.time_multiplier;
    trail_multiplier = src.trail_multiplier;
    death_multiplier = src.death_multiplier;
    birth_multiplier = src.birth_multiplier;
    bounce_multiplier = src.bounce_multiplier;
    p_radius_fn = src.p_radius_fn;
    p_alpha_fn = src.p_alpha_fn;
    p_spriterot_fn = src.p_spriterot_fn;
    p_spriteanim_fn = src.p_spriteanim_fn;
    p_emitterpos_fn = src.p_emitterpos_fn;
    actions = src.actions;
    param_fns = src.param_fns;
}

/*
================
ParticleSystem::~ParticleSystem

Deletes the systems that hang on it, too. The list of sprites goes when nobody needs it any more
================
*/
ParticleSystem::~ParticleSystem()
{
    delete_particles();

    if (sprite_dlist_p) {
        if (--sprite_dlist_p->ref_count == 0) {
            dbg_free(sprite_dlist_p);
        }
        sprite_dlist_p = NULL;
    }

    if (birth_system_p) {
        delete birth_system_p;
    }
    if (death_system_p) {
        delete death_system_p;
    }
    if (trail_system_p) {
        delete trail_system_p;
    }
    if (bounce_system_p) {
        delete bounce_system_p;
    }

    if (parent_particle_p) {
        parent_particle_p->trail_system_p = NULL;
    }
}

/*
================
ParticleSystem::init
================
*/
void ParticleSystem::init(const Vec4 &pos)
{
    Entity::init(get_name(), pos);
}

/*
================
ParticleSystem::get_root_psys

The system at the top of those that psys_p hangs on. NULL stands for this one
================
*/
ParticleSystem *ParticleSystem::get_root_psys(ParticleSystem *psys_p)
{
    if (!psys_p) {
        psys_p = this;
    }

    if (psys_p->parent_system_p) {
        return get_root_psys(psys_p->parent_system_p);
    }

    return psys_p;
}

/*
================
ParticleSystem::init_pos_vel

Finds a place and a velocity for a new particle, both in the world. A system that goes with the camera (PSYS_ATTRIB_FRUSTUM_SYSTEM)
tries until the camera sees the place
================
*/
void ParticleSystem::init_pos_vel(Particle_s *particle_p)
{
    float min_dist;

try_again:                                              // our name
    switch (emitter.shape) {
    case gen_point:
        point_emitter(particle_p);
        break;
    case gen_line:
        line_emitter(particle_p);
        break;
    case gen_rectangle:
        rectangle_emitter(particle_p);
        break;
    case gen_circle:
        circle_emitter(particle_p);
        break;
    case gen_sphere:
        sphere_emitter(particle_p);
        break;
    }

    if (attrib_flags & PSYS_ATTRIB_FRUSTUM_SYSTEM) {
        if (!camera_mgr.point_in_frustum(particle_p->position, PARTICLE_NEAR_CLIP, PARTICLE_FAR_CLIP, min_dist)) {
            goto try_again;
        }
    }

    // particles that a moving system leaves behind take a part of its velocity with them
    if (trail_multiplier != 0.0f) {
        particle_p->velocity += velocity * trail_multiplier;
    }

    particle_p->old_position = particle_p->old_position * m_matrix;
    particle_p->position = particle_p->position * m_matrix;
    particle_p->velocity = m_matrix.normal_multiply(particle_p->velocity);
}

/*
================
ParticleSystem::init_particle

Sets everything of a new particle and of its sprite. If the particles of this system have trails, it gets a system of its own that follows it
================
*/
void ParticleSystem::init_particle(Particle_s *particle_p)
{
    particle_p->parent_system_p = this;
    particle_p->life = set_var_param_plusminus(emitter.mean_plife, emitter.var_plife) * p_emitterpos_fn.Query(0.0f, particle_p->radial_gen_pos);
    particle_p->initial_life = particle_p->life;
    particle_p->normalised_life = 1.0f;
    particle_p->frame = 0.0f;
    particle_p->num_collisions = 0;
    particle_p->parent_system_p->num_particles++;
    particle_p->flags = PARTICLE_FLAG_NO_FLAGS;
    particle_p->obscuration_multiplier = 1.0f;

    if (attrib_flags & PSYS_ATTRIB_RND_RADIUS_CURVE_OFFSET) {
        particle_p->radius_curve_offset = get_frandom_number(0.0f, p_radius_fn.get_loop_freq());
    } else {
        particle_p->radius_curve_offset = 0.0f;
    }

    if (attrib_flags & PSYS_ATTRIB_SPRITE_RAND_ROT_DIR) {
        particle_p->flags += get_random_bool() ? PARTICLE_FLAG_FLIP_ROT_CURVE : PARTICLE_FLAG_NO_FLAGS;
    }

    particle_p->nearfar_clipplane_dist = 1000000.0f;

    init_pos_vel(particle_p);

    if (trail_system_p) {
        ParticleSystem *psys_p;

        psys_p = new ParticleSystem;
        psys_p->set_name("trail system");
        object_mgr.add_object(psys_p);
        psys_p->init(particle_p->position);
        psys_p->copy_particle_system(*trail_system_p);
        psys_p->actions = trail_system_p->actions;
        psys_p->param_fns = trail_system_p->param_fns;

        psys_p->sprite_dlist_p = (sprite_dlist_s *) dbg_malloc(0, sizeof(sprite_dlist_s), 399, __FILE__, "sprite_dlist_s");
        memset(psys_p->sprite_dlist_p, 0, sizeof(sprite_dlist_s));
        psys_p->sprite_dlist_p->ref_count = 1;
        psys_p->sprite_dlist_p->entity_handle = get_handle();

        // it lives as long as the particle
        psys_p->attrib_flags &= ~PSYS_ATTRIB_INFINITE_LIFE;
        psys_p->work_flags += PSYS_CHILD;
        particle_p->trail_system_p = psys_p;
        psys_p->parent_particle_p = particle_p;
        psys_p->teleport(particle_p->position);
    } else {
        particle_p->trail_system_p = NULL;
    }

    Sprite &sprite = particle_p->sprite;                // our name

    sprite.flags = texture_mgr.get_sprite_caps(particle_type);

    switch (blend_mode) {
    case 0:
    default:
        sprite.blend_type = BLEND_MODE_SOLID;
        break;
    case 1:
        sprite.blend_type = BLEND_MODE_CUTOUT;
        break;
    case 2:
        sprite.blend_type = BLEND_MODE_ADD;
        break;
    case 3:
        sprite.blend_type = BLEND_MODE_ALPHA;
        break;
    }

    sprite.frame_num = 0.0f;
    sprite.width = p_radius_fn.Query(0.0f, 0.0f);
    sprite.height = sprite.width * sprite_aspect;
    sprite.nelly_id = sprite_id;
    sprite.pos.x = particle_p->position.x;
    sprite.pos.y = particle_p->position.y;
    sprite.pos.z = particle_p->position.z;

    if (attrib_flags & PSYS_ATTRIB_SPRITE_INIT_RAND_ROT) {
        sprite.rotate = get_frandom_number(0.0f, geom3d::TWICE_PI);
    } else {
        sprite.rotate = 0.0f;
    }

    if (palette_type == pal_rnd) {
        slong colour_index = get_random_number(0, 255) << 2;
        ubyte *colour_triple_p = &palette[colour_index];

        sprite.colour.r = *colour_triple_p++;
        sprite.colour.g = *colour_triple_p++;
        sprite.colour.b = *colour_triple_p++;
    }

    // sprites with motion blur need the place of the last frame
    if ((sprite.flags & SPRITE_KIND_MASK) == SPRITE_KIND_BLUR_1 || (sprite.flags & SPRITE_KIND_MASK) == SPRITE_KIND_BLUR_2) {
        sprite_dlist_p->flags |= 1;
        sprite.prev_pos = sprite.pos;
    }

    if (p_spriterot_fn.get_type() == fncurve_rnd_value) {
        if (particle_p->flags & PARTICLE_FLAG_FLIP_ROT_CURVE) {
            sprite.d_rotate = -p_spriterot_fn.Query(0.0f, 0.0f);
        } else {
            sprite.d_rotate = p_spriterot_fn.Query(0.0f, 0.0f);
        }
    } else {
        sprite.d_rotate = 0.0f;
    }

    if (!(attrib_flags & PSYS_ATTRIB_ANIM_OVER_LIFE)) {
        sprite.flags |= SPRITE_ONE_PICTURE;
    }

    if (attrib_flags & PSYS_ATTRIB_SPRITE_ANCHOR_TOP) {
        sprite.flags |= SPRITE_ANCHOR_TOP;
    } else {
        if (attrib_flags & PSYS_ATTRIB_SPRITE_ANCHOR_BOTTOM) {
            sprite.flags |= SPRITE_ANCHOR_BOTTOM;
        }
    }
}

/*
================
ParticleSystem::create_particles

birth_rate_count falls with the time. Each time that it reaches 0 the next birth_gen particles come, and it rises by birth_freq,
several times in one frame if need be
================
*/
void ParticleSystem::create_particles()
{
    Particle_s particle;                                // never used
    Particle_s *particle_p;
    slong i;
    float psys_life;

    psys_life = life;
    if (birth_rate_count <= 0.0f) {
        while (birth_rate_count <= 0.0f) {
            birth_rate_count += emitter.birth_freq;

            if (psys_life >= 1.0f) {
                i = emitter.birth_gen;
                while (num_particles < max_particles && i-- > 0) {
                    particle_p = particle_list.New();
                    init_particle(particle_p);
                    render_mgr.add_sprite_to_dlist(&particle_p->sprite, sprite_dlist_p);
                }
            }
            psys_life -= psys_frame_time;
        }
    } else {
        birth_rate_count -= psys_frame_time;
    }
}

/*
================
ParticleSystem::maintain_particles

Removes the particles whose life is over, lets the actions of the system change the velocity of the others, and moves them
================
*/
void ParticleSystem::maintain_particles()
{
    Particle_s *particle_p;
    particle_list_node_s *list_node_p;
    particle_list_node_s *next_list_node_p;
    ParticleActionTemplate *pa;
    Vec3 intersection;                                  // these three are never used
    Vec3 next_position;
    Vec3 velocity;
    float fi_g;
    lbool not_inf_life;
    lbool gravity;
    ulong caps;
    lbool motion_blur;

    list_node_p = particle_list.Head();
    while (!particle_list.IsEnd(list_node_p)) {
        particle_p = &list_node_p->Item;
        next_list_node_p = list_node_p->Next;

        // the system goes with the camera: what leaves the picture is gone
        if (attrib_flags & PSYS_ATTRIB_FRUSTUM_SYSTEM) {
            float min_dist;

            if (!camera_mgr.point_in_frustum(particle_p->position, PARTICLE_NEAR_CLIP, PARTICLE_FAR_CLIP, min_dist)) {
                particle_p->life = 0.0f;
            } else {
                particle_p->nearfar_clipplane_dist = camera_mgr.clipplane_dist(particle_p->position, PARTICLE_NEAR_CLIP, PARTICLE_FAR_CLIP);
            }
        }

        if (particle_p->life <= 0.0f) {
            Vec3 pos = particle_p->position;
            Vec3 vel = particle_p->velocity;            // never read

            // the trail ends by itself
            if (particle_p->trail_system_p) {
                particle_p->trail_system_p->life = 0.0f;
                particle_p->trail_system_p->parent_particle_p = NULL;
            }

            render_mgr.remove_sprite_from_dlist(&particle_p->sprite, sprite_dlist_p);
            particle_p->parent_system_p->num_particles--;
            list_node_p->Remove();

            if (death_system_p) {
                ParticleSystem *psys_p;

                psys_p = new ParticleSystem;
                psys_p->set_name("death system");
                object_mgr.add_object(psys_p);
                psys_p->init(pos);
                psys_p->copy_particle_system(*death_system_p);

                psys_p->sprite_dlist_p = (sprite_dlist_s *) dbg_malloc(0, sizeof(sprite_dlist_s), 713, __FILE__, "sprite_dlist_s");
                memset(psys_p->sprite_dlist_p, 0, sizeof(sprite_dlist_s));
                psys_p->sprite_dlist_p->ref_count = 1;
                psys_p->sprite_dlist_p->entity_handle = get_handle();

                psys_p->attrib_flags &= ~PSYS_ATTRIB_INFINITE_LIFE;
                psys_p->work_flags |= PSYS_CHILD;
            }
        }

        list_node_p = next_list_node_p;
    }

    list_node_p = particle_list.Head();
    while (!particle_list.IsEnd(list_node_p)) {
        particle_p = &list_node_p->Item;
        next_list_node_p = list_node_p->Next;

        for (int i = actions.No() - 1; i >= 0; i--) {
            pa = &actions[i];
            pa->dt = psys_frame_time;

            switch (pa->type) {
            case PAAppearanceID:
                ((PAAppearance *) pa)->Execute(this, particle_p);
                break;
            case PAAvoidID:
                ((PAAvoid *) pa)->Execute(this, particle_p);
                break;
            case PABounceID:
                ((PABounce *) pa)->Execute(this, particle_p);
                break;
            case PADampingID:
                ((PADamping *) pa)->Execute(this, particle_p);
                break;
            case PAWindID:
                ((PAWind *) pa)->Execute(this, particle_p);
                break;
            case PAExplosionID:
                ((PAExplosion *) pa)->Execute(this, particle_p);
                break;
            case PAFollowID:
                ((PAFollow *) pa)->Execute(this, particle_p);
                break;
            case PAGravitateID:
                ((PAGravitate *) pa)->Execute(this, particle_p);
                break;
            case PAJetID:
                ((PAJet *) pa)->Execute(this, particle_p);
                break;
            case PAMatchVelocityID:
                ((PAMatchVelocity *) pa)->Execute(this, particle_p);
                break;
            case PAOrbitLineID:
                ((PAOrbitLine *) pa)->Execute(this, particle_p);
                break;
            case PAOrbitPointID:
                ((PAOrbitPoint *) pa)->Execute(this, particle_p);
                break;
            case PARandomAccelID:
                ((PARandomAccel *) pa)->Execute(this, particle_p);
                break;
            case PARestoreID:
                ((PARestore *) pa)->Execute(this, particle_p);
                break;
            case PASpeedLimitID:
                ((PASpeedLimit *) pa)->Execute(this, particle_p);
                break;
            case PATargetVelocityID:
                ((PATargetVelocity *) pa)->Execute(this, particle_p);
                break;
            case PAVortexID:
                ((PAVortex *) pa)->Execute(this, particle_p);
                break;
            case PATurbulenceID:
                ((PATurbulence *) pa)->Execute(this, particle_p);
                break;
            }
        }

        list_node_p = next_list_node_p;
    }

    fi_g = emitter.g * psys_frame_time;
    not_inf_life = !(attrib_flags & PSYS_ATTRIB_INFINITE_PARTICLE_LIFE);
    gravity = attrib_flags & PSYS_ATTRIB_GRAVITY;
    caps = texture_mgr.get_sprite_caps(particle_type) & SPRITE_KIND_MASK;
    motion_blur = caps == 0x60000000 || caps == 0x70000000;

    list_node_p = particle_list.Head();
    while (!particle_list.IsEnd(list_node_p)) {
        particle_p = &list_node_p->Item;

        if (gravity) {
            particle_p->velocity.y += fi_g;
        }

        particle_p->old_position = particle_p->position;
        Vec3 new_pos = particle_p->position + particle_p->velocity * psys_frame_time;

        if (attrib_flags & PSYS_ATTRIB_COLLISION) {
            collide_particle(*particle_p, new_pos);
        } else {
            particle_p->position = new_pos;
        }

        if (motion_blur) {
            particle_p->sprite.prev_pos = particle_p->sprite.pos;
        }
        particle_p->sprite.pos = particle_p->position;

        if (particle_p->trail_system_p) {
            particle_p->trail_system_p->move_to(particle_p->position);
        }

        if (not_inf_life) {
            particle_p->life -= psys_frame_time;
        } else {
            // counts how old the particle is
            particle_p->life += psys_frame_time;
        }

        list_node_p = list_node_p->Next;
    }
}

/*
================
ParticleSystem::set_lod_alpha

Only for systems that live for ever: how much of the system is seen from here. It fades away towards psys_max_render_distance.
Returns 0 when it is further away than that
================
*/
lbool ParticleSystem::set_lod_alpha()
{
    const Vec4 &camera_pos = camera_mgr.get_current_camera().get_pos();      // our name. const: get_pos() returns a value

    if (attrib_flags & PSYS_ATTRIB_INFINITE_LIFE) {
        float inner_boundary;

        lod_alpha = 0.0f;
        inner_boundary = psys_max_render_distance - psys_render_fade_boundary;
        distance_from_camera = get_pos().distance(camera_pos);

        if (distance_from_camera > psys_max_render_distance) {
            return 0;
        }

        if (distance_from_camera > inner_boundary) {
            lod_alpha = 1.0f - (distance_from_camera - inner_boundary) / psys_render_fade_boundary;
        } else {
            lod_alpha = 1.0f;
        }
    }

    return 1;
}

/*
================
ParticleSystem::infinite_render
================
*/
void ParticleSystem::infinite_render()
{
    Entity::infinite_render();
}

/*
================
ParticleSystem::execute
================
*/
void ParticleSystem::execute()
{
    slong i;
    const Vec4 &camera_pos = camera_mgr.get_current_camera().get_pos();      // our name. const: get_pos() returns a value

    {
        // for the profiler
        char the_name[256];

        sprintf(the_name, "Psys execute (%s)", name);
        profiler.start_profile(the_name);
    }

    num_executed++;

    if (attrib_flags & PSYS_ATTRIB_FRUSTUM_SYSTEM) {
        move_to(camera_pos);
    }

    if ((attrib_flags & PSYS_ATTRIB_INFINITE_LIFE) && !set_lod_alpha()) {
        update_bounding_box();
        return;
    }

    // a system that burns all the time begins as if it had done so already
    if (work_flags & PSYS_PRE_RUN) {
        if (!death_system_p && !trail_system_p && !bounce_system_p) {
            psys_frame_time = 4.0f;
            for (i = 0; i < emitter.mean_plife / 4.0f; i++) {
                create_particles();
                maintain_particles();
            }
            work_flags &= ~PSYS_PRE_RUN;
            update_bounding_box();
        }
    }

    psys_frame_time = app_timer.get_frames_passed() * (2.0f / 3.0f) * time_multiplier;

    if ((work_flags & PSYS_GENERATING) && life > 0.0f) {
        create_particles();
    }

    if (num_particles) {
        maintain_particles();
        if (num_particles) {
            update_bounding_box();
        }
    }

    if (!(attrib_flags & PSYS_ATTRIB_INFINITE_LIFE)) {
        if (life > 0.0f) {
            life -= psys_frame_time;
        } else {
            if (life <= 0.0f && num_particles == 0) {
                object_mgr.remove_object(this, __FILE__, 1087, 0);
            }
        }
    }
}

/*
================
ParticleSystem::render
================
*/
void ParticleSystem::render()
{
    particle_list_node_s *list_node_p;

    if ((attrib_flags & PSYS_ATTRIB_INFINITE_LIFE) && !set_lod_alpha()) {
        return;
    }

    if (dbg_draw_sprite_switch) {
        char profile[256];

        sprintf(profile, "sprt dma (%d)(%s) ", particle_list.No(), name);
        profiler.start_profile(profile);
    }

    list_node_p = particle_list.Head();
    while (!particle_list.IsEnd(list_node_p)) {
        list_node_p->Item.sprite.render();
        list_node_p = list_node_p->Next;
    }
}

/*
================
ParticleSystem::delete_particles
================
*/
void ParticleSystem::delete_particles()
{
    particle_list_node_s *node_p;
    particle_list_node_s *next_node_p;

    node_p = particle_list.Head();
    while (!particle_list.IsEnd(node_p)) {
        next_node_p = node_p->Next;

        if (node_p->Item.trail_system_p) {
            node_p->Item.trail_system_p->parent_particle_p = NULL;
        }
        if (sprite_dlist_p) {
            render_mgr.remove_sprite_from_dlist(&node_p->Item.sprite, sprite_dlist_p);
        }

        node_p = next_node_p;
    }

    particle_list.Reset();
    num_particles = 0;
}

/*
================
ParticleSystem::update_bounding_box

The sphere that the drawing and the collisions know: around the middle of all particles. A system on another floor is hidden
================
*/
void ParticleSystem::update_bounding_box()
{
    particle_list_node_s *list_node_p;
    float max_radius = 0.0f;
    Vec3 centre(0.0f, 0.0f, 0.0f);
    int count = 0;
    float radius;

    list_node_p = particle_list.Head();
    while (!particle_list.IsEnd(list_node_p)) {
        Particle_s &particle = list_node_p->Item;       // our name

        if (particle.sprite.width > particle.sprite.height) {
            if (particle.sprite.width > max_radius) {
                max_radius = particle.sprite.width;
            }
        } else {
            if (particle.sprite.height > max_radius) {
                max_radius = particle.sprite.width;            // BUG: this should be the height
            }
        }
        centre += particle.position;
        count++;
        list_node_p = list_node_p->Next;
    }

    centre /= count;

    radius = 0.0f;
    list_node_p = particle_list.Head();
    while (!particle_list.IsEnd(list_node_p)) {
        Particle_s &particle = list_node_p->Item;       // our name
        const float dist2 = centre.distance2(particle.position);        // our name

        if (dist2 > radius) {
            radius = dist2;
        }
        list_node_p = list_node_p->Next;
    }
    max_radius += sqrtf(radius);

    if (get_floor_from_ypos(get_pos().y) != current_floor) {
        set_flag(ENT_FLAG_ENT_HIDDEN);
    } else {
        clear_flag(ENT_FLAG_ENT_HIDDEN);
    }

    set_rendered_centre_and_radius((Vec4 &) centre, max_radius);
    set_collision_radius(max_radius);
}

/*
================
ParticleSystem::init_defaults

A small fountain of glowing points, for a system that isn't read from a file
================
*/
void ParticleSystem::init_defaults()
{
    PAAppearance appearance;

    sprite_id = 0;

    sprite_dlist_p = (sprite_dlist_s *) dbg_malloc(0, sizeof(sprite_dlist_s), 1367, __FILE__, "sprite_dlist_s");
    sprite_dlist_s *dlist_p = sprite_dlist_p;           // our name
    memset(dlist_p, 0, sizeof(sprite_dlist_s));
    sprite_dlist_p->entity_handle = get_handle();
    dlist_p->ref_count = 1;

    attrib_flags = PSYS_ATTRIB_INFINITE_LIFE | PSYS_ATTRIB_GRAVITY;
    life = 100.0f;

    emitter.origin.x = 0.0f;
    emitter.origin.y = 0.0f;
    emitter.origin.z = 0.0f;
    emitter.var_angle = 30.0f;
    emitter.var_angle2 = 0.0f;
    emitter.mean_speed = 3.0f;
    emitter.var_speed = 0.5f;
    emitter.flags = 0;
    emitter.shape = gen_circle;
    emitter.boundary = in_boundary;
    emitter.boundary_width = 0.0f;
    emitter.radius = 1.0f;
    emitter.mean_plife = 50;
    emitter.var_plife = 10;
    emitter.birth_freq = 1.0f;
    emitter.birth_gen = 1;
    emitter.g = -0.1f;
    emitter.elevation = 0.0f;
    emitter.twist = 0.0f;
    emitter.velocity_type = ev_normal;
    emitter.dir.y = 1.0f;

    max_particles = 2000;
    max_collisions = 100;
    particle_type = pr_normal_sprite;
    palette_type = pal_forwards;
    blend_mode = 2;
    memset(palette, 255, sizeof(palette));
    palette[3] = 1;
    palette[1023] = 1;
    memset(sprite_filename, 0, sizeof(sprite_filename));
    sprintf(sprite_filename, "%s", "pointglow.spr");
    sprite_aspect = 1.0f;

    time_multiplier = 1.0f;
    trail_multiplier = 1.0f;
    death_multiplier = 1.0f;
    birth_multiplier = 1.0f;
    bounce_multiplier = 1.0f;

    p_radius_fn.set_max(3.0f);
    p_alpha_fn.set_max(255.0f);
    p_spriteanim_fn.set_max(1.0f);
    p_spriterot_fn.set_max(0.0f);
    p_alpha_fn.set_max(255.0f);
    p_emitterpos_fn.set_max(1.0f);

    appearance.type = PAAppearanceID;
    actions.Add((ParticleActionTemplate_t &) appearance);
}

/*
================
ParticleSystem::collide_particle

The release tests nothing: the particle flies on
================
*/
void ParticleSystem::collide_particle(Particle_s &p, Vec3 &next_pos)
{
    p.position = next_pos;
}
