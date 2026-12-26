// BaseRenderMgr.cpp -- the lists of what is drawn in a frame: meshes and sprites are collected here, sorted, and then drawn by the RenderMgr

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "CameraMgr.h"
#include "Vector.h"
#include "LevelData.h"
#include "List.h"
#include "BaseRenderMgr.h"
#include "MiniFindpath.h"
#include "logging.h"

// How many meshes and sprites there may be in a frame
#define MAX_MESH_SORT_NODES 1536    // our name, but one of the messages has it
#define MAX_SPRITE_SORT_NODES 4096    // our name

vu1_light_matrix_t *global_light_matrix_p = NULL;

/*
================
BaseRenderMgr::init
================
*/
bool BaseRenderMgr::init()
{
    m_num_mesh_qsort_nodes = m_num_sprite_qsort_nodes = 0;

    m_sprite_dlist_dlist_p = NULL;
    m_overlaid_sprite_dlist_dlist_p = NULL;

    m_mesh_qsort_nodes_p = (mesh_qsort_node_s *) dbg_malloc(0, MAX_MESH_SORT_NODES * sizeof(mesh_qsort_node_s), 131, __FILE__, "Rend Qsort1");
    m_mesh_qsort_nodes_pp = (mesh_qsort_node_s **) dbg_malloc(0, MAX_MESH_SORT_NODES * sizeof(mesh_qsort_node_s *), 132, __FILE__, "Rend Qsort PP1");
    m_sprite_qsort_nodes_p = (mesh_qsort_node_s *) dbg_malloc(0, MAX_SPRITE_SORT_NODES * sizeof(mesh_qsort_node_s), 133, __FILE__, "Rend Qsort3");
    m_sprite_qsort_nodes_pp = (mesh_qsort_node_s **) dbg_malloc(0, MAX_SPRITE_SORT_NODES * sizeof(mesh_qsort_node_s *), 134, __FILE__, "Rend Qsort PP3");

    return true;
}

/*
================
BaseRenderMgr::shutdown

The two tables of the sprites are never freed
================
*/
bool BaseRenderMgr::shutdown()
{
    dbg_free(m_mesh_qsort_nodes_pp);
    m_mesh_qsort_nodes_pp = NULL;
    dbg_free(m_mesh_qsort_nodes_p);
    m_mesh_qsort_nodes_p = NULL;
    return true;
}

/*
================
dlist_qsort_compare

For qsort: the farthest list first
================
*/
static int dlist_qsort_compare(const void *dlist1_pp, const void *dlist2_pp)
{
    if ((*(sprite_dlist_s **) dlist2_pp)->dist_to_camera > (*(sprite_dlist_s **) dlist1_pp)->dist_to_camera) {
        return 1;
    } else {
        return -1;
    }
}

/*
================
cmp_sprite_pp

For qsort: the farthest sprite first
================
*/
static int cmp_sprite_pp(const void *elem1_p, const void *elem2_p)
{
    return (*(Sprite **) elem1_p)->xformed_pos.z > (*(Sprite **) elem2_p)->xformed_pos.z ? 1 : -1;
}

/*
================
BaseRenderMgr::sort_sprite_dlist

Orders the list's transparent sprites by their depth and links them back together. Stops the game if there are more than 16,384
================
*/
void BaseRenderMgr::sort_sprite_dlist(sprite_dlist_s *dlist_p)
{
    Sprite *sprite_p;
    void *scratchpad_p;
    Sprite **sprites_pp;
    slong num_sprites = 0;
    slong n;

    allocate_64k_scratchpad(&scratchpad_p);

    sprites_pp = (Sprite **) scratchpad_p;
    sprite_p = dlist_p->trans_sprite_p;

    while (sprite_p) {
        *sprites_pp++ = sprite_p;
        sprite_p = sprite_p->next_p;
        num_sprites++;

        if (num_sprites > 16384) {
            SHUT_DOWN("Sorry, max 16.384 transparent sprites in any given sprite_dlist", 221);
        }
    }

    qsort(scratchpad_p, num_sprites, sizeof(Sprite *), cmp_sprite_pp);

    sprites_pp = (Sprite **) scratchpad_p;
    dlist_p->trans_sprite_p = sprites_pp[0];

    sprites_pp[0]->prev_p = NULL;
    sprites_pp[num_sprites - 1]->next_p = NULL;

    for (n = 0; n < num_sprites - 1; n++) {
        sprites_pp[n]->next_p = sprites_pp[n + 1];
        sprites_pp[n + 1]->prev_p = sprites_pp[n];
    }

    free_64k_scratchpad(&scratchpad_p);
}

