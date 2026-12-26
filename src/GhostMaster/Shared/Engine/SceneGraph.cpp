// SceneGraph.cpp -- which parts of the level are drawn: the sectors that the camera sees and the objects in them. A Tracker knows in which
// sector an entity stands

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Frustum.h"
#include "vif1.h"
#include "SceneGraph.h"
#include "LevelData.h"
#include "Object.h"
#include "entity.h"
#include "AppTimer.h"
#include "game.h"
#include "List.h"
#include "CameraMgr.h"
#include "MiniFindpath.h"
#include "Matrix.h"
#include "CollisionMesh.h"
#include "MeshDma.h"
#include "logging.h"

long light_matrix_pool_size = 0;

// name, type, base_rot, pivot, locked
geom_behave_def_t geom_behave_defs[39] = {
    { "OBJ_LAMP", OBH_LANTERN, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 15.0f, 0.0f, 1.0f }, 0 },
    { "OBJ_LAMP02", OBH_LANTERN, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 15.0f, 0.0f, 1.0f }, 0 },
    { "OBJ_DETAILTEST", OBH_BALL_TEST, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBJ_CART01", OBH_CART, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "LOD0_SWAMPY", OBH_LANTERN, { 0.0f, 65.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "LOD0_SWAMPY01", OBH_LANTERN, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 65.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_DOOR_P90Z", OBH_LOPEN_DOOR_P90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 30.0f, 1.0f }, 0 },
    { "OBH_LOPEN_DOOR_N90Z", OBH_LOPEN_DOOR_N90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 30.0f, 1.0f }, 0 },
    { "OBH_ROPEN_DOOR_P90Z", OBH_ROPEN_DOOR_P90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -30.0f, 1.0f }, 0 },
    { "OBH_ROPEN_DOOR_N90Z", OBH_ROPEN_DOOR_N90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -30.0f, 1.0f }, 0 },
    { "OBH_LOPEN_DOOR_P90X", OBH_LOPEN_DOOR_P90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { 30.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_DOOR_N90X", OBH_LOPEN_DOOR_N90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { 30.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_ROPEN_DOOR_P90X", OBH_ROPEN_DOOR_P90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { -30.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_ROPEN_DOOR_N90X", OBH_ROPEN_DOOR_N90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { -30.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_FDOOR_P90Z", OBH_LOPEN_FDOOR_P90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 30.0f, 1.0f }, 0 },
    { "OBH_LOPEN_FDOOR_N90Z", OBH_LOPEN_FDOOR_N90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 30.0f, 1.0f }, 0 },
    { "OBH_ROPEN_FDOOR_P90Z", OBH_ROPEN_FDOOR_P90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 3.0f, 0.0f, -16.0f, 1.0f }, 0 },
    { "OBH_ROPEN_FDOOR_N90Z", OBH_ROPEN_FDOOR_N90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -30.0f, 1.0f }, 0 },
    { "OBH_LOPEN_FDOOR_P90X", OBH_LOPEN_FDOOR_P90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { 16.0f, 0.0f, 3.0f, 1.0f }, 0 },
    { "OBH_LOPEN_FDOOR_N90X", OBH_LOPEN_FDOOR_N90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { 30.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_ROPEN_FDOOR_P90X", OBH_ROPEN_FDOOR_P90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { -16.0f, 0.0f, -3.0f, 1.0f }, 0 },
    { "OBH_ROPEN_FDOOR_N90X", OBH_ROPEN_FDOOR_N90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { -30.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_SDOOR_P90X", OBH_LOPEN_SDOOR_P90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { -7.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_SDOOR_N90X", OBH_LOPEN_SDOOR_N90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { -9.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_ROPEN_SDOOR_P90X", OBH_ROPEN_SDOOR_P90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { 8.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_ROPEN_SDOOR_N90X", OBH_ROPEN_SDOOR_N90X, { 0.0f, 0.0f, 0.0f, 1.0f }, { 10.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_SDOOR_P90Z", OBH_LOPEN_SDOOR_P90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_SDOOR_N90Z", OBH_LOPEN_SDOOR_N90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 7.0f, 1.0f }, 0 },
    { "OBH_ROPEN_SDOOR_P90Z", OBH_ROPEN_SDOOR_P90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -10.0f, 1.0f }, 0 },
    { "OBH_ROPEN_SDOOR_N90Z", OBH_ROPEN_SDOOR_N90Z, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_TLID_P", OBH_LOPEN_TLID_P, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_LOPEN_TLID_N", OBH_LOPEN_TLID_N, { 0.0f, 0.0f, 0.0f, 1.0f }, { -9.0f, 0.0f, -2.0f, 1.0f }, 0 },
    { "OBH_ROPEN_TLID_P", OBH_ROPEN_TLID_P, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_ROPEN_TLID_N", OBH_ROPEN_TLID_N, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_FOPEN_TLID_P", OBH_FOPEN_TLID_P, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_FOPEN_TLID_N", OBH_FOPEN_TLID_N, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, -2.0f, -9.0f, 1.0f }, 0 },
    { "OBH_BOPEN_TLID_P", OBH_BOPEN_TLID_P, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { "OBH_BOPEN_TLID_N", OBH_BOPEN_TLID_N, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { NULL, OBH_CART, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 }
};

vu1_light_matrix_t light_matrix_pool[512];

SceneGraph g_scene_graph;

Sprite test_sprite;

/*
================
test_sphere_frustum_intersection

Does the camera see the sphere? The planes point outwards. The second one, the far plane, isn't tested
================
*/
intersect_code_e test_sphere_frustum_intersection(Vec4 &centre, float rad)
{
    long inter = 0;

    for (long plane = 0; plane < 6; plane++) {
        if (plane != 1) {
            float dist = camera_mgr.get_frustum_plane(plane)->planedist((Vec3) centre);

            if (dist > rad) {
                return INTER_OUTSIDE;
            }
            if (dist >= -rad) {
                inter++;
            }
        }
    }
    return inter == 0 ? INTER_INSIDE : INTER_INTERSECT;
}

/*
================
test_sphere_guardband_frustum_intersection

The same for the wider frustum around the view, inside of which the graphics chip can cut off triangles by itself
================
*/
intersect_code_e test_sphere_guardband_frustum_intersection(Vec4 &centre, float rad)
{
    long inter = 0;

    for (long plane = 0; plane < 6; plane++) {
        if (plane != 1) {
            float dist = camera_mgr.get_guardband_frustum_plane(plane)->planedist((Vec3) centre);

            if (dist > rad) {
                return INTER_OUTSIDE;
            }
            if (dist >= -rad) {
                inter++;
            }
        }
    }
    return inter == 0 ? INTER_INSIDE : INTER_INTERSECT;
}

/*
================
test_sphere_guardband_frustum_intersection

clip_code gets a bit for each plane that cuts the sphere, or all bits when the sphere lies outside
================
*/
intersect_code_e test_sphere_guardband_frustum_intersection(Vec4 &centre, float rad, u_int &clip_code)
{
    u_int field = 1;

    clip_code = 0;

    long inter = 0;

    for (long plane = 0; plane < 6; plane++) {
        if (plane != 1) {
            float dist = camera_mgr.get_guardband_frustum_plane(plane)->planedist((Vec3) centre);

            if (dist > rad) {
                clip_code = 0xFFFFFFFF;
                return INTER_OUTSIDE;
            }
            if (dist >= -rad) {
                clip_code |= field;
                inter++;
            }
        }
        field <<= 1;
    }
    return inter == 0 ? INTER_INSIDE : INTER_INTERSECT;
}

/*
================
MeshDma::check_integrity

Ends the game when a mesh's packets are broken: each unpack must have a call of the vector unit's program behind it, and all of them
together must be as long as the DMA tag says
================
*/
void MeshDma::check_integrity()
{
    u_int dma_qwc = ((sceDmaTag *) get_dma_p())->qwc;

    u_int *unpack_p = get_dma_p()[1].ui32;

    u_int acc_byte_size = 0;

    for (long i = 0; i < m_num_unpacks; i++) {
        // The third byte of an unpack is its number of quadwords
        u_int qwc = *unpack_p >> 16 & 0xFF;
        u_int *mscnt_p = &unpack_p[qwc * 4 + 1];

        acc_byte_size += 4;
        if (*mscnt_p != 0x17000000) {                   // MSCNT
            SHUT_DOWN("**** MISSING MICRO CODE CALL ****\n", 666);
        }
        acc_byte_size += qwc * 16;

        acc_byte_size += 4;

        unpack_p = mscnt_p + 1;
    }

    if (m_num_unpacks & 1) {
        acc_byte_size += 8;
    }

    if (acc_byte_size != dma_qwc * 16) {
        SHUT_DOWN("**** DMA QWC SIZE MISMATCH ****\n", 679);
    }
}

/*
================
MeshDma::add_to_vif_chain

For the background: starts its program on the vector unit, then sends the mesh
================
*/
void MeshDma::add_to_vif_chain(Vif1_packet &vif1, long render_mode, u_int clip_code)
{
    vif1.start_tag(1, 0, NULL);
    vif1.add_data((ulong) &bg_db_flip >> 3 | 0x14000000);                       // MSCAL
    vif1.add_nop();

    vif1.add_data((int) render_mode | 0x4000000);                               // ITOP
    vif1.add_data((ulong) vu1_bg_render_table[1] | 0x15000000);                 // MSCALF
    vif1.add_nop(2);
    vif1.end_tag();

    add_to_vif_chain(vif1, clip_code);
}

/*
================
MeshDma::add_to_vif_chain

Adds a call of the mesh's packets to the chain. The vector unit gets the clip code with them
================
*/
void MeshDma::add_to_vif_chain(Vif1_packet &vif1, u_int clip_code)
{
    vif1.start_tag(5, 0, (void *) ((ulong) get_dma_p() & 0xFFFFFFF));
    vif1.add_data((clip_code & 0x3F) | 0x4000000);                              // ITOP
    vif1.add_nop();
    vif1.end_tag();
}

/*
================
MeshDma::update_unpack_addresses

Does nothing in the release. BUG: it returns nothing, either
================
*/
long MeshDma::update_unpack_addresses(long current_unpack_base)
{
}

/*
================
Tracker::operator new
================
*/
void *Tracker::operator new(size_t size)
{
    return global_new_heap.allocate("Tracker", size);
}

/*
================
Tracker::operator delete
================
*/
void Tracker::operator delete(void *mem_p)
{
    global_new_heap.free(mem_p);
}

/*
================
Tracker::Tracker

Finds the sector of the entity at once
================
*/
Tracker::Tracker(Entity *entity_p)
{
    m_entity_p = entity_p;
    m_in_sector_p = NULL;

    update_pos_and_centre();
    do_move();
}

/*
================
Tracker::~Tracker
================
*/
Tracker::~Tracker()
{
}

/*
================
Tracker::get_default_sector

The sector for everything that isn't in one
================
*/
Sector *Tracker::get_default_sector()
{
    return g_scene_graph.m_sectors_p[0];
}

/*
================
find_findpath_face_intersection

The first of the level's walkable faces that the line from start to end goes through from above, or NULL. intersection becomes the point
where it does so
================
*/
FpFace *find_findpath_face_intersection(Vec4 &start, Vec4 &end, Vec4 &intersection)
{
    FpFace *intersect_faces[128];
    Vec4 intersect_intersections[128];

    FindpathGraph *findpath_p = g_scene_graph.get_findpath_p();    // our name

    if (!findpath_p) {
        printf("No Findpath Graph found!\n...");
        return NULL;
    }

    Vec4 dir = end - start;

    dir.normalize3();

    Vec4 linev0 = start;
    Vec4 linev1 = end;

    // All the faces that it goes through
    FpFace *face_p = findpath_p->faces_p;
    Vec4 *verts_p = findpath_p->verts_p;
    int face_count = findpath_p->num_faces;
    int intersect_index = 0;

    while (face_count--) {
        float dot1 = linev0.dot3(face_p->face_plane) + face_p->face_plane.w;
        float dot2 = linev1.dot3(face_p->face_plane) + face_p->face_plane.w;

        // From the front to the back
        if (dot1 >= 0.0f && dot2 < 0.0f) {
            float ratio = dot1 / (dot1 - dot2);
            Vec4 intersection;

            intersection.set((1.0f - ratio) * linev0.x + ratio * linev1.x, (1.0f - ratio) * linev0.y + ratio * linev1.y,
                    (1.0f - ratio) * linev0.z + ratio * linev1.z, 1.0f);

            // Inside of all its edges?
            int i;

            for (i = 0; i < face_p->number_of_vertices; i++) {
                Vec4 *curr_vert_p = &verts_p[face_p->vertex_offset_p[i]];
                Vec4 temp_intersection = intersection - *curr_vert_p;

                if (temp_intersection.dot3(face_p->edge_planes_p[i]) < 0.0f) {
                    break;
                }
            }

            if (i == face_p->number_of_vertices) {
                intersect_faces[intersect_index] = face_p;
                intersect_intersections[intersect_index] = intersection;
                intersect_index++;

                // BUG: the 129th has been written behind the end by then
                if (intersect_index > 128) {
                    SHUT_DOWN("More than 128 intersections!!!\n", 946);
                }
            }
        }
        face_p++;
    }

    // The closest of them
    float dist = 10000000.0f;

    face_p = NULL;
    while (intersect_index) {
        intersect_index--;

        float distance = start.distance(intersect_intersections[intersect_index]);    // our name

        if (distance < dist) {
            face_p = intersect_faces[intersect_index];
            intersection = intersect_intersections[intersect_index];
            dist = distance;
        }
    }

    return face_p;
}

/*
================
Tracker::pos_to_unique_sector

The sector of the floor up to 100 units below this place, or else one whose box contains it, or else the one with the nearest portal
================
*/
Sector *Tracker::pos_to_unique_sector(const Vec4 &pos)
{
    Sector **sector_pp;
    float min;
    Sector *sec_p;

    {
        Vec4 start = pos;
        Vec4 end = pos;
        Sector *sector_p = NULL;
        Vec4 intersection;
        FpFace *face_p;

        end.y -= 100.0f;

        face_p = find_findpath_face_intersection(start, end, intersection);

        if (face_p) {
            sector_p = get_sector_from_floor_and_room(face_p->zone_poly_p->floor, face_p->zone_poly_p->room);
        }

        if (sector_p) {
            return sector_p;
        }
    }

    sector_pp = &g_scene_graph.m_sectors_p[g_scene_graph.m_num_sectors - 1];

    for (long i = g_scene_graph.m_num_sectors - 1; i >= 0; i--) {
        Sector *sector_p = *sector_pp;

        if (pos.x >= sector_p->m_bounding_box[0].x && pos.y >= sector_p->m_bounding_box[0].y &&
                pos.z >= sector_p->m_bounding_box[0].z && pos.x < sector_p->m_bounding_box[1].x &&
                pos.y < sector_p->m_bounding_box[1].y && pos.z < sector_p->m_bounding_box[1].z) {
            return sector_p;
        }

        sector_pp--;
    }

    sector_pp = g_scene_graph.m_sectors_p;
    min = 99999999999.0f;
    sec_p = NULL;

    for (long i = 0; i < g_scene_graph.m_num_sectors; i++) {
        Sector *sector_p = *sector_pp;

        for (long p = 0; p < sector_p->m_num_portals; p++) {
            float dist = pos.distance2(sector_p->m_portals_p[p].m_verts[0]);    // our name

            if (dist < min) {
                min = dist;
                sec_p = sector_p;
            }
        }

        sector_pp++;
    }

    return sec_p;
}

/*
================
Tracker::display_debug_info
================
*/
void Tracker::display_debug_info()
{
    dbg_printf("Tracker: Sector %s\n", m_in_sector_p->get_name());
    dbg_printf("Tracker: Pos %0.2f %0.2f %0.2f Rad %0.2f\n", m_pos.x, m_pos.y, m_pos.z, m_radius);
}

/*
================
Tracker::debug_draw
================
*/
void Tracker::debug_draw()
{
    if (m_in_sector_p) {
        char share_string[32] = "";

        dbg_printf(m_pos, "%s\n@ %0.2f,%0.2f,%0.2f\nRad %0.2f\n%s\n",
                m_entity_p->get_name(), m_pos.x, m_pos.y, m_pos.z, m_radius, share_string);
    } else {
        dbg_printf(m_pos, "%s\n@ %0.2f,%0.2f,%0.2f\nRad %0.2f\nNo Sector\n",
                m_entity_p->get_name(), m_pos.x, m_pos.y, m_pos.z, m_radius);
    }
}

/*
================
Tracker::remove_from_sector
================
*/
void Tracker::remove_from_sector()
{
    m_in_sector_p = NULL;
}

/*
================
Tracker::update_pos_and_centre

Also notes that the camera sees the entity in this frame
================
*/
void Tracker::update_pos_and_centre()
{
    if (m_entity_p) {
        if (!m_in_sector_p) {
            m_pos = m_entity_p->get_pos();
            m_radius = 10.0f;
        } else {
            m_pos = m_entity_p->get_rendered_centre();
            m_radius = m_entity_p->get_rendered_radius();
        }

        if (test_sphere_frustum_intersection(m_pos, m_radius) != INTER_OUTSIDE) {
            m_entity_p->set_last_gameloop_visible(app_timer.get_num_gameloops());
        }
    }
}

/*
================
Tracker::do_move

Looks for a sector only when there is none yet
================
*/
void Tracker::do_move()
{
    update_pos_and_centre();

    if (!m_in_sector_p) {
        m_in_sector_p = pos_to_unique_sector(m_pos);
    }

    if (!m_in_sector_p) {
        m_in_sector_p = get_default_sector();
        printf("\nTRACKER WARNING!!!\nCouldn't find sector For '%s' Using Default Sector\n\n", m_entity_p->get_name());
    }

    m_last_pos = m_pos;
}

/*
================
SceneGraph::init

Does nothing in the release
================
*/
void SceneGraph::init(long node_max, long sgo_max)
{
}

/*
================
SceneGraph::object_is_door

By its name: see setup_geom_obj_behaviours
================
*/
lbool SceneGraph::object_is_door(char *name)
{
    lbool door = 0;

    if (name[7] == 'D' || name[7] == 'd') {
        if (name[9] == 'L' || name[9] == 'l' || name[9] == 'R' || name[9] == 'r') {
            if (name[10] == '+' || name[10] == '-') {
                if (name[13] == 'Z' || name[13] == 'z' || name[13] == 'X' || name[13] == 'x') {
                    door = 1;
                }
            }
        }
    }

    return door;
}

/*
================
SceneGraph::remove_geom_obj_behaviours
================
*/
void SceneGraph::remove_geom_obj_behaviours()
{
    for (long sector = 0; sector < m_num_sectors; sector++) {
        Sector *sector_p = &m_level_p->m_sectors_p[sector];
        GeometryObject *instances_p = sector_p->m_objects_p;

        for (long i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = instances_p[i];      // our name

            object.remove_behaviour();
        }
    }

    door_list.Reset();
}

/*
================
find_closest_light

NULL when the sector has no light
================
*/
StaticLight *find_closest_light(Sector *sector_p, Vec4 pos)
{
    StaticLight *light_p = sector_p->get_light_p(0);
    StaticLight *closest_p = NULL;
    float closest = 9999999.0f;

    for (int i = 0; i < sector_p->m_num_lights; i++) {
        float dist = pos.distance(light_p->m_pos);        // our name

        if (dist < closest) {
            closest_p = light_p;
            closest = dist;
        }

        light_p++;
    }

    return closest_p;
}

/*
================
SceneGraph::check_if_door_is_locked

A locked door has LOCK in its name
================
*/
lbool SceneGraph::check_if_door_is_locked(GeometryObject &object)
{
    return stristr(object.m_name, "LOCK") != NULL;
}

/*
================
SceneGraph::get_level_pivot_adjust

How far the hinges of the doors lie from their centre in this level
================
*/
float SceneGraph::get_level_pivot_adjust()
{
    switch (game.get_level_number()) {
    case LEVEL_FRAT_BOYZ:
        return 35.0f;
    case LEVEL_FREE_WILLY_AND_BILLY:
        return 29.0f;
    default:
        break;
    }

    return 30.0f;
}

/*
================
SceneGraph::adjust_geom_behave_defs

Puts the level's distance into the pivot of a definition, on the same side as before
================
*/
void SceneGraph::adjust_geom_behave_defs(int num)
{
    for (int i = 0; i < 3; i++) {
        if (geom_behave_defs[num].pivot[i] != 0.0f) {
            if (geom_behave_defs[num].pivot[i] > 0.0f) {
                geom_behave_defs[num].pivot[i] = get_level_pivot_adjust();
            } else {
                geom_behave_defs[num].pivot[i] = -get_level_pivot_adjust();
            }
        }
    }
}

/*
================
SceneGraph::setup_geom_obj_behaviours

Gives each object that moves its behaviour. The names of doors tell all about them: in OBJ_...D.L+..Z, for example, the eighth letter is the kind
of door (D a door, F, S one that slides, T a lid), then come the side that it's fixed at, the direction it opens in and the axis along
which its pivot lies. Every other object gets a behaviour when the table has its name
================
*/
void SceneGraph::setup_geom_obj_behaviours()
{
    for (long sector = 0; sector < m_num_sectors; sector++) {
        Sector *sector_p = &m_level_p->m_sectors_p[sector];
        GeometryObject *instances_p = sector_p->m_objects_p;

        for (long i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = instances_p[i];
            lbool door = 0;

            // Doors that can be locked
            if (object.m_name[7] == 'D' || object.m_name[7] == 'd') {
                if (object.m_name[9] == 'L' || object.m_name[9] == 'l') {
                    if (object.m_name[10] == '+') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            geom_behave_defs[6].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[6].locked = 1;
                            }
                            adjust_geom_behave_defs(6);

                            object.add_behaviour(&geom_behave_defs[6]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            geom_behave_defs[10].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[10].locked = 1;
                            }
                            adjust_geom_behave_defs(10);

                            object.add_behaviour(&geom_behave_defs[10]);
                            door = 1;
                        }
                    } else if (object.m_name[10] == '-') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            geom_behave_defs[7].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[7].locked = 1;
                            }
                            adjust_geom_behave_defs(7);

                            object.add_behaviour(&geom_behave_defs[7]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            geom_behave_defs[11].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[11].locked = 1;
                            }
                            adjust_geom_behave_defs(11);

                            object.add_behaviour(&geom_behave_defs[11]);
                            door = 1;
                        }
                    }
                } else if (object.m_name[9] == 'R' || object.m_name[9] == 'r') {
                    if (object.m_name[10] == '+') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            geom_behave_defs[8].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[8].locked = 1;
                            }
                            adjust_geom_behave_defs(8);

                            object.add_behaviour(&geom_behave_defs[8]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            geom_behave_defs[12].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[12].locked = 1;
                            }
                            adjust_geom_behave_defs(12);

                            object.add_behaviour(&geom_behave_defs[12]);
                            door = 1;
                        }
                    } else if (object.m_name[10] == '-') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            geom_behave_defs[9].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[9].locked = 1;
                            }
                            adjust_geom_behave_defs(9);

                            object.add_behaviour(&geom_behave_defs[9]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            geom_behave_defs[13].locked = 0;
                            if (check_if_door_is_locked(object)) {
                                geom_behave_defs[13].locked = 1;
                            }
                            adjust_geom_behave_defs(13);

                            object.add_behaviour(&geom_behave_defs[13]);
                            door = 1;
                        }
                    }
                }

                if (door) {
                    door_list.AddToHead(&object);
                }
            }

            // A kind of door that remembers the light next to it
            if (object.m_name[7] == 'F' || object.m_name[7] == 'f') {
                if (object.m_name[9] == 'L' || object.m_name[9] == 'l') {
                    if (object.m_name[10] == '+') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[14]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[18]);
                            door = 1;
                        }
                    } else if (object.m_name[10] == '-') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[15]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[19]);
                            door = 1;
                        }
                    }
                } else if (object.m_name[9] == 'R' || object.m_name[9] == 'r') {
                    if (object.m_name[10] == '+') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[16]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[20]);
                            door = 1;
                        }
                    } else if (object.m_name[10] == '-') {
                        if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[17]);
                            door = 1;
                        } else if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[21]);
                            door = 1;
                        }
                    }
                }

                if (door) {
                    object.m_data_segment[2] = (int) find_closest_light(sector_p, object.m_centre);
                    door_list.AddToHead(&object);
                }
            }

            // Doors that slide
            if (object.m_name[7] == 'S' || object.m_name[7] == 's') {
                if (object.m_name[9] == 'L' || object.m_name[9] == 'l') {
                    if (object.m_name[10] == '+') {
                        if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[22]);
                            door = 1;
                        } else if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[26]);
                            door = 1;
                        }
                    } else if (object.m_name[10] == '-') {
                        if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[23]);
                            door = 1;
                        } else if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[27]);
                            door = 1;
                        }
                    }
                } else if (object.m_name[9] == 'R' || object.m_name[9] == 'r') {
                    if (object.m_name[10] == '+') {
                        if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[24]);
                            door = 1;
                        } else if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[28]);
                            door = 1;
                        }
                    } else if (object.m_name[10] == '-') {
                        if (object.m_name[13] == 'X' || object.m_name[13] == 'x') {
                            object.add_behaviour(&geom_behave_defs[25]);
                            door = 1;
                        } else if (object.m_name[13] == 'Z' || object.m_name[13] == 'z') {
                            object.add_behaviour(&geom_behave_defs[29]);
                            door = 1;
                        }
                    }
                }

                if (door) {
                    door_list.AddToHead(&object);
                }
            }

            // Lids. They open to the left, right, front or back
            if (object.m_name[7] == 'T' || object.m_name[7] == 't') {
                if (object.m_name[9] == 'L' || object.m_name[9] == 'l') {
                    if (object.m_name[10] == '+') {
                        object.add_behaviour(&geom_behave_defs[30]);
                        door = 1;
                    } else if (object.m_name[10] == '-') {
                        object.add_behaviour(&geom_behave_defs[31]);
                        door = 1;
                    }
                } else if (object.m_name[9] == 'R' || object.m_name[9] == 'r') {
                    if (object.m_name[10] == '+') {
                        object.add_behaviour(&geom_behave_defs[32]);
                        door = 1;
                    } else if (object.m_name[10] == '-') {
                        object.add_behaviour(&geom_behave_defs[33]);
                        door = 1;
                    }
                } else if (object.m_name[9] == 'F' || object.m_name[9] == 'f') {
                    if (object.m_name[10] == '+') {
                        object.add_behaviour(&geom_behave_defs[34]);
                        door = 1;
                    } else if (object.m_name[10] == '-') {
                        object.add_behaviour(&geom_behave_defs[35]);
                        door = 1;
                    }
                } else if (object.m_name[9] == 'B' || object.m_name[9] == 'b') {
                    if (object.m_name[10] == '+') {
                        object.add_behaviour(&geom_behave_defs[36]);
                        door = 1;
                    } else if (object.m_name[10] == '-') {
                        object.add_behaviour(&geom_behave_defs[37]);
                        door = 1;
                    }
                }

                if (door) {
                    door_list.AddToHead(&object);
                }
            }

            if (!door) {
                geom_behave_def_s *def_p = geom_behave_defs;

                while (def_p->obj_name_p) {
                    if (strcasecmp(object.m_name, def_p->obj_name_p) == 0) {
                        object.add_behaviour(def_p);
                        break;
                    }
                    def_p++;
                }
            }
        }
    }
}

