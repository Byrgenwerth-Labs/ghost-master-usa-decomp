// Findpath.cpp -- how people find their way: the search over the polygons of the floor (A*), and the steering along the way

#include "library.h"
#include "functions.h"
#include "globals.h"
#include "FileMgr.h"
#include "Object.h"
#include "entity.h"
#include "SimCam.h"
#include "Actor.h"
#include "geom3d.h"
#include "List.h"
#include "MiniFindpath.h"
#include "Findpath.h"
#include "SceneGraph.h"
#include "AppTimer.h"
#include "logging.h"

static float er = 6.0f;                                     // the greatest force of a wall
Vec4 *edge_plane_pool_p = NULL;                             // the planes of all edges of all faces
Vec4 *current_edge_plane_pool_p = NULL;                     // the first one that is still free
int no_of_A_nodes = 0;                                      // so many lie in free_A_node_stack
int max_A_nodes = 0;
bool *vertex_in_wall_edge_table = NULL;                     // for each vertex of the graph: does a wall begin or end there?
static int rec_check = 0;                                   // how often the functions that call each other have been called
static ubyte *global_fp_status_mem_p;
static ubyte *findpath_mem;                                 // all nodes
zone_polygon_s door_edge_zone_poly;                         // its walls are the doors. Nothing fills it, so no door is ever in the way
ANode free_A_node_stack;                                    // its right is the first free node
FindpathStatus fp_status(NULL, FP_COST_TYPE_GENERIC);
char nodes[16];                                             // a text for printf

/*
================
generic_findpath_cost_function

What the way to a node costs: g is the length of the way so far, cost adds the straight distance from there to the target. Both
are measured from above
================
*/
static void generic_findpath_cost_function(FindpathStatus *fp_status_p, ANode *current_A_node_p, ANode *successor_A_node_p)
{
    successor_A_node_p->g = current_A_node_p->g + current_A_node_p->entry_point.distance_xz(successor_A_node_p->entry_point);
    successor_A_node_p->cost = successor_A_node_p->g + successor_A_node_p->entry_point.distance_xz(fp_status_p->get_target_pos());
}

/*
================
test_findpath_cost_function

The same for the global fp_status, whoever asks
================
*/
static void test_findpath_cost_function(FindpathStatus *fp_status_p, ANode *current_A_node_p, ANode *successor_A_node_p)
{
    successor_A_node_p->g = current_A_node_p->g + current_A_node_p->entry_point.distance_xz(successor_A_node_p->entry_point);
    successor_A_node_p->cost = successor_A_node_p->g + successor_A_node_p->entry_point.distance_xz(fp_status.get_target_pos());
}

/*
================
hero_findpath_cost_function

The same with heights. A leap over an unconnected edge costs as much more as its clearance on the side that it starts from
================
*/
static void hero_findpath_cost_function(FindpathStatus *fp_status_p, ANode *current_A_node_p, ANode *successor_A_node_p)
{
    unconnected_edge_s *unconnected_edge_p = successor_A_node_p->eu.unconnected_edge_p;

    if (successor_A_node_p->eu.unconnected_edge_p->type == UNCONNECTED_EDGE) {
        if (unconnected_edge_p->zone_polygon_A_p == current_A_node_p->zone_polygon_p) {
            successor_A_node_p->g = current_A_node_p->entry_point.distance_xz(successor_A_node_p->entry_point)
                    + current_A_node_p->g + unconnected_edge_p->clearance_A;
        } else {
            successor_A_node_p->g = current_A_node_p->entry_point.distance_xz(successor_A_node_p->entry_point)
                    + current_A_node_p->g + unconnected_edge_p->clearance_B;
        }
        successor_A_node_p->cost = successor_A_node_p->g + successor_A_node_p->entry_point.distance(fp_status_p->get_target_pos());
    } else {
        successor_A_node_p->g = current_A_node_p->g + current_A_node_p->entry_point.distance(successor_A_node_p->entry_point);
        successor_A_node_p->cost = successor_A_node_p->g + successor_A_node_p->entry_point.distance(fp_status_p->get_target_pos());
    }
}

/*
================
FindpathStatus::set_cost_function_pointer
================
*/
void FindpathStatus::set_cost_function_pointer(fp_cost_type_e cost_type)
{
    switch (cost_type) {
    case FP_COST_TYPE_GENERIC:
        findpath_cost_function_fp = generic_findpath_cost_function;
        break;
    case FP_COST_TYPE_TEST:
        findpath_cost_function_fp = test_findpath_cost_function;
        break;
    case FP_COST_TYPE_HERO:
        findpath_cost_function_fp = hero_findpath_cost_function;
        break;
    default:
        SHUT_DOWN("Illegal FP Cost Type", 315);
    }
}

/*
================
FindpathStatus::FindpathStatus

parent_actor_p is who looks for ways, or NULL: fp_status, which only tests the graph, has nobody and gets its graph later
================
*/
FindpathStatus::FindpathStatus(Entity *parent_actor_p, fp_cost_type_e cost_type)
{
    m_actor_p = parent_actor_p;
    m_status = IDLE;
    m_nav_state = WAITING;
    m_fp_exception_flag = FP_EXCEPTION_IGNORE_UNCONNECTED;

    if (m_actor_p) {
        m_findpath_graph_p = g_scene_graph.get_findpath_p();
    } else {
        m_findpath_graph_p = NULL;
    }

    m_start_zone_polygon_p = NULL;
    m_target_zone_polygon_p = NULL;
    m_current_A_node_p = NULL;
    m_path_p = NULL;

    m_force_vector.set(0.0f, 0.0f, 0.0f, 1.0f);

    set_cost_function_pointer(cost_type);

    m_old_target.x = fabsf(2147483648.0f);
    m_old_target.y = fabsf(2147483648.0f);
    m_old_target.z = fabsf(2147483648.0f);

    m_fp_call_freq = 15;
    m_fp_delay = 0;

    if (m_findpath_graph_p) {
        allocate_open_closed_tables(m_findpath_graph_p);
    } else {
        m_open_table_pp = NULL;
        m_closed_table_pp = NULL;
    }

    m_finding_path = 0;
    m_dest_face_p = m_face_on_p = NULL;

    if (m_actor_p) {
        Vec4 actor_pos = m_actor_p->get_pos();

        m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

        if (!m_face_on_p) {                                 // just beside a face? Look in front, behind, and to both sides
            Vec3 dir = m_actor_p->get_dir();

            actor_pos += dir;
            m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

            if (!m_face_on_p) {
                actor_pos = m_actor_p->get_pos();
                actor_pos -= dir;
                m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

                if (!m_face_on_p) {
                    actor_pos = m_actor_p->get_pos();
                    actor_pos.x += dir.z;
                    actor_pos.z -= dir.x;
                    m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

                    if (!m_face_on_p) {
                        actor_pos = m_actor_p->get_pos();
                        actor_pos.x -= dir.z;
                        actor_pos.z += dir.x;
                        m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);
                    }
                }
            }
        }
    }

    m_turn_speed = 0.2f;
    m_process_navigation_fp = NULL;
}

/*
================
FindpathStatus::display_debug_info
================
*/
void FindpathStatus::display_debug_info()
{
    static char *nav_state_text[5] = { "WAITING", "NAVIGATING", "NEW_PATH", "REACHED_TARGET", "CONFUSED" };
    static char *fp_state_text[7] = {
        "IDLE", "FINDING_PATH", "FINDING_PATH_A", "FINDING_PATH_B", "FOUND_PATH_A", "FOUND_PATH", "NOT_FOUND_PATH"
    };

    dbg_printf("Findpath Status: %s\n", fp_state_text[m_status]);
    dbg_printf("Navigate Status: %s\n", nav_state_text[m_nav_state]);
}

/*
================
FindpathStatus::allocate_open_closed_tables

Both tables have a pointer for each polygon of the graph: the open one to the node's element in m_open_list, the closed one to the
node itself. It is NULL as long as the search hasn't come there.
BUG: the size comes from findpath_graph_p, what is cleared from m_findpath_graph_p. Every caller gives the same graph
================
*/
void FindpathStatus::allocate_open_closed_tables(FindpathGraph *findpath_graph_p)
{
    m_open_table_pp = (ANode_list_node **) global_new_heap.allocate("FindPath Open Tab",
            findpath_graph_p->no_of_zone_polygons * sizeof(ANode_list_node *));
    m_closed_table_pp = (ANode **) global_new_heap.allocate("FindPath Closed Tab",
            findpath_graph_p->no_of_zone_polygons * sizeof(ANode *));

    memset(m_open_table_pp, 0, m_findpath_graph_p->no_of_zone_polygons * sizeof(ANode_list_node *));
    memset(m_closed_table_pp, 0, m_findpath_graph_p->no_of_zone_polygons * sizeof(ANode *));
}

/*
================
FindpathStatus::operator new
================
*/
void *FindpathStatus::operator new(size_t size)
{
    void *mem_p = global_new_heap.allocate("FpStatus", size);

    memset(mem_p, 0, size);

    return mem_p;
}

/*
================
FindpathStatus::operator delete
================
*/
void FindpathStatus::operator delete(void *mem_p)
{
    global_new_heap.free(mem_p);
}

/*
================
FindpathStatus::free_open_closed_tables
================
*/
void FindpathStatus::free_open_closed_tables()
{
    if (m_closed_table_pp) {
        global_new_heap.free(m_closed_table_pp);
        m_closed_table_pp = NULL;
    }

    if (m_open_table_pp) {
        global_new_heap.free(m_open_table_pp);
        m_open_table_pp = NULL;
    }
}

/*
================
FindpathStatus::findpath_to_background

Begins to look for a way to this place; execute goes on with it. Returns 0 when the actor or the target stands on no face
================
*/
lbool FindpathStatus::findpath_to_background(Vec4 *target_p)
{
    Vec4 actor_pos = m_actor_p->get_pos();

    if (!m_face_on_p) {
        return 0;
    }

    m_target = *target_p;
    m_final_dest_face_p = m_dest_face_p = find_findpath_face_below_point_i(target_p, &m_target);

    if (!m_dest_face_p) {
        char debug_string[128];

        sprintf(debug_string, "No face under findpath target: x:%f y:%f z:%f\n", target_p->x, target_p->y, target_p->z);
        printf(debug_string);
        draw_world_space_line(actor_pos, m_target, DBG_WHITE, 300);

        return 0;
    }

    m_finding_path = 1;
    m_fp_target_type = FP_TARGET_BACKGROUND;
    check_target_too_close_to_wall();

    initialise_new_findpath();

    return 1;
}

/*
================
FindpathStatus::check_target_too_close_to_wall

Notes whether the target lies so near to a wall or in a corner that the actor can't reach it, and how near it can come then
================
*/
lbool FindpathStatus::check_target_too_close_to_wall()
{
    zone_polygon_s *zone_polygon_p = m_dest_face_p->zone_poly_p;
    Vec4 *target_p = &m_target;
    float solid_radius;

    solid_radius = m_actor_p->get_collision_radius() * 1.2f;

    m_closest_distance_to_corner = check_point_in_a_corner(zone_polygon_p, target_p, solid_radius);
    m_target_too_close_to_corner = m_closest_distance_to_corner != -1.0f;

    return m_target_too_close_to_wall = check_point_too_close_to_wall(zone_polygon_p, target_p, solid_radius);
}

/*
================
FindpathStatus::check_point_too_close_to_wall

Is a wall, the end of a wall or a door less than check_radius away from this place, which lies in zone_polygon_p? Through the
polygon's connecting edges it also looks for the walls of the neighbours
================
*/
lbool FindpathStatus::check_point_too_close_to_wall(zone_polygon_s *zone_polygon_p, Vec4 *target_p, float check_radius)
{
    zone_polygon_s *collision_zone_polygon_p;
    wall_edge_s *wall_edge_p;
    connecting_edge_s *edge_p;
    connecting_edge_s *prev_edge_p;                         // set, but not used
    Vec4 collision_point;
    Vec4 radius_v;
    Vec4 con_norm;
    Vec4 to_char_v;
    int edge_no;
    int wall_no;
    int no_of_wall_edges;
    int no_of_edges;
    float d_to_wall;
    float d_to_point;
    float temp;

    no_of_wall_edges = zone_polygon_p->no_of_wall_edges - zone_polygon_p->no_of_step_edges;
    for (wall_no = 0; wall_no < no_of_wall_edges; wall_no++) {
        wall_edge_p = zone_polygon_p->wall_edge_list_pp[wall_no];

        if (in_line_field(target_p, wall_edge_p->p1, wall_edge_p->p2, &wall_edge_p->normal)) {
            d_to_wall = distance_from_point_to_line(target_p, wall_edge_p->p1, &wall_edge_p->normal);
            if (d_to_wall < check_radius) {
                return 1;
            }
        }
    }

    no_of_edges = zone_polygon_p->no_of_connecting_edges + zone_polygon_p->no_of_wall_edges;

    for (edge_no = 0; edge_no < no_of_edges; edge_no++) {
        prev_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no - 1 >= 0 ? edge_no - 1 : no_of_edges - 1].connecting_edge_p;
        edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p;

        if (edge_p->type == CONNECTING_EDGE) {
            con_norm = edge_p->edge_vector;                 // turned by 90 degrees, so that it points out of the polygon

            temp = con_norm.x;
            con_norm.x = -con_norm.z;
            con_norm.z = temp;

            to_char_v = *target_p - *edge_p->p1;
            if (to_char_v.x * con_norm.x + to_char_v.z * con_norm.z > 0.0f) {
                con_norm.x = -con_norm.x;
                con_norm.y = -con_norm.y;
                con_norm.z = -con_norm.z;
            }
            con_norm *= check_radius;
            radius_v = *target_p + con_norm;

            if (vector_collision_with_walls_and_doors(zone_polygon_p, target_p, &radius_v, &collision_zone_polygon_p,
                    &collision_point, 0)) {
                return 1;
            }

            if (vertex_in_wall_edge_table[edge_p->p1 - m_findpath_graph_p->verts_p]) {
                d_to_point = edge_p->p1->distance_xz(*target_p);

                if (d_to_point < check_radius) {
                    return 1;
                }
            }

            if (vertex_in_wall_edge_table[edge_p->p2 - m_findpath_graph_p->verts_p]) {
                d_to_point = edge_p->p2->distance_xz(*target_p);

                if (d_to_point < check_radius) {
                    return 1;
                }
            }
        }
    }

    return check_point_too_close_to_doors(target_p, check_radius);
}

/*
================
FindpathStatus::check_point_in_a_corner

Is this place less than check_radius away from both walls of a corner of the polygon? Then it returns how near to the corner
somebody with this radius can come, else -1
================
*/
float FindpathStatus::check_point_in_a_corner(zone_polygon_s *z_p, Vec4 *target_p, float check_radius)
{
    wall_edge_s *wall_edge_A_p;
    wall_edge_s *wall_edge_B_p;
    FpFace *face_p = z_p->m_face_p;
    Vec4 evA;                                               // both walls, as directions away from the corner
    Vec4 evB;
    Vec4 bev;                                               // the middle between them
    Vec4 *v_p;
    snvert v_offset;
    int v;
    float sin_theta_2;
    float cos_theta_2;                                      // of half the angle between the walls
    float d_to_wall;
    lbool close_to_wall_A;
    lbool close_to_wall_B;

    for (v = 0; v < face_p->number_of_vertices; v++) {
        v_offset = face_p->vertex_offset_p[v];
        v_p = &m_findpath_graph_p->verts_p[v_offset];

        wall_edge_A_p = NULL;
        wall_edge_B_p = NULL;

        if (vertex_in_wall_edge_table[v_p - m_findpath_graph_p->verts_p]) {
            if (return_two_walls_containing_vertex(z_p, z_p, v_p, &wall_edge_A_p, &wall_edge_B_p)) {
                if (wall_edge_A_p && wall_edge_B_p) {
                    evA = wall_edge_A_p->edge_vector;

                    if (v_p == wall_edge_A_p->p1) {
                        evA.x = -evA.x;
                        evA.y = -evA.y;
                        evA.z = -evA.z;
                    }

                    evB = wall_edge_B_p->edge_vector;

                    if (v_p == wall_edge_B_p->p1) {
                        evB.x = -evB.x;
                        evB.y = -evB.y;
                        evB.z = -evB.z;
                    }

                    bev = evB + evA;
                    bev.normalize();

                    if ((cos_theta_2 = bev.dot3(evA)) > 0.0f) {
                        close_to_wall_A = 0;
                        if (in_line_field(target_p, wall_edge_A_p->p1, wall_edge_A_p->p2, &wall_edge_A_p->normal)) {
                            d_to_wall = distance_from_point_to_line(target_p, wall_edge_A_p->p1, &wall_edge_A_p->normal);
                            close_to_wall_A = d_to_wall < check_radius;
                        }

                        close_to_wall_B = 0;
                        if (in_line_field(target_p, wall_edge_B_p->p1, wall_edge_B_p->p2, &wall_edge_B_p->normal)) {
                            d_to_wall = distance_from_point_to_line(target_p, wall_edge_B_p->p1, &wall_edge_B_p->normal);
                            close_to_wall_B = d_to_wall < check_radius;
                        }

                        if (close_to_wall_A && close_to_wall_B) {
                            sin_theta_2 = sinf(acosf(cos_theta_2));

                            return check_radius / sin_theta_2;
                        }
                    }
                }
            }
        }
    }

    return -1.0f;
}