/*
================
BaseRenderMgr::sprite_dlist_is_visible

Adds a visible sprite list to the regular or overlaid chain for this frame and counts its sprites
================
*/
void BaseRenderMgr::sprite_dlist_is_visible(sprite_dlist_s *dlist_p, lbool overlaid_sprites)
{
    m_num_sprites_rendered += dlist_p->num_additive_sprites + dlist_p->num_blended_sprites + dlist_p->num_opaque_sprites;

    if (overlaid_sprites) {
        dlist_p->next_p = m_overlaid_sprite_dlist_dlist_p;
        m_overlaid_sprite_dlist_dlist_p = dlist_p;
    } else {
        dlist_p->next_p = m_sprite_dlist_dlist_p;
        m_sprite_dlist_dlist_p = dlist_p;
    }
}

/*
================
BaseRenderMgr::render_opaque_sprite_dlists

Draws the opaque sprites of every visible regular list
================
*/
void BaseRenderMgr::render_opaque_sprite_dlists()
{
    sprite_dlist_s *dlist_p = m_sprite_dlist_dlist_p;

    while (dlist_p) {
        render_opaque_sprite_dlist(dlist_p);
        dlist_p = dlist_p->next_p;
    }
}

/*
================
BaseRenderMgr::render_trans_sprite_dlists

Draws the transparent sprites of every visible list, the farthest list first. A list whose object is gone is left out
================
*/
void BaseRenderMgr::render_trans_sprite_dlists()
{
    sprite_dlist_s **dlist_pp;
    sprite_dlist_s *dlist_p;
    ulong num_dlists = 0;
    ulong i;
    Vec3 cam_pos = camera_mgr.get_current_camera().get_pos();

    allocate_64k_scratchpad((void **) &dlist_pp);

    dlist_p = m_sprite_dlist_dlist_p;
    while (dlist_p) {
        Entity *entity_p = (Entity *) object_mgr.get_object_ptr(dlist_p->entity_handle);    // our name

        if (entity_p) {
            dlist_pp[num_dlists++] = dlist_p;
            dlist_p->dist_to_camera = entity_p->get_pos().distance2(cam_pos);
        }
        dlist_p = dlist_p->next_p;
    }

    qsort(dlist_pp, num_dlists, sizeof(sprite_dlist_s *), dlist_qsort_compare);

    for (i = 0; i < num_dlists; i++) {
        render_trans_sprite_dlist(dlist_pp[i]);
    }

    free_64k_scratchpad((void **) &dlist_pp);
}

/*
================
BaseRenderMgr::render_overlaid_sprite_dlists

Draws the opaque and transparent sprites of every visible overlaid list
================
*/
void BaseRenderMgr::render_overlaid_sprite_dlists()
{
    sprite_dlist_s *dlist_p = m_overlaid_sprite_dlist_dlist_p;

    while (dlist_p) {
        render_opaque_sprite_dlist(dlist_p);
        render_trans_sprite_dlist(dlist_p);
        dlist_p = dlist_p->next_p;
    }
}

/*
================
BaseRenderMgr::xform_sprite_dlist

Only copies the places: the graphics chip's side transforms them
================
*/
void BaseRenderMgr::xform_sprite_dlist(Sprite *sprite_p)
{
    while (sprite_p) {
        sprite_p->xformed_pos = sprite_p->pos;
        sprite_p = sprite_p->next_p;
    }
}

