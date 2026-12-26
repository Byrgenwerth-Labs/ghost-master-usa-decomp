// LevelData.cpp -- the geometry of a level as it comes from the disc: its sectors and what stands in them, and the parts of it that move by
// themselves (doors, lids, lamps)

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "List.h"
#include "LevelData.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "game.h"
#include "entity.h"
#include "CheatMgr.h"
#include "Light.h"
#include "SplineList.h"
#include "CollisionMesh.h"
#include "logging.h"

List<GeometryObject *> door_list;

/*
================
Level::create_collision_quadspace
================
*/
void Level::create_collision_quadspace()
{
    for (int i = 0; i < m_num_sectors; i++) {
        m_sectors_p[i].create_collision_quadspace();
    }
}

/*
================
Sector::create_collision_quadspace

Each object with collision triangles gets memory for a grid over them, one pointer for each cell of 50 units
================
*/
void Sector::create_collision_quadspace()
{
    Vec4 minn;
    Vec4 maxx;

    for (int i = 0; i < m_num_objects; i++) {
        GeometryObject *geom_object_p;

        minn.x = minn.y = minn.z = 10000000.0f;
        maxx.x = maxx.y = maxx.z = -10000000.0f;

        geom_object_p = &m_objects_p[i];

        if (geom_object_p->m_collision_p != NULL) {
            int x_size;
            int y_size;
            int z_size;

            for (int i2 = 0; i2 < geom_object_p->m_collision_p->get_num_tris(); i2++) {
                for (int i3 = 0; i3 < 3; i3++) {
                    Vec4 *vert_p = &geom_object_p->m_collision_p->get_collision_tri_p(i2)->m_tri_verts[i3];

                    if (minn.x > vert_p->x) {
                        minn.x = vert_p->x;
                    }
                    if (minn.y > vert_p->y) {
                        minn.y = vert_p->y;
                    }
                    if (minn.z > vert_p->z) {
                        minn.z = vert_p->z;
                    }
                    if (maxx.x < vert_p->x) {
                        maxx.x = vert_p->x;
                    }
                    if (maxx.y < vert_p->y) {
                        maxx.y = vert_p->y;
                    }
                    if (maxx.z < vert_p->z) {
                        maxx.z = vert_p->z;
                    }
                }
            }

            x_size = (int) ((maxx.x - minn.x) / 50.0f + 1.0f);
            y_size = (int) ((maxx.y - minn.y) / 50.0f + 1.0f);
            z_size = (int) ((maxx.z - minn.z) / 50.0f + 1.0f);

            if (x_size < 0) {
                x_size = -x_size;
            }
            if (y_size < 0) {
                y_size = -y_size;
            }
            if (z_size < 0) {
                z_size = -z_size;
            }

            geom_object_p->m_grid_cell_p = (GridCell *) dbg_malloc(0, sizeof(GridCell *) * x_size * y_size * z_size, 139, __FILE__, NULL);
        } else {
            geom_object_p->m_grid_cell_p = NULL;
        }
    }
}

int g_num_scene_object = 0;

/*
================
Level::relocate_pointers

Turns the offsets of the loaded file into pointers. Always returns true
================
*/
bool Level::relocate_pointers()
{
    int i;
    ubyte *base_address_p = (ubyte *) this;               // our name

    g_num_scene_object = 0;

    m_sectors_p = (Sector *) (base_address_p + (ulong) m_sectors_p);

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];               // our name

        sector_p->relocate_pointers(base_address_p);
    }

    printf("***************************\n");
    printf("* %d Objects In Scene\n", g_num_scene_object);
    printf("***************************\n");

    if (m_findpath_p != NULL) {
        m_findpath_p = (FindpathGraph *) (base_address_p + (ulong) m_findpath_p);
        m_findpath_p->relocate_pointers(base_address_p);
    }

    m_textures_p = (TextureName *) (base_address_p + (ulong) m_textures_p);

    return true;
}

/*
================
Level::load_textures

The meshes have the numbers of the level's own list of textures. Each becomes the handle of the texture that was loaded. Always returns true
================
*/
bool Level::load_textures(const char *level_name_p)
{
    ulong t;
    char file_loc[256];

    set_all_meshes_as_unconverted();

    for (t = 0; t < m_num_textures; t++) {
        char *filename_p = m_textures_p[t].m_name;        // our name

        sprintf(file_loc, "%s%s%s%s", "LEVELS\\", level_name_p, filename_p, ".TEX");

        fix_texture_mesh_texture_ids(t, texture_mgr.load_texture(file_loc, 0, false, NULL));
    }

    return true;
}

/*
================
Level::free_textures

Always returns true
================
*/
bool Level::free_textures(const char *level_name_p)
{
    ulong t;
    char *filename_p;
    char file_loc[256];

    for (t = 0; t < m_num_textures; t++) {
        filename_p = m_textures_p[t].m_name;

        sprintf(file_loc, "%s%s%s%s", "LEVELS\\", level_name_p, filename_p, ".TEX");

        if (!texture_mgr.free_texture_by_filename(file_loc)) {
            printf("Error freeing texture '%s'\n", filename_p);
        }
    }

    return true;
}

/*
================
Level::set_all_meshes_as_unconverted

Marks the texture numbers of all meshes as those of the level's list, so that none is replaced twice
================
*/
void Level::set_all_meshes_as_unconverted()
{
    int i;
    int j;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        for (j = 0; j < sector_p->m_num_objects; j++) {
            GeometryObject *obj_p = &sector_p->m_objects_p[j];    // our name

            obj_p->set_mesh_id_as_unconverted();
        }
    }
}

/*
================
Level::reset

Always returns true
================
*/
bool Level::reset()
{
    reset_destructibles();

    return true;
}

/*
================
Level::destruct_all

Everything that can break gets one step more broken. Always returns true
================
*/
bool Level::destruct_all()
{
    for (int i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];               // our name

        sector_p->destruct_all();
    }

    return true;
}

/*
================
Level::reset_destructibles

Everything is whole again. Always returns true
================
*/
bool Level::reset_destructibles()
{
    for (int i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];               // our name

        sector_p->reset_destructibles();
    }

    return true;
}

/*
================
Level::get_sector_by_name

Capitals and small letters are the same. NULL when there is none
================
*/
Sector *Level::get_sector_by_name(char *sector_name_p)
{
    Sector *sector_p = m_sectors_p;

    for (int i = 0; i < m_num_sectors; i++) {
        if (strcasecmp(sector_p->m_name, sector_name_p) == 0) {
            return sector_p;
        }

        sector_p++;
    }

    return NULL;
}

