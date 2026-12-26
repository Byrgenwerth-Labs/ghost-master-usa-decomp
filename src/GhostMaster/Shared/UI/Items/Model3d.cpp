// Model3d.cpp -- a three-dimensional object in a menu, such as a building of the choice of the level

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Model3d.h"
#include "Vector.h"
#include "entity.h"
#include "LevelData.h"
#include "Matrix.h"
#include "geom3d.h"
#include "geomobj.h"
#include "objectmgr.h"

/*
================
Model3d::Model3d

One without an object: it shows nothing
================
*/
Model3d::Model3d(LayoutMgr *layout_mgr_p) : Item(layout_mgr_p)
{
    m_geom_obj_p = NULL;
    set_rot_pivot_offset_z(0.0f);
    set_rot_axis_side_angle(0.0f);
}

/*
================
Model3d::Model3d

Takes the object of the level's geometry with this name and begins where it stands
================
*/
Model3d::Model3d(const char *geom_obj_name_p, LayoutMgr *layout_mgr_p) : Item(layout_mgr_p)
{
    m_geom_obj_p = new GeomObj;
    m_geom_obj_p->set_name("Model3d");
    object_mgr.add_object(m_geom_obj_p);

    Vec3 pos(0.0f, 0.0f, 0.0f);

    m_geom_obj_p->init(pos, (char *) geom_obj_name_p);
    m_geom_obj_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
    m_geom_obj_p->clear_flag(ENT_FLAG_HAS_BVOL);
    pos = *m_geom_obj_p->get_geometry_object_p()->get_centre_ptr();
    set_pos(pos);
    set_rot_pivot_offset_z(0.0f);
    set_rot_axis_side_angle(0.0f);
}

/*
================
Model3d::~Model3d

Hides the object, which stays in the level
================
*/
Model3d::~Model3d()
{
    m_geom_obj_p->set_flag(ENT_FLAG_HAS_BVOL);
    m_geom_obj_p->set_flag(ENT_FLAG_ENT_HIDDEN);
}

/*
================
Model3d::process

Gives the object the item's place. It turns by m_rot.x around an axis that lies level, m_rot_axis_side_angle degrees to the side
================
*/
bool Model3d::process()
{
    if (!Item::process()) {
        return false;
    }
    if (m_geom_obj_p) {
        if (test_flag(ITEM_CHANGED)) {
            Vec3 pos = get_pos();

            m_geom_obj_p->set_pos(pos);

            Vec3 pivot = m_geom_obj_p->get_geometry_object_p()->m_centre;

            pivot.z += m_rot_pivot_offset_z;
            m_geom_obj_p->set_pivot((Vec4 &) pivot);

            Vec3 rot_axis;

            rot_axis.x = cosf(m_rot_axis_side_angle * geom3d::PI / 180.0f);
            rot_axis.y = 0.0f;
            rot_axis.z = sinf(m_rot_axis_side_angle * geom3d::PI / 180.0f);

            Matrix &matrix = m_geom_obj_p->get_matrix();        // our name
            Vec3 other = rot_axis.cross(geom3d::up);

            matrix.set_x_axis(rot_axis);
            matrix.set_y_axis(geom3d::up);
            matrix.set_z_axis(other);
            matrix.do_glRotatef(get_rot().x, rot_axis);
            matrix.to_bobspace();
            m_geom_obj_p->set_matrix(matrix);
        }
    }
    return post_process();
}

/*
================
Model3d::display

Hides the object together with the item
================
*/
bool Model3d::display()
{
    if (!Item::display()) {
        if (m_geom_obj_p) {
            m_geom_obj_p->set_flag(ENT_FLAG_HAS_BVOL);
            m_geom_obj_p->set_flag(ENT_FLAG_ENT_HIDDEN);
        }
        return false;
    }
    if (!m_geom_obj_p) {
        return true;
    }
    m_geom_obj_p->clear_flag(ENT_FLAG_HAS_BVOL);
    m_geom_obj_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
    return true;
}