/*
================
BaseRenderMgr::render_opaque_sprite_dlist

Transforms and draws every opaque sprite in the list
================
*/
void BaseRenderMgr::render_opaque_sprite_dlist(sprite_dlist_s *dlist_p)
{
    Sprite *sprite_p;

    xform_sprite_dlist(dlist_p->opaque_sprite_p);

    sprite_p = dlist_p->opaque_sprite_p;

    while (sprite_p) {
        // guess: the cases. The original asks for the kind and has ten lines more here, but every kind is drawn in the same way
        switch (sprite_p->flags & SPRITE_KIND_MASK) {
        case 0x10000000:
        case 0x20000000:
        case 0x30000000:
        case 0x40000000:
        case 0x50000000:
        case SPRITE_KIND_BLUR_1:
        case SPRITE_KIND_BLUR_2:
        default:
            render_sprite(sprite_p);
            break;
        }
        sprite_p = sprite_p->next_p;
    }
}

/*
================
BaseRenderMgr::render_trans_sprite_dlist

Transforms, sorts if any are blended, and draws every transparent sprite in the list
================
*/
void BaseRenderMgr::render_trans_sprite_dlist(sprite_dlist_s *dlist_p)
{
    Sprite *sprite_p;

    xform_sprite_dlist(dlist_p->trans_sprite_p);

    if (dlist_p->num_blended_sprites) {
        sort_sprite_dlist(dlist_p);
    }

    sprite_p = dlist_p->trans_sprite_p;

    while (sprite_p) {
        // guess: the cases. The original asks for the kind and has ten lines more here, but every kind is drawn in the same way
        switch (sprite_p->flags & SPRITE_KIND_MASK) {
        case 0x10000000:
        case 0x20000000:
        case 0x30000000:
        case 0x40000000:
        case 0x50000000:
        case SPRITE_KIND_BLUR_1:
        case SPRITE_KIND_BLUR_2:
        default:
            render_sprite(sprite_p);
            break;
        }
        sprite_p = sprite_p->next_p;
    }
}

/*
================
BaseRenderMgr::reset_sprite_dlists
================
*/
void BaseRenderMgr::reset_sprite_dlists()
{
    m_sprite_dlist_dlist_p = NULL;
    m_overlaid_sprite_dlist_dlist_p = NULL;
}

/*
================
BaseRenderMgr::render
================
*/
void BaseRenderMgr::render()
{
    render_trans_sprite_dlists();
    render_opaque_sprite_dlists();
    render_overlaid_sprite_dlists();
    reset_sprite_dlists();
}

/*
================
BaseRenderMgr::add_sprite_to_dlist

Inserts a sprite into the list's opaque or transparent chain according to its blend type and updates the counts
================
*/
void BaseRenderMgr::add_sprite_to_dlist(Sprite *sprite_p, sprite_dlist_s *dlist_p)
{
    if (sprite_p->blend_type == 0 || sprite_p->blend_type == 1) {
        dlist_p->num_opaque_sprites++;
        if (!dlist_p->opaque_sprite_p) {
            dlist_p->opaque_sprite_p = sprite_p;
            sprite_p->prev_p = NULL;
            sprite_p->next_p = NULL;
        } else {
            if (sprite_p->blend_type == 0) {
                sprite_p->prev_p = NULL;
                sprite_p->next_p = dlist_p->opaque_sprite_p;
                sprite_p->next_p->prev_p = sprite_p;
                dlist_p->opaque_sprite_p = sprite_p;
            } else {
                Sprite *tail_p = dlist_p->opaque_sprite_p;

                while (tail_p->next_p) {
                    tail_p = tail_p->next_p;
                }
                tail_p->next_p = sprite_p;
                sprite_p->prev_p = tail_p;
                sprite_p->next_p = NULL;
            }
        }
    } else {
        if (sprite_p->blend_type == 2) {
            dlist_p->num_additive_sprites++;
        } else {
            dlist_p->num_blended_sprites++;
        }
        if (!dlist_p->trans_sprite_p) {
            dlist_p->trans_sprite_p = sprite_p;
            sprite_p->prev_p = NULL;
            sprite_p->next_p = NULL;
        } else {
            sprite_p->prev_p = NULL;
            sprite_p->next_p = dlist_p->trans_sprite_p;
            sprite_p->next_p->prev_p = sprite_p;
            dlist_p->trans_sprite_p = sprite_p;
        }
    }
}