/*
================
GeometryObject::set_mesh_id_as_unconverted

Sets the highest bit of each mesh's texture number, in the broken states of the object as well
================
*/
void GeometryObject::set_mesh_id_as_unconverted()
{
    int mesh_id;
    int index;

    for (index = 0; index < m_num_lods; index++) {
        ObjectTemplate *template_p = m_lod_p[index];
        int num_meshes = template_p->m_num_meshes;

        for (mesh_id = 0; mesh_id < num_meshes; mesh_id++) {
            TriMesh *mesh_p = &template_p->m_meshes_p[mesh_id];

            mesh_p->m_texture_page |= 0x80000000;
        }
    }

    for (index = 0; index < m_num_destructibles; index++) {
        GeometryObject *obj_p = m_destructible_p[index];  // our name

        obj_p->set_mesh_id_as_unconverted();
    }
}

/*
================
Level::fix_texture_mesh_texture_ids

Each mesh with the number original_id of the level's list gets the handle new_id. Always returns true
================
*/
bool Level::fix_texture_mesh_texture_ids(int original_id, int new_id)
{
    int i;
    int j;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        for (j = 0; j < sector_p->m_num_objects; j++) {
            GeometryObject *obj_p = &sector_p->m_objects_p[j];    // our name

            obj_p->fix_mesh_ids(original_id, new_id, m_num_textures);
        }
    }

    return true;
}

/*
================
Level::run_level_gfx

Starts the effects at all places of the level that have one. Always returns true
================
*/
bool Level::run_level_gfx()
{
    int i;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];               // our name

        sector_p->load_gfx();
    }

    return true;
}

/*
================
Level::reload_gfx

Always returns true
================
*/
bool Level::reload_gfx()
{
    clear_all_effects();
    run_level_gfx();

    return true;
}

/*
================
GeometryObject::fix_mesh_ids

The same as Level::fix_texture_mesh_texture_ids for one object and its broken states. max_tex_id isn't used. Always returns true
================
*/
bool GeometryObject::fix_mesh_ids(int original_id, int new_id, int max_tex_id)
{
    int mesh_id;
    int index;

    for (index = 0; index < m_num_lods; index++) {
        ObjectTemplate *template_p = m_lod_p[index];
        int num_meshes = template_p->m_num_meshes;

        for (mesh_id = 0; mesh_id < num_meshes; mesh_id++) {
            TriMesh *mesh_p = &template_p->m_meshes_p[mesh_id];

            if (mesh_p->m_texture_page & 0x80000000) {
                if ((mesh_p->m_texture_page & 0x7FFFFFFF) == original_id) {
                    mesh_p->m_texture_page = new_id;
                }
            }
        }
    }

    for (index = 0; index < m_num_destructibles; index++) {
        GeometryObject *obj_p = m_destructible_p[index];  // our name

        obj_p->fix_mesh_ids(original_id, new_id, max_tex_id);
    }

    return true;
}

/*
================
Sector::relocate_pointers

Turns the offsets of the loaded file into pointers, and scales the radii of the lights. Always returns true
================
*/
bool Sector::relocate_pointers(ubyte *base_address_p)
{
    int i;

    if (m_portals_p != NULL) {
        m_portals_p = (WorldPortal *) (base_address_p + (ulong) m_portals_p);

        for (i = 0; i < m_num_portals; i++) {
            WorldPortal *portal_p = &m_portals_p[i];      // our name

            portal_p->relocate_pointers(base_address_p);
        }
    }

    if (m_objects_p != NULL) {
        m_objects_p = (GeometryObject *) (base_address_p + (ulong) m_objects_p);

        for (i = 0; i < m_num_objects; i++) {
            GeometryObject *object_p = &m_objects_p[i];   // our name

            g_num_scene_object++;

            object_p->relocate_pointers(base_address_p);
        }
    }

    if (m_spline_lists_p != NULL) {
        m_spline_lists_p = (SplineList *) (base_address_p + (ulong) m_spline_lists_p);

        for (i = 0; i < m_num_spline_lists; i++) {
            SplineList *spline_list_p = &m_spline_lists_p[i];

            if (spline_list_p->m_nodes_p != NULL) {
                spline_list_p->m_nodes_p = (SplineNode *) (base_address_p + (ulong) spline_list_p->m_nodes_p);
            }

            if (spline_list_p->m_target_spline_p != NULL) {
                spline_list_p->m_target_spline_p = (SplineList *) (base_address_p + (ulong) spline_list_p->m_target_spline_p);
            }
        }
    }

    if (m_lights_p != NULL) {
        m_lights_p = (StaticLight *) (base_address_p + (ulong) m_lights_p);

        for (int i = 0; i < m_num_lights; i++) {
            m_lights_p[i].m_inner_radius *= 39.6423264f;
            m_lights_p[i].m_outer_radius *= 39.6423264f;
        }
    }

    if (m_locators_p != NULL) {
        m_locators_p = (Locator *) (base_address_p + (ulong) m_locators_p);
    }

    if (m_naabb_list_p != NULL) {
        m_naabb_list_p = (NamedNAABBox *) (base_address_p + (ulong) m_naabb_list_p);
    }

    return true;
}

/*
================
Sector::load_gfx

Starts the effect of each locator that has one. Always returns true
================
*/
bool Sector::load_gfx()
{
    int i;

    for (i = 0; i < m_num_locators; i++) {
        Locator *locator_p = &m_locators_p[i];

        if (locator_p->m_type == LOC_GFX_OBJECT) {
            load_effect(locator_p->m_name, locator_p->m_position, 1, &locator_p->m_handle);
        }
    }

    return true;
}

/*
================
Sector::reset_destructibles

Always returns true
================
*/
bool Sector::reset_destructibles()
{
    for (int i = 0; i < m_num_objects; i++) {
        GeometryObject *object_p = &m_objects_p[i];       // our name

        object_p->reset_destructible_state();
    }

    return true;
}

/*
================
Sector::destruct_all

Always returns true
================
*/
bool Sector::destruct_all()
{
    for (int i = 0; i < m_num_objects; i++) {
        GeometryObject *object_p = &m_objects_p[i];       // our name

        object_p->destruct();
    }

    return true;
}

/*
================
WorldPortal::relocate_pointers

Turns the offsets of the loaded file into pointers. Always returns true
================
*/
bool WorldPortal::relocate_pointers(ubyte *base_address_p)
{
    if (m_parent_sector_p != NULL) {
        m_parent_sector_p = (Sector *) (base_address_p + (ulong) m_parent_sector_p);
    }

    if (m_target_sector_p != NULL) {
        m_target_sector_p = (Sector *) (base_address_p + (ulong) m_target_sector_p);
    }

    if (m_flipside_portal_p != NULL) {
        m_flipside_portal_p = (WorldPortal *) (base_address_p + (ulong) m_flipside_portal_p);
    }

    if (m_collision_p != NULL) {
        m_collision_p = (CollisionMesh *) (base_address_p + (ulong) m_collision_p);
        m_collision_p->relocate_tris_ptr(base_address_p);
    }

    return true;
}

