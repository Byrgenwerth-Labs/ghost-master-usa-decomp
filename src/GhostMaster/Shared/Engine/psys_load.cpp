// psys_load.cpp -- particle effects out of files (.psm): reads them, keeps them in memory, and starts them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "List.h"
#include "Vector.h"
#include "Object.h"
#include "entity.h"
#include "FileMgr.h"
#include "objectmgr.h"
#include "File.h"
#include "Array.h"
#include "ParticleSystem.h"
#include "MiniFindpath.h"
#include "logging.h"

static bool pre_load_psys_data(psys_res_s *psys_res_p);

List<psys_res_t> psys_res_list;

/*
================
get_psys_resource

The file of this name, if it is in memory already, or NULL
================
*/
psys_res_s *get_psys_resource(const char *filename_p)
{
    psys_res_node_s *psys_res_node_p;

    psys_res_node_p = psys_res_list.Head();
    while (!psys_res_list.IsEnd(psys_res_node_p)) {
        if (strcasecmp(psys_res_node_p->Item.filename, filename_p) == 0) {
            return &psys_res_node_p->Item;
        }
        psys_res_node_p = psys_res_node_p->Next;
    }

    return NULL;
}

/*
================
load_psys_body

Reads the values of one system. In the file they stand in the order of the class
================
*/
void load_psys_body(File &file, ParticleSystem *psys_p)
{
    ulong size;
    emitter_s &emitter = psys_p->emitter;

    // from name to life
    size = (ubyte *) &psys_p->emitter - (ubyte *) psys_p->name;
    file.ReadBytes((ubyte *) psys_p->name, size);

    file.ReadBytes((ubyte *) &emitter.flags, sizeof(emitter.flags));
    file.ReadBytes((ubyte *) &emitter.shape, sizeof(emitter.shape));
    file.ReadBytes((ubyte *) &emitter.origin, sizeof(emitter.origin));
    emitter.radius = file.ReadFloat();
    emitter.radius2 = file.ReadFloat();
    file.ReadBytes((ubyte *) &emitter.num_points, sizeof(emitter.num_points));
    file.ReadBytes((ubyte *) &emitter.points_p, sizeof(emitter.points_p));
    file.ReadBytes((ubyte *) &emitter.boundary, sizeof(emitter.boundary));
    emitter.boundary_width = file.ReadFloat();
    file.ReadBytes((ubyte *) &emitter.velocity_type, sizeof(emitter.velocity_type));
    emitter.mean_speed = file.ReadFloat();
    emitter.var_speed = file.ReadFloat();
    file.ReadBytes((ubyte *) &emitter.dir, sizeof(emitter.dir));
    emitter.elevation = file.ReadFloat();
    emitter.twist = file.ReadFloat();
    emitter.var_angle = file.ReadFloat();
    emitter.var_angle2 = file.ReadFloat();
    emitter.mean_plife = file.ReadInt();
    emitter.var_plife = file.ReadInt();
    emitter.birth_freq = file.ReadFloat();
    emitter.birth_gen = file.ReadInt();
    emitter.g = file.ReadFloat();

    // the rest of the emitter, max_render_distance and fade_boundary
    file.ReadBytes((ubyte *) emitter.expansion, sizeof(emitter.expansion) + sizeof(psys_p->max_render_distance) + sizeof(psys_p->fade_boundary));

    // from max_particles to particle_file_name
    size = (ubyte *) &psys_p->actions - (ubyte *) &psys_p->max_particles;
    file.ReadBytes((ubyte *) &psys_p->max_particles, size);
}