/*
================
BaseRenderMgr::remove_sprite_from_dlist

Unlinks a sprite from the list's opaque or transparent chain and updates the counts
================
*/
void BaseRenderMgr::remove_sprite_from_dlist(Sprite *sprite_p, sprite_dlist_s *dlist_p)
{
    if (sprite_p->blend_type == 0 || sprite_p->blend_type == 1) {
        dlist_p->num_opaque_sprites--;
        if (dlist_p->opaque_sprite_p == sprite_p) {
            dlist_p->opaque_sprite_p = sprite_p->next_p;
            if (sprite_p->next_p) {
                sprite_p->next_p->prev_p = NULL;
            }
            return;
        }
    } else {
        if (sprite_p->blend_type == 2) {
            dlist_p->num_additive_sprites--;
        } else {
            dlist_p->num_blended_sprites--;
        }
        if (dlist_p->trans_sprite_p == sprite_p) {
            dlist_p->trans_sprite_p = sprite_p->next_p;
            if (sprite_p->next_p) {
                sprite_p->next_p->prev_p = NULL;
            }
            return;
        }
    }

    if (sprite_p->prev_p) {
        sprite_p->prev_p->next_p = sprite_p->next_p;
    }
    if (sprite_p->next_p) {
        sprite_p->next_p->prev_p = sprite_p->prev_p;
    }
}

/*
================
BaseRenderMgr::render_sprite

Works out the four corners and the colour of a sprite and does nothing with them: the PS2 version never draws it
================
*/
void BaseRenderMgr::render_sprite(Sprite *sprite_p)
{
    float sintheta = sinf(sprite_p->rotate);
    float costheta = cosf(sprite_p->rotate);
    float min_x = -sprite_p->width * 0.5f;
    float min_y = -sprite_p->height * 0.5f;
    float max_x = -min_x;
    float max_y = -min_y;

    if (sprite_p->flags & SPRITE_ANCHOR_BOTTOM) {
        min_y = 0.0f;
        max_y = sprite_p->height;
    } else if (sprite_p->flags & SPRITE_ANCHOR_TOP) {
        min_y = -sprite_p->height;
        max_y = 0.0f;
    }

    Vec3 rot_coords[4];

    rot_coords[0].x = min_x * costheta + min_y * sintheta + sprite_p->xformed_pos.x;
    rot_coords[0].y = -min_x * sintheta + min_y * costheta + sprite_p->xformed_pos.y;
    rot_coords[0].z = sprite_p->xformed_pos.z;

    rot_coords[1].x = max_x * costheta + min_y * sintheta + sprite_p->xformed_pos.x;
    rot_coords[1].y = -max_x * sintheta + min_y * costheta + sprite_p->xformed_pos.y;
    rot_coords[1].z = sprite_p->xformed_pos.z;

    rot_coords[2].x = max_x * costheta + max_y * sintheta + sprite_p->xformed_pos.x;
    rot_coords[2].y = -max_x * sintheta + max_y * costheta + sprite_p->xformed_pos.y;
    rot_coords[2].z = sprite_p->xformed_pos.z;

    rot_coords[3].x = min_x * costheta + max_y * sintheta + sprite_p->xformed_pos.x;
    rot_coords[3].y = -min_x * sintheta + max_y * costheta + sprite_p->xformed_pos.y;
    rot_coords[3].z = sprite_p->xformed_pos.z;

    colour_s col;

    // both cases are the same
    if (sprite_p->blend_type == 2 || sprite_p->blend_type == 3) {
        col.r = sprite_p->colour.r / 2;
        col.g = sprite_p->colour.g / 2;
        col.b = sprite_p->colour.b / 2;
    } else {
        col.r = sprite_p->colour.r / 2;
        col.g = sprite_p->colour.g / 2;
        col.b = sprite_p->colour.b / 2;
    }

    col.a = sprite_p->colour.a / 2;
}