/*
================
FindpathStatus::in_line_field

Does the place lie, seen from above, between the two lines that stand on the ends of this edge at a right angle?
Then the edge itself is what is nearest to it, and not one of its ends
================
*/
lbool FindpathStatus::in_line_field(Vec4 *check_point_p, Vec4 *start_p, Vec4 *end_p, Vec4 *norm_p)
{
    float d_start;
    float d_end;
    float dx;
    float dz;
    float temp;
    Vec4 f_start;
    Vec4 f_end;
    Vec4 check_point;

    check_point.x = check_point_p->x;
    check_point.z = check_point_p->z;

    f_start.x = start_p->x;
    f_start.z = start_p->z;

    f_end.x = end_p->x;
    f_end.z = end_p->z;

    dx = norm_p->x;
    dz = norm_p->z;

    d_start = dx * f_start.z - dz * f_start.x;
    d_end = dx * f_end.z - dz * f_end.x;

    temp = dz * check_point.x - dx * check_point.z;

    if ((temp + d_start) * (temp + d_end) < 0.0f) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
FindpathStatus::~FindpathStatus

Gives all nodes back
================
*/
FindpathStatus::~FindpathStatus()
{
    if (m_findpath_graph_p) {
        ANode *current_A_node_p;
        int node;

        free_A_node_list(&m_open_list);
        free_A_node_list(&m_successor_list);

        for (node = 0; node < m_findpath_graph_p->no_of_zone_polygons; node++) {
            if (m_closed_table_pp[node]) {
                push_A_node(m_closed_table_pp[node]);
            }
        }

        while (m_path_p) {
            current_A_node_p = m_path_p->right;
            push_A_node(m_path_p);
            m_path_p = current_A_node_p;
        }
    }

    free_open_closed_tables();
}

/*
================
FpFace::winding_order_correct

Turns the planes of the edges so that all of them face the middle of the face. Always returns 1
================
*/
lbool FpFace::winding_order_correct(Vec4 *verts_p)
{
    int i;
    Vec4 centre;
    int prev;                                               // set, but not used

    centre.x = centre.y = centre.z = centre.w = 0.0f;

    for (i = 0; i < number_of_vertices; i++) {
        centre += verts_p[vertex_offset_p[i]];
    }
    centre /= centre.w;                                     // each vertex has a w of 1, so this is their number

    prev = number_of_vertices - 1;

    for (i = 0; i < number_of_vertices; i++) {
        Vec4 *curr_vert_p = &verts_p[vertex_offset_p[i]];
        Vec4 temp_intersection = centre - *curr_vert_p;

        if (temp_intersection.dot3(edge_planes_p[i]) < 0.0f) {
            edge_planes_p[i].x = -edge_planes_p[i].x;
            edge_planes_p[i].y = -edge_planes_p[i].y;
            edge_planes_p[i].z = -edge_planes_p[i].z;
        }

        prev = i;
    }

    return 1;
}

/*
================
FpFace::create_edge_planes_and_normal

Works out the planes that stand upright on the edges of the face. They come out of the pool of the graph, which has one for each
vertex of each face. The normal is there already
================
*/
void FpFace::create_edge_planes_and_normal(Vec4 *verts_p)
{
    int prev_vert;
    Vec4 *curr_plane_p;

    edge_planes_p = current_edge_plane_pool_p;
    current_edge_plane_pool_p = &current_edge_plane_pool_p[number_of_vertices];

    prev_vert = number_of_vertices - 1;
    curr_plane_p = edge_planes_p;
    Vec4 vec1, vec2;                                        // not used
    Vec4 &vert0 = verts_p[vertex_offset_p[0]];

    for (int i = 0; i < number_of_vertices; i++) {
        Vec4 *curr_vert_p = &verts_p[vertex_offset_p[i]];
        Vec4 *prev_vert_p = &verts_p[vertex_offset_p[prev_vert]];
        Vec4 edge_vector = *curr_vert_p - *prev_vert_p;

        edge_vector.normalize();

        Vec4 edge_normal = edge_vector.cross(-face_plane);

        edge_normal.normalize();
        edge_normal.w = -edge_normal.dot3(vert0);           // BUG: vert0 lies on the first and the last edge only. Nothing reads w

        *curr_plane_p = edge_normal;
        curr_plane_p++;
        prev_vert = i;
    }

    winding_order_correct(verts_p);
}

/*
================
FpFace::free_edge_planes_and_normal
================
*/
void FpFace::free_edge_planes_and_normal()
{
    if (edge_planes_p) {
        dbg_free(edge_planes_p);
    }
}

/*
================
FindpathStatus::find_findpath_face_below_point_i

The face of the graph that lies at most 8 above or below this place, or NULL. The place on it goes to *intersection_p
================
*/
FpFace *FindpathStatus::find_findpath_face_below_point_i(Vec4 *point_p, Vec4 *intersection_p)
{
    Vec4 linev0 = *point_p;

    linev0.y += 8.0f;

    Vec4 linev1 = *point_p;

    linev1.y -= 8.0f;

    return find_findpath_face_below_points_i(linev0, linev1, intersection_p);
}

/*
================
FindpathStatus::find_findpath_face_below_points_i

The first face of the graph that the line from linev0 down to linev1 goes through, or NULL. intersection_p may be NULL
================
*/
FpFace *FindpathStatus::find_findpath_face_below_points_i(Vec4 &linev0, Vec4 &linev1, Vec4 *intersection_p)
{
    FpFace *face_p = m_findpath_graph_p->faces_p;
    Vec4 *verts_p = m_findpath_graph_p->verts_p;
    int face_count;

    face_count = m_findpath_graph_p->num_faces;

    while (face_count--) {
        float dot1 = linev0.dot3(face_p->face_plane) + face_p->face_plane.w;
        float dot2 = linev1.dot3(face_p->face_plane) + face_p->face_plane.w;

        if (dot1 >= 0.0f && dot2 < 0.0f) {                  // one end above the face, the other one below it
            float ratio = dot1 / (dot1 - dot2);
            Vec4 intersection;

            intersection.set((1.0f - ratio) * linev0.x + ratio * linev1.x, (1.0f - ratio) * linev0.y + ratio * linev1.y,
                    (1.0f - ratio) * linev0.z + ratio * linev1.z, 1.0f);

            Vec4 *curr_vert_p = verts_p;                    // the one of the loop hides it
            int i;

            for (i = 0; i < face_p->number_of_vertices; i++) {
                Vec4 *curr_vert_p = &verts_p[face_p->vertex_offset_p[i]];
                Vec4 temp_intersection = intersection - *curr_vert_p;

                if (temp_intersection.dot3(face_p->edge_planes_p[i]) < 0.0f) {
                    break;                                  // outside this edge
                }
                curr_vert_p++;
            }

            if (i == face_p->number_of_vertices) {
                if (intersection_p) {
                    *intersection_p = intersection;
                }
                return face_p;
            }
        }

        face_p++;
    }

    return NULL;
}

/*
================
FindpathStatus::calculate_y_position_on_polygon

Does nothing
================
*/
void FindpathStatus::calculate_y_position_on_polygon(FpFace *face_p, Vec4 *position_p)
{
}

/*
================
FindpathStatus::line_intersection1

Do the lines from (ax, by) to (cx, dy) and from (x, wy) to (xx, yy) cross? The place where they do goes to *int_x and *int_y
================
*/
int FindpathStatus::line_intersection1(float ax, float by, float cx, float dy, float x, float wy, float xx, float yy,
        float *int_x, float *int_y)
{
    float nx = -(wy - yy);                                  // the normal of the second line
    float ny = x - xx;
    float nx1;                                              // and of the first
    float ny1;
    float t;
    float dx1;
    float dy1;
    float dx2;
    float dy2;
    float dx3;
    float dy3;
    float dx4;
    float dy4;

    nx1 = -(by - dy);
    ny1 = ax - cx;

    dx1 = x - ax;
    dy1 = wy - by;
    dx2 = x - cx;
    dy2 = wy - dy;

    dx3 = ax - x;
    dy3 = by - wy;
    dx4 = ax - xx;
    dy4 = by - yy;

    // the ends of each line have to lie on different sides of the other one
    if ((nx * dx1 + ny * dy1) * (nx * dx2 + ny * dy2) <= 0.0f && (nx1 * dx3 + ny1 * dy3) * (nx1 * dx4 + ny1 * dy4) <= 0.0f) {
        t = ((xx - ax) * nx + (yy - by) * ny) / ((cx - ax) * nx + (dy - by) * ny);

        if (t >= 0.0f && t <= 1.0f) {
            *int_x = (cx - ax) * t + ax;
            *int_y = (dy - by) * t + by;
            return 1;
        } else {
            return 0;
        }
    } else {
        return 0;
    }
}

/*
================
FindpathStatus::distance_from_point_to_line

How far v_p is from the line through start_p with this normal, seen from above
================
*/
float FindpathStatus::distance_from_point_to_line(Vec4 *v_p, Vec4 *start_p, Vec4 *norm_p)
{
    Vec4 start;
    Vec4 norm;
    float c;
    float d;

    start.x = start_p->x;
    start.y = start_p->z;
    norm.x = norm_p->x;
    norm.y = norm_p->z;

    c = -(start.x * norm.x + start.y * norm.y);
    d = v_p->x * norm.x + v_p->z * norm.y + c;

    return fabsf(d);
}

/*
================
FindpathStatus::reset_findpath_status

Gives back the nodes of the search, but not those of the path that it found before
================
*/
void FindpathStatus::reset_findpath_status()
{
    int node;

    m_status = IDLE;
    m_target_zone_polygon_p = NULL;
    m_start_zone_polygon_p = NULL;

    free_A_node_list(&m_open_list);
    free_A_node_list(&m_successor_list);

    for (node = 0; node < m_findpath_graph_p->no_of_zone_polygons; node++) {
        if (m_closed_table_pp[node]) {
            push_A_node(m_closed_table_pp[node]);
        }
    }

    memset(m_open_table_pp, 0, m_findpath_graph_p->no_of_zone_polygons * sizeof(ANode_list_node *));
    memset(m_closed_table_pp, 0, m_findpath_graph_p->no_of_zone_polygons * sizeof(ANode *));
}

/*
================
FindpathStatus::first_move_in_poly

A new path: walk to its second node, or right to the target when it has no other
================
*/
void FindpathStatus::first_move_in_poly()
{
    if (m_path_p->right) {
        m_walk_point = m_path_p->right->entry_point;
    } else {
        m_walk_point = m_nav_target;
    }
}

/*
================
FindpathStatus::process_navigation

Calls the function that walks the owner along its way
================
*/
void FindpathStatus::process_navigation()
{
    if (!m_process_navigation_fp) {
        return;
    }
    m_process_navigation_fp(m_actor_p);
}

/*
================
FindpathStatus::get_edge_walk_point

Goes on to the next node of the path. There has to be one
================
*/
void FindpathStatus::get_edge_walk_point()
{
    ANode *next_findpath_node_p = m_current_A_node_p->right;

    m_walk_point.x = next_findpath_node_p->entry_point.x;
    m_walk_point.y = next_findpath_node_p->entry_point.y;
    m_walk_point.z = next_findpath_node_p->entry_point.z;

    m_current_A_node_p = next_findpath_node_p;
}

/*
================
FindpathStatus::turn_mid_move

The actor has come to a node of its path: goes on to the first one that it hasn't passed yet
================
*/
void FindpathStatus::turn_mid_move()
{
    ANode *next_findpath_node_p;

    if (m_status == IDLE) {
        if (m_current_A_node_p->right) {
            do {
                get_edge_walk_point();

                if (m_current_A_node_p->right) {
                    next_findpath_node_p = m_current_A_node_p->right;

                    m_dest_vector.x = m_current_A_node_p->entry_point.x - next_findpath_node_p->entry_point.x;
                    m_dest_vector.y = 0.0f;
                    m_dest_vector.z = m_current_A_node_p->entry_point.z - next_findpath_node_p->entry_point.z;

                    m_dest_vector.normalize();
                } else {
                    m_walk_point = m_nav_target;

                    m_dest_vector.x = m_current_A_node_p->entry_point.x - m_nav_target.x;
                    m_dest_vector.y = 0.0f;
                    m_dest_vector.z = m_current_A_node_p->entry_point.z - m_nav_target.z;

                    m_dest_vector.normalize();
                }
                calculate_forced_action2(m_force_vector);
            } while (check_past_dest_point_line() && m_current_A_node_p->right);
        } else {
            // nothing under this test in the release
        }
    }
}

/*
================
FindpathStatus::execute

Once each frame: finds the face that the owner stands on, goes on with the search, and lets the owner walk. A new target begins a
new search. A path that was found is tried once more from its end (FINDING_PATH_B) before the owner gets it
================
*/
void FindpathStatus::execute()
{
    Vec4 actor_pos = m_actor_p->get_pos();

    m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

    if (!m_face_on_p) {                                     // just beside a face? Look in front, behind, and to both sides
        Vec3 dir = m_actor_p->get_dir();

        actor_pos += dir;
        m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

        if (!m_face_on_p) {
            actor_pos = m_actor_p->get_pos();
            actor_pos -= dir;
            m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

            if (!m_face_on_p) {
                actor_pos = m_actor_p->get_pos();
                actor_pos.x += dir.z;
                actor_pos.z -= dir.x;
                m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);

                if (!m_face_on_p) {
                    actor_pos = m_actor_p->get_pos();
                    actor_pos.x -= dir.z;
                    actor_pos.z += dir.x;
                    m_face_on_p = find_findpath_face_below_point_i(&actor_pos, &m_face_on_intersection);
                }
            }
        }
    }

    switch (m_status) {
    case IDLE:
        if (m_dest_face_p) {
            initialise_new_findpath();
            findpath();
        }
        break;
    case FINDING_PATH_A:
        if (m_dest_face_p) {
            initialise_new_findpath();
        }
        findpath();
        break;
    case FINDING_PATH_B:
        if (m_dest_face_p) {
            initialise_new_findpath();
        }
        findpath();
        break;
    case FOUND_PATH_A:
        if (m_dest_face_p) {
            initialise_new_findpath();
        } else {
            initialise_alternative_findpath();
        }
        findpath();
        break;
    case FOUND_PATH:
        if (--m_fp_delay <= 0) {
            m_old_target = m_target;
            m_status = IDLE;
            m_nav_state = NEW_PATH;
            m_fp_delay = 0;
        }
        break;
    case NOT_FOUND_PATH:
        m_finding_path = 0;
        m_status = IDLE;
        m_nav_state = CONFUSED;
        break;
    }

    process_navigation();
}

/*
================
FindpathStatus::finish_current_findpath

Ends the search and the walk. The nodes of both stay where they are until the next search
================
*/
void FindpathStatus::finish_current_findpath()
{
    m_status = IDLE;
    m_nav_state = WAITING;
    m_finding_path = 0;
}

/*
================
FindpathStatus::initialise_new_findpath

Forgets the old search and begins a new one: from the face that the actor stands on to m_dest_face_p, which is NULL afterwards
================
*/
void FindpathStatus::initialise_new_findpath()
{
    ANode *start_A_node_p;

    if (!m_dest_face_p) {
        char string[128];

        sprintf(string, "m_dest_face_p = NULL\nin initialise_new_findpath\nfor Character '%s'", m_actor_p->get_name());
        SHUT_DOWN(string, 1841);
    }

    char message[128];                                      // not used
    reset_findpath_status();

    m_status = FINDING_PATH_A;
    m_start_zone_polygon_p = m_face_on_p->zone_poly_p;
    m_target_zone_polygon_p = m_dest_face_p->zone_poly_p;
    m_start = m_actor_p->get_pos();

    start_A_node_p = initialise_A_node(m_start_zone_polygon_p);
    start_A_node_p->parent_p = start_A_node_p;              // the first node is its own parent
    start_A_node_p->entry_point = m_start;
    start_A_node_p->cost = start_A_node_p->entry_point.distance_xz(m_target);
    start_A_node_p->g = 0.0f;

    m_iteration = 0;

    m_open_table_pp[m_start_zone_polygon_p->index] = m_open_list.AddToHead(start_A_node_p);

    m_dest_face_p = NULL;
}

/*
================
FindpathStatus::retrigger_findpath

Begins the search again, after propagate_path has called itself too often. That may happen when the start or the target doesn't lie
in its polygon, so it looks for the right ones. When both are right, the game ends with a message
================
*/
void FindpathStatus::retrigger_findpath()
{
    zone_polygon_s *the_target_zone_polygon_p = NULL, *the_start_zone_polygon_p = NULL;
    ANode *start_A_node_p;
    FpFace *start_face_p;
    FpFace *target_face_p;
    Vec4 intersect, temp_v3d;
    lbool points_on_findpath = 1;

    start_face_p = find_findpath_face_below_point_i(&m_start, &intersect);
    if (start_face_p != m_start_zone_polygon_p->m_face_p) {
        points_on_findpath = 0;
        the_start_zone_polygon_p = start_face_p->zone_poly_p;
        printf("%s\n", "Start point does not lie on start zone polygon.");
    } else {
        the_start_zone_polygon_p = m_start_zone_polygon_p;
    }

    target_face_p = find_findpath_face_below_point_i(&m_target, &intersect);
    if (target_face_p != m_target_zone_polygon_p->m_face_p) {
        points_on_findpath = 0;
        the_target_zone_polygon_p = target_face_p->zone_poly_p;
        printf("%s\n", "Target point does not lie on target zone polygon.");
    } else {
        the_target_zone_polygon_p = m_target_zone_polygon_p;
    }

    if (points_on_findpath) {
        char debug_string[128];

        sprintf(debug_string, "Propagate findpath madness: Start:x:%2f y:%2f z:%2f End:x:%2f y%2f z:%2f \n zps:%d zpe:%d",
                m_start.x, m_start.y, m_start.z, m_target.x, m_target.y, m_target.z,
                m_start_zone_polygon_p->index, m_target_zone_polygon_p->index);
        SHUT_DOWN(debug_string, 1938);
    }

    reset_findpath_status();

    if (m_status == FINDING_PATH_B) {                       // BUG: never true, m_status is IDLE by now
        temp_v3d = m_start;
        m_start = m_target;
        m_start = temp_v3d;                                 // BUG: meant is m_target

        m_start_zone_polygon_p = the_target_zone_polygon_p;
        m_target_zone_polygon_p = the_start_zone_polygon_p;
    } else {
        m_start_zone_polygon_p = the_start_zone_polygon_p;
        m_target_zone_polygon_p = the_target_zone_polygon_p;
    }

    m_status = FINDING_PATH_A;
    start_A_node_p = initialise_A_node(m_start_zone_polygon_p);
    start_A_node_p->parent_p = start_A_node_p;
    start_A_node_p->entry_point = m_start;
    start_A_node_p->cost = start_A_node_p->entry_point.distance_xz(m_target);
    start_A_node_p->g = 0.0f;

    m_iteration = 0;

    m_open_table_pp[m_start_zone_polygon_p->index] = m_open_list.AddToHead(start_A_node_p);

    m_dest_face_p = NULL;
}

/*
================
FindpathStatus::finished_findpath

Has the owner arrived? Also 1 when it had nowhere to go, but 0 when there was no way
================
*/
lbool FindpathStatus::finished_findpath()
{
    return !m_finding_path && m_nav_state != CONFUSED;
}

/*
================
FindpathStatus::get_clockwise_edge_index

The place of this edge in the polygon's clockwise list, -1 when it isn't one of its edges
================
*/
int FindpathStatus::get_clockwise_edge_index(zone_polygon_s *zone_polygon_p, edge_u eu)
{
    int edge_index = 0;
    int no_of_edges = zone_polygon_p->no_of_connecting_edges + zone_polygon_p->no_of_wall_edges;
    lbool found_index = 0;

    while (!found_index && edge_index < no_of_edges) {
        if (eu.connecting_edge_p == zone_polygon_p->clockwise_edge_list_p[edge_index].connecting_edge_p) {
            found_index = 1;
        } else {
            edge_index++;
        }
    }
    if (!found_index) {
        return -1;
    } else {
        return edge_index;
    }
}

/*
================
FindpathStatus::no_of_A_nodes_in_fp_status

Always 0: it doesn't count any more
================
*/
int FindpathStatus::no_of_A_nodes_in_fp_status()
{
    int a = 0;

    return a;
}

/*
================
FindpathStatus::push_A_node

Gives a node back
================
*/
void FindpathStatus::push_A_node(ANode *old_A_node)
{
    no_of_A_nodes++;

    old_A_node->right = free_A_node_stack.right;
    free_A_node_stack.right = old_A_node;
}

/*
================
FindpathStatus::verify_free_A_node_stack

A test for debugging: are all free nodes inside findpath_mem, is their number right, and is add_A_node_p not among them?
================
*/
void FindpathStatus::verify_free_A_node_stack(ANode *add_A_node_p)
{
    ANode *current_A_node_p;
    int max_mem_range = (int) &findpath_mem[max_A_nodes * sizeof(ANode)];
    int current_A_node_mem;
    int no_of_links = 0;

    current_A_node_p = free_A_node_stack.right;

    while (current_A_node_p) {
        current_A_node_mem = (int) current_A_node_p;

        if (current_A_node_mem < (int) findpath_mem || current_A_node_mem >= max_mem_range) {
            printf("%s\n", "There is a dodgy findpath man in the list");
        }

        current_A_node_p = current_A_node_p->right;
    }

    current_A_node_p = free_A_node_stack.right;
    while (current_A_node_p) {
        no_of_links++;
        if (current_A_node_p == add_A_node_p) {
            printf("%s\n", "MULTIPLE OCCURENCE OF A_NODE IN FREE_A_NODE_STACK");
        }

        current_A_node_p = current_A_node_p->right;
    }

    if (no_of_links != no_of_A_nodes) {
        printf("%s\n", "FREE_A_NODE_STACK out of sync with no_of_A_nodes");
    }
}

/*
================
FindpathStatus::pop_A_node

Takes a free node. When there is none, it gets memory for one more
================
*/
ANode *FindpathStatus::pop_A_node()
{
    ANode *new_A_node;

    no_of_A_nodes--;
    if (free_A_node_stack.right) {
        new_A_node = free_A_node_stack.right;
        free_A_node_stack.right = free_A_node_stack.right->right;
    } else {
        printf("%s\n", "Findpath free node stack empty");
        printf("%s\n", "Please Increase Pool Size!!!");

        new_A_node = (ANode *) global_new_heap.allocate("NODE", sizeof(ANode));

        memset(new_A_node, 0, sizeof(ANode));
    }

    return new_A_node;
}

/*
================
FindpathStatus::initialise_A_node

A new node for this polygon, which nobody has come to yet
================
*/
ANode *FindpathStatus::initialise_A_node(zone_polygon_s *zone_polygon_p)
{
    ANode *new_A_node;

    new_A_node = pop_A_node();
    new_A_node->parent_p = new_A_node->left = new_A_node->right = NULL;
    new_A_node->cost = 2147483648.0f;
    new_A_node->g = 0.0f;

    new_A_node->zone_polygon_p = zone_polygon_p;
    new_A_node->eu.connecting_edge_p = NULL;
    new_A_node->closest_vertex_p = NULL;

    return new_A_node;
}

/*
================
FindpathStatus::total_A_nodes

Always 0, as no_of_A_nodes_in_fp_status
================
*/
int FindpathStatus::total_A_nodes()
{
    int nodes = 0;

    return nodes;
}

/*
================
FindpathStatus::exists_in_free_A_node_stack

A test for debugging: a node in use shouldn't be free
================
*/
void FindpathStatus::exists_in_free_A_node_stack(ANode *A_node_p)
{
    ANode *current_A_node_p = free_A_node_stack.right;

    while (current_A_node_p) {
        if (current_A_node_p == A_node_p) {
            printf("break_point()\n");
        }

        current_A_node_p = current_A_node_p->right;
    }
}

/*
================
FindpathStatus::check_for_infinite_path

A test for debugging: does a node on the way back to the start have its child as its parent?
================
*/
void FindpathStatus::check_for_infinite_path(ANode *path_p)
{
    while (path_p != path_p->parent_p) {
        if (path_p == path_p->parent_p->parent_p) {
            printf("break_point()\n");
        }

        path_p = path_p->parent_p;
    }
}

/*
================
FindpathStatus::check_closed_table

exists_in_free_A_node_stack for all nodes of a table
================
*/
void FindpathStatus::check_closed_table(ANode **A_node_table_pp, int no_of_nodes)
{
    int n;

    for (n = 0; n < no_of_nodes; n++) {
        exists_in_free_A_node_stack(A_node_table_pp[n]);
    }
}

/*
================
FindpathStatus::check_path_is_completely_closed

A test for debugging: do all nodes on the way back to the start stand in the closed table?
================
*/
void FindpathStatus::check_path_is_completely_closed(ANode *current_A_node_p)
{
    while (current_A_node_p->parent_p != current_A_node_p) {
        if (!m_closed_table_pp[current_A_node_p->zone_polygon_p->index]) {
            printf("break_point()\n");
        }

        current_A_node_p = current_A_node_p->parent_p;
    }

    if (!m_closed_table_pp[current_A_node_p->zone_polygon_p->index]) {
        printf("break_point()\n");
    }
}

/*
================
FindpathStatus::free_A_node_list

Empties the list and gives its nodes back
================
*/
void FindpathStatus::free_A_node_list(List<ANode *> *A_node_list_p)
{
    int n = 0;                                              // counts them, but nothing reads it

    while (!A_node_list_p->IsEmpty()) {
        push_A_node(A_node_list_p->RemoveHead());
        n++;
    }
}

/*
================
FindpathStatus::draw_findpath

Shows the path for debugging: yellow from node to node, white from the last one to the target
================
*/
void FindpathStatus::draw_findpath()
{
    ANode *temp_A_node_p;

    temp_A_node_p = m_path_p;
    while (temp_A_node_p->right) {
        draw_world_space_line(temp_A_node_p->entry_point, temp_A_node_p->right->entry_point, DBG_YELLOW, DBG_YELLOW, 300);
        temp_A_node_p = temp_A_node_p->right;
    }

    draw_world_space_line(temp_A_node_p->entry_point, m_target, DBG_WHITE, DBG_WHITE, 300);
}

/*
================
FindpathStatus::findpath

Goes on with the search for up to 32 polygons, and again in the next frame when that isn't enough. It takes the cheapest node of the
open list, and gives each neighbour of its polygon to the open list, unless the search has already come there in a cheaper way
================
*/
void FindpathStatus::findpath()
{
    ANode *best_A_node_p;
    ANode *found_A_node_p;
    ANode *successor_A_node_p;
    ANode *old_A_node_p;
    ANode *closed_old_A_node_p;
    ANode_list_node *old_list_node_p;
    ANode_list_node *new_list_node_p;                       // not used
    bool found_goal = false;
    bool prop_flag = false;                                 // set, but not used

    while (!m_open_list.IsEmpty() && !found_goal && m_iteration < 32) {
        best_A_node_p = m_open_list.RemoveHead();
        m_open_table_pp[best_A_node_p->zone_polygon_p->index] = NULL;

        if (best_A_node_p->zone_polygon_p == m_target_zone_polygon_p) {
            found_A_node_p = best_A_node_p;
            findpath_cost_function_fp(this, best_A_node_p, best_A_node_p);
            found_goal = true;
        } else {
            generate_successor_list(best_A_node_p, m_actor_p->get_collision_radius() * 2.3f);

            while (!m_successor_list.IsEmpty()) {
                successor_A_node_p = m_successor_list.RemoveHead();

                findpath_cost_function_fp(this, best_A_node_p, successor_A_node_p);

                if (successor_A_node_p->zone_polygon_p == m_target_zone_polygon_p) {
                    found_goal = true;
                    found_A_node_p = successor_A_node_p;
                } else {
                    if ((old_list_node_p = m_open_table_pp[successor_A_node_p->zone_polygon_p->index]) != NULL) {
                        old_A_node_p = old_list_node_p->Item;

                        if (successor_A_node_p->cost < old_A_node_p->cost) {
                            push_A_node(old_list_node_p->Remove());
                            m_open_table_pp[successor_A_node_p->zone_polygon_p->index] =
                                    m_open_list.AddSorted(successor_A_node_p, (int) successor_A_node_p->cost);
                        } else {
                            push_A_node(successor_A_node_p);
                        }
                    } else {
                        if ((closed_old_A_node_p = m_closed_table_pp[successor_A_node_p->zone_polygon_p->index]) != NULL) {
                            if (successor_A_node_p->cost < closed_old_A_node_p->cost - 1.0f) {
                                closed_old_A_node_p->parent_p = successor_A_node_p->parent_p;
                                closed_old_A_node_p->cost = successor_A_node_p->cost;
                                closed_old_A_node_p->g = successor_A_node_p->g;

                                rec_check = 0;
                                if (!propagate_path(closed_old_A_node_p)) {
                                    retrigger_findpath();
                                }

                                printf("%s\n", "Propagate me quickly");
                                sprintf(nodes, "%d fp recurses", rec_check);
                                printf("%s\n", nodes);
                                prop_flag = true;

                                push_A_node(successor_A_node_p);
                            } else {
                                push_A_node(successor_A_node_p);
                            }
                        } else {
                            m_open_table_pp[successor_A_node_p->zone_polygon_p->index] =
                                    m_open_list.AddSorted(successor_A_node_p, (int) successor_A_node_p->cost);
                        }
                    }
                }
            }
        }

        m_closed_table_pp[best_A_node_p->zone_polygon_p->index] = best_A_node_p;
        m_iteration++;
    }

    m_iteration = 0;

    if (found_goal) {
        m_closed_table_pp[found_A_node_p->zone_polygon_p->index] = found_A_node_p;

        save_findpath();

        if (m_status == FOUND_PATH) {
            if (dbg_show_findpath) {
                draw_findpath();
            }
        }
    } else {
        if (m_open_list.IsEmpty()) {
            m_status = NOT_FOUND_PATH;
        }
    }
}