/*
================
GeometryObject::relocate_pointers

Turns the offsets of the loaded file into pointers, in the broken states of the object as well. Always returns true
================
*/
bool GeometryObject::relocate_pointers(ubyte *base_address_p)
{
    int i;

    for (i = 0; i < 1; i++) {
        if (m_lod_p[i] != NULL) {
            m_lod_p[i] = (ObjectTemplate *) (base_address_p + (ulong) m_lod_p[i]);
            m_lod_p[i]->relocate_pointers(base_address_p);
        }
    }

    for (i = 0; i < 5; i++) {
        if (m_destructible_p[i] != NULL) {
            m_destructible_p[i] = (GeometryObject *) (base_address_p + (ulong) m_destructible_p[i]);
            m_destructible_p[i]->relocate_pointers(base_address_p);
        }
    }

    if (m_collision_p != NULL) {
        m_collision_p = (CollisionMesh *) (base_address_p + (ulong) m_collision_p);
        m_collision_p->relocate_tris_ptr(base_address_p);
    }

    if (m_num_psys != 0) {
        m_psys_names_p = (filename_s *) (base_address_p + (ulong) m_psys_names_p);
    }

    if (m_parent_p != NULL) {
        m_parent_p = (GeometryObject *) (base_address_p + (ulong) m_parent_p);
    }

    return true;
}

/*
================
ObjectTemplate::relocate_pointers

Turns the offsets of the loaded file into pointers. Always returns true
================
*/
bool ObjectTemplate::relocate_pointers(ubyte *base_address_p)
{
    if (m_meshes_p != NULL) {
        int i;

        m_meshes_p = (TriMesh *) (base_address_p + (ulong) m_meshes_p);

        for (i = 0; i < m_num_meshes; i++) {
            TriMesh *mesh_p = &m_meshes_p[i];             // our name

            mesh_p->relocate_pointers(base_address_p);
        }
    }

    return true;
}

/*
================
TriMesh::relocate_pointers

Always returns true
================
*/
bool TriMesh::relocate_pointers(ubyte *base_address_p)
{
    if (m_data_p != NULL) {
        m_data_p = base_address_p + (ulong) m_data_p;
    }

    return true;
}

/*
================
GeometryObject::destruct

One step more broken. false when nothing is left to break
================
*/
bool GeometryObject::destruct()
{
    if (m_num_destructibles == 0) {
        return false;
    }

    if (m_destructible_state >= m_num_destructibles) {
        return false;
    }

    m_destructible_state++;

    return true;
}

/*
================
GeometryObject::undestruct

One step back. false when the object is whole
================
*/
bool GeometryObject::undestruct()
{
    if (m_num_destructibles == 0) {
        return false;
    }

    if (m_destructible_state <= 0) {
        return false;
    }

    m_destructible_state--;

    return true;
}

/*
================
GeometryObject::reset_destructible_state

The object is whole again. Always returns true
================
*/
bool GeometryObject::reset_destructible_state()
{
    m_destructible_state = 0;

    return true;
}

/*
================
Level::render_spline_lists
================
*/
void Level::render_spline_lists()
{
    int i;
    int j;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        for (j = 0; j < sector_p->m_num_spline_lists; j++) {
            SplineList *spline_list_p = &sector_p->m_spline_lists_p[j];    // our name

            spline_list_p->render();
        }
    }
}

/*
================
Level::get_sector_spline_list

Capitals and small letters are the same. NULL when there is none
================
*/
SplineList *Level::get_sector_spline_list(const char *sector_name_p, const char *spline_list_name_p)
{
    int i;
    int j;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        if (sector_p->m_num_spline_lists != 0 && strcasecmp(sector_name_p, sector_p->m_name) == 0) {
            for (j = 0; j < sector_p->m_num_spline_lists; j++) {
                SplineList *spline_list_p = &sector_p->m_spline_lists_p[j];

                if (strcasecmp(spline_list_name_p, spline_list_p->m_name) == 0) {
                    return spline_list_p;
                }
            }
        }
    }

    return NULL;
}

/*
================
Level::get_spline_list

The first one with this name in any sector. Capitals and small letters are the same. NULL when there is none
================
*/
SplineList *Level::get_spline_list(const char *spline_list_name_p)
{
    int i;
    int j;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        if (sector_p->m_num_spline_lists != 0) {
            for (j = 0; j < sector_p->m_num_spline_lists; j++) {
                SplineList *spline_list_p = &sector_p->m_spline_lists_p[j];

                if (strcasecmp(spline_list_name_p, spline_list_p->m_name) == 0) {
                    return spline_list_p;
                }
            }
        }
    }

    return NULL;
}

/*
================
Level::get_nearest_sector_spline_list

The spline list of a sector that is nearest to point, of those that have spline_list_name_p in their name. Capitals and small letters are the same.
The current one counts as a little nearer than it is. NULL when there is none
================
*/
SplineList *Level::get_nearest_sector_spline_list(const char *sector_name_p, const Vec3 &point,
        char *spline_list_name_p, SplineList *current_spline_list_p)
{
    int i;
    int j;
    float nearest = 1000000.0f;
    SplineList *nearest_spline_list_p;
    SplineList *spline_list_p;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        if (strcasecmp(sector_name_p, sector_p->m_name) == 0) {
            for (j = 0; j < sector_p->m_num_spline_lists; j++) {
                char p1[256];
                char p2[256];

                spline_list_p = &sector_p->m_spline_lists_p[j];

                strcpy(p1, spline_list_name_p);
                strupr(p1);

                strcpy(p2, spline_list_p->m_name);
                strupr(p2);

                if (strstr(p2, p1) != NULL) {
                    const int node = spline_list_p->get_nearest_node_to_pos(point);    // our name
                    float distance = spline_list_p->get_node(node)->m_pos.distance2(point);

                    if (current_spline_list_p == spline_list_p) {
                        distance *= 0.8f;
                    }

                    if (distance < nearest) {
                        nearest_spline_list_p = spline_list_p;
                        nearest = distance;
                    }
                }
            }

            if (nearest < 1000000.0f) {
                return nearest_spline_list_p;
            }
        }
    }

    return NULL;
}

/*
================
Level::get_camera_bounding_box

The first box of the sector that the point lies in. NULL when there is none
================
*/
NamedNAABBox *Level::get_camera_bounding_box(const char *sector_name_p, const Vec3 &point)
{
    int i;
    int j;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        if (strcasecmp(sector_name_p, sector_p->m_name) == 0) {
            for (j = 0; j < sector_p->m_num_naabbs; j++) {
                if (check_point_inside_bounding_box(point, sector_p->m_naabb_list_p[j])) {
                    return &sector_p->m_naabb_list_p[j];
                }
            }
        }
    }

    return NULL;
}

/*
================
Level::check_point_inside_bounding_box

A point on a side of the box counts as outside
================
*/
bool Level::check_point_inside_bounding_box(const Vec3 &point, const NamedNAABBox &box)
{
    if (point.x > box.m_top[0].x && point.x < box.m_btm[2].x &&
            point.y < box.m_top[0].y && point.y > box.m_btm[2].y &&
            point.z > box.m_top[0].z && point.z < box.m_btm[2].z) {
        return true;
    }

    return false;
}