/*
================
get_fetter

Reads the fetters from what follows the floors in an object's name: an 'F' and a letter or digit for each. The names of the fetters
are appended to fetter_name_p, which may be NULL
================
*/
fetter_e get_fetter(char *fetter_p, int &num_fetters, char *fetter_name_p)
{
    fetter_e fetter = FETTER_NULL;

    num_fetters = 0;

    if (strstr(fetter_p, "FETTER_RED")) {
        num_fetters = 1;
        if (fetter_name_p) {
            strcat(fetter_name_p, "Inside Red");
        }
        return FETTER_INSIDE_RED;
    } else if (strstr(fetter_p, "FETTER_GREEN")) {
        num_fetters = 1;
        if (fetter_name_p) {
            strcat(fetter_name_p, "Inside Green");
        }
        return FETTER_INSIDE_GREEN;
    }

    while (*fetter_p == 'F' || *fetter_p == 'f') {
        fetter_p++;

        if (num_fetters > 0) {
            if (fetter_name_p) {
                strcat(fetter_name_p, ", ");
            }
        }

        switch (*fetter_p) {
        case '0':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Mirror");
            }
            fetter = (fetter_e) (fetter | FETTER_MIRROR);
            break;

        case '1':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Electrical");
            }
            fetter = (fetter_e) (fetter | FETTER_ELECTRICAL);
            break;

        case '2':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Emotional");
            }
            fetter = (fetter_e) (fetter | FETTER_EMOTIONAL);
            break;

        case '3':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Murder");
            }
            fetter = (fetter_e) (fetter | FETTER_MURDER);
            break;

        case '4':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Child");
            }
            fetter = (fetter_e) (fetter | FETTER_CHILD);
            break;

        case '5':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Earth");
            }
            fetter = (fetter_e) (fetter | FETTER_EARTH);
            break;

        case '6':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Violence");
            }
            fetter = (fetter_e) (fetter | FETTER_VIOLENCE);
            break;

        case '7':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Sleeping");
            }
            fetter = (fetter_e) (fetter | FETTER_SLEEPING);
            break;

        case '8':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Water");
            }
            fetter = (fetter_e) (fetter | FETTER_WATER);
            break;

        case '9':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Fire");
            }
            fetter = (fetter_e) (fetter | FETTER_FIRE);
            break;

        case 'A':
        case 'a':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Corpse");
            }
            fetter = (fetter_e) (fetter | FETTER_CORPSE);
            break;

        case 'B':
        case 'b':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Outside");
            }
            fetter = (fetter_e) (fetter | FETTER_OUTSIDE);
            break;

        case 'C':
        case 'c':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Connect");
            }
            fetter = (fetter_e) (fetter | FETTER_CONNECT);
            break;

        case 'D':
        case 'd':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Air");
            }
            fetter = (fetter_e) (fetter | FETTER_AIR);
            break;

        case 'R':
        case 'r':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Inside");
            }
            fetter = (fetter_e) (fetter | FETTER_INSIDE);
            break;

        case 'W':
        case 'w':
            if (fetter_name_p) {
                strcat(fetter_name_p, "Waypoint");
            }
            fetter = (fetter_e) (fetter | FETTER_WAYPOINT);
            break;

        case 'L':
        case 'l':
            if (fetter_name_p) {
                strcat(fetter_name_p, "LightSwitch");
            }
            fetter = (fetter_e) (fetter | FETTER_LIGHT_SWITCH);
            break;

        case 'F':
        case 'f':
            if (fetter_name_p) {
                strcat(fetter_name_p, "FuseBox");
            }
            fetter = (fetter_e) (fetter | FETTER_FUSE_BOX);
            break;

        default:
            num_fetters--;
            break;
        }

        num_fetters++;
        fetter_p++;
    }

    return fetter;
}