/*
================
FindpathStatus::propagate_path

The search has found a cheaper way to this closed node: hands that on to its neighbours, and to theirs. Returns 0 when it has called
itself too often, which happens with a start or target outside its polygon. Then the search has to begin again
================
*/
lbool FindpathStatus::propagate_path(ANode *current_A_node_p)
{
    ANode_list_node *old_list_node_p;
    List<ANode *> successor_list;
    ANode *successor_A_node_p;
    ANode *old_closed_A_node_p;
    ANode *old_A_node_p;

    if (rec_check > 25) {
        char debug_string[128];

        sprintf(debug_string, "Propagate findpath madness: Start:x:%2f y:%2f z:%2f End:x:%2f y%2f z:%2f\n",
                m_start.x, m_start.y, m_start.z, m_target.x, m_target.y, m_target.z);
        printf("%s\n", debug_string);
        printf("%s\n", "Retriggering findpath with correct data");

        return 0;
    }
    rec_check++;

    generate_propagate_successor_list(&successor_list, current_A_node_p, 15.0f);

    while (!successor_list.IsEmpty()) {
        successor_A_node_p = successor_list.RemoveHead();

        findpath_cost_function_fp(this, current_A_node_p, successor_A_node_p);

        if ((old_list_node_p = m_open_table_pp[successor_A_node_p->zone_polygon_p->index]) != NULL) {
            old_A_node_p = old_list_node_p->Item;

            if (successor_A_node_p->cost < old_A_node_p->cost) {
                push_A_node(old_list_node_p->Remove());
                successor_A_node_p->parent_p = current_A_node_p;
                m_open_table_pp[successor_A_node_p->zone_polygon_p->index] =
                        m_open_list.AddSorted(successor_A_node_p, (int) successor_A_node_p->cost);
            } else {
                push_A_node(successor_A_node_p);
            }
        } else {
            if ((old_closed_A_node_p = m_closed_table_pp[successor_A_node_p->zone_polygon_p->index]) != NULL) {
                if (successor_A_node_p->cost < old_closed_A_node_p->cost - 1.0f) {
                    old_closed_A_node_p->parent_p = successor_A_node_p->parent_p;
                    old_closed_A_node_p->cost = successor_A_node_p->cost;
                    old_closed_A_node_p->g = successor_A_node_p->g;

                    if (!propagate_path(old_closed_A_node_p)) {
                        return 0;
                    }
                    sprintf(nodes, "%d fp recurses", rec_check);
                    printf("%s\n", nodes);
                    push_A_node(successor_A_node_p);
                } else {
                    push_A_node(successor_A_node_p);
                }
            } else {
                push_A_node(successor_A_node_p);            // the search hasn't come there yet, and will find it by itself
            }
        }
    }

    return 1;
}

/*
================
FindpathStatus::generate_successor_list

Fills m_successor_list with a new node for each polygon that one can walk to from this node: through connecting edges that are at
least minimum_edge_length long or that aren't narrowed by walls on both sides, over steps, and over unconnected edges
================
*/
void FindpathStatus::generate_successor_list(ANode *current_A_node_p, float minimum_edge_length)
{
    connecting_edge_s *connecting_edge_p;
    step_edge_s *step_edge_p;
    wall_edge_s *wall_edge_p;                               // set, but not used
    unconnected_edge_s *unconnected_edge_p;
    edge_u *clockwise_edge_list_p;
    list_node *successor_list_node_p;                       // not used
    ANode *successor_A_node_p;
    zone_polygon_s *zp_p = current_A_node_p->zone_polygon_p;
    Vec4 p1, p2, ev;
    int edge_no;
    int clock_edge_index;
    int no_of_edges;
    lbool left_is_wall;
    lbool right_is_wall;

    clockwise_edge_list_p = current_A_node_p->zone_polygon_p->clockwise_edge_list_p;
    no_of_edges = current_A_node_p->zone_polygon_p->no_of_connecting_edges + current_A_node_p->zone_polygon_p->no_of_wall_edges;

    for (edge_no = 0; edge_no < zp_p->no_of_connecting_edges; edge_no++) {
        connecting_edge_p = zp_p->connecting_edge_list_pp[edge_no];

        if (current_A_node_p->eu.connecting_edge_p != connecting_edge_p) {          // not back through the edge that led here
            if (current_A_node_p->zone_polygon_p != connecting_edge_p->zone_polygon_A_p) {
                successor_A_node_p = initialise_A_node(connecting_edge_p->zone_polygon_A_p);
            } else {
                successor_A_node_p = initialise_A_node(connecting_edge_p->zone_polygon_B_p);
            }
            successor_A_node_p->parent_p = current_A_node_p;
            successor_A_node_p->eu.connecting_edge_p = connecting_edge_p;

            clock_edge_index = get_clockwise_edge_index(current_A_node_p->zone_polygon_p, successor_A_node_p->eu);

            left_is_wall = clockwise_edge_list_p[clock_edge_index == 0 ? no_of_edges - 1 : clock_edge_index - 1].wall_edge_p->type == WALL_EDGE;
            left_is_wall |= clockwise_edge_list_p[clock_edge_index == 0 ? no_of_edges - 1 : clock_edge_index - 1].step_edge_p->type == STEP_EDGE;
            left_is_wall |= vertex_in_wall_edge_table[connecting_edge_p->p1 - m_findpath_graph_p->verts_p];
            right_is_wall = clockwise_edge_list_p[(clock_edge_index + 1) % no_of_edges].wall_edge_p->type == WALL_EDGE;
            right_is_wall |= clockwise_edge_list_p[(clock_edge_index + 1) % no_of_edges].step_edge_p->type == STEP_EDGE;
            right_is_wall |= vertex_in_wall_edge_table[connecting_edge_p->p2 - m_findpath_graph_p->verts_p];

            // too narrow to go through?
            if ((connecting_edge_p->length < minimum_edge_length && left_is_wall && right_is_wall)
                    || current_A_node_p->zone_polygon_p == successor_A_node_p->zone_polygon_p) {
                push_A_node(successor_A_node_p);
            } else {
                p1 = *connecting_edge_p->p1;
                p2 = *connecting_edge_p->p2;
                ev = connecting_edge_p->edge_vector;
                ev *= 15.0f;
                if (left_is_wall) {
                    p1 = p1 - ev;
                }
                if (right_is_wall) {
                    p2 = p2 + ev;
                }

                // enters where the straight line to the target crosses the edge, or else near one of its ends
                if (line_intersection1(p1.x, p1.z, p2.x, p2.z, current_A_node_p->entry_point.x, current_A_node_p->entry_point.z,
                        m_target.x, m_target.z, &successor_A_node_p->entry_point.x, &successor_A_node_p->entry_point.z) != 1) {
                    get_A_node_entry_point(successor_A_node_p, &m_target, left_is_wall, right_is_wall);
                } else {
                    successor_A_node_p->entry_point.y = successor_A_node_p->eu.connecting_edge_p->p1->y;
                }

                m_successor_list.AddToHead(successor_A_node_p);
            }
        }
    }

    if (!(m_fp_exception_flag & FP_EXCEPTION_IGNORE_STEPS)) {
        for (edge_no = 0; edge_no < zp_p->no_of_step_edges; edge_no++) {
            step_edge_p = zp_p->step_edge_list_pp[edge_no];

            if (current_A_node_p->eu.step_edge_p != step_edge_p) {
                if (current_A_node_p->zone_polygon_p != step_edge_p->zone_polygon_A_p) {
                    successor_A_node_p = initialise_A_node(step_edge_p->zone_polygon_A_p);
                    successor_A_node_p->eu.step_edge_p = step_edge_p;
                    wall_edge_p = step_edge_p->wall_edge_A_p;
                } else {
                    successor_A_node_p = initialise_A_node(step_edge_p->zone_polygon_B_p);
                    successor_A_node_p->eu.step_edge_p = step_edge_p;
                    wall_edge_p = step_edge_p->wall_edge_B_p;
                }
                successor_A_node_p->parent_p = current_A_node_p;

                get_A_node_entry_point(successor_A_node_p, &m_target, left_is_wall = 1, right_is_wall = 1);

                m_successor_list.AddToHead(successor_A_node_p);
            }
        }
    }

    if (!(m_fp_exception_flag & FP_EXCEPTION_IGNORE_UNCONNECTED)) {
        for (edge_no = 0; edge_no < zp_p->no_of_unconnected_edges; edge_no++) {
            unconnected_edge_p = zp_p->unconnected_edge_list_pp[edge_no];

            if (current_A_node_p->eu.unconnected_edge_p != unconnected_edge_p) {
                if (current_A_node_p->zone_polygon_p != unconnected_edge_p->zone_polygon_A_p) {
                    successor_A_node_p = initialise_A_node(unconnected_edge_p->zone_polygon_A_p);
                    successor_A_node_p->eu.unconnected_edge_p = unconnected_edge_p;
                    wall_edge_p = unconnected_edge_p->edge_A.wall_edge_p;
                } else {
                    successor_A_node_p = initialise_A_node(unconnected_edge_p->zone_polygon_B_p);
                    successor_A_node_p->eu.unconnected_edge_p = unconnected_edge_p;
                    wall_edge_p = unconnected_edge_p->edge_B.wall_edge_p;
                }
                successor_A_node_p->parent_p = current_A_node_p;

                get_A_node_entry_point(successor_A_node_p, &m_target, left_is_wall = 1, right_is_wall = 1);

                m_successor_list.AddToHead(successor_A_node_p);
            }
        }
    }
}

/*
================
FindpathStatus::generate_propagate_successor_list

The same as generate_successor_list, into a list of the caller
================
*/
void FindpathStatus::generate_propagate_successor_list(List<ANode *> *succ_list_p, ANode *current_A_node_p, float minimum_edge_length)
{
    connecting_edge_s *connecting_edge_p;
    step_edge_s *step_edge_p;
    wall_edge_s *wall_edge_p;                               // set, but not used
    unconnected_edge_s *unconnected_edge_p;
    edge_u *clockwise_edge_list_p;
    list_node *successor_list_node_p;                       // not used
    ANode *successor_A_node_p;
    zone_polygon_s *zp_p = current_A_node_p->zone_polygon_p;
    Vec4 p1, p2, ev;
    int edge_no;
    int clock_edge_index;
    int no_of_edges;
    lbool left_is_wall;
    lbool right_is_wall;

    clockwise_edge_list_p = current_A_node_p->zone_polygon_p->clockwise_edge_list_p;
    no_of_edges = current_A_node_p->zone_polygon_p->no_of_connecting_edges + current_A_node_p->zone_polygon_p->no_of_wall_edges;

    for (edge_no = 0; edge_no < zp_p->no_of_connecting_edges; edge_no++) {
        connecting_edge_p = zp_p->connecting_edge_list_pp[edge_no];

        if (current_A_node_p->eu.connecting_edge_p != connecting_edge_p) {          // not back through the edge that led here
            if (current_A_node_p->zone_polygon_p != connecting_edge_p->zone_polygon_A_p) {
                successor_A_node_p = initialise_A_node(connecting_edge_p->zone_polygon_A_p);
            } else {
                successor_A_node_p = initialise_A_node(connecting_edge_p->zone_polygon_B_p);
            }
            successor_A_node_p->parent_p = current_A_node_p;
            successor_A_node_p->eu.connecting_edge_p = connecting_edge_p;

            clock_edge_index = get_clockwise_edge_index(current_A_node_p->zone_polygon_p, successor_A_node_p->eu);

            left_is_wall = clockwise_edge_list_p[clock_edge_index == 0 ? no_of_edges - 1 : clock_edge_index - 1].wall_edge_p->type == WALL_EDGE;
            left_is_wall |= clockwise_edge_list_p[clock_edge_index == 0 ? no_of_edges - 1 : clock_edge_index - 1].step_edge_p->type == STEP_EDGE;
            left_is_wall |= vertex_in_wall_edge_table[connecting_edge_p->p1 - m_findpath_graph_p->verts_p];
            right_is_wall = clockwise_edge_list_p[(clock_edge_index + 1) % no_of_edges].wall_edge_p->type == WALL_EDGE;
            right_is_wall |= clockwise_edge_list_p[(clock_edge_index + 1) % no_of_edges].step_edge_p->type == STEP_EDGE;
            right_is_wall |= vertex_in_wall_edge_table[connecting_edge_p->p2 - m_findpath_graph_p->verts_p];

            // too narrow to go through?
            if (connecting_edge_p->length < minimum_edge_length && left_is_wall && right_is_wall) {
                push_A_node(successor_A_node_p);
            } else {
                p1 = *connecting_edge_p->p1;
                p2 = *connecting_edge_p->p2;
                ev = connecting_edge_p->edge_vector;
                ev *= 15.0f;
                if (left_is_wall) {
                    p1 = p1 - ev;
                }
                if (right_is_wall) {
                    p2 = p2 + ev;
                }

                // enters where the straight line to the target crosses the edge, or else near one of its ends
                if (line_intersection1(p1.x, p1.z, p2.x, p2.z, current_A_node_p->entry_point.x, current_A_node_p->entry_point.z,
                        m_target.x, m_target.z, &successor_A_node_p->entry_point.x, &successor_A_node_p->entry_point.z) != 1) {
                    get_A_node_entry_point(successor_A_node_p, &m_target, left_is_wall, right_is_wall);
                } else {
                    successor_A_node_p->entry_point.y = successor_A_node_p->eu.connecting_edge_p->p1->y;
                }

                succ_list_p->AddToHead(successor_A_node_p);
            }
        }
    }

    if (!(m_fp_exception_flag & FP_EXCEPTION_IGNORE_STEPS)) {
        for (edge_no = 0; edge_no < zp_p->no_of_step_edges; edge_no++) {
            step_edge_p = zp_p->step_edge_list_pp[edge_no];

            if (current_A_node_p->eu.step_edge_p != step_edge_p) {
                if (current_A_node_p->zone_polygon_p != step_edge_p->zone_polygon_A_p) {
                    successor_A_node_p = initialise_A_node(step_edge_p->zone_polygon_A_p);
                    successor_A_node_p->edge_vector_p = &step_edge_p->edge_vector_A;
                    successor_A_node_p->eu.wall_edge_p = step_edge_p->wall_edge_A_p;    // BUG: meant is step_edge_p. A wall has no entry point
                    wall_edge_p = step_edge_p->wall_edge_A_p;
                } else {
                    successor_A_node_p = initialise_A_node(step_edge_p->zone_polygon_B_p);
                    successor_A_node_p->edge_vector_p = &step_edge_p->edge_vector_B;
                    successor_A_node_p->eu.wall_edge_p = step_edge_p->wall_edge_B_p;    // BUG: the same
                    wall_edge_p = step_edge_p->wall_edge_B_p;
                }
                successor_A_node_p->parent_p = current_A_node_p;

                get_A_node_entry_point(successor_A_node_p, &m_target, left_is_wall = 1, right_is_wall = 1);

                succ_list_p->AddToHead(successor_A_node_p);
            }
        }
    }

    if (!(m_fp_exception_flag & FP_EXCEPTION_IGNORE_UNCONNECTED)) {
        for (edge_no = 0; edge_no < zp_p->no_of_unconnected_edges; edge_no++) {
            unconnected_edge_p = zp_p->unconnected_edge_list_pp[edge_no];

            if (current_A_node_p->eu.unconnected_edge_p != unconnected_edge_p) {
                if (current_A_node_p->zone_polygon_p != unconnected_edge_p->zone_polygon_A_p) {
                    successor_A_node_p = initialise_A_node(unconnected_edge_p->zone_polygon_A_p);
                    successor_A_node_p->eu.unconnected_edge_p = unconnected_edge_p;
                    wall_edge_p = unconnected_edge_p->edge_A.wall_edge_p;
                } else {
                    successor_A_node_p = initialise_A_node(unconnected_edge_p->zone_polygon_B_p);
                    successor_A_node_p->eu.unconnected_edge_p = unconnected_edge_p;
                    wall_edge_p = unconnected_edge_p->edge_B.wall_edge_p;
                }
                successor_A_node_p->parent_p = current_A_node_p;

                get_A_node_entry_point(successor_A_node_p, &m_target, left_is_wall = 1, right_is_wall = 1);

                succ_list_p->AddToHead(successor_A_node_p);
            }
        }
    }
}

/*
================
FindpathStatus::initialise_alternative_findpath

There is a path: begins a second search from the target back to the start, which may find a cheaper one. Start and target are
exchanged until restore_original_findpath_data
================
*/
void FindpathStatus::initialise_alternative_findpath()
{
    ANode *start_A_node_p;
    list_node *new_list_node_p;                             // not used
    zone_polygon_s *temp_z_p;
    Vec4 temp;
    char message[128];                                      // not used
    char nodes[6];                                          // not used

    reset_alternative_findpath_status();
    m_status = FINDING_PATH_B;

    temp_z_p = m_start_zone_polygon_p;
    m_start_zone_polygon_p = m_target_zone_polygon_p;
    m_target_zone_polygon_p = temp_z_p;

    temp = m_start;
    m_start = m_target;
    m_target = temp;

    start_A_node_p = initialise_A_node(m_start_zone_polygon_p);
    start_A_node_p->parent_p = start_A_node_p;
    start_A_node_p->entry_point = m_start;
    start_A_node_p->cost = start_A_node_p->entry_point.distance_xz(m_target);
    start_A_node_p->g = 0.0f;

    m_iteration = 0;

    m_open_table_pp[m_start_zone_polygon_p->index] = m_open_list.AddToHead(start_A_node_p);

    m_dest_face_p = NULL;
}

/*
================
FindpathStatus::reset_alternative_findpath_status

As reset_findpath_status, but m_status and both polygons stay
================
*/
void FindpathStatus::reset_alternative_findpath_status()
{
    int node;

    free_A_node_list(&m_open_list);
    free_A_node_list(&m_successor_list);

    for (node = 0; node < m_findpath_graph_p->no_of_zone_polygons; node++) {
        if (m_closed_table_pp[node]) {
            push_A_node(m_closed_table_pp[node]);
        }
    }
    memset(m_open_table_pp, 0, m_findpath_graph_p->no_of_zone_polygons * sizeof(ANode_list_node *));
    memset(m_closed_table_pp, 0, m_findpath_graph_p->no_of_zone_polygons * sizeof(ANode *));
}

/*
================
FindpathStatus::save_findpath

The search has reached its goal: makes the path that m_path_p points to out of the nodes that lead there. right of a node is the
next one, left of the first is the last one. The path of the second search only counts when it is cheaper than the first
================
*/
void FindpathStatus::save_findpath()
{
    ANode *temp_A_node_p;
    ANode *del_A_node_p;
    ANode *end_of_path_p;
    ANode *the_path_p;
    Vec4 temp_entry_point, temp_entry_point2, the_start_point;
    int new_cost;
    int inc = 0;                                            // more than 200 nodes would be an endless loop

    if (m_status == FINDING_PATH_A) {
        end_of_path_p = the_path_p = m_closed_table_pp[m_target_zone_polygon_p->index];

        while (the_path_p->parent_p != the_path_p) {
            m_closed_table_pp[the_path_p->zone_polygon_p->index] = NULL;
            the_path_p->parent_p->right = the_path_p;
            the_path_p = the_path_p->parent_p;

            exists_in_free_A_node_stack(the_path_p);
            inc++;
            if (inc > 200) {
                printf("break_point()\n");
            }
        }
        m_closed_table_pp[m_start_zone_polygon_p->index] = NULL;
        the_path_p->left = end_of_path_p;

        inc = 0;
        while (m_path_p) {
            del_A_node_p = m_path_p;
            m_path_p = m_path_p->right;
            push_A_node(del_A_node_p);

            inc++;
            if (inc > 200) {
                printf("break_point()\n");
            }
        }

        m_path_p = m_current_A_node_p = the_path_p;
        m_status = FOUND_PATH_A;
    } else {
        if (m_status == FINDING_PATH_B) {
            m_status = FOUND_PATH;

            new_cost = (int) m_closed_table_pp[m_target_zone_polygon_p->index]->cost;
            if (new_cost < m_path_p->left->cost) {
                the_start_point.x = m_path_p->entry_point.x;                // set, but not used
                the_start_point.y = m_path_p->entry_point.y;
                the_start_point.z = m_path_p->entry_point.z;

                while (m_path_p) {
                    del_A_node_p = m_path_p;
                    m_path_p = m_path_p->right;
                    push_A_node(del_A_node_p);
                }

                temp_A_node_p = m_path_p = end_of_path_p = m_closed_table_pp[m_target_zone_polygon_p->index];

                // this search went backwards, so where it came into a polygon is where the path leaves it: moves the points on by one
                temp_entry_point2 = m_target;
                while (temp_A_node_p != temp_A_node_p->parent_p) {
                    temp_entry_point = temp_A_node_p->entry_point;
                    temp_A_node_p->entry_point = temp_entry_point2;

                    temp_entry_point2 = temp_entry_point;
                    m_closed_table_pp[temp_A_node_p->zone_polygon_p->index] = NULL;

                    temp_A_node_p->right = temp_A_node_p->parent_p;
                    temp_A_node_p = temp_A_node_p->right;
                    end_of_path_p = temp_A_node_p;
                }
                end_of_path_p->right = NULL;
                temp_A_node_p->entry_point = temp_entry_point2;
                m_path_p->left = end_of_path_p;

                m_closed_table_pp[m_target_zone_polygon_p->index] = NULL;
                m_closed_table_pp[m_start_zone_polygon_p->index] = NULL;
            }

            restore_original_findpath_data();
        }
    }
}