/*
================
SceneGraph::create

Prepares a level that has just been loaded: a sphere around each sector, the marks in the flags of the objects, and the table of the fetters
(things that a ghost can be bound to)
================
*/
void SceneGraph::create(Level *level_p)
{
    m_level_p = level_p;

    m_num_sectors = level_p->m_num_sectors;

    // The centre of a sector is the average of those of its objects, and the radius reaches around the farthest of them
    for (long sector = 0; sector < m_num_sectors; sector++) {
        m_sectors_p[sector] = &level_p->m_sectors_p[sector];

        m_sector_radii[sector].x = m_sector_radii[sector].y = m_sector_radii[sector].z = m_sector_radii[sector].w = 0.0f;

        for (int i2 = 0; i2 < m_sectors_p[sector]->m_num_objects; i2++) {
            m_sector_radii[sector] += m_sectors_p[sector]->m_objects_p[i2].m_centre;
        }

        // Each centre has w = 1, so w is their number now
        m_sector_radii[sector] /= m_sector_radii[sector].w;
        m_sector_radii[sector].w = 0.0f;

        for (int i2 = 0; i2 < m_sectors_p[sector]->m_num_objects; i2++) {
            float rad = m_sector_radii[sector].distance(m_sectors_p[sector]->m_objects_p[i2].m_centre)
                    + m_sectors_p[sector]->m_objects_p[i2].m_radius;

            if (m_sector_radii[sector].w < rad) {
                m_sector_radii[sector].w = rad;
            }
        }
    }

    // The objects get their floor (the four highest bits of the flags) and room (the four below). The numbers are still those of the file here:
    // the last loop works them out from the name
    for (int i = 0; i < m_num_sectors; i++) {
        Sector &sector = *m_sectors_p[i];
        int floor = sector.m_floor;
        int room = sector.m_room;

        for (int i2 = 0; i2 < sector.m_num_objects; i2++) {
            GeometryObject &object = sector.m_objects_p[i2];    // our name

            object.m_flags |= (room << 24) | (floor << 28);
        }
    }

    for (int i = 0; i < m_num_sectors; i++) {
        for (int i2 = 0; i2 < m_sectors_p[i]->m_num_objects; i2++) {
            char name[64];

            strcpy(name, m_sectors_p[i]->m_objects_p[i2].m_name);
            strupr(name);

            if (strstr(name, "WALL1")) {
                m_sectors_p[i]->m_objects_p[i2].m_flags |= 0x2;
            } else if (strstr(name, "WALL2")) {
                m_sectors_p[i]->m_objects_p[i2].m_flags |= 0x4;
            }
        }
    }

    m_num_fetters = 0;

    for (int i = 0; i < m_num_sectors; i++) {
        for (int i2 = 0; i2 < m_sectors_p[i]->m_num_objects; i2++) {
            if (m_sectors_p[i]->m_objects_p[i2].m_name[7] == 'F' || m_sectors_p[i]->m_objects_p[i2].m_name[7] == 'f') {
                m_num_fetters++;
                m_sectors_p[i]->m_objects_p[i2].m_flags |= 0x8;
            }
        }
    }

    m_fetters_p = (fetter_s *) dbg_malloc(0, m_num_fetters * sizeof(fetter_s), 2109, __FILE__, "Fetters");

    int index_fetters = 0;

    for (int i = 0; i < m_num_sectors; i++) {
        // The name of a sector has its floor (one digit) and its room (two)
        int floor = m_sectors_p[i]->m_name[4] - '0';
        int room = (m_sectors_p[i]->m_name[6] - '0') * 10 + (m_sectors_p[i]->m_name[7] - '0');

        m_sectors_p[i]->m_floor = floor;
        m_sectors_p[i]->m_room = room;

        for (int i2 = 0; i2 < m_sectors_p[i]->m_num_objects; i2++) {
            int fcount = 0;

            if (m_sectors_p[i]->m_objects_p[i2].m_name[7] == 'F' || m_sectors_p[i]->m_objects_p[i2].m_name[7] == 'f') {
                m_fetters_p[index_fetters].fetter = get_fetter(&m_sectors_p[i]->m_objects_p[i2].m_name[7], fcount, NULL);

                m_fetters_p[index_fetters].object_p = &m_sectors_p[i]->m_objects_p[i2];

                m_fetters_p[index_fetters].floor = floor;
                m_fetters_p[index_fetters].room = room;

                // The locator with the same name behind the first letters
                int i3;
                lbool match = 0;

                for (i3 = 0; i3 < m_sectors_p[i]->m_num_locators; i3++) {
                    if (strcasecmp(&m_sectors_p[i]->m_objects_p[i2].m_name[5], &m_sectors_p[i]->m_locators_p[i3].m_name[4]) == 0) {
                        match = 1;
                        break;
                    }
                }

                if (match) {
                    m_fetters_p[index_fetters].locator_p = &m_sectors_p[i]->m_locators_p[i3];
                } else {
                    m_fetters_p[index_fetters].locator_p = NULL;
                }

                m_fetters_p[index_fetters].sector_p = m_sectors_p[i];

                index_fetters++;
            }
        }
    }
}