/*
================
Level::get_geometry_object_ptr

Looks in the sector with this name, or in all of them when sector_name_p is NULL. Capitals and small letters are the same. NULL when there is none
================
*/
GeometryObject *Level::get_geometry_object_ptr(const char *sector_name_p, const char *geom_name_p)
{
    int i;
    int j;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];

        if (sector_name_p == NULL || strcasecmp(sector_name_p, sector_p->m_name) == 0) {
            for (j = 0; j < sector_p->m_num_objects; j++) {
                GeometryObject *obj_p = &sector_p->m_objects_p[j];

                if (strcasecmp(geom_name_p, obj_p->m_name) == 0) {
                    return obj_p;
                }
            }
        }
    }

    return NULL;
}

/*
================
Level::render_naabbs
================
*/
void Level::render_naabbs()
{
    int i;

    for (i = 0; i < m_num_sectors; i++) {
        Sector *sector_p = &m_sectors_p[i];               // our name

        sector_p->render_naabbs();
    }
}

/*
================
Sector::render_naabbs
================
*/
void Sector::render_naabbs()
{
    int i;

    for (i = 0; i < m_num_naabbs; i++) {
        NamedNAABBox *naabb_p = &m_naabb_list_p[i];       // our name

        naabb_p->render();
    }
}

/*
================
NamedNAABBox::render

Draws the twelve edges of the box
================
*/
void NamedNAABBox::render()
{
    draw_world_space_line(m_top[0], m_top[1], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_top[1], m_top[2], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_top[2], m_top[3], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_top[3], m_top[0], 0x800000FF, 0x800000FF);

    draw_world_space_line(m_top[0], m_btm[0], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_top[1], m_btm[1], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_top[2], m_btm[2], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_top[3], m_btm[3], 0x800000FF, 0x800000FF);

    draw_world_space_line(m_btm[0], m_btm[1], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_btm[1], m_btm[2], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_btm[2], m_btm[3], 0x800000FF, 0x800000FF);
    draw_world_space_line(m_btm[3], m_btm[0], 0x800000FF, 0x800000FF);
}

/*
================
GeometryObject::get_current_object_p

The object itself, or the one that shows it in its broken state. lod becomes the last that this one has, if it's higher
================
*/
GeometryObject *GeometryObject::get_current_object_p(int &lod)
{
    GeometryObject *object_p = this;

    if (m_num_destructibles != 0) {
        if (m_destructible_state > 0) {
            object_p = m_destructible_p[m_destructible_state - 1];
        }
    }

    if (lod >= object_p->m_num_lods) {
        lod = object_p->m_num_lods - 1;
    }

    return object_p;
}

/*
================
GeometryObject::get_current_obj_template_p

What is drawn of the object, in the state that it's in
================
*/
ObjectTemplate *GeometryObject::get_current_obj_template_p(int lod)
{
    ObjectTemplate *template_p = get_current_object_p(lod)->m_lod_p[lod];

    if (!template_p) {
        SHUT_DOWN_WITH(1441, "LOD %d is NULL", lod);
    }

    return template_p;
}

float door_col_scale = 1.0f;                               // how bright the light on doors is

/*
================
GeometryObject::prerender_execute

Works out which lights reach the object, up to three, and gives it a light matrix from the pool. The moving lights come first. Fixed lights only
count for doors: setup_geom_obj_behaviours puts the nearest ones into m_data_segment. Always returns 1
================
*/
lbool GeometryObject::prerender_execute()
{
    if (dbg_dynamic_light_switch) {
        m_flags &= ~0x8;

        if (light_matrix_pool_size != 512) {
            lbool has_ex_lights = m_flags & 0x2000;
            int type = 0;
            long light_count = 0;
            vu1_light_matrix_s *lm_p = &light_matrix_pool[light_matrix_pool_size];

            if (has_ex_lights || (!m_data_segment[2] && !m_data_segment[3])) {
                light_list_node *list_node_p;

                // Lights that belong to it. m_data_segment has their handles
                if (has_ex_lights) {
                    for (int l = 0; l < 2; l++) {
                        DynamicLight *light_p = (DynamicLight *) object_mgr.get_object_ptr(m_data_segment[l + 2]);

                        if (light_p) {
                            if (light_count == 0) {
                                memset(lm_p, 0, sizeof(vu1_light_matrix_t));
                            }
                            set_vu1_light_matrix(lm_p, light_count, (Vec4 &) light_p->get_pos(), light_p->get_colour(), light_p->get_radius2(),
                                    light_p->get_one_over_radius2());
                            type = (ulong) &bg_light_strips >> 3;

                            light_count++;
                        }
                    }
                }

                // The others, when they are close enough
                list_node_p = light_list.Head();
                while (!light_list.IsEnd(list_node_p) && light_count < 3) {
                    DynamicLight *light_p = list_node_p->Item;

                    if (light_p->allowed_in_room(get_floor(), get_room())) {
                        if (!light_p->test_light_flag(0x2) || (m_flags & 0x1000)) {
                            float dist = light_p->get_pos().distance(m_centre);                         // our name

                            if (dist <= m_radius + light_p->get_radius()) {
                                if (light_count == 0) {
                                    memset(lm_p, 0, sizeof(vu1_light_matrix_t));
                                }
                                set_vu1_light_matrix(lm_p, light_count, (Vec4 &) light_p->get_pos(), light_p->get_colour(),
                                        light_p->get_radius2(), light_p->get_one_over_radius2());
                                type = (ulong) &bg_light_strips >> 3;

                                light_count++;
                            }
                        }
                    }

                    list_node_p = list_node_p->Next;
                }
            }

            if (!has_ex_lights && (m_data_segment[2] || m_data_segment[3])) {
                Vec4 col;
                int i;

                col.x = door_col_scale * 127.5f;
                col.y = door_col_scale * 113.5f;
                col.z = door_col_scale * 57.0f;
                col.w = 1.0f;

                for (i = 0; i < 2; i++) {
                    StaticLight *light_p = (StaticLight *) m_data_segment[i + 2];

                    if (!light_p) {
                        continue;
                    }
                    if (light_p->m_flags & 0x1) {
                        continue;
                    }

                    if (light_count == 0) {
                        memset(lm_p, 0, sizeof(vu1_light_matrix_t));
                    }

                    // A light with a colour of its own
                    if (light_p->m_flags & 0x2) {
                        col.x = light_p->m_colour.r * 0.5f * door_col_scale;
                        col.y = light_p->m_colour.g * 0.5f * door_col_scale;
                        col.z = light_p->m_colour.b * 0.5f * door_col_scale;
                        col.w = light_p->m_colour.a;
                    }

                    if (type == 0) {
                        // Its direction, turned back by the door's rotation
                        const Vec4 &pos = light_p->m_pos;                                       // our name
                        Vec4 light_dir = pos - m_centre;

                        light_dir.normalize();

                        if (m_behaviour_p && (m_flags & 0x10)) {
                            Matrix mat = m_behaviour_p->m_matrix;

                            mat.transpose();
                            mat.set_translation(Vec3(0.0f, 0.0f, 0.0f));
                            sceVu0ApplyMatrix(&light_dir.x, mat.m_elements.m_4x4, &light_dir.x);
                        }

                        set_vu1_light_matrix(lm_p, light_count, light_dir, col);
                    } else {
                        float _rad2 = light_p->m_outer_radius * 2.0f;

                        set_vu1_light_matrix(lm_p, light_count, light_p->m_pos, col, _rad2, 1.0f / _rad2);
                    }

                    light_count++;
                }
            }

            if (light_count) {
                lm_p->global_intensity = m_centre.w;
                m_light_matrix_p = lm_p;
                m_flags |= 0x8;

                light_matrix_pool_size++;
            }
        } else {
            dbg_printf("Light Matrix Pool Full\n");
            return 1;
        }
    }

    return 1;
}