/*
================
FindpathStatus::restore_original_findpath_data

Behind the second search: start and target change places again, and the path is ready to be walked
================
*/
void FindpathStatus::restore_original_findpath_data()
{
    zone_polygon_s *temp_z_p;
    Vec4 start_point;

    start_point = m_start;
    m_start = m_target;
    m_target = start_point;
    m_nav_target = start_point;

    temp_z_p = m_target_zone_polygon_p;
    m_target_zone_polygon_p = m_start_zone_polygon_p;
    m_start_zone_polygon_p = temp_z_p;

    m_current_A_node_p = m_path_p;
}

/*
================
FindpathStatus::get_A_node_entry_point

Chooses the place at which the path crosses the node's edge into its polygon. Over a connecting edge or a step it is the end of
the edge that lies nearer to the target, moved towards the middle: by 15 beside a wall, else by 25. Over an unconnected edge it is
the middle of the edge on this node's side
================
*/
void FindpathStatus::get_A_node_entry_point(ANode *A_node_p, Vec4 *target_p, lbool p1_next_to_wall, lbool p2_next_to_wall)
{
    wall_edge_s *wall_edge_p;
    unconnected_edge_s *unconnected_edge_p;
    connecting_edge_s *connecting_edge_p;
    Vec4 *edge_vector_p;
    float upper_y;                                          // worked out for a step, but nothing reads it

    switch (A_node_p->eu.connecting_edge_p->type) {
    case CONNECTING_EDGE:
        edge_vector_p = &A_node_p->eu.connecting_edge_p->edge_vector;

        if (A_node_p->eu.connecting_edge_p->p1->distance2(*target_p) < A_node_p->eu.connecting_edge_p->p2->distance2(*target_p)) {
            A_node_p->closest_vertex_p = A_node_p->eu.connecting_edge_p->p1;

            if (p1_next_to_wall) {
                A_node_p->entry_point.x = A_node_p->eu.connecting_edge_p->p1->x - edge_vector_p->x * 15.0f;
                A_node_p->entry_point.y = A_node_p->eu.connecting_edge_p->p1->y;
                A_node_p->entry_point.z = A_node_p->eu.connecting_edge_p->p1->z - edge_vector_p->z * 15.0f;
            } else {
                A_node_p->entry_point.x = A_node_p->eu.connecting_edge_p->p1->x - edge_vector_p->x * 25.0f;
                A_node_p->entry_point.y = A_node_p->eu.connecting_edge_p->p1->y;
                A_node_p->entry_point.z = A_node_p->eu.connecting_edge_p->p1->z - edge_vector_p->z * 25.0f;
            }
        } else {
            A_node_p->closest_vertex_p = A_node_p->eu.connecting_edge_p->p2;

            if (p2_next_to_wall) {
                A_node_p->entry_point.x = A_node_p->eu.connecting_edge_p->p2->x + edge_vector_p->x * 15.0f;
                A_node_p->entry_point.y = A_node_p->eu.connecting_edge_p->p2->y;
                A_node_p->entry_point.z = A_node_p->eu.connecting_edge_p->p2->z + edge_vector_p->z * 15.0f;
            } else {
                A_node_p->entry_point.x = A_node_p->eu.connecting_edge_p->p2->x + edge_vector_p->x * 25.0f;
                A_node_p->entry_point.y = A_node_p->eu.connecting_edge_p->p2->y;
                A_node_p->entry_point.z = A_node_p->eu.connecting_edge_p->p2->z + edge_vector_p->z * 25.0f;
            }
        }
        break;
    case STEP_EDGE:
        if (A_node_p->zone_polygon_p == A_node_p->eu.step_edge_p->zone_polygon_A_p) {
            edge_vector_p = &A_node_p->eu.step_edge_p->edge_vector_B;
            wall_edge_p = A_node_p->eu.step_edge_p->wall_edge_B_p;
        } else {
            edge_vector_p = &A_node_p->eu.step_edge_p->edge_vector_A;
            wall_edge_p = A_node_p->eu.step_edge_p->wall_edge_A_p;
        }

        // BUG: closest_vertex_p gets one of the step's two polygons. wall_edge_p has the vertices
        if (wall_edge_p->p1->distance(*target_p) < wall_edge_p->p2->distance(*target_p)) {
            if (A_node_p->eu.step_edge_p->wall_edge_A_p->p1->y > A_node_p->eu.step_edge_p->wall_edge_B_p->p1->y) {
                upper_y = A_node_p->eu.step_edge_p->wall_edge_A_p->p1->y;
            } else {
                upper_y = A_node_p->eu.step_edge_p->wall_edge_B_p->p1->y;
            }
            A_node_p->closest_vertex_p = A_node_p->eu.connecting_edge_p->p1;

            if (p1_next_to_wall) {
                A_node_p->entry_point.x = wall_edge_p->p1->x - edge_vector_p->x * 15.0f;
                A_node_p->entry_point.y = wall_edge_p->p1->y;
                A_node_p->entry_point.z = wall_edge_p->p1->z - edge_vector_p->z * 15.0f;
            } else {
                A_node_p->entry_point.x = wall_edge_p->p1->x - edge_vector_p->x * 25.0f;
                A_node_p->entry_point.y = wall_edge_p->p1->y;
                A_node_p->entry_point.z = wall_edge_p->p1->z - edge_vector_p->z * 25.0f;
            }
        } else {
            if (A_node_p->eu.step_edge_p->wall_edge_A_p->p2->y > A_node_p->eu.step_edge_p->wall_edge_B_p->p2->y) {
                upper_y = A_node_p->eu.step_edge_p->wall_edge_A_p->p2->y;
            } else {
                upper_y = A_node_p->eu.step_edge_p->wall_edge_B_p->p2->y;
            }
            A_node_p->closest_vertex_p = A_node_p->eu.connecting_edge_p->p2;

            if (p2_next_to_wall) {
                A_node_p->entry_point.x = wall_edge_p->p2->x + edge_vector_p->x * 15.0f;
                A_node_p->entry_point.y = wall_edge_p->p2->y;
                A_node_p->entry_point.z = wall_edge_p->p2->z + edge_vector_p->z * 15.0f;
            } else {
                A_node_p->entry_point.x = wall_edge_p->p2->x + edge_vector_p->x * 25.0f;
                A_node_p->entry_point.y = wall_edge_p->p2->y;
                A_node_p->entry_point.z = wall_edge_p->p2->z + edge_vector_p->z * 25.0f;
            }
        }
        break;
    case UNCONNECTED_EDGE:
        unconnected_edge_p = A_node_p->eu.unconnected_edge_p;
        if (A_node_p->zone_polygon_p->index == unconnected_edge_p->zone_polygon_A_p->index) {
            if (unconnected_edge_p->edge_A.wall_edge_p->type == WALL_EDGE) {
                wall_edge_p = unconnected_edge_p->edge_A.wall_edge_p;
                A_node_p->entry_point = *wall_edge_p->p1 + *wall_edge_p->p2;
                A_node_p->entry_point.x /= 2.0f;
                A_node_p->entry_point.y /= 2.0f;
                A_node_p->entry_point.z /= 2.0f;
            } else {
                connecting_edge_p = unconnected_edge_p->edge_A.connecting_edge_p;
                A_node_p->entry_point = *connecting_edge_p->p1 + *connecting_edge_p->p2;
                A_node_p->entry_point.x /= 2.0f;
                A_node_p->entry_point.y /= 2.0f;
                A_node_p->entry_point.z /= 2.0f;
            }
        } else {
            if (unconnected_edge_p->edge_B.wall_edge_p->type == WALL_EDGE) {
                wall_edge_p = unconnected_edge_p->edge_B.wall_edge_p;
                A_node_p->entry_point = *wall_edge_p->p1 + *wall_edge_p->p2;
                A_node_p->entry_point.x /= 2.0f;
                A_node_p->entry_point.y /= 2.0f;
                A_node_p->entry_point.z /= 2.0f;
            } else {
                connecting_edge_p = unconnected_edge_p->edge_B.connecting_edge_p;
                A_node_p->entry_point = *connecting_edge_p->p1 + *connecting_edge_p->p2;
                A_node_p->entry_point.x /= 2.0f;
                A_node_p->entry_point.y /= 2.0f;
                A_node_p->entry_point.z /= 2.0f;
            }
        }
        break;
    }
}