/*
================
SceneGraph::destroy
================
*/
void SceneGraph::destroy()
{
    dbg_free(m_fetters_p);
    m_fetters_p = NULL;
    m_num_fetters = 0;

    m_num_sectors = 0;

    m_level_p = NULL;
}

/*
================
SceneGraph::debug_process

Begins to count anew in each frame
================
*/
void SceneGraph::debug_process()
{
    m_number_of_full_clipped_drawn = m_number_of_guardband_clipped_drawn = m_number_of_not_clipped_drawn = m_num_visible_portals = 0;
}

/*
================
SceneGraph::render

Draws what the camera sees of the level
================
*/
void SceneGraph::render()
{
    light_matrix_pool_size = 0;

    debug_process();

    maintain_static_geom_obj_behaviours();

    for (int i = 0; i < g_scene_graph.m_num_sectors; i++) {
        if (g_scene_graph.m_sectors_p[i]) {
            render_sector(i);
        }
    }
}

/*
================
SceneGraph::render_sector

Draws the objects of a sector that the camera sees, each with the renderer that it needs: 0 when nothing has to be cut off, 1 when it may reach
the near plane, 2 when it reaches out of the wider frustum
================
*/
void SceneGraph::render_sector(int sector)
{
    Sector *sector_p;
    GeometryObject *object_p;

    if (!dbg_draw_world_switch) {
        return;
    }

    if (test_sphere_frustum_intersection(m_sector_radii[sector], m_sector_radii[sector].w) == INTER_OUTSIDE) {
        return;
    }

    sector_p = m_sectors_p[sector];
    object_p = sector_p->m_objects_p;

    for (int object = 0; object < sector_p->m_num_objects; object++, object_p++) {
        if (object_p->m_flags & GEOM_HIDDEN) {
            continue;
        }

        Vec4 centre = object_p->m_centre;
        float radius = object_p->m_radius;
        intersect_code_e code;

        if (object_p->m_behaviour_p) {
            object_p->m_behaviour_p->execute();
            object_p->m_behaviour_p->transform_point(object_p->m_centre, centre);
            object_p->m_behaviour_p->update_children(object_p->m_centre);
        }

        code = test_sphere_frustum_intersection(centre, radius);

        if (code != INTER_OUTSIDE) {
            if (code == INTER_INSIDE) {
                render_mgr.add_newer_than_new_object_to_display_list(object_p, 0, 0x3F, 0);
            } else {
                float near_dist = camera_mgr.get_guardband_frustum_plane(0)->planedist((Vec3) centre);    // our name

                if (near_dist >= -(radius + camera_mgr.get_near_clip())) {
                    u_int clip_code;

                    test_sphere_guardband_frustum_intersection(centre, radius, clip_code);

                    if (clip_code != 0xFFFFFFFF) {
                        render_mgr.add_newer_than_new_object_to_display_list(object_p, 1, clip_code, 0);
                    }
                } else {
                    if (test_sphere_guardband_frustum_intersection(centre, radius) == INTER_INTERSECT) {
                        render_mgr.add_newer_than_new_object_to_display_list(object_p, 2, 0x3F, 0);
                    } else {
                        render_mgr.add_newer_than_new_object_to_display_list(object_p, 0, 0x3F, 0);
                    }
                }
            }
        }
    }
}

