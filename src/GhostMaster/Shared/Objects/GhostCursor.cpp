// GhostCursor.cpp -- the mark on the floor where the player sends a ghost: a ring, a ray of light and a lamp

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Object.h"
#include "Vector.h"
#include "FxScript.h"
#include "entity.h"
#include "LightRay.h"
#include "Light.h"
#include "ShockWave.h"
#include "List.h"
#include "MiniFindpath.h"

lbool draw_cursor = 0;

/*
================
init_ghost_cursor
================
*/
void init_ghost_cursor()
{
}

int cursor_handle = 0;
int cursor_ray_handle = 0;
int cursor_light_handle = 0;

/*
================
reset_ghost_cursor
================
*/
void reset_ghost_cursor()
{
    draw_cursor = 0;
}

ulong ghost_cursor_colour = 0x40FFFFFF;
float ghost_cursor_size = 12.0f;

/*
================
trigger_ghost_cursor

Shows the cursor at pos, or moves it there. The first time it comes out of init_pos.
It is green where the ghost can go (is_on_findpath), red elsewhere; there it also keeps the height that it had
================
*/
void trigger_ghost_cursor(Vec3 &init_pos, Vec3 &pos, lbool is_on_findpath)
{
    if (!cursor_handle) {
        LightRay *lr_p;
        DynamicLight *light_p;

        cursor_handle = init_effect("GhostCursor", init_pos, NULL);

        lr_p = new LightRay;
        lr_p->set_name("LightRay");
        object_mgr.add_object(lr_p);
        lr_p->init(init_pos, 64, LIGHTRAY_B_GHOST_MOVE_MARKER);
        cursor_ray_handle = lr_p->get_handle();

        Vec4 colour(32.0f, 200.0f, 32.0f, 1.0f);

        light_p = new DynamicLight;
        light_p->set_name("Light");
        object_mgr.add_object(light_p);
        light_p->init(0, (Vec4 &) init_pos, 240.0f, colour, 0);
        lr_p->add_child_entity(*light_p);
    } else {
        FxScript *effect_p = (FxScript *) object_mgr.get_object_ptr(cursor_handle);

        if (!effect_p) {
            cursor_handle = 0;
        } else {
            Shockwave *wave_p;
            LightRay *lr_p;

            if ((wave_p = (Shockwave *) object_mgr.get_object_ptr(effect_p->get_child_handle(0))) != NULL) {
                if (is_on_findpath) {
                    wave_p->swap_in_texture(1);
                } else {
                    Vec3 old_pos = wave_p->get_pos();

                    pos.y = old_pos.y;
                    wave_p->swap_in_texture(0);
                }
                wave_p->set_pos(pos);
            }
            lr_p = (LightRay *) object_mgr.get_object_ptr(cursor_ray_handle);
            if (lr_p) {
                DynamicLight *light_p;

                lr_p->set_pos(pos);
                if (is_on_findpath) {
                    lr_p->set_colour_inner(32, 200, 32, 255);
                } else {
                    lr_p->set_colour_inner(200, 32, 32, 255);
                }
                light_p = (DynamicLight *) object_mgr.get_object_ptr(lr_p->get_child_entity_handle(0));
                if (light_p) {
                    Vec3 higher_pos = pos;

                    higher_pos.y += 40.0f;
                    light_p->set_pos(higher_pos);

                    Vec4 colour;

                    if (is_on_findpath) {
                        colour.set(32.0f, 200.0f, 32.0f, 1.0f);
                    } else {
                        colour.set(200.0f, 32.0f, 32.0f, 1.0f);
                    }
                    light_p->set_colour(colour);
                }
            }
        }
    }
    draw_cursor = 1;
}

/*
================
remove_ghost_cursor

Takes the ring away. The ray stays with the ghost in panel_slot until it arrives, or goes as well when that is -1
================
*/
void remove_ghost_cursor(int panel_slot)
{
    FxScript *effect_p;                                   // our name
    Shockwave *wave_p;                                    // our name

    if ((effect_p = (FxScript *) object_mgr.get_object_ptr(cursor_handle)) != NULL) {
        if ((wave_p = (Shockwave *) object_mgr.get_object_ptr(effect_p->get_child_handle(0))) != NULL) {
            if (wave_p->test_shockwave_flag(4)) {
                wave_p->clear_shockwave_flag(4);
            }
        }
        object_mgr.remove_object(cursor_handle, __FILE__, 200, 0);
    }
    cursor_handle = 0;
    if (panel_slot == -1) {
        Object *ray_p = object_mgr.get_object_ptr(cursor_ray_handle);    // our name

        if (ray_p) {
            object_mgr.remove_object(cursor_ray_handle, __FILE__, 211, 0);
        }
    } else {
        ghosts[panel_slot].cursor_moveto_handle = cursor_ray_handle;
    }
    cursor_ray_handle = 0;
}

/*
================
draw_ghost_cursor
================
*/
void draw_ghost_cursor()
{
}