/*
================
FindpathStatus::return_two_walls_containing_vertex

Looks for the two walls that begin or end at this vertex, also in the polygons on the other side of connecting edges that have it.
Returns 1 when both are found. What it found has to be NULL at the first call
================
*/
lbool FindpathStatus::return_two_walls_containing_vertex(zone_polygon_s *z_p, zone_polygon_s *from_z_p, Vec4 *check_vertex_p,
        wall_edge_s **found_wall_edge_A_pp, wall_edge_s **found_wall_edge_B_pp)
{
    connecting_edge_s *connecting_edge_p;
    wall_edge_s *wall_edge_p;
    int e;

    for (e = 0; e < z_p->no_of_wall_edges - z_p->no_of_step_edges; e++) {
        wall_edge_p = z_p->wall_edge_list_pp[e];

        if (wall_edge_p->p1 == check_vertex_p || wall_edge_p->p2 == check_vertex_p) {
            if (!*found_wall_edge_A_pp) {
                *found_wall_edge_A_pp = wall_edge_p;
            } else {
                *found_wall_edge_B_pp = wall_edge_p;
                return 1;
            }
        }
    }

    for (e = 0; e < z_p->no_of_connecting_edges; e++) {
        connecting_edge_p = z_p->connecting_edge_list_pp[e];

        if (connecting_edge_p->p1 == check_vertex_p || connecting_edge_p->p2 == check_vertex_p) {
            if (z_p == connecting_edge_p->zone_polygon_B_p) {
                if (connecting_edge_p->zone_polygon_A_p != from_z_p) {
                    return_two_walls_containing_vertex(connecting_edge_p->zone_polygon_A_p, z_p, check_vertex_p,
                            found_wall_edge_A_pp, found_wall_edge_B_pp);
                }
            } else {
                if (connecting_edge_p->zone_polygon_B_p != from_z_p) {
                    return_two_walls_containing_vertex(connecting_edge_p->zone_polygon_B_p, z_p, check_vertex_p,
                            found_wall_edge_A_pp, found_wall_edge_B_pp);
                }
            }
            if (*found_wall_edge_A_pp && *found_wall_edge_B_pp) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
FindpathStatus::return_two_walls_over_vertex_thru_stairs

The same without a result, and over steps as well. There the search goes on with the vertex above or below this one
================
*/
void FindpathStatus::return_two_walls_over_vertex_thru_stairs(zone_polygon_s *z_p, zone_polygon_s *from_z_p, Vec4 *check_vertex_p,
        wall_edge_s **found_wall_edge_A_pp, wall_edge_s **found_wall_edge_B_pp)
{
    connecting_edge_s *connecting_edge_p;
    step_edge_s *step_edge_p;
    wall_edge_s *wall_edge_p;
    Vec4 *new_check_vertex_p;
    int e;

    for (e = 0; e < z_p->no_of_wall_edges - z_p->no_of_step_edges; e++) {
        wall_edge_p = z_p->wall_edge_list_pp[e];

        if (wall_edge_p->p1 == check_vertex_p || wall_edge_p->p2 == check_vertex_p) {
            if (!*found_wall_edge_A_pp) {
                *found_wall_edge_A_pp = wall_edge_p;
            } else {
                *found_wall_edge_B_pp = wall_edge_p;
                return;
            }
        }
    }

    for (e = 0; e < z_p->no_of_connecting_edges; e++) {
        connecting_edge_p = z_p->connecting_edge_list_pp[e];

        if (connecting_edge_p->p1 == check_vertex_p || connecting_edge_p->p2 == check_vertex_p) {
            if (z_p == connecting_edge_p->zone_polygon_B_p) {
                if (connecting_edge_p->zone_polygon_A_p != from_z_p) {
                    return_two_walls_over_vertex_thru_stairs(connecting_edge_p->zone_polygon_A_p, z_p, check_vertex_p,
                            found_wall_edge_A_pp, found_wall_edge_B_pp);
                }
            } else {
                if (connecting_edge_p->zone_polygon_B_p != from_z_p) {
                    return_two_walls_over_vertex_thru_stairs(connecting_edge_p->zone_polygon_B_p, z_p, check_vertex_p,
                            found_wall_edge_A_pp, found_wall_edge_B_pp);
                }
            }
            if (*found_wall_edge_A_pp && *found_wall_edge_B_pp) {
                return;
            }
        }
    }

    for (e = 0; e < z_p->no_of_step_edges; e++) {
        step_edge_p = z_p->step_edge_list_pp[e];

        if (z_p == step_edge_p->zone_polygon_B_p) {
            if (step_edge_p->wall_edge_B_p->p1 == check_vertex_p || step_edge_p->wall_edge_B_p->p2 == check_vertex_p) {
                if (step_edge_p->wall_edge_B_p->p1->x == step_edge_p->wall_edge_A_p->p1->x
                        && step_edge_p->wall_edge_B_p->p1->z == step_edge_p->wall_edge_A_p->p1->z) {
                    new_check_vertex_p = step_edge_p->wall_edge_A_p->p1;
                } else {
                    new_check_vertex_p = step_edge_p->wall_edge_A_p->p2;
                }
                if (from_z_p != step_edge_p->zone_polygon_A_p) {
                    return_two_walls_over_vertex_thru_stairs(step_edge_p->zone_polygon_A_p, z_p, new_check_vertex_p,
                            found_wall_edge_A_pp, found_wall_edge_B_pp);
                }
            }
        } else {
            if (step_edge_p->wall_edge_A_p->p1 == check_vertex_p || step_edge_p->wall_edge_A_p->p2 == check_vertex_p) {
                if (step_edge_p->wall_edge_A_p->p1->x == step_edge_p->wall_edge_B_p->p1->x
                        && step_edge_p->wall_edge_A_p->p1->z == step_edge_p->wall_edge_B_p->p1->z) {
                    new_check_vertex_p = step_edge_p->wall_edge_B_p->p1;
                } else {
                    new_check_vertex_p = step_edge_p->wall_edge_B_p->p2;
                }
                if (from_z_p != step_edge_p->zone_polygon_B_p) {
                    return_two_walls_over_vertex_thru_stairs(step_edge_p->zone_polygon_B_p, z_p, new_check_vertex_p,
                            found_wall_edge_A_pp, found_wall_edge_B_pp);
                }
            }
        }
    }
}

/*
================
FindpathStatus::vector_collides_with_wall

The first wall that the line from vector_position_p to vector_end_p meets, or NULL. The line begins in zone_polygon_p, and is
followed from polygon to polygon. from_zone_polygon_p is where it came from; at the first call it is zone_polygon_p, too
================
*/
wall_edge_s *FindpathStatus::vector_collides_with_wall(zone_polygon_s *zone_polygon_p, zone_polygon_s *from_zone_polygon_p,
        Vec4 *vector_position_p, Vec4 *vector_end_p)
{
    zone_polygon_s *adjacent_zone_polygon_p;
    FpFace *face_on_p;                                      // not used
    connecting_edge_s *connecting_edge_p;
    step_edge_s *step_edge_p;
    wall_edge_s *wall_edge_p;
    Vec4 *p1, *p2;
    Vec4 new_vector_position;
    Vec4 *normal_p;                                         // set, but not used
    Vec4 normal;
    float intersect_x;
    float intersect_z;
    int no_of_edges;
    int edge_no;

    for (edge_no = 0; edge_no < zone_polygon_p->no_of_wall_edges - zone_polygon_p->no_of_step_edges; edge_no++) {
        wall_edge_p = zone_polygon_p->wall_edge_list_pp[edge_no];

        if (line_intersection1(wall_edge_p->p1->x, wall_edge_p->p1->z, wall_edge_p->p2->x, wall_edge_p->p2->z,
                vector_position_p->x, vector_position_p->z, vector_end_p->x, vector_end_p->z, &intersect_x, &intersect_z) == 1) {
            return wall_edge_p;
        }
    }

    no_of_edges = zone_polygon_p->no_of_connecting_edges + zone_polygon_p->no_of_wall_edges;

    for (edge_no = 0; edge_no < no_of_edges; edge_no++) {
        switch (zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p->type) {
        case WALL_EDGE:
            adjacent_zone_polygon_p = from_zone_polygon_p;  // done above: skip it
            break;
        case CONNECTING_EDGE:
            connecting_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p;

            p1 = connecting_edge_p->p1;
            p2 = connecting_edge_p->p2;

            normal.x = -connecting_edge_p->edge_vector.z;
            normal.y = -connecting_edge_p->edge_vector.y;
            normal.z = connecting_edge_p->edge_vector.x;
            normal_p = &normal;

            if (connecting_edge_p->zone_polygon_A_p == zone_polygon_p) {
                adjacent_zone_polygon_p = connecting_edge_p->zone_polygon_B_p;
            } else {
                adjacent_zone_polygon_p = connecting_edge_p->zone_polygon_A_p;
            }
            break;
        case STEP_EDGE:
            step_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].step_edge_p;

            p1 = step_edge_p->wall_edge_A_p->p1;
            p2 = step_edge_p->wall_edge_A_p->p2;

            normal_p = &step_edge_p->wall_edge_A_p->normal;

            if (step_edge_p->zone_polygon_A_p == zone_polygon_p) {
                adjacent_zone_polygon_p = step_edge_p->zone_polygon_B_p;
            } else {
                adjacent_zone_polygon_p = step_edge_p->zone_polygon_A_p;
            }
            break;
        }

        if (adjacent_zone_polygon_p != from_zone_polygon_p) {
            if (line_intersection1(p1->x, p1->z, p2->x, p2->z, vector_position_p->x, vector_position_p->z,
                    vector_end_p->x, vector_end_p->z, &intersect_x, &intersect_z) == 1) {
                if (vector_position_p->x == intersect_x && vector_position_p->z == intersect_z) {
                    return NULL;                            // no step forward
                }
                new_vector_position.x = intersect_x;
                new_vector_position.y = vector_position_p->y;
                new_vector_position.z = intersect_z;

                return vector_collides_with_wall(adjacent_zone_polygon_p, zone_polygon_p, &new_vector_position, vector_end_p);
            }
        }
    }

    return NULL;
}

/*
================
FindpathStatus::calc_vector_collision

The same, and tells where: *collision_point_p is the place on the wall, or the end of the line when there is none,
*end_zone_polygon_pp the polygon that it lies in. With FP_EXCEPTION_IGNORE_STEPS in fp_except a step is a wall, too
================
*/
wall_edge_s *FindpathStatus::calc_vector_collision(zone_polygon_s *zone_polygon_p, zone_polygon_s *from_zone_polygon_p,
        Vec4 *vector_position_p, Vec4 *vector_end_p, zone_polygon_s **end_zone_polygon_pp, Vec4 *collision_point_p, int fp_except)
{
    zone_polygon_s *adjacent_zone_polygon_p;
    connecting_edge_s *connecting_edge_p;
    step_edge_s *step_edge_p;
    wall_edge_s *wall_edge_p;
    Vec4 *p1, *p2;
    Vec4 new_vector_position;
    float intersect_x;
    float intersect_z;
    int no_of_edges;
    int edge_no;
    edge_e edge_type;

    for (edge_no = 0; edge_no < zone_polygon_p->no_of_wall_edges - zone_polygon_p->no_of_step_edges; edge_no++) {
        wall_edge_p = zone_polygon_p->wall_edge_list_pp[edge_no];

        if (line_intersection1(wall_edge_p->p1->x, wall_edge_p->p1->z, wall_edge_p->p2->x, wall_edge_p->p2->z,
                vector_position_p->x, vector_position_p->z, vector_end_p->x, vector_end_p->z, &intersect_x, &intersect_z) == 1) {
            collision_point_p->x = intersect_x;
            collision_point_p->y = wall_edge_p->p1->y;
            collision_point_p->z = intersect_z;

            *end_zone_polygon_pp = zone_polygon_p;
            return wall_edge_p;
        }
    }

    no_of_edges = zone_polygon_p->no_of_connecting_edges + zone_polygon_p->no_of_wall_edges;

    for (edge_no = 0; edge_no < no_of_edges; edge_no++) {
        switch (edge_type = zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p->type) {
        case WALL_EDGE:
            adjacent_zone_polygon_p = from_zone_polygon_p;
            break;
        case CONNECTING_EDGE:
            connecting_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p;

            p1 = connecting_edge_p->p1;
            p2 = connecting_edge_p->p2;

            if (connecting_edge_p->zone_polygon_A_p == zone_polygon_p) {
                adjacent_zone_polygon_p = connecting_edge_p->zone_polygon_B_p;
            } else {
                adjacent_zone_polygon_p = connecting_edge_p->zone_polygon_A_p;
            }
            break;
        case STEP_EDGE:
            step_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].step_edge_p;

            if (step_edge_p->zone_polygon_A_p == zone_polygon_p) {
                wall_edge_p = step_edge_p->wall_edge_A_p;
                adjacent_zone_polygon_p = step_edge_p->zone_polygon_B_p;
            } else {
                wall_edge_p = step_edge_p->wall_edge_B_p;
                adjacent_zone_polygon_p = step_edge_p->zone_polygon_A_p;
            }

            p1 = wall_edge_p->p1;
            p2 = wall_edge_p->p2;
            break;
        }

        if (adjacent_zone_polygon_p != from_zone_polygon_p) {
            if (line_intersection1(p1->x, p1->z, p2->x, p2->z, vector_position_p->x, vector_position_p->z,
                    vector_end_p->x, vector_end_p->z, &intersect_x, &intersect_z) == 1) {
                if (vector_position_p->x == intersect_x && vector_position_p->z == intersect_z) {
                    return NULL;
                }

                if (edge_type == STEP_EDGE && (fp_except & FP_EXCEPTION_IGNORE_STEPS)) {
                    collision_point_p->x = intersect_x;
                    collision_point_p->y = wall_edge_p->p1->y;
                    collision_point_p->z = intersect_z;

                    *end_zone_polygon_pp = zone_polygon_p;
                    return wall_edge_p;
                } else {
                    new_vector_position.x = intersect_x;
                    new_vector_position.y = vector_position_p->y;
                    new_vector_position.z = intersect_z;

                    return calc_vector_collision(adjacent_zone_polygon_p, zone_polygon_p, &new_vector_position, vector_end_p,
                            end_zone_polygon_pp, collision_point_p, fp_except);
                }
            }
        }
    }

    *end_zone_polygon_pp = zone_polygon_p;

    collision_point_p->x = vector_end_p->x;
    collision_point_p->y = (*end_zone_polygon_pp)->centroid.y;
    collision_point_p->z = vector_end_p->z;

    if ((*end_zone_polygon_pp)->m_face_p) {
        calculate_y_position_on_polygon((*end_zone_polygon_pp)->m_face_p, collision_point_p);
    }

    return NULL;
}

/*
================
FindpathStatus::vector_collision_with_walls_and_doors

The same with the doors, whose edges are all in door_edge_zone_poly: returns whichever of wall and door comes first. A door only
counts when it is at most 50 higher or lower than the place where the line ends
================
*/
wall_edge_s *FindpathStatus::vector_collision_with_walls_and_doors(zone_polygon_s *zone_polygon_p, Vec4 *start_point_p,
        Vec4 *end_point_p, zone_polygon_s **end_zone_polygon_pp, Vec4 *collision_point_p, int fp_except)
{
    zone_polygon_s *closer_zone_polygon_p;
    wall_edge_s *wall_edge_p;
    wall_edge_s *closer_wall_edge_p;
    Vec4 new_end_point, closer_collision_point;

    if ((wall_edge_p = calc_vector_collision(&door_edge_zone_poly, &door_edge_zone_poly, start_point_p, end_point_p,
            end_zone_polygon_pp, collision_point_p, 0)) != NULL) {
        new_end_point = *collision_point_p;                 // look for a wall in front of the door

        if ((closer_wall_edge_p = calc_vector_collision(zone_polygon_p, zone_polygon_p, start_point_p, &new_end_point,
                &closer_zone_polygon_p, &closer_collision_point, fp_except)) != NULL) {
            *collision_point_p = closer_collision_point;
            *end_zone_polygon_pp = closer_zone_polygon_p;

            return closer_wall_edge_p;
        } else {
            if (fabsf(wall_edge_p->p1->y - closer_collision_point.y) <= 50.0f) {
                *end_zone_polygon_pp = closer_zone_polygon_p;

                return wall_edge_p;
            }
        }
    } else {
        if ((wall_edge_p = calc_vector_collision(zone_polygon_p, zone_polygon_p, start_point_p, end_point_p,
                end_zone_polygon_pp, collision_point_p, fp_except)) != NULL) {
            return wall_edge_p;
        }
    }

    return NULL;
}

/*
================
FindpathStatus::check_target_too_close_to_doors
================
*/
lbool FindpathStatus::check_target_too_close_to_doors()
{
    float solid_radius = m_actor_p->get_collision_radius() * 1.05f;

    return check_point_too_close_to_doors(&m_target, solid_radius);
}

/*
================
FindpathStatus::check_point_too_close_to_doors

Is a door less than check_radius away from this place?
================
*/
lbool FindpathStatus::check_point_too_close_to_doors(Vec4 *target_p, float check_radius)
{
    zone_polygon_s *zone_polygon_p = &door_edge_zone_poly;
    wall_edge_s *wall_edge_p;
    int wall_no;
    int no_of_wall_edges;
    float d_to_wall;

    no_of_wall_edges = zone_polygon_p->no_of_wall_edges - zone_polygon_p->no_of_step_edges;

    for (wall_no = 0; wall_no < no_of_wall_edges; wall_no++) {
        wall_edge_p = zone_polygon_p->wall_edge_list_pp[wall_no];

        if (in_line_field(target_p, wall_edge_p->p1, wall_edge_p->p2, &wall_edge_p->normal)) {
            d_to_wall = distance_from_point_to_line(target_p, wall_edge_p->p1, &wall_edge_p->normal);
            if (d_to_wall < check_radius) {
                return 1;
            }
        }
    }

    return 0;
}

/*
================
FindpathGraph::relocate_pointers

The graph has just been loaded, and begins at base_address_p. Its pointers are offsets from there or numbers of elements: makes real
ones of them, and builds what isn't in the file (vertex_in_wall_edge_table and the planes of the edges)
================
*/
void FindpathGraph::relocate_pointers(ubyte *base_address_p)
{
    zone_polygon_list_p = (zone_polygon_s *) ((int) zone_polygon_list_p + (int) base_address_p);
    verts_p = (Vec4 *) ((int) verts_p + (int) base_address_p);
    faces_p = (FpFace *) ((int) faces_p + (int) base_address_p);
    connecting_edge_list_p = (connecting_edge_s *) ((int) connecting_edge_list_p + (int) base_address_p);
    wall_edge_list_p = (wall_edge_s *) ((int) wall_edge_list_p + (int) base_address_p);
    step_edge_list_p = (step_edge_s *) ((int) step_edge_list_p + (int) base_address_p);
    unconnected_edge_list_p = (unconnected_edge_s *) ((int) unconnected_edge_list_p + (int) base_address_p);

    for (int i = 0; i < num_faces; i++) {
        faces_p[i].vertex_offset_p = (snvert *) &base_address_p[(int) faces_p[i].vertex_offset_p];
    }

    // an edge belongs to two polygons: these tables note whether it is done
    bool *con_edge_is_init = (bool *) dbg_malloc(0, no_of_connecting_edges * sizeof(bool), 4085, __FILE__, "FP");
    memset(con_edge_is_init, 0, no_of_connecting_edges * sizeof(bool));

    bool *step_edge_is_init = (bool *) dbg_malloc(0, no_of_step_edges * sizeof(bool), 4090, __FILE__, "FP");
    memset(step_edge_is_init, 0, no_of_step_edges * sizeof(bool));

    bool *uncon_edge_is_init = (bool *) dbg_malloc(0, no_of_unconnected_edges * sizeof(bool), 4095, __FILE__, "FP");
    memset(uncon_edge_is_init, 0, no_of_unconnected_edges * sizeof(bool));

    for (int zp = 0; zp < no_of_zone_polygons; zp++) {
        zone_polygon_s *zone_polygon_p = &zone_polygon_list_p[zp];
        connecting_edge_s *connecting_edge_p;
        wall_edge_s *wall_edge_p;
        step_edge_s *step_edge_p;
        unconnected_edge_s *unconnected_edge_p;

        zone_polygon_p->m_face_p = &faces_p[(int) zone_polygon_p->m_face_p];
        zone_polygon_p->m_face_p->zone_poly_p = zone_polygon_p;

        zone_polygon_p->clockwise_edge_list_p = (edge_u *) &base_address_p[(int) zone_polygon_p->clockwise_edge_list_p];
        zone_polygon_p->connecting_edge_list_pp =
                (connecting_edge_s **) &base_address_p[(int) zone_polygon_p->connecting_edge_list_pp];
        zone_polygon_p->wall_edge_list_pp = (wall_edge_s **) &base_address_p[(int) zone_polygon_p->wall_edge_list_pp];
        zone_polygon_p->step_edge_list_pp = (step_edge_s **) &base_address_p[(int) zone_polygon_p->step_edge_list_pp];
        zone_polygon_p->unconnected_edge_list_pp =
                (unconnected_edge_s **) &base_address_p[(int) zone_polygon_p->unconnected_edge_list_pp];

        for (int edge = 0; edge < zone_polygon_p->no_of_connecting_edges; edge++) {
            int connecting_edge_index = (int) zone_polygon_p->connecting_edge_list_pp[edge];

            connecting_edge_p = zone_polygon_p->connecting_edge_list_pp[edge] =
                    connecting_edge_list_p + connecting_edge_index;

            if (!con_edge_is_init[connecting_edge_index]) {
                con_edge_is_init[connecting_edge_index] = true;

                connecting_edge_p->zone_polygon_A_p = &zone_polygon_list_p[(int) connecting_edge_p->zone_polygon_A_p];
                connecting_edge_p->zone_polygon_B_p = &zone_polygon_list_p[(int) connecting_edge_p->zone_polygon_B_p];
            }
        }

        for (int edge = 0; edge < zone_polygon_p->no_of_wall_edges; edge++) {
            int wall_edge_index = (int) zone_polygon_p->wall_edge_list_pp[edge];

            zone_polygon_p->wall_edge_list_pp[edge] = wall_edge_p = wall_edge_list_p + wall_edge_index;     // no neighbour to look up
        }

        for (int edge = 0; edge < zone_polygon_p->no_of_step_edges; edge++) {
            int step_edge_index = (int) zone_polygon_p->step_edge_list_pp[edge];

            zone_polygon_p->step_edge_list_pp[edge] = step_edge_p = step_edge_list_p + step_edge_index;
            if (!step_edge_is_init[step_edge_index]) {
                step_edge_is_init[step_edge_index] = true;

                step_edge_p->zone_polygon_A_p = &zone_polygon_list_p[(int) step_edge_p->zone_polygon_A_p];
                step_edge_p->zone_polygon_B_p = &zone_polygon_list_p[(int) step_edge_p->zone_polygon_B_p];

                step_edge_p->wall_edge_A_p = &wall_edge_list_p[(int) step_edge_p->wall_edge_A_p];
                step_edge_p->wall_edge_B_p = &wall_edge_list_p[(int) step_edge_p->wall_edge_B_p];
            }
        }

        for (int edge = 0; edge < zone_polygon_p->no_of_unconnected_edges; edge++) {
            int unconnected_edge_index = (int) zone_polygon_p->unconnected_edge_list_pp[edge];

            zone_polygon_p->unconnected_edge_list_pp[edge] = unconnected_edge_p =
                    unconnected_edge_list_p + unconnected_edge_index;
            if (!uncon_edge_is_init[unconnected_edge_index]) {
                int edge_type;

                uncon_edge_is_init[unconnected_edge_index] = true;

                unconnected_edge_p->zone_polygon_A_p = &zone_polygon_list_p[(int) unconnected_edge_p->zone_polygon_A_p];
                unconnected_edge_p->zone_polygon_B_p = &zone_polygon_list_p[(int) unconnected_edge_p->zone_polygon_B_p];

                // the upper eight bits are the type of the edge, the others its number
                edge_type = (int) unconnected_edge_p->edge_A.connecting_edge_p >> 24;
                switch (edge_type) {
                case CONNECTING_EDGE:
                    unconnected_edge_p->edge_A.connecting_edge_p =
                            &connecting_edge_list_p[(int) unconnected_edge_p->edge_A.connecting_edge_p & 0xFFFFFF];
                    break;
                case WALL_EDGE:
                    unconnected_edge_p->edge_A.wall_edge_p =
                            &wall_edge_list_p[(int) unconnected_edge_p->edge_A.wall_edge_p & 0xFFFFFF];
                    break;
                }
                edge_type = (int) unconnected_edge_p->edge_B.connecting_edge_p >> 24;
                switch (edge_type) {
                case CONNECTING_EDGE:
                    unconnected_edge_p->edge_B.connecting_edge_p =
                            &connecting_edge_list_p[(int) unconnected_edge_p->edge_B.connecting_edge_p & 0xFFFFFF];
                    break;
                case WALL_EDGE:
                    unconnected_edge_p->edge_B.wall_edge_p =
                            &wall_edge_list_p[(int) unconnected_edge_p->edge_B.wall_edge_p & 0xFFFFFF];
                    break;
                }
            }
        }

        int no_of_edges = zone_polygon_p->no_of_connecting_edges + zone_polygon_p->no_of_wall_edges;

        int connecting_edge_index;
        int step_edge_index;
        int wall_edge_index;
        int unconnected_edge_index;
        for (int edge = 0; edge < no_of_edges; edge++) {
            int clock_edge = (int) zone_polygon_p->clockwise_edge_list_p[edge].connecting_edge_p;   // type and number again

            switch (clock_edge >> 24) {
            case CONNECTING_EDGE:
                connecting_edge_index = clock_edge & 0xFFFFFF;
                zone_polygon_p->clockwise_edge_list_p[edge].connecting_edge_p =
                        zone_polygon_p->connecting_edge_list_pp[connecting_edge_index];
                break;
            case STEP_EDGE:
                step_edge_index = clock_edge & 0xFFFFFF;
                zone_polygon_p->clockwise_edge_list_p[edge].step_edge_p =
                        zone_polygon_p->step_edge_list_pp[step_edge_index];
                break;
            case WALL_EDGE:
                wall_edge_index = clock_edge & 0xFFFFFF;
                zone_polygon_p->clockwise_edge_list_p[edge].wall_edge_p =
                        zone_polygon_p->wall_edge_list_pp[wall_edge_index];
                break;
            case UNCONNECTED_EDGE:
                unconnected_edge_index = clock_edge & 0xFFFFFF;
                zone_polygon_p->clockwise_edge_list_p[edge].unconnected_edge_p =
                        zone_polygon_p->unconnected_edge_list_pp[unconnected_edge_index];
                break;
            default:
                break;
            }
        }
    }

    for (int edge = 0; edge < no_of_connecting_edges; edge++) {
        connecting_edge_list_p[edge].p1 = &verts_p[(int) connecting_edge_list_p[edge].p1];
        connecting_edge_list_p[edge].p2 = &verts_p[(int) connecting_edge_list_p[edge].p2];
    }

    for (int edge = 0; edge < no_of_wall_edges; edge++) {
        wall_edge_list_p[edge].p1 = &verts_p[(int) wall_edge_list_p[edge].p1];
        wall_edge_list_p[edge].p2 = &verts_p[(int) wall_edge_list_p[edge].p2];
    }

    dbg_free(uncon_edge_is_init);
    dbg_free(step_edge_is_init);
    dbg_free(con_edge_is_init);

    validate_findpath_graph();
    create_vertex_in_wall_edge_table();

    initialise_global_findpath_status(this);

    int num_planes = 0;
    for (int i = 0; i < num_faces; i++) {
        num_planes += faces_p[i].number_of_vertices;
    }

    current_edge_plane_pool_p = edge_plane_pool_p =
            (Vec4 *) dbg_malloc(0, num_planes * sizeof(Vec4), 4288, __FILE__, "FpFacePlanePool");

    for (int i = 0; i < num_faces; i++) {
        faces_p[i].create_edge_planes_and_normal(verts_p);
    }
}

/*
================
FindpathGraph::debug_draw_face

Shows a face with its normal, for so many frames. Flag 1 makes its edges blue, flag 2 adds a normal at each vertex
================
*/
void FindpathGraph::debug_draw_face(FpFace *face_p, int persistance)
{
    Vec4 norm_end = verts_p[face_p->vertex_offset_p[0]] + face_p->face_plane * 50.0f;

    draw_world_space_line(verts_p[face_p->vertex_offset_p[0]], norm_end, DBG_BLUE, DBG_BLUE, persistance);

    ulong colour = DBG_GREEN;

    if (face_p->flags & 1) {
        colour = DBG_BLUE;
    }
    for (int j = 0; j < face_p->number_of_vertices - 1; j++) {
        Vec4 &v1 = verts_p[face_p->vertex_offset_p[j]];
        Vec4 &v2 = verts_p[face_p->vertex_offset_p[j + 1]];

        draw_world_space_line(v1, v2, colour, colour, persistance);
    }
    draw_world_space_line(verts_p[face_p->vertex_offset_p[0]],
            verts_p[face_p->vertex_offset_p[face_p->number_of_vertices - 1]], colour, colour, persistance);

    if (face_p->flags & 2) {
        int prev = face_p->number_of_vertices - 1;
        int next = 1;

        for (int j = 0; j < face_p->number_of_vertices; j++) {
            Vec4 org = verts_p[face_p->vertex_offset_p[j]];
            Vec4 v0 = verts_p[face_p->vertex_offset_p[prev]] - org;
            Vec4 v1 = verts_p[face_p->vertex_offset_p[next]] - org;
            Vec4 normal = v1.cross(v0);
            normal.normalize();

            normal *= 200.0f;
            normal += org;

            prev = j;
            next++;
            if (next == face_p->number_of_vertices) {
                next = 0;
            }
            draw_world_space_line(org, normal, DBG_WHITE, DBG_WHITE, persistance);
        }
    }
}

/*
================
FindpathGraph::debug_draw

Shows the faces of the current floor
================
*/
void FindpathGraph::debug_draw()
{
    FpFace *face_p = faces_p;

    for (int i = 0; i < num_faces; i++) {
        if (face_p->zone_poly_p->floor == current_floor) {
            debug_draw_face(face_p, 0);
        }

        face_p++;
    }
}

/*
================
FindpathGraph::validate_findpath_graph

Puts the edges of all polygons into the right order
================
*/
void FindpathGraph::validate_findpath_graph()
{
    zone_polygon_s *zone_polygon_p;
    int zp;
    int fixed_zp = 0;                                       // counts those that were wrong, but nothing reads it

    for (zp = 0; zp < no_of_zone_polygons; zp++) {
        zone_polygon_p = &zone_polygon_list_p[zp];

        if (!validate_zone_polygon(zone_polygon_p)) {
            fixed_zp++;
        }
    }
}

/*
================
FindpathGraph::validate_zone_polygon

Does the clockwise list of this polygon go round it, each edge beginning where the one before it ends? Puts the edges into this
order. Returns 0 when that changed something
================
*/
lbool FindpathGraph::validate_zone_polygon(zone_polygon_s *z_p)
{
    connecting_edge_s *connecting_edge_p;
    wall_edge_s *wall_edge_p;
    step_edge_s *step_edge_p;
    edge_u prev_edge;
    Vec4 *p1, *p2;
    Vec4 *end_vertex_p;                                     // set, but not used
    Vec4 *prev_vertex_p;                                    // where the edges so far end
    int wall_edge;
    int connecting_edge;
    int step_edge;
    int no_of_edges;
    int current_clock_edge = 0;
    int edge_type;
    lbool found_edge = 0, valid_poly = 1;

    no_of_edges = z_p->no_of_connecting_edges + z_p->no_of_wall_edges;

    wall_edge_p = NULL;
    step_edge_p = NULL;
    connecting_edge_p = NULL;

    switch (edge_type = z_p->clockwise_edge_list_p[0].connecting_edge_p->type) {
    case WALL_EDGE:
        prev_edge.wall_edge_p = wall_edge_p = z_p->clockwise_edge_list_p[0].wall_edge_p;

        p1 = wall_edge_p->p1;
        p2 = wall_edge_p->p2;
        break;
    case CONNECTING_EDGE:
        prev_edge.connecting_edge_p = connecting_edge_p = z_p->clockwise_edge_list_p[0].connecting_edge_p;

        p1 = connecting_edge_p->p1;
        p2 = connecting_edge_p->p2;
        break;
    case STEP_EDGE:
        prev_edge.step_edge_p = step_edge_p = z_p->clockwise_edge_list_p[0].step_edge_p;

        if (step_edge_p->zone_polygon_A_p == z_p) {
            wall_edge_p = step_edge_p->wall_edge_A_p;
        } else {
            wall_edge_p = step_edge_p->wall_edge_B_p;
        }

        p1 = wall_edge_p->p1;
        p2 = wall_edge_p->p2;
        break;
    }

    end_vertex_p = p1;
    prev_vertex_p = p2;

    for (current_clock_edge = 1; current_clock_edge < no_of_edges; current_clock_edge++) {
        found_edge = 0;

        for (wall_edge = 0; wall_edge < z_p->no_of_wall_edges - z_p->no_of_step_edges; wall_edge++) {
            wall_edge_p = z_p->wall_edge_list_pp[wall_edge];

            if (wall_edge_p != prev_edge.wall_edge_p) {
                p1 = wall_edge_p->p1;
                p2 = wall_edge_p->p2;

                if (p1 == prev_vertex_p) {
                    if (z_p->clockwise_edge_list_p[current_clock_edge].wall_edge_p != wall_edge_p) {
                        valid_poly = 0;
                    }
                    z_p->clockwise_edge_list_p[current_clock_edge].wall_edge_p = wall_edge_p;
                    prev_vertex_p = p2;
                    prev_edge.wall_edge_p = wall_edge_p;
                    wall_edge = z_p->no_of_wall_edges;      // ends the loop
                    found_edge = 1;
                    continue;
                }
                if (p2 == prev_vertex_p) {
                    if (z_p->clockwise_edge_list_p[current_clock_edge].wall_edge_p != wall_edge_p) {
                        valid_poly = 0;
                    }
                    z_p->clockwise_edge_list_p[current_clock_edge].wall_edge_p = wall_edge_p;
                    prev_vertex_p = p1;
                    prev_edge.wall_edge_p = wall_edge_p;
                    wall_edge = z_p->no_of_wall_edges;
                    found_edge = 1;
                    continue;
                }
            }
        }

        if (!found_edge) {
            for (connecting_edge = 0; connecting_edge < z_p->no_of_connecting_edges; connecting_edge++) {
                connecting_edge_p = z_p->connecting_edge_list_pp[connecting_edge];

                if (connecting_edge_p != prev_edge.connecting_edge_p) {
                    p1 = connecting_edge_p->p1;
                    p2 = connecting_edge_p->p2;

                    if (p1 == prev_vertex_p) {
                        if (z_p->clockwise_edge_list_p[current_clock_edge].connecting_edge_p != connecting_edge_p) {
                            valid_poly = 0;
                        }
                        z_p->clockwise_edge_list_p[current_clock_edge].connecting_edge_p = connecting_edge_p;
                        prev_vertex_p = p2;
                        prev_edge.connecting_edge_p = connecting_edge_p;
                        connecting_edge = z_p->no_of_connecting_edges;
                        found_edge = 1;
                        continue;
                    }
                    if (p2 == prev_vertex_p) {
                        if (z_p->clockwise_edge_list_p[current_clock_edge].connecting_edge_p != connecting_edge_p) {
                            valid_poly = 0;
                        }
                        z_p->clockwise_edge_list_p[current_clock_edge].connecting_edge_p = connecting_edge_p;
                        prev_vertex_p = p1;
                        prev_edge.connecting_edge_p = connecting_edge_p;
                        connecting_edge = z_p->no_of_connecting_edges;
                        found_edge = 1;
                        continue;
                    }
                }
            }
        }

        if (!found_edge) {
            for (step_edge = 0; step_edge < z_p->no_of_step_edges; step_edge++) {
                step_edge_p = z_p->step_edge_list_pp[step_edge];

                if (step_edge_p != prev_edge.step_edge_p) {
                    if (step_edge_p->zone_polygon_A_p == z_p) {
                        wall_edge_p = step_edge_p->wall_edge_A_p;
                    } else {
                        wall_edge_p = step_edge_p->wall_edge_B_p;
                    }

                    p1 = wall_edge_p->p1;
                    p2 = wall_edge_p->p2;

                    if (p1 == prev_vertex_p) {
                        if (z_p->clockwise_edge_list_p[current_clock_edge].step_edge_p != step_edge_p) {
                            valid_poly = 0;
                        }
                        z_p->clockwise_edge_list_p[current_clock_edge].step_edge_p = step_edge_p;
                        prev_vertex_p = p2;
                        prev_edge.step_edge_p = step_edge_p;
                        step_edge = z_p->no_of_step_edges;
                        found_edge = 1;
                        continue;
                    }
                    if (p2 == prev_vertex_p) {
                        if (z_p->clockwise_edge_list_p[current_clock_edge].step_edge_p != step_edge_p) {
                            valid_poly = 0;
                        }
                        z_p->clockwise_edge_list_p[current_clock_edge].step_edge_p = step_edge_p;
                        prev_vertex_p = p1;
                        prev_edge.step_edge_p = step_edge_p;
                        step_edge = z_p->no_of_step_edges;
                        found_edge = 1;
                        continue;
                    }
                }
            }
        }
    }

    return valid_poly;
}

/*
================
FindpathGraph::create_vertex_in_wall_edge_table

Notes for each vertex whether a wall begins or ends there
================
*/
void FindpathGraph::create_vertex_in_wall_edge_table()
{
    zone_polygon_s *zone_polygon_p;
    wall_edge_s *wall_edge_p;
    connecting_edge_s *connecting_edge_p;
    step_edge_s *step_edge_p;
    Vec4 *p1;
    Vec4 *p2;
    int zp;
    int p1_index;
    int p2_index;
    int no_of_edges;
    int edge_no;
    bool *has_been_checked;

    if (vertex_in_wall_edge_table) {
        dbg_free(vertex_in_wall_edge_table);
    }

    vertex_in_wall_edge_table = (bool *) dbg_malloc(0, num_verts * sizeof(bool), 4712, __FILE__, "FP");
    has_been_checked = (bool *) dbg_malloc(0, num_verts * sizeof(bool), 4714, __FILE__, "FP");
    memset(has_been_checked, 0, num_verts * sizeof(bool));

    for (zp = 0; zp < no_of_zone_polygons; zp++) {
        zone_polygon_p = &zone_polygon_list_p[zp];

        no_of_edges = zone_polygon_p->no_of_connecting_edges + zone_polygon_p->no_of_wall_edges;
        for (edge_no = 0; edge_no < no_of_edges; edge_no++) {
            switch (zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p->type) {
            case WALL_EDGE:
                wall_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].wall_edge_p;

                p1 = wall_edge_p->p1;
                p2 = wall_edge_p->p2;
                break;
            case CONNECTING_EDGE:
                connecting_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p;

                p1 = connecting_edge_p->p1;
                p2 = connecting_edge_p->p2;
                break;
            case STEP_EDGE:
                step_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].step_edge_p;

                if (step_edge_p->zone_polygon_A_p == zone_polygon_p) {
                    p1 = step_edge_p->wall_edge_A_p->p1;
                    p2 = step_edge_p->wall_edge_A_p->p2;
                } else {
                    p1 = step_edge_p->wall_edge_B_p->p1;
                    p2 = step_edge_p->wall_edge_B_p->p2;
                }
                break;
            }
            p1_index = p1 - verts_p;
            p2_index = p2 - verts_p;

            if (!has_been_checked[p1_index]) {
                has_been_checked[p1_index] = true;
                vertex_in_wall_edge_table[p1_index] = vertex_in_wall_edge(zone_polygon_p, zone_polygon_p, NULL, p1);
            }

            if (!has_been_checked[p2_index]) {
                has_been_checked[p2_index] = true;
                vertex_in_wall_edge_table[p2_index] = vertex_in_wall_edge(zone_polygon_p, zone_polygon_p, NULL, p2);
            }
        }
    }

    dbg_free(has_been_checked);
}