/*
================
SceneGraph::adjust_sector_lighting

Makes everything in a room dark (state 0) or bright again (1), by changing the colours in the meshes themselves, except for the fetters
================
*/
void SceneGraph::adjust_sector_lighting(Sector *sector_p, int state)
{
    float factor;
    GeometryObject *instances_p;

    if (!sector_p) {
        printf("Trying To Switch Lights On/Off For Room With NULL Sector Pointer!\n");
        return;
    }

    if (state) {
        factor = 1.0f / 0.3f;
    } else {
        factor = 0.3f;
    }

    instances_p = sector_p->m_objects_p;

    for (long i = 0; i < sector_p->m_num_objects; i++) {
        GeometryObject &object = instances_p[i];          // our name

        if (object.m_name[7] == 'F') {
            continue;
        }

        ObjectTemplate *template_p = object.get_current_obj_template_p(0);
        int num_meshes = template_p->m_num_meshes;
        TriMesh *mesh_p = template_p->m_meshes_p;

        if (!mesh_p) {
            continue;
        }

        while (num_meshes) {
            parse_dma_s handle;

            get_vert_info_from_dma_start(handle, (QWdata *) mesh_p->m_data_p + 1, 0);
            while (get_vert_info_from_object_dma(handle)) {
                for (int j = 0; j < handle.num_verts; j++) {
                    packed_colour_s &colour = handle.colours_p[j];    // our name
                    float r = (colour.r + 0.5f) * factor;
                    float g = (colour.g + 0.5f) * factor;
                    float b = (colour.b + 0.5f) * factor;

                    colour.r = (int) r;
                    colour.g = (int) g;
                    colour.b = (int) b;
                }
            }
            num_meshes--;
            mesh_p++;
        }

        FlushCache(0);
    }

    // BUG: `!` was meant for state only. This way a light that has other flags loses them all
    for (int i = 0; i < sector_p->m_num_lights; i++) {
        sector_p->m_lights_p[i].m_flags = !((sector_p->m_lights_p[i].m_flags & ~1) | state);
    }
}