/*
================
GeometryObject::add_behaviour

From now on the object moves as def_p says: its meshes get the behaviour's matrix
================
*/
void GeometryObject::add_behaviour(geom_behave_def_s *def_p)
{
    m_behaviour_p = (GeomObjBehaviour *) dbg_malloc(0, sizeof(GeomObjBehaviour), 1661, __FILE__, "GeomBehave");

    m_behaviour_p->m_num_child_objects = 0;

    m_behaviour_p->m_type = def_p->type;
    m_behaviour_p->init(this, def_p);

    if (def_p->locked) {
        m_flags |= 0x80;
    }

    attach_matrix(m_behaviour_p->m_matrix);
}

/*
================
GeometryObject::remove_behaviour

Removes the things that move with the object, too
================
*/
void GeometryObject::remove_behaviour()
{
    if (m_behaviour_p != NULL) {
        if (m_behaviour_p->m_num_child_objects != 0) {
            GeomObjChild *child_p = m_behaviour_p->m_children;
            long i = m_behaviour_p->m_num_child_objects;

            while (i--) {
                Object *const obj_p = object_mgr.get_object_ptr(child_p->m_obj_handle);    // our name

                if (obj_p != NULL) {
                    object_mgr.remove_object(obj_p, __FILE__, 1702, 0);
                    child_p++;                                                          // BUG: only advances when the child exists
                    m_behaviour_p->m_num_child_objects--;
                }
            }
        }

        dbg_free(m_behaviour_p);
        m_behaviour_p = NULL;
    }
}

/*
================
GeometryObject::apply_uv_matrix

Lays the texture onto the object from above: u and v come from x and z of each corner, seen from pivot and transformed by the matrix
================
*/
void GeometryObject::apply_uv_matrix(Matrix &matrix, Vec3 &pivot)
{
    TriMesh *mesh_p = m_lod_p[0]->m_meshes_p;
    parse_dma_s handle;

    get_vert_info_from_dma_start(handle, (QWdata *) mesh_p->m_data_p + 1, 0);

    while (get_vert_info_from_object_dma(handle)) {
        Vec4 *vert_p = handle.verts_p;
        packed_uv_s *uv_p = handle.uvs_p;

        for (int i = 0; i < handle.num_verts; i++) {
            if (handle.uvs_p) {
                Vec3 vert = *vert_p - pivot;

                vert = vert * matrix;
                uv_p->u = (int) (vert.x * 2048.0f);
                uv_p->v = (int) (vert.z * 2048.0f);
            }
            vert_p++;
            uv_p++;
        }
    }
}

/*
================
GeometryObject::has_matrix
================
*/
lbool GeometryObject::has_matrix()
{
    return m_lod_p[0]->m_meshes_p[0].m_matrix_p != NULL;
}

/*
================
GeometryObject::detach_matrix

From all meshes of the object, in its broken states as well
================
*/
void GeometryObject::detach_matrix()
{
    m_flags &= ~0x10u;

    for (int i = 0; i < 1; i++) {
        if (m_lod_p[i]) {
            ObjectTemplate *template_p = m_lod_p[i];      // our name

            for (int j = 0; j < template_p->m_num_meshes; j++) {
                template_p->m_meshes_p[j].m_matrix_p = NULL;
                template_p->m_meshes_p[j].m_flags &= ~0x10u;
            }
        }
    }

    for (int i = 0; i < 5; i++) {
        if (m_destructible_p[i]) {
            m_destructible_p[i]->detach_matrix();
        }
    }
}

/*
================
GeometryObject::attach_matrix

All meshes of the object are drawn with this matrix, in its broken states as well
================
*/
void GeometryObject::attach_matrix(Matrix &matrix)
{
    m_flags |= 0x10;

    for (int i = 0; i < 1; i++) {
        if (m_lod_p[i]) {
            ObjectTemplate *template_p = m_lod_p[i];      // our name

            for (int j = 0; j < template_p->m_num_meshes; j++) {
                template_p->m_meshes_p[j].m_matrix_p = &matrix;
                template_p->m_meshes_p[j].m_flags |= 0x10;
            }
        }
    }

    for (int i = 0; i < 5; i++) {
        if (m_destructible_p[i]) {
            m_destructible_p[i]->attach_matrix(matrix);
        }
    }
}

/*
================
GeomObjBehaviour::init

The object turns around a point that lies at pivot, seen from its centre
================
*/
void GeomObjBehaviour::init(GeometryObject *parent_p, geom_behave_def_s *def_p)
{
    m_parent_p = parent_p;

    m_centre = m_parent_p->m_centre + *(Vec4 *) def_p->pivot;
    m_pivot.w = 0.0f;                                   // BUG: sets m_pivot.w instead of m_centre.w

    m_pivot = m_parent_p->m_centre + *(Vec4 *) def_p->pivot;
    m_pivot.w = 0.0f;

    m_translate = m_parent_p->m_centre + *(Vec4 *) def_p->pivot;
    m_translate.w = 0.0f;

    m_rotate = *(Vec4 *) def_p->base_rot;
    m_rotate.w = 0.0f;
}

static int freq = 80;
static int freq_count = 0;
static float lamp_damp = 0.04f;                             // how much slower a lamp gets each frame at the end of its swing
static float lamp_range = 3.0f;                             // how far it swings, in degrees
static float lamp_rnd = 0.03f;
static Vec4 lamp_angular_vel(1.0f, 0.0f, 1.0f);
static Vec4 lamp_rotate(0.0f, 0.0f, 0.0f);
static Matrix lamp_mat;