/*
================
FindpathGraph::destroy

Frees what belongs to the graph, but not the graph itself
================
*/
void FindpathGraph::destroy()
{
    if (edge_plane_pool_p) {
        dbg_free(edge_plane_pool_p);
        edge_plane_pool_p = NULL;
    }

    if (vertex_in_wall_edge_table) {
        dbg_free(vertex_in_wall_edge_table);
        vertex_in_wall_edge_table = NULL;
    }

    free_global_findpath_status();
}

/*
================
FindpathGraph::vertex_in_wall_edge

Does a wall begin or end at this vertex? Goes round it from polygon to polygon, through the connecting edges that have it, until
it finds a wall or comes back to the start. through_edge_p is the edge that it came through, NULL at the first call
================
*/
lbool FindpathGraph::vertex_in_wall_edge(zone_polygon_s *start_zone_polygon_p, zone_polygon_s *current_zone_polygon_p,
        connecting_edge_s *through_edge_p, Vec4 *check_vertex_p)
{
    connecting_edge_s *connecting_edge_p;
    wall_edge_s *wall_edge_p;
    int e;
    lbool is_in_wall = 0;

    for (e = 0; e < current_zone_polygon_p->no_of_wall_edges; e++) {
        wall_edge_p = current_zone_polygon_p->wall_edge_list_pp[e];
        if (is_in_wall = (wall_edge_p->p1 == check_vertex_p || wall_edge_p->p2 == check_vertex_p)) {
            return is_in_wall;
        }
    }

    for (e = 0; e < current_zone_polygon_p->no_of_connecting_edges; e++) {
        connecting_edge_p = current_zone_polygon_p->connecting_edge_list_pp[e];

        if (connecting_edge_p != through_edge_p) {
            if (connecting_edge_p->p1 == check_vertex_p || connecting_edge_p->p2 == check_vertex_p) {
                if (connecting_edge_p->zone_polygon_A_p == current_zone_polygon_p) {
                    if (connecting_edge_p->zone_polygon_B_p != start_zone_polygon_p) {
                        return vertex_in_wall_edge(start_zone_polygon_p, connecting_edge_p->zone_polygon_B_p,
                                connecting_edge_p, check_vertex_p);
                    } else {
                        return 0;
                    }
                } else {
                    if (connecting_edge_p->zone_polygon_A_p != start_zone_polygon_p) {
                        return vertex_in_wall_edge(start_zone_polygon_p, connecting_edge_p->zone_polygon_A_p,
                                connecting_edge_p, check_vertex_p);
                    } else {
                        return 0;
                    }
                }
            }
        }
    }
    return is_in_wall;
}

/*
================
initialise_findpath_system

Gets memory for the nodes of all searches together. Once, before the first level
================
*/
void initialise_findpath_system(int no_of_findpath_nodes)
{
    max_A_nodes = no_of_findpath_nodes;

    initialise_free_A_node_stack();

    findpath_mem = (ubyte *) dbg_malloc(0, no_of_findpath_nodes * sizeof(ANode), 4882, __FILE__, "FindPath Nodes");
    memset(findpath_mem, 0, no_of_findpath_nodes * sizeof(ANode));

    for (int node = 0; node < no_of_findpath_nodes; node++) {
        push_A_node((ANode *) &findpath_mem[node * sizeof(ANode)]);
    }

    global_fp_status_mem_p = (ubyte *) dbg_malloc(0, 4096, 4893, __FILE__, "GlobalFpStatus");
    memset(global_fp_status_mem_p, 0, 4096);

    vertex_in_wall_edge_table = NULL;
}

/*
================
initialise_free_A_node_stack
================
*/
void initialise_free_A_node_stack()
{
    free_A_node_stack.left = NULL;
    free_A_node_stack.right = NULL;
    free_A_node_stack.parent_p = NULL;
    free_A_node_stack.g = free_A_node_stack.cost = 0.0f;
}

/*
================
push_A_node

The same as FindpathStatus::push_A_node, for initialise_findpath_system
================
*/
void push_A_node(ANode *old_A_node)
{
    no_of_A_nodes++;

    old_A_node->right = free_A_node_stack.right;
    free_A_node_stack.right = old_A_node;
}

/*
================
initialise_global_findpath_status

Gets fp_status ready for a new graph
================
*/
void initialise_global_findpath_status(FindpathGraph *fp_graph_p)
{
    fp_status.set_findpath_graph_p(fp_graph_p);
    fp_status.set_fp_exception_flag(FP_EXCEPTION_IGNORE_UNCONNECTED);
    fp_status.allocate_open_closed_tables(fp_graph_p);
}

/*
================
free_global_findpath_status
================
*/
void free_global_findpath_status()
{
    fp_status.free_open_closed_tables();
}

float char_to_char_theshold = 80.0f;                        // from this distance on somebody in front is in the way
float rotate_threshold = 30.0f;                             // so many degrees at most the actor turns aside for them

/*
================
FindpathStatus::calculate_forced_action3

Which way does the actor have to go now? final_direction becomes the way along the path, turned aside when the nearest person in
front comes closer than char_to_char_theshold: by up to rotate_threshold degrees. Always returns MOVE_ALONG_VECTOR
================
*/
forced_action_e FindpathStatus::calculate_forced_action3(Vec4 &final_direction)
{
    Vec4 to_target_vector;
    Vec4 copy_of_to_target_vector;
    Vec4 waypoint_force;
    Vec4 wall_force;
    float d_to_target;
    lbool characters_to_avoid;
    lbool is_first_waypoint;

    d_to_target = 0.0f;
    characters_to_avoid = 0;
    is_first_waypoint = m_current_A_node_p == m_path_p;

    rec_check = 0;

    calculate_waypoint_forces3(waypoint_force);

    if (!m_current_A_node_p) {
        m_current_A_node_p = m_path_p;
    }
    if (m_current_A_node_p->right) {
        d_to_target = 1000.0f;
    } else {
        Vec4 actor_pos = m_actor_p->get_pos();
        d_to_target = m_target.distance_xz(actor_pos) + 200.0f;
    }

    to_target_vector = m_general_direction_v;

    Actor *closest_to_char_object_p = NULL;
    float closest_d_to_char = 100000.0f;
    {
        Actor *to_char_object_p;
        float d_to_char;
        Vec4 actor_pos = m_actor_p->get_pos();

        for (int i = 0; i < num_humans; i++) {
            to_char_object_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);

            if (to_char_object_p && to_char_object_p != m_actor_p) {
                d_to_char = to_char_object_p->get_pos().distance(actor_pos);

                if (d_to_char < d_to_target) {
                    if (is_infront(to_char_object_p, &to_target_vector)) {
                        if (d_to_char < closest_d_to_char) {
                            characters_to_avoid = 1;

                            closest_d_to_char = d_to_char;
                            closest_to_char_object_p = to_char_object_p;
                        }
                    }
                }
            }
        }
    }

    if (characters_to_avoid) {
        copy_of_to_target_vector = to_target_vector;

        if (closest_d_to_char < char_to_char_theshold) {
            float near_distance;
            float rotate_amount;

            near_distance = m_actor_p->get_findpath_radius() + closest_to_char_object_p->get_findpath_radius();

            rotate_amount = 1.0f - (closest_d_to_char - near_distance) / (char_to_char_theshold - near_distance);

            to_target_vector.rotate(rotate_threshold * rotate_amount, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
        }

        if (copy_of_to_target_vector.x == to_target_vector.x && copy_of_to_target_vector.y == to_target_vector.y
                && copy_of_to_target_vector.z == to_target_vector.z) {
            if (!is_first_waypoint) {
                calculate_zone_polygon_wall_forces(m_face_on_p->zone_poly_p, &wall_force, &m_general_direction_v);
                to_target_vector = wall_force + waypoint_force;
                to_target_vector.normalize();
            } else {
                to_target_vector = waypoint_force;
                to_target_vector.normalize();
            }
        }

        final_direction = to_target_vector;

        if (dbg_render_force) {
            draw_vector_from_actor(&to_target_vector, 128.0f, DBG_YELLOW);
        }
        return MOVE_ALONG_VECTOR;
    } else {
        if (!is_first_waypoint) {
            calculate_zone_polygon_wall_forces(m_face_on_p->zone_poly_p, &wall_force, &m_general_direction_v);
            final_direction = wall_force + waypoint_force;
        } else {
            final_direction = waypoint_force;
        }

        final_direction.normalize();

        if (dbg_render_force) {
            draw_vector_from_actor(&waypoint_force, 30.0f, DBG_WHITE);
            draw_vector_from_actor(&final_direction, 200.0f, DBG_RED);
        }

        return MOVE_ALONG_VECTOR;
    }
}

/*
================
FindpathStatus::calculate_forced_action2

The same with a real search for a way past the others. Returns SURROUNDED when there is none; final_direction stays as it is then
================
*/
forced_action_e FindpathStatus::calculate_forced_action2(Vec4 &final_direction)
{
    List<Entity *> char_list;
    Vec4 to_target_vector;
    Vec4 copy_of_to_target_vector;
    Vec4 waypoint_force;
    Vec4 wall_force;
    float d_to_target;
    lbool characters_to_avoid;
    lbool is_first_waypoint;

    d_to_target = 0.0f;
    characters_to_avoid = 0;
    is_first_waypoint = m_current_A_node_p == m_path_p;

    rec_check = 0;

    calculate_waypoint_forces3(waypoint_force);

    if (!m_current_A_node_p) {
        m_current_A_node_p = m_path_p;
    }
    if (m_current_A_node_p->right) {
        d_to_target = 1000.0f;
    } else {
        Vec4 actor_pos = m_actor_p->get_pos();
        d_to_target = m_target.distance_xz(actor_pos) + 200.0f;
    }

    to_target_vector = m_general_direction_v;

    create_new_char_list(&char_list, &to_target_vector, d_to_target, &characters_to_avoid);

    if (characters_to_avoid) {
        copy_of_to_target_vector = to_target_vector;

        if (check_left_vector_intersection(NULL, &char_list, &to_target_vector, &to_target_vector, d_to_target)) {
            if (copy_of_to_target_vector.x == to_target_vector.x && copy_of_to_target_vector.y == to_target_vector.y
                    && copy_of_to_target_vector.z == to_target_vector.z) {
                if (!is_first_waypoint) {
                    calculate_zone_polygon_wall_forces(m_face_on_p->zone_poly_p, &wall_force, &m_general_direction_v);
                    to_target_vector = wall_force + waypoint_force;
                    to_target_vector.normalize();
                } else {
                    to_target_vector = waypoint_force;
                    to_target_vector.normalize();
                }
            }

            final_direction = to_target_vector;

            if (dbg_render_force) {
                draw_vector_from_actor(&to_target_vector, 128.0f, DBG_YELLOW);
            }

            while (!char_list.IsEmpty()) {
                char_list.RemoveHead();
            }
            return MOVE_ALONG_VECTOR;
        } else {
            while (!char_list.IsEmpty()) {
                char_list.RemoveHead();
            }
            return SURROUNDED;
        }
    } else {
        if (!is_first_waypoint) {
            calculate_zone_polygon_wall_forces(m_face_on_p->zone_poly_p, &wall_force, &m_general_direction_v);
            final_direction = wall_force + waypoint_force;
        } else {
            final_direction = waypoint_force;
        }

        final_direction.normalize();

        if (dbg_render_force) {
            draw_vector_from_actor(&waypoint_force, 30.0f, DBG_WHITE);
            draw_vector_from_actor(&final_direction, 200.0f, DBG_RED);
        }

        while (!char_list.IsEmpty()) {
            char_list.RemoveHead();
        }
        return MOVE_ALONG_VECTOR;
    }
}

/*
================
FindpathStatus::check_left_vector_intersection

Can the actor go along check_v_p without running into somebody? If a person stands in the way, it tries to pass on the left and on
the right (each of which may meet the next person: the two functions call each other), and check_v_p becomes the better way.
0 means that both sides are blocked. prev_intersect_object_p is the person that was passed on the left just before, or NULL
================
*/
lbool FindpathStatus::check_left_vector_intersection(Entity *prev_intersect_object_p, List<Entity *> *char_list_p,
        Vec4 *check_v_p, Vec4 *target_v_p, float d_to_target)
{
    Entity *intersected_char_p = NULL;
    List<Entity *> char_intersect_list;
    List<Entity *> copy_of_char_list;
    Vec4 left_v;
    Vec4 right_v;
    Vec4 char_force_v;
    float left_dot;
    float right_dot;
    float left_to_dir_dot;
    float right_to_dir_dot;
    float combined_radius;
    float d_to_prev_char;
    float d_to_intersect_char;
    float d_from_intersect_to_prev_char;
    lbool do_check_left_vector;
    lbool do_check_right_vector;
    lbool found_left_vector;
    lbool found_right_vector;

    do_check_left_vector = 1;
    do_check_right_vector = 1;
    found_left_vector = 0;
    found_right_vector = 0;

    // BUG: the direction is a temporary object, and actor_pos takes its place below: char_dir is the position when it is read
    Vec4 &char_dir = (Vec4 &) m_actor_p->get_dir();

    rec_check++;
    if (rec_check > 20) {
        return 0;
    }

    copy_char_list(char_list_p, &copy_of_char_list);
    create_char_intersect_list(&copy_of_char_list, &char_intersect_list, prev_intersect_object_p, check_v_p);

    while (!copy_of_char_list.IsEmpty()) {
        copy_of_char_list.RemoveHead();
    }
    if (!char_intersect_list.IsEmpty()) {
        find_closest_intersected_character_with_direction(&char_intersect_list, &intersected_char_p, check_v_p);

        while (!char_intersect_list.IsEmpty()) {
            char_intersect_list.RemoveHead();
        }
        if (intersected_char_p) {
            Vec4 actor_pos = m_actor_p->get_pos();

            d_to_intersect_char = intersected_char_p->get_pos().distance(actor_pos);
            combined_radius = m_actor_p->get_findpath_radius() + intersected_char_p->get_findpath_radius();

            if (d_to_intersect_char < combined_radius) {
                m_is_colliding = 1;
                return 1;
            }

            if (prev_intersect_object_p) {
                d_to_intersect_char = intersected_char_p->get_pos().distance(actor_pos);
                d_to_prev_char = prev_intersect_object_p->get_pos().distance(actor_pos);
                combined_radius = prev_intersect_object_p->get_findpath_radius() + intersected_char_p->get_findpath_radius();
                d_from_intersect_to_prev_char = intersected_char_p->get_pos().distance(prev_intersect_object_p->get_pos());

                if (d_from_intersect_to_prev_char - combined_radius > m_actor_p->get_findpath_radius() * 2.0f) {
                    return 1;                               // it fits between the two
                } else {
                    do_check_right_vector = 0;
                }
            }

            calculate_left_right_vectors(intersected_char_p, &left_v, &right_v);

            if (do_check_left_vector) {
                if (check_left_vector_intersection(intersected_char_p, char_list_p, &left_v, target_v_p, d_to_target)) {
                    char_force_v.x = -left_v.z;
                    char_force_v.y = 0.0f;
                    char_force_v.z = left_v.x;

                    if (d_to_intersect_char < 400.0f) {     // farther away a wall doesn't matter yet
                        if (!check_wall_intersection(intersected_char_p, &left_v, &char_force_v, d_to_target)) {
                            found_left_vector = 1;
                            left_dot = left_v.dot3(*target_v_p);
                        }
                    } else {
                        found_left_vector = 1;
                        left_dot = left_v.dot3(*target_v_p);
                    }
                }
            }
            if (do_check_right_vector) {
                if (check_right_vector_intersection(intersected_char_p, char_list_p, &right_v, target_v_p, d_to_target)) {
                    char_force_v.x = right_v.z;
                    char_force_v.y = 0.0f;
                    char_force_v.z = -right_v.x;

                    if (!check_wall_intersection(intersected_char_p, &right_v, &char_force_v, d_to_target)) {
                        found_right_vector = 1;             // needless: what follows finds the same
                        right_dot = right_v.dot3(*target_v_p);
                    }

                    if (d_to_intersect_char < 400.0f) {
                        if (!check_wall_intersection(intersected_char_p, &right_v, &char_force_v, d_to_target)) {
                            found_right_vector = 1;
                            right_dot = right_v.dot3(*target_v_p);
                        }
                    } else {
                        found_right_vector = 1;
                        right_dot = right_v.dot3(*target_v_p);
                    }
                }
            }

            if (found_left_vector) {
                if (found_right_vector) {
                    if (left_dot > 0.9766f) {               // nearly the way that it wants to go
                        check_v_p->x = left_v.x;
                        check_v_p->y = left_v.y;
                        check_v_p->z = left_v.z;
                        return 1;
                    }
                    if (right_dot > 0.9766f) {
                        check_v_p->x = right_v.x;
                        check_v_p->y = right_v.y;
                        check_v_p->z = right_v.z;
                        return 1;
                    }

                    left_to_dir_dot = left_v.dot3(char_dir);
                    right_to_dir_dot = right_v.dot3(char_dir);

                    if (left_to_dir_dot > 0.9155f) {        // meant: nearly the way that it goes already
                        check_v_p->x = left_v.x;
                        check_v_p->y = left_v.y;
                        check_v_p->z = left_v.z;
                        return 1;
                    }
                    if (right_to_dir_dot > 0.9155f) {
                        check_v_p->x = right_v.x;
                        check_v_p->y = right_v.y;
                        check_v_p->z = right_v.z;
                        return 1;
                    }

                    if (left_dot > right_dot) {
                        check_v_p->x = left_v.x;
                        check_v_p->y = left_v.y;
                        check_v_p->z = left_v.z;
                        return 1;
                    } else {
                        check_v_p->x = right_v.x;
                        check_v_p->y = right_v.y;
                        check_v_p->z = right_v.z;
                        return 1;
                    }
                } else {
                    check_v_p->x = left_v.x;
                    check_v_p->y = left_v.y;
                    check_v_p->z = left_v.z;
                    return 1;
                }
            } else {
                if (found_right_vector) {
                    check_v_p->x = right_v.x;
                    check_v_p->y = right_v.y;
                    check_v_p->z = right_v.z;
                    return 1;
                } else {
                    return 0;
                }
            }
        }
    }

    return 1;
}

/*
================
FindpathStatus::find_closest_intersected_character_with_direction

Finds the nearest of these people whom the actor would touch on its way along direction_p. Their elements in the list have the
distance as their priority. Leaves *intersect_char_object_pp alone when there is none
================
*/
void FindpathStatus::find_closest_intersected_character_with_direction(List<Entity *> *intersect_check_list_p,
        Entity **intersect_char_object_pp, Vec4 *direction_p)
{
    Entity *to_char_object_p;
    List<Entity *>::Element *char_list_node_p;
    Vec4 direction_normal;
    float combined_radius;
    float d_to_line;
    float d_to_char;
    float closest_distance;
    lbool found_intersected_character;                      // stays 0
    float actor_radius;

    closest_distance = 2147483648.0f;
    found_intersected_character = 0;

    actor_radius = m_actor_p->get_findpath_radius();

    direction_normal.x = -direction_p->z;
    direction_normal.y = direction_p->y;
    direction_normal.z = direction_p->x;

    char_list_node_p = intersect_check_list_p->Head();
    while (!intersect_check_list_p->IsEnd(char_list_node_p) && !found_intersected_character) {
        to_char_object_p = char_list_node_p->Item;

        combined_radius = to_char_object_p->get_findpath_radius() + actor_radius;

        Vec4 actor_pos = m_actor_p->get_pos();
        Vec4 to_char_pos = to_char_object_p->get_pos();
        d_to_line = distance_from_point_to_line(&to_char_pos, &actor_pos, &direction_normal);

        if (d_to_line < combined_radius) {
            d_to_char = char_list_node_p->m_priority;

            if (d_to_char < closest_distance) {
                closest_distance = d_to_char;
                *intersect_char_object_pp = to_char_object_p;
            }
        }

        char_list_node_p = char_list_node_p->Next;
    }
}