/*
================
temp_visible_on_floor

Is an object to be drawn while the player looks at current_floor? Its name says so: four letters, the lowest and the highest floor on
which it's drawn ('B' is the ground floor), and its fetters
================
*/
lbool temp_visible_on_floor(GeometryObject *object_p)
{
    char *fetter_p;
    char fetter_name[128];
    fetter_e fetter = FETTER_NULL;
    int num_fetters = 0;
    char *name_p = object_p->m_name;

    {
        int object_floor;
        int visible_floor;

        // BUG: object_floor has no value if the name isn't valid
        if (name_p[5] == 'B' || name_p[5] == 'b') {
            object_floor = 0;
        } else if (isdigit(name_p[5])) {
            object_floor = name_p[5] - '0';
        } else {
            printf("Not a Valid Floor - %s\n", name_p);
        }

        if (isdigit(name_p[6])) {
            visible_floor = name_p[6] - '0';
        } else {
            visible_floor = object_floor;
        }

        switch (current_floor) {
        case 0:
            if (object_floor != 0) {
                return 0;
            }
            break;

        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            if (current_floor < object_floor) {
                return 0;
            }
            if (visible_floor < current_floor) {
                return 0;
            }
            break;
        }

        // with the walls cut off a flag hides the object on its own floor, without that another one
        if (!walls_on_off) {
            if (current_floor == object_floor) {
                if (object_p->m_flags & 2) {
                    return 0;
                }
            }
        } else {
            if (current_floor == object_floor) {
                if (object_p->m_flags & 4) {
                    return 0;
                }
            }
        }
    }

    fetter_p = &name_p[7];
    fetter_name[0] = 0;

    if (object_p->m_flags & 8) {
        fetter = get_fetter(fetter_p, num_fetters, fetter_name);
    }

    if (!draw_panel_side && panel_on) {
        if (num_fetters) {
            if (!fetter_focus_p) {
                return 0;
            }
            if (fetter_focus_p->object_p != object_p) {
                return 0;
            }
        }
    } else {
        room_focus = -1;
        if (fetter) {
            return 0;
        }
    }

    return 1;
}

/*
================
BaseRenderMgr::add_newer_than_new_object_to_display_list

Adds all meshes of an object to what is drawn in this frame, if it's visible on the floor that the player looks at
================
*/
void BaseRenderMgr::add_newer_than_new_object_to_display_list(GeometryObject *object_p, u_int renderer, u_int clip_code, int lod)
{
    ulong num_meshes;
    TriMesh *mesh_p;
    ObjectTemplate *template_p;
    ulong force_flags;

    if (!(object_p->m_flags & 1) && !temp_visible_on_floor(object_p)) {
        return;
    }

    if (!object_p->prerender_execute()) {
        return;
    }

    template_p = object_p->get_current_obj_template_p(lod);
    mesh_p = template_p->m_meshes_p;
    num_meshes = template_p->m_num_meshes;

    if (!mesh_p) {
        return;
    }

    force_flags = object_p->m_flags & 8;
    if (force_flags) {
        global_light_matrix_p = object_p->get_light_matrix_p();
    }
    force_flags |= object_p->m_flags & 0x80;

    g_temp_mesh_cam_dist = object_p->get_centre_ptr()->distance(camera_mgr.get_current_camera().get_pos());

    if (object_p->m_flags & GEOM_DEPTH_FIRST) {
        while (num_meshes) {
            long bm = mesh_p->m_flags & BLEND_MODE_MASK;
            long old_flags = mesh_p->m_flags;

            if (bm == BLEND_MODE_ALPHA) {
                mesh_p->m_flags = (mesh_p->m_flags & ~BLEND_MODE_MASK) | BLEND_MODE_DEPTH_FIRST;
            }

            add_mesh_to_display_list(mesh_p, force_flags, renderer, clip_code, 128.0f, 0);
            mesh_p->m_flags = old_flags;

            mesh_p++;
            num_meshes--;
        }
    } else {
        while (num_meshes) {
            add_mesh_to_display_list(mesh_p, force_flags, renderer, clip_code, 128.0f, 0);
            mesh_p++;
            num_meshes--;
        }
    }

    global_light_matrix_p = NULL;
}