/*
================
maintain_static_geom_obj_behaviours

Swings all the lamps of the level, together. Once each frame
================
*/
void maintain_static_geom_obj_behaviours()
{
    lamp_mat.do_glLoadIdentity();
    lamp_rotate += lamp_angular_vel;

    if (lamp_angular_vel.x > 0.0f && lamp_rotate.x > lamp_range) {
        lamp_angular_vel.x -= lamp_damp;
    }
    if (lamp_angular_vel.x < 0.0f && lamp_rotate.x < -lamp_range) {
        lamp_angular_vel.x += lamp_damp;
    }
    lamp_mat.do_glRotatef(lamp_rotate.x, Vec3(1.0f, 0.0f, 0.0f));

    if (lamp_angular_vel.z > 0.0f && lamp_rotate.z > lamp_range) {
        lamp_angular_vel.z -= lamp_damp;
    }
    if (lamp_angular_vel.z < 0.0f && lamp_rotate.z < -lamp_range) {
        lamp_angular_vel.z += lamp_damp;
    }
    if (lamp_angular_vel.z == 0.0f) {
        lamp_angular_vel.z += get_frandom_number(-1.0f, 1.0f);
    }
    lamp_mat.do_glRotatef(lamp_rotate.z, Vec3(0.0f, 0.0f, 1.0f));

    // Now and then a little push. BUG: freq_count should become 0. After the first 80 frames this comes each frame
    freq_count++;
    if (freq_count >= freq) {
        if (lamp_angular_vel.x > 0.0f) {
            lamp_angular_vel.x += get_frandom_number(0.0f, lamp_rnd);
        } else {
            lamp_angular_vel.x -= get_frandom_number(0.0f, lamp_rnd);
        }

        if (lamp_angular_vel.z > 0.0f) {
            lamp_angular_vel.z += get_frandom_number(0.0f, lamp_rnd);
        } else {
            lamp_angular_vel.z -= get_frandom_number(0.0f, lamp_rnd);
        }

        freq = 0;
    }
}

/*
================
GeomObjBehaviour::rotate_and_translate_x
================
*/
void GeomObjBehaviour::rotate_and_translate_x()
{
    m_matrix.do_glRotatef(m_rotate.x, Vec3(1.0f, 0.0f, 0.0f));
    m_matrix.set_translation(m_translate);
}

/*
================
GeomObjBehaviour::rotate_and_translate_y
================
*/
void GeomObjBehaviour::rotate_and_translate_y()
{
    m_matrix.do_glRotatef(m_rotate.y, Vec3(0.0f, 1.0f, 0.0f));
    m_matrix.set_translation(m_translate);
}

/*
================
GeomObjBehaviour::rotate_and_translate_z
================
*/
void GeomObjBehaviour::rotate_and_translate_z()
{
    m_matrix.do_glRotatef(m_rotate.z, Vec3(0.0f, 0.0f, 1.0f));
    m_matrix.set_translation(m_translate);
}

/*
================
GeomObjBehaviour::open_left_tlid

type is the state that follows when it's open
================
*/
void GeomObjBehaviour::open_left_tlid(obh_type_e type, float frames)
{
    m_rotate.z += (-91.0f - m_rotate.z) * (frames * 0.06f);

    if (m_rotate.z < -90.0f) {
        m_type = type;
    }
}

/*
================
GeomObjBehaviour::open_right_tlid

type is the state that follows when it's open
================
*/
void GeomObjBehaviour::open_right_tlid(obh_type_e type, float frames)
{
    m_rotate.z += (91.0f - m_rotate.z) * (frames * 0.06f);

    if (m_rotate.z > 90.0f) {
        m_type = type;
    }
}

/*
================
GeomObjBehaviour::open_front_tlid

type is the state that follows when it's open
================
*/
void GeomObjBehaviour::open_front_tlid(obh_type_e type, float frames)
{
    m_rotate.x += (-91.0f - m_rotate.x) * (frames * 0.06f);

    if (m_rotate.x < -90.0f) {
        m_type = type;
    }
}

/*
================
GeomObjBehaviour::open_back_tlid

type is the state that follows when it's open
================
*/
void GeomObjBehaviour::open_back_tlid(obh_type_e type, float frames)
{
    m_rotate.x += (91.0f - m_rotate.x) * (frames * 0.06f);

    if (m_rotate.x > 90.0f) {
        m_type = type;
    }
}

/*
================
GeomObjBehaviour::close_left_tlid

type is the state that follows when it's closed. That makes a sound
================
*/
void GeomObjBehaviour::close_left_tlid(obh_type_e type, float frames)
{
    Vec4 pos = m_centre;

    pos.y -= 42.0f;

    if (m_rotate.z < 0.0f) {
        m_rotate.z += (1.0f - m_rotate.z) * (frames * 0.02f);
    } else {
        m_type = type;

        sound_mgr.play_sfx(SFX_DOOR_NORMAL_CLOSE_3, 0.75f, false, pos);
    }
}

/*
================
GeomObjBehaviour::close_right_tlid

type is the state that follows when it's closed. That makes a sound
================
*/
void GeomObjBehaviour::close_right_tlid(obh_type_e type, float frames)
{
    Vec4 pos = m_centre;

    pos.y -= 42.0f;

    if (m_rotate.z > 0.0f) {
        m_rotate.z += (-1.0f - m_rotate.z) * (frames * 0.02f);
    } else {
        m_type = type;

        sound_mgr.play_sfx(SFX_DOOR_NORMAL_CLOSE_3, 0.75f, false, pos);
    }
}

/*
================
GeomObjBehaviour::close_front_tlid

type is the state that follows when it's closed. That makes a sound
================
*/
void GeomObjBehaviour::close_front_tlid(obh_type_e type, float frames)
{
    Vec4 pos = m_centre;

    pos.y -= 42.0f;

    if (m_rotate.x < 0.0f) {
        m_rotate.x += (1.0f - m_rotate.x) * (frames * 0.02f);
    } else {
        m_type = type;

        sound_mgr.play_sfx(SFX_DOOR_NORMAL_CLOSE_3, 0.75f, false, pos);
    }
}

/*
================
GeomObjBehaviour::close_back_tlid

type is the state that follows when it's closed. That makes a sound
================
*/
void GeomObjBehaviour::close_back_tlid(obh_type_e type, float frames)
{
    Vec4 pos = m_centre;

    pos.y -= 42.0f;

    if (m_rotate.x > 0.0f) {
        m_rotate.x += (-1.0f - m_rotate.x) * (frames * 0.02f);
    } else {
        m_type = type;

        sound_mgr.play_sfx(SFX_DOOR_NORMAL_CLOSE_3, 0.75f, false, pos);
    }
}

/*
================
GeomObjBehaviour::open_left_door

type is the state that follows when it's open
================
*/
void GeomObjBehaviour::open_left_door(obh_type_e type, float frames)
{
    m_rotate.y += (91.0f - m_rotate.y) * (frames * 0.06f);

    if (m_rotate.y > 90.0f) {
        m_type = type;
    }
}

/*
================
GeomObjBehaviour::open_right_door

type is the state that follows when it's open
================
*/
void GeomObjBehaviour::open_right_door(obh_type_e type, float frames)
{
    m_rotate.y += (-91.0f - m_rotate.y) * (frames * 0.06f);

    if (m_rotate.y < -90.0f) {
        m_type = type;
    }
}