/*
================
FindpathStatus::create_char_intersect_list

Moves the people whom the actor may run into from char_list_p to char_intersect_list_p, the nearest first: those in front of it,
seen along front_v_p, who don't go the same way or are very close. Leaves out prev_intersect_char_object_p
================
*/
void FindpathStatus::create_char_intersect_list(List<Entity *> *char_list_p, List<Entity *> *char_intersect_list_p,
        Entity *prev_intersect_char_object_p, Vec4 *front_v_p)
{
    Entity *to_char_object_p;
    List<Entity *>::Element *char_list_node_p;
    List<Entity *>::Element *remove_node_p;
    float d_to_char;
    float avoidance_d;
    lbool remove_list_node;

    m_is_colliding = 0;

    char_list_node_p = char_list_p->Head();
    while (!char_list_p->IsEnd(char_list_node_p)) {
        to_char_object_p = char_list_node_p->Item;

        remove_list_node = 0;

        if (to_char_object_p != prev_intersect_char_object_p) {
            Vec4 actor_pos = m_actor_p->get_pos();
            d_to_char = to_char_object_p->get_pos().distance(actor_pos);

            if (is_infront(to_char_object_p, front_v_p)) {
                if (!is_going_in_the_same_direction(to_char_object_p)) {
                    remove_list_node = 1;

                    char_intersect_list_p->AddSorted(to_char_object_p, (int) d_to_char);
                } else {
                    avoidance_d = m_actor_p->get_findpath_radius() * 2.0f + to_char_object_p->get_findpath_radius();

                    if (d_to_char < avoidance_d) {
                        remove_list_node = 1;

                        char_intersect_list_p->AddSorted(to_char_object_p, (int) d_to_char);
                    }
                }
            }
        }

        remove_node_p = char_list_node_p;
        char_list_node_p = char_list_node_p->Next;

        if (remove_list_node) {
            remove_node_p->Remove();
        }
    }
}

/*
================
FindpathStatus::is_going_in_the_same_direction

Do the actor and this person go about the same way? 0 when one of them stands
================
*/
lbool FindpathStatus::is_going_in_the_same_direction(Entity *to_char_object_p)
{
    Vec4 char_dir;
    Vec4 to_char_dir;
    float cos;
    float char_speed;
    float to_char_speed;
    float angle;

    char_dir.x = m_actor_p->get_velocity_vector().x;
    char_dir.y = 0.0f;
    char_dir.z = m_actor_p->get_velocity_vector().z;

    to_char_dir.x = to_char_object_p->get_velocity_vector().x;
    to_char_dir.y = 0.0f;
    to_char_dir.z = to_char_object_p->get_velocity_vector().z;

    char_speed = char_dir.x * char_dir.x + char_dir.z * char_dir.z;
    to_char_speed = to_char_dir.x * to_char_dir.x + to_char_dir.z * to_char_dir.z;

    if (char_speed < 0.001f || to_char_speed < 0.001f) {
        return 0;
    } else {
        char_dir.normalize();
        to_char_dir.normalize();

        angle = 60.0f;

        // BUG: meant is cosf(angle / geom3d::TO_DEG). This is -54.6, so everybody who moves goes the same way
        cos = cosf(angle) * geom3d::TO_DEG;

        if (cos < char_dir.dot3(to_char_dir)) {
            return 1;
        } else {
            return 0;
        }
    }
}

/*
================
FindpathStatus::check_right_vector_intersection

The same as check_left_vector_intersection for a person that is to be passed on the right: when the next one stands close behind
prev_intersect_object_p, it only looks further to the right
================
*/
lbool FindpathStatus::check_right_vector_intersection(Entity *prev_intersect_object_p, List<Entity *> *char_list_p,
        Vec4 *check_v_p, Vec4 *target_v_p, float d_to_target)
{
    Entity *intersected_char_p = NULL;
    List<Entity *> char_intersect_list;
    List<Entity *> copy_of_char_list;
    Vec4 left_v;
    Vec4 right_v;
    Vec4 char_force_v;
    float left_dot;
    float right_dot;
    float left_to_dir_dot;
    float right_to_dir_dot;
    float combined_radius;
    float d_to_prev_char;
    float d_to_intersect_char;
    float d_from_intersect_to_prev_char;
    lbool do_check_left_vector;
    lbool do_check_right_vector;
    lbool found_left_vector;
    lbool found_right_vector;

    do_check_left_vector = 1;
    do_check_right_vector = 1;
    found_left_vector = 0;
    found_right_vector = 0;

    // BUG: the direction is a temporary object, and actor_pos takes its place below: char_dir is the position when it is read
    Vec4 &char_dir = (Vec4 &) m_actor_p->get_dir();

    rec_check++;
    if (rec_check > 20) {
        return 0;
    }

    copy_char_list(char_list_p, &copy_of_char_list);
    create_char_intersect_list(&copy_of_char_list, &char_intersect_list, prev_intersect_object_p, check_v_p);

    while (!copy_of_char_list.IsEmpty()) {
        copy_of_char_list.RemoveHead();
    }
    if (!char_intersect_list.IsEmpty()) {
        find_closest_intersected_character_with_direction(&char_intersect_list, &intersected_char_p, check_v_p);

        while (!char_intersect_list.IsEmpty()) {
            char_intersect_list.RemoveHead();
        }
        if (intersected_char_p) {
            Vec4 actor_pos = m_actor_p->get_pos();

            d_to_intersect_char = intersected_char_p->get_pos().distance(actor_pos);
            combined_radius = m_actor_p->get_findpath_radius() + intersected_char_p->get_findpath_radius();

            if (d_to_intersect_char < combined_radius) {
                m_is_colliding = 1;
                return 1;
            }

            if (prev_intersect_object_p) {
                d_to_intersect_char = intersected_char_p->get_pos().distance(actor_pos);
                d_to_prev_char = prev_intersect_object_p->get_pos().distance(actor_pos);
                combined_radius = prev_intersect_object_p->get_findpath_radius() + intersected_char_p->get_findpath_radius();
                d_from_intersect_to_prev_char = intersected_char_p->get_pos().distance(prev_intersect_object_p->get_pos());

                if (d_from_intersect_to_prev_char - combined_radius > m_actor_p->get_findpath_radius() * 2.0f) {
                    return 1;                               // it fits between the two
                } else {
                    do_check_left_vector = 0;
                }
            }

            calculate_left_right_vectors(intersected_char_p, &left_v, &right_v);

            if (do_check_left_vector) {
                if (check_left_vector_intersection(intersected_char_p, char_list_p, &left_v, target_v_p, d_to_target)) {
                    char_force_v.x = -left_v.z;
                    char_force_v.y = 0.0f;
                    char_force_v.z = left_v.x;

                    if (d_to_intersect_char < 400.0f) {     // farther away a wall doesn't matter yet
                        if (!check_wall_intersection(intersected_char_p, &left_v, &char_force_v, d_to_target)) {
                            found_left_vector = 1;
                            left_dot = left_v.dot3(*target_v_p);
                        }
                    } else {
                        found_left_vector = 1;
                        left_dot = left_v.dot3(*target_v_p);
                    }
                }
            }
            if (do_check_right_vector) {
                if (check_right_vector_intersection(intersected_char_p, char_list_p, &right_v, target_v_p, d_to_target)) {
                    char_force_v.x = right_v.z;
                    char_force_v.y = 0.0f;
                    char_force_v.z = -right_v.x;

                    if (!check_wall_intersection(intersected_char_p, &right_v, &char_force_v, d_to_target)) {
                        found_right_vector = 1;             // needless: what follows finds the same
                        right_dot = right_v.dot3(*target_v_p);
                    }

                    if (d_to_intersect_char < 400.0f) {
                        if (!check_wall_intersection(intersected_char_p, &right_v, &char_force_v, d_to_target)) {
                            found_right_vector = 1;
                            right_dot = right_v.dot3(*target_v_p);
                        }
                    } else {
                        found_right_vector = 1;
                        right_dot = right_v.dot3(*target_v_p);
                    }
                }
            }

            if (found_left_vector) {
                if (found_right_vector) {
                    if (left_dot > 0.9766f) {               // nearly the way that it wants to go
                        check_v_p->x = left_v.x;
                        check_v_p->y = left_v.y;
                        check_v_p->z = left_v.z;
                        return 1;
                    }
                    if (right_dot > 0.9766f) {
                        check_v_p->x = right_v.x;
                        check_v_p->y = right_v.y;
                        check_v_p->z = right_v.z;
                        return 1;
                    }

                    left_to_dir_dot = left_v.dot3(char_dir);
                    right_to_dir_dot = right_v.dot3(char_dir);

                    if (left_to_dir_dot > 0.9155f) {        // meant: nearly the way that it goes already
                        check_v_p->x = left_v.x;
                        check_v_p->y = left_v.y;
                        check_v_p->z = left_v.z;
                        return 1;
                    }
                    if (right_to_dir_dot > 0.9155f) {
                        check_v_p->x = right_v.x;
                        check_v_p->y = right_v.y;
                        check_v_p->z = right_v.z;
                        return 1;
                    }

                    if (left_dot > right_dot) {
                        check_v_p->x = left_v.x;
                        check_v_p->y = left_v.y;
                        check_v_p->z = left_v.z;
                        return 1;
                    } else {
                        check_v_p->x = right_v.x;
                        check_v_p->y = right_v.y;
                        check_v_p->z = right_v.z;
                        return 1;
                    }
                } else {
                    check_v_p->x = left_v.x;
                    check_v_p->y = left_v.y;
                    check_v_p->z = left_v.z;
                    return 1;
                }
            } else {
                if (found_right_vector) {
                    check_v_p->x = right_v.x;
                    check_v_p->y = right_v.y;
                    check_v_p->z = right_v.z;
                    return 1;
                } else {
                    return 0;
                }
            }
        }
    }

    return 1;
}

/*
================
FindpathStatus::check_wall_intersection

Is there a wall between the actor and the place beside this person, when it goes along check_v_p?
================
*/
lbool FindpathStatus::check_wall_intersection(Entity *intersected_char_object_p, Vec4 *check_v_p, Vec4 *force_v_p,
        float d_to_target)
{
    zone_polygon_s *start_zone_poly_p = m_face_on_p->zone_poly_p;
    wall_edge_s *wall_edge_p;
    Vec4 endpoint;
    float d_to_char;
    Vec4 actor_pos = m_actor_p->get_pos();

    d_to_char = actor_pos.distance(intersected_char_object_p->get_pos()) + m_actor_p->get_findpath_radius();

    endpoint = *check_v_p;
    endpoint *= d_to_char;
    endpoint = actor_pos + endpoint;

    if ((wall_edge_p = vector_collides_with_wall(start_zone_poly_p, start_zone_poly_p, &actor_pos, &endpoint)) != NULL) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
FindpathStatus::copy_char_list
================
*/
void FindpathStatus::copy_char_list(List<Entity *> *char_list_p, List<Entity *> *copy_of_char_list_p)
{
    List<Entity *>::Element *char_list_node_p = char_list_p->Head();

    while (!char_list_p->IsEnd(char_list_node_p)) {
        copy_of_char_list_p->AddToHead(char_list_node_p->Item);
        char_list_node_p = char_list_node_p->Next;
    }
}

/*
================
FindpathStatus::calculate_left_right_vectors

The two directions in which the actor just gets past this person
================
*/
void FindpathStatus::calculate_left_right_vectors(Entity *intersected_char_p, Vec4 *left_v_p, Vec4 *right_v_p)
{
    Vec4 to_intersected_char_vector;
    Vec4 t_left;
    Vec4 t_right;
    float combined_radius;
    float intersected_char_radius_ratio;
    float d_from_path_intersection;
    float d_between_chars;
    float sin_alpha;
    float alpha;
    Vec4 actor_pos = m_actor_p->get_pos();

    d_between_chars = actor_pos.distance(intersected_char_p->get_pos());

    combined_radius = intersected_char_p->get_findpath_radius() + m_actor_p->get_findpath_radius();

    intersected_char_radius_ratio = intersected_char_p->get_findpath_radius() / combined_radius;
    d_from_path_intersection = intersected_char_radius_ratio * d_between_chars;

    sin_alpha = intersected_char_p->get_findpath_radius() / d_from_path_intersection;
    alpha = asinf(sin_alpha) * geom3d::TO_DEG + 2.0f;

    to_intersected_char_vector = intersected_char_p->get_pos() - actor_pos;
    to_intersected_char_vector.y = 0.0f;
    to_intersected_char_vector.normalize();

    right_v_p->x = left_v_p->x = to_intersected_char_vector.x;
    right_v_p->y = left_v_p->y = to_intersected_char_vector.y;
    right_v_p->z = left_v_p->z = to_intersected_char_vector.z;

    left_v_p->rotate(360.0f - alpha, Vec4(0.0f, 1.0f, 0.0f, 1.0f));
    right_v_p->rotate(alpha, Vec4(0.0f, 1.0f, 0.0f, 1.0f));

    t_left.x = left_v_p->x;
    t_left.y = left_v_p->y;
    t_left.z = left_v_p->z;

    t_right.x = right_v_p->x;
    t_right.y = right_v_p->y;
    t_right.z = right_v_p->z;

    if (dbg_render_force) {
        draw_vector_from_actor(&t_left, 640.0f, DBG_YELLOW);
        draw_vector_from_actor(&t_right, 640.0f, DBG_YELLOW);
    }
}

/*
================
FindpathStatus::draw_vector_from_actor

A line for debugging: from the actor along vec_p, whose length is multiplied with length
================
*/
void FindpathStatus::draw_vector_from_actor(Vec4 *vec_p, float length, ulong colour)
{
    Vec4 pos = m_actor_p->get_pos();
    Vec4 end = pos + *vec_p * length;

    draw_world_space_line(pos, end, colour, colour);
}

/*
================
FindpathStatus::calculate_zone_polygon_wall_forces

Adds up in res_force_p what the walls near the actor do to it: those of its polygon and of the neighbours. At most er
================
*/
void FindpathStatus::calculate_zone_polygon_wall_forces(zone_polygon_s *z_p, Vec4 *res_force_p, Vec4 *waypoint_force_p)
{
    zone_polygon_s *adj_z_p;
    wall_edge_s *wall_edge_p;
    connecting_edge_s *connecting_edge_p;
    Vec4 wall_force;
    Vec4 connecting_edge_normal;
    float magnitude;
    slong d;
    slong edge;

    res_force_p->x = 0.0f;
    res_force_p->y = 0.0f;
    res_force_p->z = 0.0f;

    for (edge = 0; edge < z_p->no_of_wall_edges - z_p->no_of_step_edges; edge++) {
        wall_edge_p = z_p->wall_edge_list_pp[edge];

        calculate_wall_force(wall_edge_p, &wall_force, waypoint_force_p);

        res_force_p->x += wall_force.x;
        res_force_p->z += wall_force.z;
    }

    for (edge = 0; edge < z_p->no_of_connecting_edges; edge++) {
        connecting_edge_p = z_p->connecting_edge_list_pp[edge];

        if (connecting_edge_p->zone_polygon_A_p == z_p) {
            adj_z_p = connecting_edge_p->zone_polygon_B_p;
        } else {
            adj_z_p = connecting_edge_p->zone_polygon_A_p;
        }
        connecting_edge_normal.x = -connecting_edge_p->edge_vector.z;
        connecting_edge_normal.z = connecting_edge_p->edge_vector.x;

        Vec4 actor_pos = m_actor_p->get_pos();
        d = (int) distance_from_point_to_line(&actor_pos, connecting_edge_p->p1, &connecting_edge_normal);
        if (d < 600.0f) {
            calculate_adjacent_zone_polygon_forces(adj_z_p, &wall_force, waypoint_force_p);

            res_force_p->x += wall_force.x;
            res_force_p->z += wall_force.z;
        }
    }

    if ((magnitude = res_force_p->x * res_force_p->x + res_force_p->z * res_force_p->z) > er * er) {
        magnitude = er;
        res_force_p->normalize();
        *res_force_p *= er;
    }
}

/*
================
FindpathStatus::calculate_adjacent_zone_polygon_forces

Adds up in res_force_p what the walls of a neighbouring polygon do to the actor. Only walls that face it count
================
*/
void FindpathStatus::calculate_adjacent_zone_polygon_forces(zone_polygon_s *z_p, Vec4 *res_force_p, Vec4 *waypoint_force_p)
{
    wall_edge_s *wall_edge_p;
    Vec4 body_pos_vec, line_mid_point, wall_force;
    slong e;

    res_force_p->x = res_force_p->y = res_force_p->z = 0.0f;

    for (e = 0; e < z_p->no_of_wall_edges - z_p->no_of_step_edges; e++) {
        wall_edge_p = z_p->wall_edge_list_pp[e];

        line_mid_point = *wall_edge_p->p1 + *wall_edge_p->p2;
        line_mid_point *= 0.5f;
        Vec4 actor_pos = m_actor_p->get_pos();
        body_pos_vec = actor_pos - line_mid_point;

        if (body_pos_vec.x * wall_edge_p->normal.x + body_pos_vec.z * wall_edge_p->normal.z > 0.0f) {
            calculate_wall_force(wall_edge_p, &wall_force, waypoint_force_p);
            res_force_p->x += wall_force.x;
            res_force_p->z += wall_force.z;
        }
    }
}

/*
================
FindpathStatus::calculate_wall_force

A wall pushes the actor away when it is nearer than twice its radius. When the actor wants to go straight into the wall, it is
pushed along the wall instead, to the side that is less of a detour
================
*/
void FindpathStatus::calculate_wall_force(wall_edge_s *wall_edge_p, Vec4 *wall_force_p, Vec4 *waypoint_force_p)
{
    Vec4 force_pos;
    float d;
    float inv_d;
    float force_dot;

    wall_force_p->x = wall_force_p->y = wall_force_p->z = 0.0f;

    Vec4 actor_pos = m_actor_p->get_pos();

    if (in_line_field(&actor_pos, wall_edge_p->p1, wall_edge_p->p2, &wall_edge_p->normal)) {
        d = distance_from_point_to_line(&actor_pos, wall_edge_p->p1, &wall_edge_p->normal);

        if (m_actor_p->get_collision_radius() * 2.0f > d) {
            if (d < 7.5f) {
                inv_d = 1.0f;
            } else {
                inv_d = 7.5f / d;
            }

            force_dot = waypoint_force_p->x * -wall_edge_p->normal.x + waypoint_force_p->z * -wall_edge_p->normal.z;

            if (force_dot > 0.95f) {
                if (waypoint_force_p->x * wall_edge_p->edge_vector.x + waypoint_force_p->z * wall_edge_p->edge_vector.z
                        > waypoint_force_p->x * -wall_edge_p->edge_vector.x + waypoint_force_p->z * -wall_edge_p->edge_vector.z) {
                    wall_force_p->x = inv_d * wall_edge_p->edge_vector.x * er;
                    wall_force_p->z = inv_d * wall_edge_p->edge_vector.z * er;
                } else {
                    wall_force_p->x = -wall_edge_p->edge_vector.x * inv_d * er;
                    wall_force_p->z = -wall_edge_p->edge_vector.z * inv_d * er;
                }
            } else {
                wall_force_p->x = inv_d * wall_edge_p->normal.x * er;
                wall_force_p->z = inv_d * wall_edge_p->normal.z * er;
            }
        }

        if (dbg_render_force) {
            force_pos.x = wall_edge_p->p1->x + wall_force_p->x * 150.0f;
            force_pos.y = wall_edge_p->p1->y;
            force_pos.z = wall_edge_p->p1->z + wall_force_p->z * 150.0f;
            draw_world_space_line(*wall_edge_p->p1, force_pos, DBG_YELLOW, DBG_YELLOW);

            force_pos.x = wall_edge_p->p2->x + wall_force_p->x * 150.0f;
            force_pos.y = wall_edge_p->p2->y;
            force_pos.z = wall_edge_p->p2->z + wall_force_p->z * 150.0f;
            draw_world_space_line(*wall_edge_p->p2, force_pos, DBG_YELLOW, DBG_YELLOW);

            draw_world_space_circle(*wall_edge_p->p1, 15.0f, X, NULL);
            draw_world_space_circle(*wall_edge_p->p2, 15.0f, X, NULL);
        }
    } else {
        calculate_edge_field(wall_edge_p, wall_force_p, waypoint_force_p);
    }
}

/*
================
FindpathStatus::calculate_edge_field

The same for an actor that isn't beside the wall but past one of its ends: the nearer end pushes it
================
*/
void FindpathStatus::calculate_edge_field(wall_edge_s *wall_edge_p, Vec4 *wall_force_p, Vec4 *waypoint_force_p)
{
    Vec4 force_pos;
    Vec4 force_vector;
    float inv_d;
    float d1;
    float d2;
    float d;
    float force_dot;

    wall_force_p->x = wall_force_p->y = wall_force_p->z = 0.0f;

    Vec4 actor_pos = m_actor_p->get_pos();

    d1 = wall_edge_p->p1->distance(actor_pos);
    d2 = wall_edge_p->p2->distance(actor_pos);

    if (d1 < d2) {
        d = d1;
        force_vector = actor_pos - *wall_edge_p->p1;
        force_vector.normalize();
    } else {
        d = d2;
        force_vector = actor_pos - *wall_edge_p->p2;
        force_vector.normalize();
    }

    if (m_actor_p->get_collision_radius() * 2.0f > d) {
        if (d < 7.5f) {
            inv_d = 1.0f;
        } else {
            inv_d = 7.5f / d;
        }

        force_dot = waypoint_force_p->x * force_vector.x + waypoint_force_p->z * force_vector.z;

        if (force_dot < -0.707f) {
            if (waypoint_force_p->x * force_vector.z + waypoint_force_p->z * -force_vector.x
                    > waypoint_force_p->x * -force_vector.z + waypoint_force_p->z * force_vector.x) {
                wall_force_p->x = inv_d * force_vector.z * er;
                wall_force_p->y = 0.0f;
                wall_force_p->z = -force_vector.x * inv_d * er;
            } else {
                wall_force_p->x = -force_vector.z * inv_d * er;
                wall_force_p->y = 0.0f;
                wall_force_p->z = inv_d * force_vector.x * er;
            }
        } else {
            if (force_dot < 0.707f) {
                wall_force_p->x = inv_d * force_vector.x * er;
                wall_force_p->y = 0.0f;
                wall_force_p->z = inv_d * force_vector.z * er;
            }
        }
    }

    if (dbg_render_force) {
        if (d == d1) {
            force_pos.x = wall_edge_p->p1->x + wall_force_p->x * 150.0f;
            force_pos.y = wall_edge_p->p1->y;
            force_pos.z = wall_edge_p->p1->z + wall_force_p->z * 150.0f;

            draw_world_space_line(*wall_edge_p->p1, force_pos, DBG_YELLOW / 3, DBG_YELLOW / 3);
        } else {
            force_pos.x = wall_edge_p->p2->x + wall_force_p->x * 150.0f;
            force_pos.y = wall_edge_p->p2->y;
            force_pos.z = wall_edge_p->p2->z + wall_force_p->z * 150.0f;

            draw_world_space_line(*wall_edge_p->p2, force_pos, DBG_YELLOW / 3, DBG_YELLOW / 3);
        }
    }
}

/*
================
FindpathStatus::calculate_waypoint_forces3

The way along the path: the sum of the directions to the next point and to those behind it that the actor could walk to in a
straight line, up to 1000 away. m_general_direction_v gets it with the length 1, waypoint_force with 16
================
*/
void FindpathStatus::calculate_waypoint_forces3(Vec4 &waypoint_force)
{
    zone_polygon_s *zone_polygon_p = m_face_on_p->zone_poly_p;
    ANode *current_A_node_p = m_current_A_node_p;
    Vec4 *next_waypoint_p;
    Vec4 waypoint_v;
    Vec4 general_direction_v;
    float d_to_point;
    slong wp;
    lbool path_collision;

    wp = 0;
    path_collision = 0;

    Vec4 actor_pos = m_actor_p->get_pos();

    waypoint_force.x = waypoint_force.y = waypoint_force.z = 0.0f;

    waypoint_v.x = waypoint_v.y = waypoint_v.z = 0.0f;

    general_direction_v.x = general_direction_v.y = general_direction_v.z = 0.0f;

    if (current_A_node_p->right) {
        d_to_point = current_A_node_p->right->entry_point.distance_xz(actor_pos);

        waypoint_v = current_A_node_p->right->entry_point - actor_pos;

        waypoint_v.y = 0.0f;
        general_direction_v = waypoint_v + general_direction_v;

        wp = 1;
        current_A_node_p = current_A_node_p->right;

        while (!path_collision && wp < 6 && current_A_node_p && d_to_point < 1000.0f) {
            if (current_A_node_p->right) {
                next_waypoint_p = &current_A_node_p->right->entry_point;
            } else {
                next_waypoint_p = &m_target;
            }

            d_to_point = next_waypoint_p->distance(actor_pos);

            if (wp > 0 && d_to_point < 1000.0f) {
                rec_check = 0;
                path_collision = path_collides_with_wall(zone_polygon_p, zone_polygon_p, &actor_pos, next_waypoint_p,
                        m_actor_p->get_collision_radius());

                if (!path_collision) {
                    waypoint_v = *next_waypoint_p - actor_pos;
                    waypoint_v.y = 0.0f;
                    general_direction_v = waypoint_v + general_direction_v;
                }
            }
            wp++;
            current_A_node_p = current_A_node_p->right;
        }
    } else {
        general_direction_v = m_nav_target - actor_pos;
        general_direction_v.y = 0.0f;
    }

    general_direction_v.normalize();
    m_general_direction_v = general_direction_v;
    general_direction_v *= 8.0f;
    general_direction_v *= 2.0f;

    waypoint_force = general_direction_v;
}

/*
================
FindpathStatus::path_collides_with_wall

Does somebody with this radius run into a wall on the straight way to path_end_p? Follows the line from polygon to polygon, and
says 1 when that takes more than 20 steps
================
*/
lbool FindpathStatus::path_collides_with_wall(zone_polygon_s *zone_polygon_p, zone_polygon_s *from_zone_polygon_p,
        Vec4 *char_position_p, Vec4 *path_end_p, float char_radius)
{
    zone_polygon_s *adjacent_zone_polygon_p;
    connecting_edge_s *connecting_edge_p;
    step_edge_s *step_edge_p;
    wall_edge_s *wall_edge_p;
    Vec4 p1;
    Vec4 p2;
    Vec4 edge_vector;
    Vec4 new_char_position;
    Vec4 *normal_p;                                         // set, but not used
    Vec4 normal;                                            // set, but not used
    float intersect_x;
    float intersect_z;
    slong no_of_edges;
    slong edge_no;

    rec_check++;

    if (rec_check > 20) {
        return 1;
    }

    for (edge_no = 0; edge_no < zone_polygon_p->no_of_wall_edges - zone_polygon_p->no_of_step_edges; edge_no++) {
        wall_edge_p = zone_polygon_p->wall_edge_list_pp[edge_no];

        p1 = *wall_edge_p->p1;
        p2 = *wall_edge_p->p2;

        edge_vector = wall_edge_p->edge_vector;
        edge_vector *= char_radius;

        p1 = p1 + edge_vector;
        p2 = p2 - edge_vector;

        adjacent_zone_polygon_p = NULL;

        if (line_intersection1(p1.x, p1.z, p2.x, p2.z, char_position_p->x, char_position_p->z, path_end_p->x,
                path_end_p->z, &intersect_x, &intersect_z) == 1) {
            return 1;
        }
    }

    no_of_edges = zone_polygon_p->no_of_connecting_edges + zone_polygon_p->no_of_wall_edges;

    for (edge_no = 0; edge_no < no_of_edges; edge_no++) {
        switch (zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p->type) {
        case WALL_EDGE:
            adjacent_zone_polygon_p = from_zone_polygon_p;
            break;
        case CONNECTING_EDGE:
            connecting_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].connecting_edge_p;

            p1 = *connecting_edge_p->p1;
            p2 = *connecting_edge_p->p2;

            normal.x = -connecting_edge_p->edge_vector.z;
            normal.y = -connecting_edge_p->edge_vector.y;
            normal.z = connecting_edge_p->edge_vector.x;
            normal_p = &normal;

            if (connecting_edge_p->zone_polygon_A_p == zone_polygon_p) {
                adjacent_zone_polygon_p = connecting_edge_p->zone_polygon_B_p;
            } else {
                adjacent_zone_polygon_p = connecting_edge_p->zone_polygon_A_p;
            }
            break;
        case STEP_EDGE:
            step_edge_p = zone_polygon_p->clockwise_edge_list_p[edge_no].step_edge_p;

            p1 = *step_edge_p->wall_edge_A_p->p1;
            p2 = *step_edge_p->wall_edge_A_p->p2;

            normal_p = &step_edge_p->wall_edge_A_p->normal;

            if (step_edge_p->zone_polygon_A_p == zone_polygon_p) {
                adjacent_zone_polygon_p = step_edge_p->zone_polygon_B_p;
            } else {
                adjacent_zone_polygon_p = step_edge_p->zone_polygon_A_p;
            }
            break;
        }

        if (adjacent_zone_polygon_p != from_zone_polygon_p) {
            if (line_intersection1(p1.x, p1.z, p2.x, p2.z, char_position_p->x, char_position_p->z, path_end_p->x,
                    path_end_p->z, &intersect_x, &intersect_z) == 1) {
                if (char_position_p->x == intersect_x && char_position_p->z == intersect_z) {
                    return 0;
                }
                new_char_position.x = intersect_x;
                new_char_position.y = char_position_p->y;
                new_char_position.z = intersect_z;

                return path_collides_with_wall(adjacent_zone_polygon_p, zone_polygon_p, &new_char_position, path_end_p,
                        char_radius);
            }
        }
    }

    return 0;
}