/*
================
load_psys_chunks

Reads a system and all that hang on it: those that its particles draw behind them, and those that begin where one is born, dies or bounces.
Without a *psys_pp it makes one. A 0 in the file stands for a system that isn't there
================
*/
void load_psys_chunks(File &file, ParticleSystem **psys_pp)
{
    ParticleSystem *psys_p;
    slong chunk_type;

    chunk_type = file.ReadInt();
    if (chunk_type) {
        if (!*psys_pp) {
            *psys_pp = new ParticleSystem;
        }
        psys_p = *psys_pp;

        load_psys_body(file, psys_p);
        psys_p->actions.LoadBlock(file, 0);
        psys_p->param_fns.LoadBlock(file, 0);

        if (strlen(psys_p->sprite_filename)) {
            psys_p->sprite_id = texture_mgr.load_nelly(psys_p->sprite_filename);
        }

        load_psys_chunks(file, &psys_p->trail_system_p);
        if (psys_p->trail_system_p) {
            psys_p->trail_system_p->parent_system_p = psys_p;
        }

        load_psys_chunks(file, &psys_p->death_system_p);
        if (psys_p->death_system_p) {
            psys_p->death_system_p->parent_system_p = psys_p;
        }

        load_psys_chunks(file, &psys_p->birth_system_p);
        if (psys_p->birth_system_p) {
            psys_p->birth_system_p->parent_system_p = psys_p;
        }

        load_psys_chunks(file, &psys_p->bounce_system_p);
        if (psys_p->bounce_system_p) {
            psys_p->bounce_system_p->parent_system_p = psys_p;
        }
    }
}

/*
================
save_psys_chunks

What load_psys_chunks() reads. The release writes nothing: the functions of File that would do it are empty.
What is left is that a system without actions gets one that sets the looks of its particles
================
*/
void save_psys_chunks(File &file, ParticleSystem *ps)
{
    if (!ps) {
        return;
    }

    if (ps->actions.No() == 0) {
        PAAppearance appearance;

        appearance.type = PAAppearanceID;
        ps->actions.Add((ParticleActionTemplate_t &) appearance);
    }

    ps->actions.SaveBlock(file);
    ps->param_fns.SaveBlock(file);

    save_psys_chunks(file, ps->trail_system_p);
    save_psys_chunks(file, ps->death_system_p);
    save_psys_chunks(file, ps->birth_system_p);
    save_psys_chunks(file, ps->bounce_system_p);
}

/*
================
run_effect

Starts an effect at a place, turned into a direction if there is one. A file can have several systems: the others hang on the first one,
whose handle is returned (0 when there is no such file)
================
*/
obj_handle run_effect(const char *name_p, const Vec4 &origin, const Vec4 *emitter_dir_p)
{
    File file;
    slong num_psys;
    psys_res_s *psys_res_p;
    ParticleSystem *psys_p;
    Vec4 vel;                                           // never used
    ParticleSystem *parent_psys_p = NULL;
    obj_handle parent_psys_handle = 0;

    psys_res_p = get_psys_resource(name_p);
    if (!psys_res_p) {
        printf("WARNING: run_effect() is loading '%s' which isn't pre-loaded! Please use load_effect() to preload it first!!\n", name_p);
        psys_res_p = load_effect((char *) name_p, (Vec4 &) origin, 0, NULL);
        if (!psys_res_p) {
            printf("ERROR! Cannot find '%s' to load!!\n", name_p);
            return 0;
        }
    }

    if (!file.Open(psys_res_p->resourced_file_p, psys_res_p->resourced_file_size)) {
        return 0;
    }
    num_psys = file.ReadInt();

    while (num_psys--) {
        psys_p = new ParticleSystem;
        psys_p->set_name(name_p);
        object_mgr.add_object(psys_p);
        psys_p->init(origin + psys_p->emitter.origin);

        if (!parent_psys_p) {
            parent_psys_p = psys_p;
            parent_psys_handle = psys_p->get_handle();
        }

        if (psys_p != parent_psys_p) {
            if (!parent_psys_p->add_child_entity(*psys_p)) {
                SHUT_DOWN("Too many child entities in run_effect", 435);
            }
        }

        psys_p->init_defaults();
        load_psys_chunks(file, &psys_p);

        if (psys_p->max_render_distance < 0.0f || psys_p->max_render_distance > 1000000.0f) {
            SHUT_DOWN_WITH(445, "Silly max_render_distance in particle system %s", name_p);
        }

        psys_p->set_max_draw_dist(psys_p->max_render_distance);
        if (psys_p->get_max_draw_dist() != 0.0f) {
            psys_p->attrib_flags |= PSYS_ATTRIB_MAX_DISTANCE;
        }

        if (psys_p->attrib_flags & PSYS_ATTRIB_INFINITE_LIFE) {
            psys_p->work_flags |= PSYS_PRE_RUN;
            psys_p->set_exec_freq(-1.0f);
        } else {
            psys_p->set_exec_freq(0.0f);
        }

        if (emitter_dir_p) {
            psys_p->align_to_normal(*emitter_dir_p);
        }
    }

    file.Close();

    return parent_psys_handle;
}