/*
================
BaseRenderMgr::execute
================
*/
bool BaseRenderMgr::execute()
{
    m_num_meshes_rendered = m_num_strips_rendered = m_num_tris_rendered = m_num_background_tris_rendered = m_num_sprites_rendered = 0;
    return true;
}

/*
================
BaseRenderMgr::reset_mesh_display_list
================
*/
void BaseRenderMgr::reset_mesh_display_list()
{
    m_num_mesh_qsort_nodes = m_num_sprite_qsort_nodes = 0;
}

/*
================
get_mesh_first_vert

The first vertex of a mesh is behind the first code that unpacks data into vector unit 1. A mesh without data has one at the origin
================
*/
Ps2Vert *get_mesh_first_vert(TriMesh *mesh_p)
{
    vif_code_s *data_p;

    if (!mesh_p->m_data_p) {
        static Vec4 arse(0.0f, 0.0f, 0.0f, 1.0f);
        return (Ps2Vert *) &arse;
    }

    data_p = (vif_code_s *) mesh_p->m_data_p + 6;
    while ((data_p->cmd & 0x60) != 0x60) {
        data_p++;
    }
    return (Ps2Vert *) (data_p + 9);
}

float g_temp_mesh_cam_dist = 0.0f;
lbool had_sort_error = 0;

/*
================
BaseRenderMgr::add_mesh_to_display_list

Returns the mesh's place among what is drawn in this frame, NULL if there's no room. render_parms decides about the order: the lowest
bits are the renderer, then come the texture, the way to blend, and the distance from the camera, if the mesh is transparent
================
*/
mesh_qsort_node_s *BaseRenderMgr::add_mesh_to_display_list(TriMesh *mesh_p, ulong force_render_flags, u_int renderer, u_int clip_code, float alpha,
        ulong prim_mode)
{
    ulong bm;

    if (alpha == 0.0f) {
        return NULL;
    }

    if (!mesh_p->m_data_p) {
        printf("No Mesh Dma Data In 'add_mesh_to_display_list' !\n");
        return NULL;
    }

    if (m_num_mesh_qsort_nodes >= MAX_MESH_SORT_NODES) {
        if (!had_sort_error) {
            dbg_printf("m_num_mesh_qsort_nodes >= MAX_MESH_SORT_NODES\n");
        }
        had_sort_error = 1;
        return NULL;
    }

    had_sort_error = 0;

    mesh_qsort_node_s *node_p = m_mesh_qsort_nodes_pp[m_num_mesh_qsort_nodes] = &m_mesh_qsort_nodes_p[m_num_mesh_qsort_nodes];    // our name
    m_num_mesh_qsort_nodes++;

    node_p->material.ui32[0] = prim_mode;
    node_p->material.float32[3] = alpha;
    node_p->data.mesh_p = mesh_p;
    node_p->clip_code = clip_code;
    node_p->render_parms = renderer | (mesh_p->m_flags & BLEND_MODE_MASK) | ((mesh_p->m_texture_page << 8) & 0xFFF00);

    bm = mesh_p->m_flags & BLEND_MODE_MASK;

    // 0x40: the primitive is blended
    if ((bm > BLEND_MODE_CUTOUT && bm <= BLEND_MODE_ALPHA) || bm == BLEND_MODE_DEPTH_FIRST || (prim_mode && (prim_mode & 0x40))) {
        RM_SORT_ELEMENT z = (RM_SORT_ELEMENT) g_temp_mesh_cam_dist;

        if (z > 0xFFFFFE) {
            z = 0xFFFFFE;
        }
        z = 0xFFFFFE - z;
        z <<= 24;
        node_p->render_parms |= z;
    }

    // BUG: the bit 0x80 is never taken away again: |= is one too many
    mesh_p->m_flags |= (mesh_p->m_flags & ~0x80) | (force_render_flags & 0x80);

    if (force_render_flags & 8) {
        node_p->misc_data_p = global_light_matrix_p;
        node_p->render_parms |= 8;
    }

    bm = mesh_p->m_flags & BLEND_MODE_MASK;

    // this way to blend takes two passes
    if (bm == BLEND_MODE_DEPTH_FIRST) {
        node_p->render_parms &= ~BLEND_MODE_MASK;

        mesh_qsort_node_s *node2_p = m_mesh_qsort_nodes_pp[m_num_mesh_qsort_nodes] = &m_mesh_qsort_nodes_p[m_num_mesh_qsort_nodes];    // our name
        m_num_mesh_qsort_nodes++;

        memcpy(node2_p, node_p, sizeof(mesh_qsort_node_s));
        node_p->misc_data_p = NULL;
        node_p->render_parms &= ~8;
        node_p->render_parms |= BLEND_MODE_DEPTH_FIRST;
        node2_p->render_parms |= BLEND_MODE_AFTER_DEPTH;
    }

    return node_p;
}

