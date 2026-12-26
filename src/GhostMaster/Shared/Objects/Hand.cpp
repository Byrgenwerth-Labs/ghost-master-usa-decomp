// Hand.cpp -- the ghostly hand that carries a human, and the column of light that marks a place

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "AppTimer.h"
#include "geomobj.h"
#include "Matrix.h"
#include "entity.h"
#include "Object.h"
#include "objectmgr.h"

int hand_handle = 0;
int column_light_handle = 0;
float hand_length = 0.0f;
float hand_pivot_length = -3.0f;
float hand_ang = 0.0f;
float hand_ang2 = 76.0f;

Vec3 dangle_end_pos;

Vec3 hand_offset(0.0f, 20.0f, 0.0f);

Vec3 hand_pivot_offset(0.0f, 12.0f, 14.0f);

Vec3 hand_end(-4.0f, -32.0f, -2.0f);

/*
================
get_hand_object_p

NULL when there is no hand, or not any more
================
*/
GeomObj *get_hand_object_p()
{
    GeomObj *obj_p;

    if (!hand_handle) {
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(hand_handle);
    if (obj_p) {
        return obj_p;
    }
    hand_handle = 0;
    return NULL;
}

/*
================
init_hand

Lets the hand appear where the human hangs
================
*/
void init_hand()
{
    dangle_end_pos = dangle_pos;
    dangle_end_pos.y -= 70.0f;
    trigger_appear_effect((Vec3 &) dangle_pos);
}

/*
================
attatch_hand

Hangs the hand onto what is carried: it swings after dangle_pos, and the matrix is turned in the same way.
fingers_pos is where the fingers hold it, ghost_y_offset below the hand
================
*/
void attatch_hand(Matrix &matrix, float ghost_y_offset, Vec3 &fingers_pos)
{
    GeomObj *hand_p = get_hand_object_p();
    const float frames = app_timer.get_frames_passed();   // our name

    if (!hand_p) {
        return;
    }
    hand_p->get_geometry_object_p()->m_flags |= GEOM_DEPTH_FIRST;

    // The end of the string follows its beginning, but always at the same height
    Vec3 new_dang_pos = dangle_pos;

    new_dang_pos.y = dangle_end_pos.y;
    dangle_end_pos += (new_dang_pos - dangle_end_pos) * (dangle_rate * frames);

    Vec3 dir = dangle_pos - dangle_end_pos;

    dir.normalize();

    Vec3 hand_pos = hand_offset + (dangle_pos + hand_length * -dir);
    Vec4 pivot = hand_pivot_offset + (hand_p->get_geometry_object_p()->m_centre + hand_pivot_length * -dir);
    Matrix mat;

    if (dir.y < 0.0f) {
        dir.y = -dir.y;
    }
    if (dir.x < 0.0001f && dir.x > -0.0001f) {
        dir.x = 0.0001f;
        dir.normalize();
    }
    mat.set_y_axis(dir);

    Vec3 y;

    mat.get_y_axis(y);

    Vec3 xa(1.0f, 0.0f, 0.0f);
    Vec3 za(0.0f, 0.0f, 1.0f);
    Vec3 new_x = y.cross(za);
    Vec3 new_z = y.cross(xa);

    mat.set_x_axis(-new_x.unit());
    mat.set_z_axis(new_z.unit());
    pivot.w = 1.0f;
    hand_p->set_pivot(pivot);

    Vec4 piv = hand_pos + (pivot - hand_p->get_geometry_object_p()->m_centre);
    Vec3 t;

    mat.get_translation(t);

    Vec3 zero(0.0f, 0.0f, 0.0f);

    mat.set_translation(zero);
    fingers_pos = hand_end * mat + piv;
    mat.set_translation(t);
    mat.to_bobspace();
    hand_p->set_matrix(mat);
    hand_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
    hand_p->set_rendered_centre_and_radius((Vec4 &) hand_pos, hand_p->get_geometry_object_p()->m_radius);
    hand_p->teleport(hand_pos);
    matrix = mat;
    fingers_pos += -dir * ghost_y_offset;
}

/*
================
detatch_hand

Hides the hand and takes everything off it
================
*/
void detatch_hand()
{
    GeomObj *hand_p = get_hand_object_p();

    if (hand_p) {
        hand_p->set_flag(ENT_FLAG_ENT_HIDDEN);
    }
    // BUG: without a hand this reads through NULL
    hand_p->get_geometry_object_p()->m_flags &= ~GEOM_DEPTH_FIRST;
    hand_p->remove_all_children();
}

/*
================
create_hand_object

Makes the hand, hidden, and gives its handle. 0 when the level's geometry has none
================
*/
int create_hand_object()
{
    GeomObj *go_p;
    Vec3 pos(0.0f, 0.0f, 0.0f);

    go_p = new GeomObj;
    go_p->set_name("Hand");
    object_mgr.add_object(go_p);
    if (!go_p->init(pos, "LOD0_11O_HAND_ALP")) {
        object_mgr.remove_object(go_p, __FILE__, 249, 0);
        return 0;
    }
    hand_handle = go_p->get_handle();
    go_p->set_flag(ENT_FLAG_ENT_HIDDEN);
    return hand_handle;
}

/*
================
create_column_light_object

Makes the column of light, hidden, and gives its handle. 0 when the level's geometry has none
================
*/
int create_column_light_object()
{
    GeomObj *go_p;
    Vec3 pos(0.0f, 0.0f, 0.0f);

    go_p = new GeomObj;
    go_p->set_name("Column");
    object_mgr.add_object(go_p);
    if (!go_p->init(pos, "LOD0_11O_CURSOR")) {
        object_mgr.remove_object(go_p, __FILE__, 278, 0);
        return 0;
    }
    column_light_handle = go_p->get_handle();
    go_p->set_flag(ENT_FLAG_ENT_HIDDEN);
    return column_light_handle;
}

/*
================
get_column_light_object_p

NULL when there is no column of light, or not any more
================
*/
GeomObj *get_column_light_object_p()
{
    GeomObj *obj_p;

    if (!column_light_handle) {
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(column_light_handle);
    if (obj_p) {
        return obj_p;
    }
    column_light_handle = 0;
    return NULL;
}

float column_light_offset = 40.0f;

/*
================
set_column_light_pos

Shows the column of light at this place
================
*/
void set_column_light_pos(Vec4 pos)
{
    GeomObj *column_light_p = get_column_light_object_p();

    pos.y += column_light_offset;
    if (column_light_p) {
        column_light_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
        column_light_p->set_rendered_centre_and_radius(pos, column_light_p->get_geometry_object_p()->m_radius);
        column_light_p->teleport(pos);
    }
}

/*
================
hide_column_light
================
*/
void hide_column_light()
{
    GeomObj *column_light_p = get_column_light_object_p();

    if (column_light_p) {
        column_light_p->set_flag(ENT_FLAG_ENT_HIDDEN);
    }
}
