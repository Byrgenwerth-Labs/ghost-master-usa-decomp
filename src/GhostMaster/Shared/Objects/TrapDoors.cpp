// TrapDoors.cpp -- the trap doors in the cellar of the level Summoners: covered with leaves, chained up, rattled from below, and opened at last

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "List.h"
#include "Matrix.h"
#include "Object.h"
#include "entity.h"
#include "Light.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "game.h"
#include "TrapDoors.h"

/*
================
Trap_Doors::init

Makes a GeomObj of each of the two doors, so that they can be moved. The level goes on drawing them
================
*/
lbool Trap_Doors::init()
{
    left_top_td_handle = 0;
    right_top_td_handle = 0;

    m_rotate = 0.0f;

    movement_counter = 0;

    leaves_visible = 1;

    door_slamming = 0;

    doors_open = 0;

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];
        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];

            if (strcmp(object.m_name, "LOD0_12O_TRAPD01") == 0) {
                GeomObj *go_p;
                Vec3 pos = object.m_centre;

                pos.x -= 20.0f;

                go_p = new GeomObj;
                go_p->set_name("Left_Trap_door");
                object_mgr.add_object(go_p);
                go_p->init(pos, object.m_name);

                object.m_flags &= ~GEOM_HIDDEN;

                Vec4 pivot(0.0f, 0.0f, 0.0f, 0.0f);
                pivot += go_p->get_pos();
                go_p->set_pivot(pivot);

                left_top_td_handle = go_p->get_handle();
            } else if (strcmp(object.m_name, "LOD0_12O_TRAPD02") == 0) {
                GeomObj *go_p;
                Vec3 pos = object.m_centre;

                pos.x += 16.0f;

                go_p = new GeomObj;
                go_p->set_name("Right_Trap_door");
                object_mgr.add_object(go_p);
                go_p->init(pos, object.m_name);

                object.m_flags &= ~GEOM_HIDDEN;

                Vec4 pivot(0.0f, 0.0f, 0.0f, 0.0f);
                pivot += go_p->get_pos();
                go_p->set_pivot(pivot);

                right_top_td_handle = go_p->get_handle();
            }
        }
    }

    return 1;
}

/*
================
Trap_Doors::execute

The north wind blows the leaves off the doors
================
*/
void Trap_Doors::execute()
{
    if (open_trap_doors == 1) {
        open_doors();
    }
    if (is_power_going_off_in_room(POWER_NORTH_WIND, 1, 10)) {
        remove_leaves();
    }
    move_doors_against_lock();
}

/*
================
Trap_Doors::remove_lock_and_chain
================
*/
void Trap_Doors::remove_lock_and_chain()
{
    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];
        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];    // our name

            if (strcmp(object.m_name, "LOD0_12O_CHAIN_ALP") == 0) {
                object.m_flags |= GEOM_HIDDEN;
            }
        }
    }
}

/*
================
Trap_Doors::will_trap_doors_open

They do when the leaves are gone, or when the light at the doors is steady (type 7). It flickers at first; cando_fix_light mends it once the
player has five ghosts
================
*/
lbool Trap_Doors::will_trap_doors_open()
{
    DynamicLight *light_p = (DynamicLight *) object_mgr.get_object_ptr(summoners_light_handle);    // our name

    if (light_p->get_type() != 7 && leaves_visible) {
        return 0;
    }
    return 1;
}

/*
================
Trap_Doors::open_doors

One step of the opening, a degree for each door. Behind the last one the people get to know the cellar. Returns 0 when nothing moves
================
*/
lbool Trap_Doors::open_doors()
{
    GeomObj *lt_obj_p;
    GeomObj *rt_obj_p;

    if (!will_trap_doors_open()) {
        return 0;
    }
    if (doors_open) {
        return 0;
    }
    if (door_slamming) {
        return 0;
    }

    if (leaves_visible) {
        remove_leaves();
    }

    doors_opening = 1;

    level_task |= 8;
    remove_lock_and_chain();

    lt_obj_p = (GeomObj *) object_mgr.get_object_ptr(left_top_td_handle);
    rt_obj_p = (GeomObj *) object_mgr.get_object_ptr(right_top_td_handle);

    if (movement_counter < 90) {
        movement_counter++;
        m_rotate = 1.0f;
    } else {
        doors_open = 1;
        m_rotate = 0.0f;
        update_summoners_for_basement();
        clear_open_doors();
    }

    if (lt_obj_p) {
        Matrix temp_matrix = lt_obj_p->get_matrix();
        temp_matrix.do_glRotatef(m_rotate, Vec3(0.0f, 0.0f, 1.0f));
        lt_obj_p->set_matrix(temp_matrix);
    }

    if (rt_obj_p) {
        Matrix temp_matrix = rt_obj_p->get_matrix();
        temp_matrix.do_glRotatef(-m_rotate, Vec3(0.0f, 0.0f, 1.0f));
        rt_obj_p->set_matrix(temp_matrix);
    }

    return 1;
}

/*
================
Trap_Doors::remove_leaves

Hides the leaves on the doors, and takes away the effects that lie at the locators with the same names
================
*/
void Trap_Doors::remove_leaves()
{
    char gfx_name[32];
    char *gfx_name_p;

    if (!leaves_visible) {
        return;
    }

    gfx_name_p = gfx_name;

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];
        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];    // our name

            if (stristr(object.m_name, "LOD0_12O_TRAPD_LEAVES")) {
                object.m_flags |= GEOM_HIDDEN;
                sprintf(gfx_name, "GFX%s", &object.m_name[4]);
                Locator *locator_p = game.get_world().get_level_locator_p(gfx_name_p);

                if (locator_p) {
                    if (locator_p->m_handle) {
                        object_mgr.remove_object(locator_p->m_handle, __FILE__, 296, 0);
                        locator_p->m_handle = 0;
                    }
                }
            }
        }
    }
    leaves_visible = 0;
}

/*
================
Trap_Doors::move_doors_against_lock

Now and then something pushes from below: the doors rise by six degrees and fall shut again. Returns 0 when nothing moves
================
*/
lbool Trap_Doors::move_doors_against_lock()
{
    GeomObj *lt_obj_p;
    GeomObj *rt_obj_p;

    if (leaves_visible) {
        return 0;
    }
    if (doors_open) {
        return 0;
    }
    if (doors_opening) {
        return 0;
    }

    lt_obj_p = (GeomObj *) object_mgr.get_object_ptr(left_top_td_handle);
    rt_obj_p = (GeomObj *) object_mgr.get_object_ptr(right_top_td_handle);

    if (get_random_number(0, 1000) < 5 && !door_slamming) {
        door_slamming = 1;
    }
    if (!door_slamming) {
        return 0;
    }

    if (movement_counter < 6) {
        movement_counter++;
        m_rotate = 1.0f;
    } else if (movement_counter < 9) {
        movement_counter++;
        m_rotate = -2.0f;
    } else {
        movement_counter = 0;
        m_rotate = 0.0f;
        door_slamming = 0;
    }

    if (lt_obj_p) {
        Matrix temp_matrix = lt_obj_p->get_matrix();
        temp_matrix.do_glRotatef(m_rotate, Vec3(0.0f, 0.0f, 1.0f));
        lt_obj_p->set_matrix(temp_matrix);
    }

    if (rt_obj_p) {
        Matrix temp_matrix = rt_obj_p->get_matrix();
        temp_matrix.do_glRotatef(-m_rotate, Vec3(0.0f, 0.0f, 1.0f));
        rt_obj_p->set_matrix(temp_matrix);
    }

    return 1;
}