/*
================
GeomObjBehaviour::close_left_door

type is the state that follows when it's closed. That makes a sound
================
*/
void GeomObjBehaviour::close_left_door(obh_type_e type, float frames)
{
    Vec4 pos = m_centre;

    pos.y -= 42.0f;

    if (m_rotate.y > 0.0f) {
        m_rotate.y += (-1.0f - m_rotate.y) * (frames * 0.02f);
    } else {
        m_type = type;

        sound_mgr.play_sfx(SFX_DOOR_NORMAL_CLOSE_3, 0.75f, false, pos);
    }
}

/*
================
GeomObjBehaviour::close_right_door

type is the state that follows when it's closed. That makes a sound
================
*/
void GeomObjBehaviour::close_right_door(obh_type_e type, float frames)
{
    Vec4 pos = m_centre;

    pos.y -= 42.0f;

    if (m_rotate.y < 0.0f) {
        m_rotate.y += (1.0f - m_rotate.y) * (frames * 0.02f);
    } else {
        m_type = type;

        sound_mgr.play_sfx(SFX_DOOR_NORMAL_CLOSE_3, 0.75f, false, pos);
    }
}

/*
================
GeomObjBehaviour::execute

Moves the object by one frame, in the way of its type. A door that's opening waits when it is open, and closes when nobody is near
================
*/
void GeomObjBehaviour::execute()
{
    Vec4 pos;
    float frames = app_timer.get_frames_passed();

    m_matrix.do_glLoadIdentity();

    switch (m_type) {
    case OBH_LANTERN:
        m_matrix = lamp_mat;
        m_matrix.set_translation(m_translate);
        break;

    case OBH_CART:
        m_rotate.y += 0.5f;
        m_matrix.do_glRotatef(m_rotate.x, Vec3(1.0f, 0.0f, 0.0f));
        m_matrix.do_glRotatef(m_rotate.y, Vec3(0.0f, 1.0f, 0.0f));
        m_matrix.do_glRotatef(m_rotate.z, Vec3(0.0f, 0.0f, 1.0f));
        m_matrix.set_translation(m_translate);
        break;

    case OBH_BALL_TEST:
        m_rotate.x += 12.0f;
        m_matrix.do_glRotatef(m_rotate.x, Vec3(1.0f, 0.0f, 0.0f));
        m_matrix.do_glRotatef(m_rotate.y, Vec3(0.0f, 1.0f, 0.0f));
        m_matrix.do_glRotatef(m_rotate.z, Vec3(0.0f, 0.0f, 1.0f));
        m_matrix.set_translation(m_translate);
        break;

    // Closed doors
    case OBH_LOPEN_DOOR_P90Z:
    case OBH_LOPEN_DOOR_N90Z:
    case OBH_ROPEN_DOOR_P90Z:
    case OBH_ROPEN_DOOR_N90Z:
    case OBH_LOPEN_DOOR_P90X:
    case OBH_LOPEN_DOOR_N90X:
    case OBH_ROPEN_DOOR_P90X:
    case OBH_ROPEN_DOOR_N90X:
    case OBH_LOPEN_FDOOR_P90Z:
    case OBH_LOPEN_FDOOR_N90Z:
    case OBH_ROPEN_FDOOR_P90Z:
    case OBH_ROPEN_FDOOR_N90Z:
    case OBH_LOPEN_FDOOR_P90X:
    case OBH_LOPEN_FDOOR_N90X:
    case OBH_ROPEN_FDOOR_P90X:
    case OBH_ROPEN_FDOOR_N90X:
    case OBH_LOPEN_SDOOR_P90X:
    case OBH_LOPEN_SDOOR_N90X:
    case OBH_ROPEN_SDOOR_P90X:
    case OBH_ROPEN_SDOOR_N90X:
    case OBH_LOPEN_SDOOR_P90Z:
    case OBH_LOPEN_SDOOR_N90Z:
    case OBH_ROPEN_SDOOR_P90Z:
    case OBH_ROPEN_SDOOR_N90Z:
        pos = m_centre;
        pos.y -= 42.0f;
        rotate_and_translate_y();
        break;

    case OBH_LOPEN_DOOR:
        open_left_door(OBH_LCLOSE_DOOR, frames);
        rotate_and_translate_y();
        break;

    case OBH_LCLOSE_DOOR:
        pos = m_centre;
        pos.y -= 42.0f;
        if (!check_actors_near(pos, 70.0f, this) && !door_stays_open(m_parent_p)) {
            close_left_door(OBH_ROPEN_DOOR_N90X, frames);
        }
        rotate_and_translate_y();
        break;

    case OBH_ROPEN_DOOR:
        open_right_door(OBH_RCLOSE_DOOR, frames);
        rotate_and_translate_y();
        break;

    case OBH_RCLOSE_DOOR:
        pos = m_centre;
        pos.y -= 42.0f;
        if (!check_actors_near(pos, 70.0f, this) && !door_stays_open(m_parent_p)) {
            close_right_door(OBH_ROPEN_DOOR_P90X, frames);
        }
        rotate_and_translate_y();
        break;

    case OBH_LOPEN_FDOOR:
        open_left_door(OBH_LWAIT_FDOOR, frames);
        rotate_and_translate_y();
        break;

    case OBH_LCLOSE_FDOOR:
        close_left_door(OBH_ROPEN_FDOOR_N90X, frames);
        rotate_and_translate_y();
        break;

    case OBH_ROPEN_FDOOR:
        open_right_door(OBH_RWAIT_FDOOR, frames);
        rotate_and_translate_y();
        break;

    case OBH_RCLOSE_FDOOR:
        close_right_door(OBH_ROPEN_FDOOR_P90X, frames);
        rotate_and_translate_y();
        break;

    case OBH_LOPEN_SDOOR:
        open_left_door(OBH_LWAIT_SDOOR, frames);
        rotate_and_translate_y();
        break;

    case OBH_LCLOSE_SDOOR:
        close_left_door(OBH_ROPEN_SDOOR_N90X, frames);
        rotate_and_translate_y();
        break;

    case OBH_ROPEN_SDOOR:
        open_right_door(OBH_RWAIT_SDOOR, frames);
        rotate_and_translate_y();
        break;

    case OBH_RCLOSE_SDOOR:
        close_right_door(OBH_ROPEN_SDOOR_P90X, frames);
        rotate_and_translate_y();
        break;

    case OBH_LWAIT_FDOOR:
    case OBH_RWAIT_FDOOR:
    case OBH_LWAIT_SDOOR:
    case OBH_RWAIT_SDOOR:
        rotate_and_translate_y();
        break;

    // Closed lids
    case OBH_LOPEN_TLID_N:
    case OBH_LOPEN_TLID_P:
    case OBH_ROPEN_TLID_N:
    case OBH_ROPEN_TLID_P:
        rotate_and_translate_z();
        break;

    case OBH_FOPEN_TLID_N:
    case OBH_FOPEN_TLID_P:
    case OBH_BOPEN_TLID_N:
    case OBH_BOPEN_TLID_P:
        rotate_and_translate_x();
        break;

    case OBH_LOPEN_TLID:
        open_left_tlid(OBH_LWAIT_TLID, frames);
        rotate_and_translate_z();
        break;

    case OBH_ROPEN_TLID:
        open_right_tlid(OBH_RWAIT_TLID, frames);
        rotate_and_translate_z();
        break;

    case OBH_FOPEN_TLID:
        open_front_tlid(OBH_FWAIT_TLID, frames);
        rotate_and_translate_x();
        break;

    case OBH_BOPEN_TLID:
        open_back_tlid(OBH_BWAIT_TLID, frames);
        rotate_and_translate_x();
        break;

    case OBH_LCLOSE_TLID:
        close_left_tlid(OBH_LOPEN_TLID_N, frames);
        rotate_and_translate_z();
        break;

    case OBH_RCLOSE_TLID:
        close_right_tlid(OBH_ROPEN_TLID_P, frames);
        rotate_and_translate_z();
        break;

    case OBH_FCLOSE_TLID:
        close_front_tlid(OBH_FOPEN_TLID_N, frames);
        rotate_and_translate_x();
        break;

    case OBH_BCLOSE_TLID:
        close_back_tlid(OBH_BOPEN_TLID_P, frames);
        rotate_and_translate_x();
        break;

    case OBH_LWAIT_TLID:
    case OBH_RWAIT_TLID:
        rotate_and_translate_z();
        break;

    case OBH_FWAIT_TLID:
    case OBH_BWAIT_TLID:
        rotate_and_translate_x();
        break;
    }
}

