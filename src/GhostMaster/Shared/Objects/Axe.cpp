// Axe.cpp -- the axe that a human carries: an object of the level's geometry that follows a limb of the human

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "entity.h"
#include "objectmgr.h"
#include "Object.h"
#include "List.h"
#include "MiniFindpath.h"
#include "geomobj.h"
#include "Actor.h"

int axe_handle = 0;
int axe_human_index = -1;
float axe_pivot_length = -3.0f;
char *axe_limb_string_p;

Vec3 axe_pivot_offset(0.0f, 0.0f, 0.0f);

/*
================
get_axe_object_p

NULL when there is no axe, or not any more
================
*/
GeomObj *get_axe_object_p()
{
    GeomObj *obj_p;

    if (!axe_handle) {
        return NULL;
    }
    obj_p = (GeomObj *) object_mgr.get_object_ptr(axe_handle);
    if (obj_p) {
        return obj_p;
    }
    axe_handle = 0;
    return NULL;
}

/*
================
init_axe

Says who carries the axe, and at which limb. panel_index is the human's place in the panel
================
*/
void init_axe(int panel_index, char *limb)
{
    GeomObj *axe_p;

    axe_limb_string_p = limb;
    axe_human_index = panel_index;
    axe_p = get_axe_object_p();

    Vec4 pivot = axe_pivot_offset + axe_p->get_pivot();

    axe_p->set_pivot(pivot);
}

/*
================
attatch_axe

Moves the axe to the limb of its human. It is hidden when nobody carries it
================
*/
void attatch_axe()
{
    GeomObj *axe_p = get_axe_object_p();

    if (axe_human_index != -1) {
        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[axe_human_index].npc_handle);    // our name

        axe_p->set_matrix(actor_p->m_skeleton_matrix_p[actor_p->find_limb(axe_limb_string_p)]);
        axe_p->clear_flag(ENT_FLAG_ENT_HIDDEN);
    } else {
        if (axe_p) {
            axe_p->set_flag(ENT_FLAG_ENT_HIDDEN);
        }
    }
}

/*
================
detatch_axe
================
*/
void detatch_axe()
{
    GeomObj *axe_p = get_axe_object_p();

    if (axe_p) {
        axe_p->set_flag(ENT_FLAG_ENT_HIDDEN);
    }
    axe_p->remove_all_children();
}

/*
================
create_axe_object

There is no axe in the release: it returns 0, which is no handle
================
*/
int create_axe_object()
{
    return 0;

    // never reached. guess: what create_hand_object does, with the texts of this file
    Vec3 pos(0.0f, 0.0f, 0.0f);
    GeomObj *go_p = new GeomObj;                          // our name

    go_p->set_name("Axe");
    object_mgr.add_object(go_p);
    if (!go_p->init(pos, "LOD0_12O_UPSIDEDOWN_AXE")) {
        object_mgr.remove_object(go_p, __FILE__, 166, 0);
        return 0;
    }
    axe_handle = go_p->get_handle();
    go_p->set_flag(ENT_FLAG_ENT_HIDDEN);
    return axe_handle;
}
