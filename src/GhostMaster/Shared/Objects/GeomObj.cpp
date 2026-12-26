// GeomObj.cpp -- an object of the level's geometry that the game moves, by hand or along a path

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "Findpath.h"
#include "AppTimer.h"
#include "List.h"
#include "geomobj.h"
#include "entity.h"
#include "Vector.h"
#include "geom3d.h"
#include "LevelData.h"

Runtimeinfo GeomObj::m_classGeomObj = { "GeomObj", &Entity::m_classEntity };

/*
================
GeomObj::get_runtime_info
================
*/
Runtimeinfo *GeomObj::get_runtime_info() const
{
    return &m_classGeomObj;
}

/*
================
GeomObj::GeomObj
================
*/
GeomObj::GeomObj()
{
    m_geom_name[0] = 0;
    m_object_p = NULL;
    m_geom_flags = 0;
    set_velocity(0.0f);
}

/*
================
GeomObj::~GeomObj

Gives the level's object back: the level draws it again, unless GEOMOBJ_KEEPS_HIDDEN is set
================
*/
GeomObj::~GeomObj()
{
    if (m_object_p) {
        if (!(m_geom_flags & GEOMOBJ_KEEPS_HIDDEN)) {
            m_object_p->m_flags &= ~GEOM_HIDDEN;
        }
        m_object_p->detach_matrix();
    }
}

float temp_delta = 2.0f;

/*
================
GeomObj::execute

Walks on along its path, if it has one
================
*/
void GeomObj::execute()
{
    if (!m_object_p) {
        return;
    }
    if (get_findpath_p()) {
        get_findpath_p()->execute();
    }
    set_rendered_centre_and_radius((Vec4 &) get_pos(), get_rendered_radius());
}

/*
================
GeomObj::render
================
*/
void GeomObj::render()
{
    if (m_object_p) {
        render_mgr.add_newer_than_new_object_to_display_list(m_object_p, 0, 0, 0);
    }
}

/*
================
find_geometry_object_by_name

Looks through all sectors of the level. NULL when none has an object with this name
================
*/
GeometryObject *find_geometry_object_by_name(char *name_p)
{
    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector &sector = *g_scene_graph.m_sectors_p[s];

        for (int i = 0; i < sector.m_num_objects; i++) {
            if (strcmp(sector.m_objects_p[i].m_name, name_p) == 0) {
                return &sector.m_objects_p[i];
            }
        }
    }
    return NULL;
}

/*
================
GeomObj::init

Takes over the object of the level with this name and moves it here. Returns it, or NULL when the level has none
================
*/
GeometryObject *GeomObj::init(Matrix &matrix, char *object_name_p)
{
    Entity::init("GeomObj", matrix);

    Vec4 entity_pos = get_pos();                        // nothing reads it

    strcpy(m_geom_name, object_name_p);
    strupr(m_geom_name);

    m_object_p = find_geometry_object_by_name(m_geom_name);
    if (m_object_p) {
        m_object_p->m_flags |= GEOM_HIDDEN;
        m_object_p->attach_matrix(get_matrix());
        set_pivot(*m_object_p->get_centre_ptr());
    } else {
        printf("Didn't Find '%s' In Level Data!\n", m_geom_name);
    }
    return m_object_p;
}

/*
================
GeomObj::init

The same with a place, and without a turn
================
*/
GeometryObject *GeomObj::init(Vec3 &pos, char *object_name_p)
{
    Matrix matrix;

    matrix.do_glLoadIdentity();
    matrix.set_translation(pos);
    return init(matrix, object_name_p);
}

/*
================
GeomObj::display_debug_info
================
*/
int GeomObj::display_debug_info()
{
    Entity::display_debug_info();
    dbg_printf("GeometryObject = %s\n", m_geom_name);
    if (!m_object_p) {
        dbg_printf("Object Not Found In Scene\n");
    }
    return 0;
}

/*
================
process_geom_obj_findpath_navigation

Moves an object of the level along its path, once each frame. It turns to the way's direction when it starts, not later
================
*/
void process_geom_obj_findpath_navigation(Entity *entity_p)
{
    GeomObj *geom_p = (GeomObj *) entity_p;
    FindpathStatus *fp_p = entity_p->get_findpath_p();

    if (!fp_p) {
        return;
    }
    if (fp_p->get_face_on_p()) {
        geom_p->set_pos((Vec3 &) fp_p->get_face_on_intersection());
    }
    if (!fp_p->get_face_on_p()) {
        fp_p->finish_current_findpath();
        geom_p->clear_geom_obj_flag(GEOMOBJ_ON_ITS_WAY);
        return;
    }
    if (fp_p->check_new_findpath()) {
        printf("Geom Object Started An New Findpath!!!!!!!!!!!!!!!!\n");
        fp_p->first_move_in_poly();
        fp_p->get_dest_point_line();
        geom_p->set_geom_obj_flag(GEOMOBJ_ON_ITS_WAY);

        Vec4 force_vector = fp_p->get_force_vector();

        fp_p->calculate_forced_action2(force_vector);

        Vec3 dir = geom_p->get_dir();
        float angle = force_vector.signed_xz_angle_between(dir) * geom3d::TO_DEG;

        if ((angle > 0.0f ? angle : -angle) > 30.0f) {
            geom_p->set_dir(force_vector);
        }
    } else if (geom_p->test_geom_obj_flag(GEOMOBJ_ON_ITS_WAY)) {
        if (fp_p->get_navigation_state() == NAVIGATING) {
            if (fp_p->move_actor_tight_to_point()) {
                fp_p->turn_mid_move();
            }

            Vec3 delta = geom_p->get_dir() * geom_p->get_velocity();

            geom_p->move_by(delta * app_timer.get_frames_passed());
        }
    }
}

/*
================
GeomObj::add_findpath

Lets the object find its way. proc_fp moves it each frame; NULL stands for process_geom_obj_findpath_navigation
================
*/
void GeomObj::add_findpath(float findpath_radius, void (*proc_fp)(Entity *))
{
    m_findpath_p = new FindpathStatus(this, FP_COST_TYPE_GENERIC);
    if (m_findpath_p) {
        m_findpath_p->set_process_navigation_fp(proc_fp ? proc_fp : process_geom_obj_findpath_navigation);
        set_findpath_radius(findpath_radius);
    }
}