/*
================
load_effect

Loads the file of an effect with its textures, unless it is in memory already, and starts it if run says so.
result_handle_p may be NULL. Returns NULL when there is no such file
================
*/
psys_res_t *load_effect(char *filename_p, Vec4 &origin, lbool run, obj_handle *result_handle_p)
{
    char *path_p = "FX\\";
    File file;
    char filename[256];
    psys_res_s *psys_res_p;

    psys_res_p = get_psys_resource(filename_p);
    if (!psys_res_p) {
        sprintf(filename, "%s%s.psm", path_p, filename_p);

        if (!file.Open(filename, "rb")) {
            printf("load_effect(): Couldn't find particle system '%s'\n", filename);
            return NULL;
        }

        psys_res_p = psys_res_list.New();
        psys_res_p->resourced_file_size = file.BytesRemaining();
        psys_res_p->resourced_file_p = (ubyte *) dbg_malloc(0, psys_res_p->resourced_file_size, 539, __FILE__, filename_p);
        sprintf(psys_res_p->filename, "%s", filename_p);
        file.ReadBytes(psys_res_p->resourced_file_p, psys_res_p->resourced_file_size);
        file.Close();
    }

    if (!pre_load_psys_data(psys_res_p)) {
        SHUT_DOWN_WITH(553, "Error preloading particle data for '%s'!", filename_p);
    }

    if (run) {
        obj_handle handle = run_effect(filename_p, origin, NULL);

        if (result_handle_p) {
            *result_handle_p = handle;
        }
    }

    return psys_res_p;
}

/*
================
pre_load_psys_data

Makes each system of the file once and throws it away again, so that its textures are loaded. Returns true
================
*/
static bool pre_load_psys_data(psys_res_s *psys_res_p)
{
    File file;
    int num_psys;

    if (!file.Open(psys_res_p->resourced_file_p, psys_res_p->resourced_file_size)) {
        return false;
    }
    num_psys = file.ReadInt();

    while (num_psys--) {
        ParticleSystem *psys_p = NULL;

        psys_p = new ParticleSystem;
        psys_p->set_name("Temp Psys");
        object_mgr.add_object(psys_p);
        load_psys_chunks(file, &psys_p);
        object_mgr.remove_object(psys_p, __FILE__, 604, 0);
    }

    file.Close();

    return true;
}

/*
================
clear_all_effects

Removes all running systems, and the files of all effects from the memory
================
*/
void clear_all_effects()
{
    psys_res_node_s *psys_res_node_p;
    psys_res_node_s *next_res_node_p;
    ParticleSystem *psys_p;

    psys_res_node_p = psys_res_list.Head();
    while (!psys_res_list.IsEnd(psys_res_node_p)) {
        next_res_node_p = psys_res_node_p->Next;
        dbg_free(psys_res_node_p->Item.resourced_file_p);
        psys_res_node_p->Remove();
        psys_res_node_p = next_res_node_p;
    }
    psys_res_list.Reset();

    psys_p = (ParticleSystem *) object_mgr.get_first_object_of_class(&ParticleSystem::m_classParticleSystem);
    while (psys_p) {
        const obj_handle handle = psys_p->get_handle();     // our name

        psys_p = (ParticleSystem *) object_mgr.get_next_object_of_class(psys_p, &ParticleSystem::m_classParticleSystem);
        object_mgr.remove_object(handle, __FILE__, 653, 0);
    }
}
