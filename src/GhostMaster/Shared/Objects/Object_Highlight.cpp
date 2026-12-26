// Object_Highlight.cpp -- the arrows that hover over things in the level, and the picture that each may carry

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "entity.h"
#include "Vector.h"
#include "geomobj.h"
#include "Sprite3d.h"
#include "Object.h"
#include "List.h"
#include "MiniFindpath.h"

int num_arrows;

/*
================
create_arrow_object

Gives the handle of a new arrow, or 0 when the level's geometry has none with this number
================
*/
int create_arrow_object(Vec3 pos, int arrow_num)
{
    char name[32];
    GeomObj *go_p;

    sprintf(name, "LOD0_11O_ARROW0%d", arrow_num);
    go_p = new GeomObj;
    go_p->set_name("Arrow");
    object_mgr.add_object(go_p);
    if (!go_p->init(pos, name)) {
        object_mgr.remove_object(go_p, __FILE__, 79, 0);
        return 0;
    }
    return go_p->get_handle();
}

/*
================
get_arrow_object_p

NULL when there is no arrow, or not any more
================
*/
GeomObj *get_arrow_object_p(int arrow_handle)
{
    GeomObj *obj_p;

    if (!arrow_handle) {
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(arrow_handle);
    if (obj_p) {
        return obj_p;
    }
    arrow_handle = 0;                                     // no effect: it is a copy of the caller's handle
    return NULL;
}

/*
================
hide_world_arrow

Hides the arrows in the level's own geometry, and counts them: they are numbered from 0 without a gap
================
*/
void hide_world_arrow()
{
    int arrow_num = 0;
    lbool arrow_found;

    do {
        char name[32];

        sprintf(name, "LOD0_11O_ARROW0%d", arrow_num);
        arrow_found = 0;
        for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
            Sector *sector_p = g_scene_graph.m_sectors_p[s];

            for (int i = 0; i < sector_p->m_num_objects; i++) {
                GeometryObject &obj = sector_p->m_objects_p[i];    // our name

                if (strcmp(obj.m_name, name) == 0) {
                    obj.m_flags |= 1;
                    arrow_found = 1;
                }
            }
        }
        arrow_num++;
    } while (arrow_found);
    num_arrows = arrow_num;
}

/*
================
animate_arrow

Lets the arrow rise and sink above its floor. It and its picture are hidden while the player looks at another floor
================
*/
void animate_arrow(arrow_s *arrow_stuff)
{
    GeomObj *arrow_p = get_arrow_object_p(arrow_stuff->handle);

    if (arrow_p) {
        Vec3 pos = arrow_p->get_pos();

        pos.y = floor_y[arrow_stuff->floor_num] + 25.0f;
        pos.y += sinf(app_timer.get_total_time() * 5.0f) * 25.0f;
        arrow_p->set_pos(pos);
        arrow_p->set_rendered_centre_and_radius((Vec4 &) pos, arrow_p->get_geometry_object_p()->m_radius);
        if (arrow_stuff->floor_num == current_floor) {
            if (!arrow_stuff->arrow_image_handle) {
                setup_arrow_image(arrow_stuff);
            }
            arrow_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
        } else {
            arrow_image_disable(arrow_stuff->arrow_image_handle);
            arrow_p->set_flag(ENT_FLAG_ENT_HIDDEN);
        }
    }
}

/*
================
setup_arrow_image

Puts a picture above the arrow: a holder, and what the arrow has in it. Returns 1
================
*/
lbool setup_arrow_image(arrow_s *arrow_stuff)
{
    Entity *arrow_p;
    Sprite3d *sprite_p;
    float xo;
    float w;

    if (arrow_stuff->arrow_image_handle) {
        arrow_image_disable(arrow_stuff->arrow_image_handle);
    }
    arrow_p = get_arrow_object_p(arrow_stuff->handle);
    sprite_p = new_sprite3d();
    sprite_p->set_target(arrow_p);
    sprite_p->set_offset(0.0f, 30.0f, 0.0f);
    xo = 0.0f;
    w = 20.0f;
    sprite_p->add_layer(icon_holder_id, xo, xo, w, w, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080);
    if (arrow_stuff->picture_id) {
        sprite_p->add_layer(arrow_stuff->picture_id, xo, 2.0f, w, w, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080);
    }
    arrow_stuff->arrow_image_handle = sprite_p->get_handle();
    return 1;
}

/*
================
arrow_image_disable

Takes the picture away and clears its handle. Returns 1
================
*/
lbool arrow_image_disable(int &handle)
{
    if (handle) {
        if (object_mgr.get_object_ptr(handle)) {
            object_mgr.remove_object(handle, __FILE__, 249, 0);
        }
        handle = 0;
    }
    return 1;
}

/*
================
update_arrow_pos

Moves the arrow. Its height stays
================
*/
void update_arrow_pos(arrow_s *arrow_stuff, Vec3 new_pos)
{
    GeomObj *arrow_p = get_arrow_object_p(arrow_stuff->handle);

    if (arrow_p) {
        Vec3 pos = arrow_p->get_pos();

        pos.x = new_pos.x;
        pos.z = new_pos.z;
        arrow_p->set_pos(pos);
    }
}
