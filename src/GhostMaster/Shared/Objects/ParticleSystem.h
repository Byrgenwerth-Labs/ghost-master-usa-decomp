// ParticleSystem.h -- a cloud of particles, and what they do
#ifndef PARTICLESYSTEM_H
#define PARTICLESYSTEM_H

#include "types.h"

// guess: written with sizeof, because each number is its class's size
static const ulong SIZE_PAAvoid = sizeof(PAAvoid_t);
static const ulong SIZE_PABounce = sizeof(PABounce_t);
static const ulong SIZE_PADamping = sizeof(PADamping_t);
static const ulong SIZE_PAWind = sizeof(PAWind_t);
static const ulong SIZE_PAExplosion = sizeof(PAExplosion_t);
static const ulong SIZE_PAFollow = sizeof(PAFollow_t);
static const ulong SIZE_PAGravitate = sizeof(PAGravitate_t);
static const ulong SIZE_PAJet = sizeof(PAJet_t);
static const ulong SIZE_PAMatchVelocity = sizeof(PAMatchVelocity_t);
static const ulong SIZE_PAOrbitLine = sizeof(PAOrbitLine_t);
static const ulong SIZE_PAOrbitPoint = sizeof(PAOrbitPoint_t);
static const ulong SIZE_PARandomAccel = sizeof(PARandomAccel_t);
static const ulong SIZE_PARestore = sizeof(PARestore_t);
static const ulong SIZE_PASpeedLimit = sizeof(PASpeedLimit_t);
static const ulong SIZE_PATargetVelocity = sizeof(PATargetVelocity_t);
static const ulong SIZE_PAVortex = sizeof(PAVortex_t);
static const ulong SIZE_PATurbulence = sizeof(PATurbulence_t);
// Room for the largest of them
static const ulong SIZE_PA1 = 120;
static const ulong SIZE_PA2 = 120;
static const ulong SIZE_PA = 120;

static const slong PSYS_NO_FLAGS = 0;
static const slong PSYS_GENERATING = 1;
static const slong PSYS_PRE_RUN = 8;
static const slong PSYS_KILL_LIGHT_EARLY = 0x10;
static const slong PSYS_CHILD = 0x20;

static const slong PSYS_ATTRIB_NO_FLAGS = 0;
static const slong PSYS_ATTRIB_INFINITE_LIFE = 1;
static const slong PSYS_ATTRIB_TRANSFORM_SYSTEM = 2;
static const slong PSYS_ATTRIB_SPRITE_INIT_RAND_ROT = 4;
static const slong PSYS_ATTRIB_SPRITE_RAND_ROT_DIR = 8;
static const slong PSYS_ATTRIB_RND_RADIUS_CURVE_OFFSET = 0x10;
static const slong PSYS_ATTRIB_CROSSFADE_FRAMES = 0x20;
static const slong PSYS_ATTRIB_ANIM_OVER_LIFE = 0x40;
static const slong PSYS_ATTRIB_SPRITE_ANCHOR_BOTTOM = 0x80;
static const slong PSYS_ATTRIB_SPRITE_ANCHOR_TOP = 0x100;
static const slong PSYS_ATTRIB_GRAVITY = 0x200;
static const slong PSYS_ATTRIB_COLLISION = 0x400;
static const slong PSYS_ATTRIB_INFINITE_PARTICLE_LIFE = 0x800;
static const slong PSYS_ATTRIB_TRANSFORM_EMITTER = 0x1000;
static const slong PSYS_ATTRIB_SPRITE_MOTIONBLUR_ALPHA = 0x2000;
static const slong PSYS_ATTRIB_FRUSTUM_SYSTEM = 0x4000;
static const slong PSYS_ATTRIB_MAX_DISTANCE = 0x8000;
static const slong PSYS_ATTRIB_OVERLAID_SPRITES = 0x10000;
static const slong PSYS_ATTRIB_2D = 0x20000;
static const slong PSYS_ATTRIB_BIRTH_SYSTEM = 0x10000000;
static const slong PSYS_ATTRIB_DEATH_SYSTEM = 0x20000000;
static const slong PSYS_ATTRIB_TRAIL_SYSTEM = 0x30000000;
static const slong PSYS_ATTRIB_BOUNCE_SYSTEM = 0x40000000;
static const slong PSYS_ATTRIB_ROOT_SYSTEM = 0x50000000;
static const slong PSYS_ATTRIB_ENTITY_MATRIX = 0xF0000000;

static const slong PSYS_EDITOR_NO_FLAGS = 0;
static const slong PSYS_EDITOR_EDITABLE = 1;

static const ulong PARTICLE_FLAG_NO_FLAGS = 0;
static const ulong PARTICLE_FLAG_FLIP_ROT_CURVE = 1;
static const ulong PARTICLE_FLAG_GENERATED_ONSCREEN = 2;

static const float PARTICLE_NEAR_CLIP = 50.0f;
static const float PARTICLE_FAR_CLIP = 2000.0f;
static const float PARTICLE_CLIP_FADE = 100.0f;

static const slong PSYS_MAX_SPRITES = 4;
static const ulong MAXIMUM_PARTICLE_FILE_SIZE = 64;

#endif