/*
================
FindpathStatus::is_infront

Is this object in front of the actor when it goes along direction_p?
================
*/
lbool FindpathStatus::is_infront(Entity *to_char_object_p, Vec4 *direction_p)
{
    Vec4 to_char_vector;
    Vec4 actor_pos = m_actor_p->get_pos();

    to_char_vector = to_char_object_p->get_pos() - actor_pos;
    to_char_vector.y = 0.0f;

    return to_char_vector.dot3(*direction_p) > 0.0f;
}

/*
================
FindpathStatus::create_new_char_list

Collects all other people who are nearer than d_to_target. *characters_to_avoid_p becomes 1 when one of them is in front
================
*/
void FindpathStatus::create_new_char_list(List<Entity *> *char_list_p, Vec4 *to_target_vector_p, float d_to_target,
        lbool *characters_to_avoid_p)
{
    Entity *to_char_object_p;
    float d_to_char;
    float combined_radius;                                  // not used
    slong char_type;                                        // not used
    lbool friends_to_ignore = 0;                            // set, but not used

    Vec4 actor_pos = m_actor_p->get_pos();

    for (int i = 0; i < num_humans; i++) {
        to_char_object_p = (Entity *) object_mgr.get_object_ptr(humans[i].npc_handle);

        if (to_char_object_p && to_char_object_p != m_actor_p) {
            d_to_char = to_char_object_p->get_pos().distance(actor_pos);

            if (d_to_char < d_to_target) {
                char_list_p->AddToHead(to_char_object_p);

                if (is_infront(to_char_object_p, to_target_vector_p)) {
                    *characters_to_avoid_p = 1;
                }
            }
        }
    }
}

/*
================
FindpathStatus::create_char_list

The same with npc_list. Here somebody in front counts at any distance
================
*/
void FindpathStatus::create_char_list(List<Entity *> *char_list_p, Vec4 *to_target_vector_p, float d_to_target,
        lbool *characters_to_avoid_p)
{
    List<obj_handle>::Element *to_hero_game_char_p;         // not used
    List<obj_handle>::Element *to_enemy_game_char_p;
    Entity *to_char_object_p;
    float d_to_char;
    float combined_radius;                                  // not used
    slong char_type;                                        // not used
    lbool friends_to_ignore = 0;                            // set, but not used

    Vec4 actor_pos = m_actor_p->get_pos();

    to_enemy_game_char_p = npc_list.Head();

    while (!npc_list.IsEnd(to_enemy_game_char_p)) {
        to_char_object_p = (Entity *) object_mgr.get_object_ptr(to_enemy_game_char_p->Item);

        if (to_char_object_p && to_char_object_p != m_actor_p) {
            d_to_char = to_char_object_p->get_pos().distance(actor_pos);

            if (d_to_char < d_to_target) {
                char_list_p->AddToHead(to_char_object_p);
            }
            if (is_infront(to_char_object_p, to_target_vector_p)) {
                *characters_to_avoid_p = 1;
            }
        }

        to_enemy_game_char_p = to_enemy_game_char_p->Next;
    }
}

float close_turn_speed_mod = 1.2f;                          // not used

/*
================
FindpathStatus::move_actor_tight_to_point

Turns the actor towards the next point of its path, a little in each frame. Returns 1 when it has come past that point or to the
target
================
*/
lbool FindpathStatus::move_actor_tight_to_point()
{
    if (m_status == IDLE) {
        forced_action_e action;                             // set, but not used

        action = calculate_forced_action3(m_force_vector);

        Vec4 current_dir = m_actor_p->get_dir();
        {
            float angle = m_force_vector.signed_xz_angle_between(current_dir) * geom3d::TO_DEG;

            float fangle = fabsf(angle);

            if (fangle < 1.0f) {
                m_actor_p->set_dir(m_force_vector);
            } else {
                if (!m_current_A_node_p) {
                    if (fangle < 30.0f) {
                        m_actor_p->set_dir(m_force_vector);
                    }
                } else {
                    float frames;

                    frames = app_timer.get_frames_passed();

                    Vec4 h = m_force_vector * (m_turn_speed * frames);

                    current_dir += h;
                    current_dir.normalize();
                    m_actor_p->set_dir(current_dir);
                }
            }
        }
    }

    if (check_past_dest_point_line()) {
        return 1;
    }
    if (check_past_last_point()) {
        return 1;
    }

    return 0;
}

/*
================
FindpathStatus::find_angle_to_point

The angle in degrees, seen from above, between where the actor looks and where the point lies. It has no sign for left and right
================
*/
float FindpathStatus::find_angle_to_point(Vec4 &point)
{
    Vec4 vector;
    Vec4 actor_pos = m_actor_p->get_pos();

    vector.x = point.x - actor_pos.x;
    vector.y = 0.0f;
    vector.z = point.z - actor_pos.z;
    vector.normalize();

    Vec4 &dir = (Vec4 &) m_actor_p->get_dir();

    return acosf(vector.dot3(dir)) * geom3d::TO_DEG;
}

/*
================
FindpathStatus::get_dest_point_line

Works out m_dest_vector for the next point of the path. It points back to where the actor comes from, halfway between the two parts
of the path that meet there: the actor is past the point when it is on the other side of the line across it
================
*/
void FindpathStatus::get_dest_point_line()
{
    ANode *next_findpath_node_p;
    Vec4 next_past_vector;

    next_findpath_node_p = m_current_A_node_p->right;

    m_dest_vector.x = m_current_A_node_p->entry_point.x;
    m_dest_vector.y = 0.0f;
    m_dest_vector.z = m_current_A_node_p->entry_point.z;

    if (next_findpath_node_p) {
        m_dest_vector.x -= next_findpath_node_p->entry_point.x;
        m_dest_vector.z -= next_findpath_node_p->entry_point.z;

        m_dest_vector.normalize();

        next_past_vector.x = next_findpath_node_p->entry_point.x;
        next_past_vector.y = 0.0f;
        next_past_vector.z = next_findpath_node_p->entry_point.z;

        if (next_findpath_node_p->right) {
            next_past_vector.x -= next_findpath_node_p->right->entry_point.x;
            next_past_vector.z -= next_findpath_node_p->right->entry_point.z;
        } else {
            next_past_vector.x -= m_nav_target.x;
            next_past_vector.z -= m_nav_target.z;
        }

        next_past_vector.normalize();

        m_dest_vector.x += next_past_vector.x;
        m_dest_vector.z += next_past_vector.z;
    } else {
        m_dest_vector.x -= m_nav_target.x;
        m_dest_vector.z -= m_nav_target.z;

        m_dest_vector.normalize();
    }
}

/*
================
FindpathStatus::check_past_dest_point_line

Has the actor come past the next point of its path? When that is the target, or when a wall or a corner keeps the actor from
coming nearer, it has reached the target (REACHED_TARGET)
================
*/
lbool FindpathStatus::check_past_dest_point_line()
{
    ANode *next_findpath_node_p;
    Vec4 past_vector, to_body_v, to_last_point_v;
    Vec4 dest_point;                                        // set, but not used
    Vec4 past_last_point_v;
    Vec4 from_first_to_next_v;
    float past_value1;
    float past_value2;
    float past_value3;
    Vec4 point1, point2;                                    // for the lines at the end
    Vec4 position = m_actor_p->get_pos();

    if (m_status == IDLE) {
        next_findpath_node_p = m_current_A_node_p->right;

        past_vector = position;

        if (m_target_too_close_to_corner) {
            if (position.distance(m_nav_target) < m_closest_distance_to_corner) {
                m_nav_state = REACHED_TARGET;
                m_finding_path = 0;

                m_target_too_close_to_corner = 0;
                m_target_too_close_to_wall = 0;
                return 1;
            }
        }

        if (m_target_too_close_to_wall) {
            if (position.distance(m_nav_target) < m_actor_p->get_collision_radius() * 1.1f) {
                m_nav_state = REACHED_TARGET;
                m_finding_path = 0;

                m_target_too_close_to_corner = 0;
                m_target_too_close_to_wall = 0;
                return 1;
            }
        }

        if (next_findpath_node_p) {
            point2.x = next_findpath_node_p->entry_point.x;
            point2.z = next_findpath_node_p->entry_point.z;
            point2.y = next_findpath_node_p->entry_point.y;

            dest_point.x = next_findpath_node_p->entry_point.x;
            dest_point.y = next_findpath_node_p->entry_point.y;
            dest_point.z = next_findpath_node_p->entry_point.z;

            past_vector.x -= next_findpath_node_p->entry_point.x;
            past_vector.z -= next_findpath_node_p->entry_point.z;
        } else {
            point2.x = m_nav_target.x;
            point2.z = m_nav_target.z;
            point2.y = m_nav_target.y;

            dest_point.x = m_nav_target.x;
            dest_point.y = m_nav_target.y;
            dest_point.z = m_nav_target.z;

            past_vector.x -= m_nav_target.x;
            past_vector.z -= m_nav_target.z;
        }

        past_vector.normalize();

        past_value1 = past_vector.x * m_dest_vector.x + past_vector.z * m_dest_vector.z;
        past_value2 = -m_general_direction_v.x * past_vector.x + -m_general_direction_v.z * past_vector.z;

        if (past_value1 <= 0.0f || past_value2 <= 0.0f) {
            past_value3 = -1.0f;

            if (m_dest_vector.x != 0.0f || m_dest_vector.y != 0.0f || m_dest_vector.z != 0.0f) {
                if (!next_findpath_node_p) {
                    to_body_v = position - m_nav_target;
                    to_last_point_v = m_path_p->left->entry_point - m_nav_target;

                    past_value3 = to_last_point_v.x * to_body_v.x + to_last_point_v.z * to_body_v.z;

                    if (past_value3 < 0.0f) {
                        m_nav_state = REACHED_TARGET;
                        m_finding_path = 0;
                    }
                } else {
                    if (m_current_A_node_p == m_path_p) {   // still at the first node: only when it has set out in the right direction
                        past_last_point_v = position - m_current_A_node_p->entry_point;
                        from_first_to_next_v = next_findpath_node_p->entry_point - m_current_A_node_p->entry_point;
                        past_last_point_v.normalize();
                        from_first_to_next_v.normalize();

                        past_value3 = -(past_last_point_v.x * from_first_to_next_v.x + past_last_point_v.z * from_first_to_next_v.z);
                    }
                }
            } else {
                if (!next_findpath_node_p) {
                    m_nav_state = REACHED_TARGET;
                    m_finding_path = 0;
                }
            }

            if (past_value3 < 0.0f) {
                return 1;
            }
        }

        if (dbg_show_findpath) {
            point1.x = past_vector.x * 50.0f + point2.x;
            point1.y = 0.0f;
            point1.z = past_vector.z * 50.0f + point2.z;

            point1 = position;

            draw_world_space_line(point1, point2, DBG_YELLOW, DBG_YELLOW);

            point1.x = m_dest_vector.x * 50.0f + point2.x;
            point1.z = m_dest_vector.z * 50.0f + point2.z;

            draw_world_space_line(point1, point2, DBG_WHITE, DBG_WHITE);

            while (next_findpath_node_p) {
                point1.x = next_findpath_node_p->entry_point.x;
                point1.y = next_findpath_node_p->entry_point.y + 100.0f;
                point1.z = next_findpath_node_p->entry_point.z;

                draw_world_space_line(next_findpath_node_p->entry_point, point1, DBG_BLUE, DBG_BLUE);

                next_findpath_node_p = next_findpath_node_p->right;
            }

            point1.x = m_nav_target.x;
            point1.y = m_nav_target.y + 100.0f;
            point1.z = m_nav_target.z;

            draw_world_space_line(m_nav_target, point1, DBG_BLUE, DBG_BLUE);

            point1 = position;
            point1.y += 100.0f;

            draw_world_space_line(position, point1, DBG_YELLOW, DBG_YELLOW);
        }
    }

    return 0;
}

/*
================
FindpathStatus::check_past_last_point

The same for the target alone: 1 when the actor is behind the last node of its path and has reached the target or gone past it
================
*/
lbool FindpathStatus::check_past_last_point()
{
    ANode *next_findpath_node_p;
    Vec4 past_vector, to_body_v, to_last_point_v;
    Vec4 dest_point;                                        // set, but not used
    float past_value;
    float past_value3;
    Vec4 position = m_actor_p->get_pos();

    if (m_status == IDLE) {
        next_findpath_node_p = m_current_A_node_p->right;

        if (!next_findpath_node_p) {
            if (!m_target_too_close_to_wall) {
                past_vector.x = position.x;
                past_vector.z = position.z;
                past_vector.y = 0.0f;

                dest_point.x = m_nav_target.x;
                dest_point.y = m_nav_target.y;
                dest_point.z = m_nav_target.z;

                past_vector.x -= m_nav_target.x;
                past_vector.z -= m_nav_target.z;

                past_vector.normalize();

                past_value = past_vector.x * m_dest_vector.x + past_vector.z * m_dest_vector.z;

                if (past_value <= 0.0f) {
                    to_body_v = position - m_nav_target;
                    to_body_v.normalize();
                    to_last_point_v = m_path_p->left->entry_point - m_nav_target;
                    to_last_point_v.normalize();
                    past_value3 = to_last_point_v.x * to_body_v.x + to_last_point_v.z * to_body_v.z;

                    if (past_value3 < 0.0f) {
                        m_nav_state = REACHED_TARGET;
                        m_finding_path = 0;
                        return 1;
                    }
                }
            } else {
                if (m_target_too_close_to_corner) {
                    if (position.distance(m_nav_target) < m_closest_distance_to_corner) {
                        m_nav_state = REACHED_TARGET;
                        m_finding_path = 0;

                        m_target_too_close_to_corner = 0;
                        m_target_too_close_to_wall = 0;
                        return 1;
                    }
                }

                if (position.distance(m_nav_target) < m_actor_p->get_collision_radius() * 0.5f) {
                    m_nav_state = REACHED_TARGET;
                    m_finding_path = 0;

                    m_target_too_close_to_wall = 0;
                    m_target_too_close_to_corner = 0;
                    return 1;
                }
            }
        }
    }

    return 0;
}

/*
================
FindpathStatus::check_new_findpath

Is there a new path, which the actor hasn't begun to walk? Only the first call says so
================
*/
lbool FindpathStatus::check_new_findpath()
{
    if (m_nav_state == NEW_PATH) {
        m_nav_state = NAVIGATING;
        return 1;
    }

    return 0;
}

/*
================
FindpathStatus::get_face_on_floor

The floor that the owner is on, -1 when it stands on no face
================
*/
int FindpathStatus::get_face_on_floor()
{
    if (m_face_on_p) {
        return m_face_on_p->zone_poly_p->floor;
    }

    return -1;
}

/*
================
FindpathStatus::get_dest_face_on_room

The room that the last target lies in, -1 when there was none
================
*/
int FindpathStatus::get_dest_face_on_room()
{
    if (m_final_dest_face_p) {
        return m_final_dest_face_p->zone_poly_p->room;
    }

    return -1;
}

/*
================
FindpathStatus::get_face_on_room

The room that the owner is in, -1 when it stands on no face
================
*/
int FindpathStatus::get_face_on_room()
{
    if (m_face_on_p) {
        return m_face_on_p->zone_poly_p->room;
    }

    return -1;
}