float max_qs_x = 640.0f;
float max_qs_y = 440.0f;
float inc_qs_x = 250.0f;

/*
================
BaseRenderMgr::display_qsort_node_info
================
*/
void BaseRenderMgr::display_qsort_node_info()
{
    static unsigned int colours[8] = {DBG_WHITE, DBG_GREEN, DBG_RED, DBG_BLUE, DBG_YELLOW, DBG_PURPLE, DBG_CYAN, DBG_ORANGE};
    float tab = 16.0f;

    dbg_text_set_y(16.0f);
    dbg_text_set_tab_pos(tab);

    dbg_text_set_colour(DBG_WHITE);
    dbg_printf("%d Meshes\n", m_num_mesh_qsort_nodes);

    for (long i = 0; i < m_num_mesh_qsort_nodes; i++) {
        if (dbg_text_get_x() > max_qs_x) {
            break;
        }

        mesh_qsort_node_s *node_p = m_mesh_qsort_nodes_pp[i];
        ulong tex_id = (node_p->render_parms & 0xFFF00) >> 8;
        ulong renderer = node_p->render_parms & 7;
        ulong eye_z = (node_p->render_parms & 0xFFFFFF000000) >> 24;
        ulong blend_mode = (node_p->render_parms & BLEND_MODE_MASK) >> 20;

        dbg_text_set_colour(colours[renderer]);
        dbg_printf("BL%d RD%d TX%2d Z%4d\n", blend_mode, renderer, tex_id, eye_z);

        if (dbg_text_get_y() > max_qs_y) {
            tab += inc_qs_x;
            dbg_text_set_tab_pos(tab);
            dbg_text_set_y(16.0f);
        }
    }

    dbg_text_set_tab_pos();
    dbg_text_set_colour(DBG_WHITE);
}

/*
================
compare_qsort_nodes

For qsort: the highest render_parms first
================
*/
int compare_qsort_nodes(const mesh_qsort_node_s **node1_p, const mesh_qsort_node_s **node2_p)
{
    return (*node1_p)->render_parms > (*node2_p)->render_parms ? 1 : -1;
}

/*
================
BaseRenderMgr::sort_mesh_nodes
================
*/
void BaseRenderMgr::sort_mesh_nodes()
{
    qsort(m_mesh_qsort_nodes_pp, m_num_mesh_qsort_nodes, sizeof(mesh_qsort_node_s *),
            (int (*)(const void *, const void *)) compare_qsort_nodes);
}

/*
================
BaseRenderMgr::sort_sprite_nodes
================
*/
void BaseRenderMgr::sort_sprite_nodes()
{
    qsort(m_sprite_qsort_nodes_pp, m_num_sprite_qsort_nodes, sizeof(mesh_qsort_node_s *),
            (int (*)(const void *, const void *)) compare_qsort_nodes);
}