/*
================
check_actors_near

Is anybody close who may go through the door? The camera of an intro counts, too. A locked door only opens for those with a key
================
*/
lbool check_actors_near(Vec4 &centre, float dist, GeomObjBehaviour *behaviour)
{
    List<obj_handle>::Element *actor_node_p = npc_list.Head();
    Actor *npc_p;

    while (!npc_list.IsEnd(actor_node_p)) {
        if (game.objective()) {
            FlyByCamera *cam_p = game.objective()->get_flyby_camera_p();

            if (cam_p) {
                Vec4 pos = cam_p->get_pos();

                if (pos.distance(centre) < dist) {
                    return 1;
                }
            }
        }

        npc_p = (Actor *) object_mgr.get_object_ptr(actor_node_p->Item);
        if (npc_p) {
            Vec4 pos = npc_p->get_pos();

            if (pos.distance(centre) < dist) {
                if (!(behaviour->m_parent_p->m_flags & 0x80)
                        || (npc_p->m_can_unlock_door_callback && npc_p->m_can_unlock_door_callback(npc_p, behaviour->m_parent_p))) {
                    return 1;
                }
                return 0;
            }
        }

        actor_node_p = actor_node_p->Next;
    }

    return 0;
}

/*
================
keep_door_open

Sets or clears the mark that the door must not close by itself
================
*/
void keep_door_open(GeometryObject *door_p, lbool keep_open)
{
    door_p->m_flags &= ~GEOM_STAYS_OPEN;
    if (keep_open) {
        door_p->m_flags |= GEOM_STAYS_OPEN;
    }
}

/*
================
door_stays_open
================
*/
lbool door_stays_open(GeometryObject *door_p)
{
    return (door_p->m_flags & GEOM_STAYS_OPEN) != 0;
}

static DynamicLight *light_p = NULL;                        // nothing uses it

/*
================
GeomObjBehaviour::add_child

What stands at this locator moves with the object from now on. base_pos is the object's own place
================
*/
void GeomObjBehaviour::add_child(Vec4 &base_pos, Locator *loc_p)
{
    m_children[m_num_child_objects].m_obj_handle = loc_p->m_handle;
    m_children[m_num_child_objects].m_offset = loc_p->m_position - base_pos;
    m_num_child_objects++;
}

/*
================
GeomObjBehaviour::update_children

Moves everything that belongs to the object. pos is the object's own place without its movement
================
*/
void GeomObjBehaviour::update_children(Vec4 &pos)
{
    if (m_num_child_objects != 0) {
        GeomObjChild *child_p = m_children;               // our name
        long i = m_num_child_objects;

        while (i--) {
            Entity *ent_p = (Entity *) object_mgr.get_object_ptr(child_p->m_obj_handle);    // our name
            Vec4 new_pos = pos + child_p->m_offset;
            Vec4 trans_pos;

            transform_point(new_pos, trans_pos);
            ent_p->set_pos(*(Vec3 *) &trans_pos);

            child_p++;
        }
    }
}

/*
================
GeomObjBehaviour::transform_point

Where a point of the object is now. w of the result isn't set
================
*/
void GeomObjBehaviour::transform_point(Vec4 &point, Vec4 &result)
{
    Vec4 *pivot_p = &m_pivot;
    Vec4 vec = point - *pivot_p;

    result.x = m_matrix.m_elements.m_4x4[0][0] * vec.x +
            m_matrix.m_elements.m_4x4[1][0] * vec.y +
            m_matrix.m_elements.m_4x4[2][0] * vec.z +
            m_matrix.m_elements.m_4x4[3][0];

    result.y = m_matrix.m_elements.m_4x4[0][1] * vec.x +
            m_matrix.m_elements.m_4x4[1][1] * vec.y +
            m_matrix.m_elements.m_4x4[2][1] * vec.z +
            m_matrix.m_elements.m_4x4[3][1];

    result.z = m_matrix.m_elements.m_4x4[0][2] * vec.x +
            m_matrix.m_elements.m_4x4[1][2] * vec.y +
            m_matrix.m_elements.m_4x4[2][2] * vec.z +
            m_matrix.m_elements.m_4x4[3][2];
}

/*
================
GeomObjBehaviour::back_transform_point

Meant to be the opposite of transform_point; draws a line between the two places, too. BUG: it changes the sign of the rotation, where rows and
columns should change places
================
*/
void GeomObjBehaviour::back_transform_point(Vec4 &point, Vec4 &result)
{
    Vec4 *pivot_p = &m_pivot;
    Matrix temp = m_matrix;
    Vec4 vec = point + *pivot_p;
    Vec3 trans;

    m_matrix.get_translation(trans);
    vec -= trans;

    result.x = -temp.m_elements.m_4x4[0][0] * vec.x +
            -temp.m_elements.m_4x4[1][0] * vec.y +
            -temp.m_elements.m_4x4[2][0] * vec.z;

    result.y = -temp.m_elements.m_4x4[0][1] * vec.x +
            -temp.m_elements.m_4x4[1][1] * vec.y +
            -temp.m_elements.m_4x4[2][1] * vec.z;

    result.z = -temp.m_elements.m_4x4[0][2] * vec.x +
            -temp.m_elements.m_4x4[1][2] * vec.y +
            -temp.m_elements.m_4x4[2][2] * vec.z;

    result -= trans;

    draw_world_space_line(point, result, DBG_GREEN, DBG_GREEN);
}
