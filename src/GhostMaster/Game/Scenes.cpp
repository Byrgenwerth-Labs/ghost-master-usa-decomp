// Scenes.cpp -- the scene of a level: its floors, rooms and doors, the places where people have something to do, and the electrical objects

#include "library.h"
#include "names.h"
#include "functions.h"
#include "globals.h"
#include "geom3d.h"
#include "List.h"
#include "MiniFindpath.h"
#include "Vector.h"
#include "LevelData.h"
#include "SceneGraph.h"
#include "Scenes.h"
#include "game.h"
#include "logging.h"

// How high each floor of a level reaches, from the lowest one upwards. floor_y is the table of the level that is played
float floor_y_front_end[6] = { -100.0f, 205.0f, 340.0f, 500.0f, 700.0f, 900.0f };
float floor_y_101[6] = { 65.0f, 205.0f, 340.0f, 500.0f, 700.0f, 900.0f };
float floor_y_asylum[6] = { -670.0f, -455.0f, -250.0f, 100.0f, 350.0f, 700.0f };
float floor_y_country_house[6] = { -155.0f, -10.0f, 130.0f, 700.0f, 700.0f, 700.0f };
float floor_y_summoners[6] = { -60.0f, 80.0f, 200.0f, 500.0f, 700.0f, 900.0f };
float floor_y_frat_boyz[6] = { -90.0f, 50.0f, 190.0f, 330.0f, 470.0f, 610.0f };
float floor_y_yacht[7] = { -30.0f, 110.0f, 200.0f, 300.0f, 420.0f, 500.0f, 800.0f };
float floor_y_ghoulroom[6] = { 30.0f, 170.0f, 310.0f, 450.0f, 590.0f, 730.0f };
float floor_y_police_station[6] = { -50.0f, 100.0f, 200.0f, 350.0f, 500.0f, 650.0f };
float floor_y_masterclass[6] = { 30.0f, 200.0f, 310.0f, 450.0f, 590.0f, 730.0f };
float floor_y_armybase[6] = { -180.0f, -30.0f, 230.0f, 290.0f, 530.0f, 700.0f };
float *floor_y = floor_y_101;

float ghost_place_distance;                               // how far away a ghost can be put down
Sector *room_to_sector[64][64];                           // by floor and room
Scene g_scene;
Scene *current_scene_p = NULL;

// The folder and the file of each level, in the order of level_e
SceneInstance scene_instance_data[16] = {
    { "FRONT_END\\", "Test2.lev" },
    { "GHOULROOM\\", "Test2.lev" },
    { "MASTERCLASS\\", "Test2.lev" },
    { "HAUNTING101\\", "Test2.lev" },
    { "SUMMONERS_FOLLY\\", "Test2.lev" },
    { "FRAT_BOYZ\\", "Test2.lev" },
    { "A_BARRACKS_TOO_FAR\\", "Test01.lev" },
    { "FREE_WILLY_AND_BILLY\\", "Test01.lev" },
    { "NURSES_ON_CALL\\", "Test2.lev" },
    { "CIRCUMSTANTIAL_EVIDENCE\\", "Test2.lev" },
    { "DEADFELLAS\\", "Test02.lev" },
    { "CALAMITYVILLE_HORROR\\", "Test01.lev" },
    { "GHOST_BREAKERS\\", "Test01.lev" },
    { "ON_THE_BRIDGE\\", "Test02.lev" },
    { "WEIRD_SCEANCE\\", "Test2.lev" }
};

flyby_cam_data_s h101_flyby = { "SPL_11O_PATH", 5.0f, 150.0f, -1, 0, NULL, 0 };
flyby_cam_data_s h_tutorial_flyby = { "SPL_11O_PATH", 5.0f, 150.0f, 0, 0, NULL, 0 };
flyby_cam_data_s h_summoners_flyby = { "SPL_11O_PATH", 5.0f, 150.0f, 0, 0, NULL, 0 };
flyby_cam_data_s h_master_flyby = { "SPL_11O_PATH", 7.5f, 150.0f, 0, 0, NULL, 0 };
flyby_cam_data_s h_circumstantial_flyby = { "SPL_11O_PATH", 10.0f, 150.0f, 0, 0, NULL, 0 };

// The rooms that lie outside: floor and room of each, and -1 at the end
int summoners_outside_room_data[20] = { 1, 8, 1, 9, 1, 10, 1, 11, 1, 12, 1, 13, 1, 14, 1, 15, 1, 17, -1, -1 };
int ce_outside_room_data[2] = { -1, -1 };
int barracks_outside_room_data[18] = { 1, 50, 1, 51, 1, 52, 1, 53, 1, 54, 1, 55, 1, 56, 1, 57, -1, -1 };
int h101_outside_room_data[4] = { 1, 10, -1, -1 };
int cn_outside_room_data[12] = { 1, 18, 1, 19, 1, 20, 1, 21, 1, 22, -1, -1 };

// Name, camera flight, speech at the start and at the end, set-up and rooms outside, in the order of level_e
LevelData level_data[15] = {
    { "Frontend", NULL, NULL, NULL, NULL, NULL },
    { "TEXT_ID_LEVEL_GHOULROOM", NULL, NULL, NULL, level_init_tutorial, NULL },
    { "TEXT_ID_LEVEL_MASTERCLASS", NULL, "hc_trmast_01", "hc_trmast_02", level_init_masterclass, NULL },
    { "TEXT_ID_LEVEL_HAUNTING101", NULL, "hc_101_01", "hc_1_9", level_init_haunting101, h101_outside_room_data },
    { "TEXT_ID_LEVEL_SUMMONERS_FOLLY", NULL, NULL, "hc_sf_ending", level_init_summoners_folly, summoners_outside_room_data },
    { "TEXT_ID_LEVEL_FRAT_BOYZ", NULL, NULL, "hc_fb_success", level_init_frat_boyz, NULL },
    { "TEXT_ID_LEVEL_A_BARRACKS_TOO_FAR", NULL, NULL, "hc_btf_success", level_init_a_barracks_too_far, barracks_outside_room_data },
    { "TEXT_ID_LEVEL_FREE_WILLY_AND_BILLY", NULL, NULL, NULL, ObjectiveFreeWillyAndBilly::level_init, NULL },
    { "TEXT_ID_LEVEL_OVER_THE_CUCKOOS_NEST", NULL, NULL, NULL, level_init_CuckoosNest, cn_outside_room_data },
    { "TEXT_ID_LEVEL_CIRCUMSTANTIAL_EVIDENCE", NULL, NULL, NULL, level_init_circumstantial_evidence, ce_outside_room_data },
    { "TEXT_ID_LEVEL_DEADFELLAS", NULL, NULL, NULL, level_init_dummy, NULL },
    { "TEXT_ID_LEVEL_CALAMITYVILLE_HORROR", NULL, NULL, NULL, level_init_calamityville_horror, NULL },
    { "TEXT_ID_LEVEL_GHOST_BREAKERS", NULL, NULL, NULL, level_init_ghost_breakers, NULL },
    { "TEXT_ID_LEVEL_ON_THE_BRIDGE", NULL, NULL, NULL, level_init_dummy, NULL },
    { "TEXT_ID_LEVEL_WEIRD_SCEANCE", NULL, NULL, NULL, level_init_frat_boyz, NULL }
};

/*
================
do_current_level_init

Starts the level that game has chosen: its people and ghosts, their powers and the bar at the bottom.
================
*/
void do_current_level_init()
{
    game.set_level_p(&level_data[game.get_level_number()]);

    num_ghosts = 0;
    num_humans = 0;

    disable_multistream();

    if (game.get_level_p()->init_fp) {
        game.get_level_p()->init_fp();
    }

    enable_multistream();

    reset_ghost_powers();
    reset_bar_pos();
}

/*
================
Room::set_light_state
================
*/
void Room::set_light_state(int state)
{
    g_scene_graph.adjust_sector_lighting(sector_p, state);
    light_on = state != 0;
}

/*
================
Room::initialise

Looks for the sector of the room by its name, which Scene has made of the numbers of floor and room, and switches the light off in a room that begins
in the dark.
================
*/
void Room::initialise(int my_floor, int my_room)
{
    if (!sector_p) {
        for (int i = 0; i < g_scene_graph.m_num_sectors; i++) {
            if (stristr(g_scene_graph.m_sectors_p[i]->m_name, sector_name)) {
                sector_p = g_scene_graph.m_sectors_p[i];

                room_to_sector[my_floor][my_room] = sector_p;

                if (toupper(g_scene_graph.m_sectors_p[i]->m_name[9]) == 'L') {      // SEC_1_02_L
                    light_on = true;
                }
                if (!light_on) {
                    set_light_state(light_on);
                }
            }
        }

        if (!sector_p) {
            printf("Found No Sector For Room '%s'\n", sector_name);
        }
    }
    is_outside = 0;

    num_active_powers = 0;
    memset(active_ghost_powers, 0, sizeof(active_ghost_powers));
    memset(active_power_ghosts, -1, sizeof(active_power_ghosts));
}

/*
================
Room::power_active_in_room
================
*/
lbool Room::power_active_in_room(power_e power)
{
    if (num_active_powers) {
        for (int i = 0; i < 16; i++) {
            if (active_ghost_powers[i] == power) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
Floor::initialise
================
*/
void Floor::initialise(int my_floor)
{
    for (int i = 0; i < num_rooms; i++) {
        rooms_p[i].initialise(my_floor, i);
    }
}

/*
================
Scene::initialise
================
*/
void Scene::initialise()
{
    memset(room_to_sector, 0, sizeof(room_to_sector));
    for (int i = 0; i < num_floors; i++) {
        floors_p[i].initialise(i);
    }

    elec_objects.initialise();
    setup_door_data();
    flag_outside_rooms();
    setup_kinesis_objects();
}

// The places that a person can't use, for the message at the end of initialise_scene_data
Vec4 waypoint_point_list[128];
char waypoint_error_list[128][128];
int waypoint_error_list_index = 0;

/*
================
get_sector_from_floor_and_room
================
*/
Sector *get_sector_from_floor_and_room(int floor, int room)
{
    return room_to_sector[floor][room];
}

/*
================
initialise_scene_data

Makes the scene of a level from its scene graph, which has to be loaded. name_p is the level's path, and the scene is called after its folder. Floors
and rooms are counted by the numbers in their sectors, and each room gets the places in it where people have something to do (the fetters of the kind
FETTER_WAYPOINT) and the rooms next to it, with the middle of the opening between the two: both rooms have triangles of the findpath that share edges
there.
================
*/
lbool initialise_scene_data(char *name_p)
{
    char name[256];
    int num_scene_waypoints;
    int num_scene_rooms;

    strcpy(name, name_p);
    strupr(name);
    *strchr(name, '\\') = '\0';

    current_scene_p = NULL;

    strcpy(g_scene.name, name);

    current_scene_p = &g_scene;

    current_scene_p->num_floors = 0;

    num_scene_waypoints = 0;
    num_scene_rooms = 0;

    waypoint_error_list_index = 0;

    // The highest number of a floor, then for each floor the highest number of a room
    for (int i = 0; i < g_scene_graph.m_num_sectors; i++) {
        if (current_scene_p->num_floors < g_scene_graph.m_sectors_p[i]->m_floor) {
            current_scene_p->num_floors = g_scene_graph.m_sectors_p[i]->m_floor;
        }
    }
    current_scene_p->num_floors++;

    current_scene_p->floors_p = (Floor *) dbg_malloc(0, current_scene_p->num_floors * sizeof(Floor), 447, __FILE__, "Floors");

    for (int i = 0; i < current_scene_p->num_floors; i++) {
        current_scene_p->floors_p[i].num_rooms = 0;

        for (int i2 = 0; i2 < g_scene_graph.m_num_sectors; i2++) {
            if (g_scene_graph.m_sectors_p[i2]->m_floor == i) {
                if (current_scene_p->floors_p[i].num_rooms < g_scene_graph.m_sectors_p[i2]->m_room) {
                    current_scene_p->floors_p[i].num_rooms = g_scene_graph.m_sectors_p[i2]->m_room;
                }
            }
        }
        current_scene_p->floors_p[i].num_rooms++;

        num_scene_rooms += current_scene_p->floors_p[i].num_rooms;
    }

    Room *room_mem_p = current_scene_p->room_mem_p = (Room *) dbg_malloc(0, num_scene_rooms * sizeof(Room), 469, __FILE__, "Rooms");

    memset(room_mem_p, 0, num_scene_rooms * sizeof(Room));

    for (int i = 0; i < current_scene_p->num_floors; i++) {
        current_scene_p->floors_p[i].rooms_p = room_mem_p;
        room_mem_p += current_scene_p->floors_p[i].num_rooms;
    }

    for (int i = 0; i < g_scene_graph.m_num_fetters; i++) {
        if (g_scene_graph.m_fetters_p[i].fetter & FETTER_WAYPOINT) {
            num_scene_waypoints++;
        }
    }
    ai_waypoint_s *waypoint_mem_p = current_scene_p->waypoint_mem_p =
            (ai_waypoint_s *) dbg_malloc(0, num_scene_waypoints * sizeof(ai_waypoint_s), 486, __FILE__, "SceneWayPoints");

    memset(waypoint_mem_p, 0, num_scene_waypoints * sizeof(ai_waypoint_s));

    lbool cando_end = 0;

    for (int i = 0; i < current_scene_p->num_floors; i++) {
        for (int i2 = 0; i2 < current_scene_p->floors_p[i].num_rooms; i2++) {
            int num_waypoints_fr;

            if (i2 < 10) {
                sprintf(current_scene_p->floors_p[i].rooms_p[i2].sector_name, "SEC_%d_0%d", i, i2);
            } else {
                sprintf(current_scene_p->floors_p[i].rooms_p[i2].sector_name, "SEC_%d_%d", i, i2);
            }
            current_scene_p->floors_p[i].rooms_p[i2].num_people_in_room = 0;
            current_scene_p->floors_p[i].rooms_p[i2].num_things_todo = 0;

            current_scene_p->floors_p[i].rooms_p[i2].light_on = false;

            current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p = waypoint_mem_p;
            current_scene_p->floors_p[i].rooms_p[i2].sector_p = NULL;

            // The places of this room
            num_waypoints_fr = 0;
            for (int i3 = 0; i3 < g_scene_graph.m_num_fetters; i3++) {
                if (g_scene_graph.m_fetters_p[i3].fetter & FETTER_WAYPOINT) {
                    if (g_scene_graph.m_fetters_p[i3].floor == i && g_scene_graph.m_fetters_p[i3].room == i2) {
                        lbool dont_add;

                        dont_add = 0;

                        if (!g_scene_graph.m_fetters_p[i3].locator_p) {
                            strcpy(waypoint_error_list[waypoint_error_list_index], g_scene_graph.m_fetters_p[i3].object_p->m_name);
                            strcat(waypoint_error_list[waypoint_error_list_index], " NO LOCATER!!! - ");
                            strcat(waypoint_error_list[waypoint_error_list_index], g_scene_graph.m_fetters_p[i3].sector_p->m_name);
                            strcat(waypoint_error_list[waypoint_error_list_index], "\n");
                            waypoint_error_list_index++;
                            dont_add = 1;
                        } else {
                            if (!check_waypoint_is_over_findpath(g_scene_graph.m_fetters_p[i3].locator_p->m_position, 8.0f)) {
                                strcpy(waypoint_error_list[waypoint_error_list_index], g_scene_graph.m_fetters_p[i3].object_p->m_name);
                                strcat(waypoint_error_list[waypoint_error_list_index], " NOT OVER FINDPATH!!! - ");
                                strcat(waypoint_error_list[waypoint_error_list_index], g_scene_graph.m_fetters_p[i3].sector_p->m_name);
                                strcat(waypoint_error_list[waypoint_error_list_index], "\n");
                                waypoint_point_list[waypoint_error_list_index] = g_scene_graph.m_fetters_p[i3].locator_p->m_position;
                                waypoint_error_list_index++;
                                dont_add = 1;
                            }

                            if (dont_add == 0) {
                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].point_x =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_position.x;
                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].point_y =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_position.y;
                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].point_z =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_position.z;
                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].point_w =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_position.w;

                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].align_dir_x =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_dir.x;
                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].align_dir_y =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_dir.y;
                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].align_dir_z =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_dir.z;
                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].align_dir_w =
                                        g_scene_graph.m_fetters_p[i3].locator_p->m_dir.w;
                                strcpy(current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].waypoint_name,
                                        g_scene_graph.m_fetters_p[i3].object_p->m_name);

                                current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].in_use_by = 0;

                                if (!add_cando(g_scene_graph.m_fetters_p[i3].object_p->m_name, i, i2, num_waypoints_fr)) {
                                    if (stristr(g_scene_graph.m_fetters_p[i3].object_p->m_name, "CANDO_")) {
                                        printf("WARNING PICKED UP AN INVALID CANDO - %s - %s \nDEFAULTING TO CANDO_NULL\n",
                                                g_scene_graph.m_fetters_p[i3].object_p->m_name, g_scene_graph.m_fetters_p[i3].sector_p->m_name);
                                        current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].anim_info = CANDO_NULL;
                                    }
                                }

                                if (cando_end == 0) {
                                    if (current_scene_p->floors_p[i].rooms_p[i2].ai_waypoint_p[num_waypoints_fr].anim_info == CANDO_END) {
                                        cando_end = 1;
                                    }
                                }
                            }
                        }
                        if (dont_add == 0) {
                            current_scene_p->floors_p[i].rooms_p[i2].num_things_todo++;
                            num_waypoints_fr++;
                        }
                    }
                }
            }
            waypoint_mem_p += num_waypoints_fr;

            // The rooms next to this one: those on the other side of an edge that connects two polygons of the findpath
            int num_adj_rooms = 0;
            FindpathGraph *fp_p = g_scene_graph.get_findpath_p();

            current_scene_p->floors_p[i].rooms_p[i2].zone_poly_p = NULL;

            for (int fi = 0; fi < fp_p->no_of_connecting_edges; fi++) {
                int floor = i;
                int room = i2;
                zone_polygon_s *zp_p = NULL;
                zone_polygon_s *check_zp_p;

                if (fp_p->connecting_edge_list_p[fi].zone_polygon_A_p->floor == floor
                        && fp_p->connecting_edge_list_p[fi].zone_polygon_A_p->room == room) {
                    zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_A_p;
                    check_zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_B_p;
                } else {
                    if (fp_p->connecting_edge_list_p[fi].zone_polygon_B_p->floor == floor
                            && fp_p->connecting_edge_list_p[fi].zone_polygon_B_p->room == room) {
                        zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_B_p;
                        check_zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_A_p;
                    }
                }
                if (zp_p) {
                    if (!current_scene_p->floors_p[i].rooms_p[i2].zone_poly_p) {
                        current_scene_p->floors_p[i].rooms_p[i2].zone_poly_p = zp_p;
                    }

                    if (check_zp_p->floor != floor || check_zp_p->room != room) {
                        lbool already_connected = 0;

                        for (int fi2 = 0; fi2 < num_adj_rooms; fi2++) {
                            if (current_scene_p->floors_p[i].rooms_p[i2].door_info[fi2].adj_rooms[0] == check_zp_p->floor
                                    && current_scene_p->floors_p[i].rooms_p[i2].door_info[fi2].adj_rooms[1] == check_zp_p->room) {
                                already_connected = 1;
                            }
                        }

                        if (already_connected == 0) {
                            current_scene_p->floors_p[i].rooms_p[i2].door_info[num_adj_rooms].adj_rooms[0] = check_zp_p->floor;
                            current_scene_p->floors_p[i].rooms_p[i2].door_info[num_adj_rooms].adj_rooms[1] = check_zp_p->room;

                            num_adj_rooms++;

                            if (num_adj_rooms > 16) {
                                SHUT_DOWN_WITH(642, "Error number of adjacent rooms exceeds %d!\n", 16);
                            }
                        }
                    }
                }
            }
            current_scene_p->floors_p[i].rooms_p[i2].num_adj_rooms = num_adj_rooms;

            // The middle of each opening: the average of all points of its edges
            for (int i3 = 0; i3 < num_adj_rooms; i3++) {
                current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.x = 0.0f;
                current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.y = 0.0f;
                current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.z = 0.0f;
                current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.w = 1.0f;

                int num_door_verts = 0;

                for (int fi = 0; fi < fp_p->no_of_connecting_edges; fi++) {
                    int floor = i;
                    int room = i2;
                    zone_polygon_s *zp_p = NULL;
                    zone_polygon_s *check_zp_p;

                    if (fp_p->connecting_edge_list_p[fi].zone_polygon_A_p->floor == floor
                            && fp_p->connecting_edge_list_p[fi].zone_polygon_A_p->room == room) {
                        zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_A_p;
                        check_zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_B_p;
                    } else {
                        if (fp_p->connecting_edge_list_p[fi].zone_polygon_B_p->floor == floor
                                && fp_p->connecting_edge_list_p[fi].zone_polygon_B_p->room == room) {
                            zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_B_p;
                            check_zp_p = fp_p->connecting_edge_list_p[fi].zone_polygon_A_p;
                        }
                    }
                    if (zp_p) {
                        if (check_zp_p->floor == current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].adj_rooms[0]
                                && check_zp_p->room == current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].adj_rooms[1]) {
                            current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.x += fp_p->connecting_edge_list_p[fi].p1->x;
                            current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.y += fp_p->connecting_edge_list_p[fi].p1->y;
                            current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.z += fp_p->connecting_edge_list_p[fi].p1->z;

                            current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.x += fp_p->connecting_edge_list_p[fi].p2->x;
                            current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.y += fp_p->connecting_edge_list_p[fi].p2->y;
                            current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.z += fp_p->connecting_edge_list_p[fi].p2->z;

                            num_door_verts += 2;
                        }
                    }
                }

                current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert /= num_door_verts;
                current_scene_p->floors_p[i].rooms_p[i2].door_info[i3].door_vert.w = 1.0f;
            }
        }
    }

    if (cando_end == 0) {
        printf("\n"
                "\t\t\t\t***********************************\n"
                "\t\t\t\t*                                 *\n"
                "\t\t\t\t* WARNING NO 'CANDO_END' IN SCENE *\n"
                "\t\t\t\t*                                 *\n"
                "\t\t\t\t***********************************\n"
                "\t\t\t\t\n");
    }

    if (waypoint_error_list_index) {
        char waypoint_error_msg[2048];

        strcpy(waypoint_error_msg, "WAYPOINT ERRORS!!!\n\n");

        for (int i = 0; i < waypoint_error_list_index; i++) {
            strcat(waypoint_error_msg, waypoint_error_list[i]);
        }
        strcat(waypoint_error_msg, "\n");

        printf(waypoint_error_msg);
    }

    current_scene_p->initialise();

    return 1;
}

/*
================
check_waypoint_is_over_findpath

Does this place lie on a face of the findpath, or error_margin above or below one at most? Only then a person can walk to it.
================
*/
lbool check_waypoint_is_over_findpath(Vec4 &waypoint, float error_margin)
{
    FindpathGraph *findpath_graph_p = g_scene_graph.get_findpath_p();

    if (!findpath_graph_p) {
        SHUT_DOWN("No Findpath Graph found!\n...", 752);
    }

    Vec4 linev0;                                          // a line that goes straight down through the place
    Vec4 linev1;
    Vec4 intersection;

    linev0 = linev1 = waypoint;

    linev0.y += error_margin;
    linev1.y -= error_margin;

    Vec4 *intersection_p = &intersection;                 // set, and not used

    FpFace *face_p = findpath_graph_p->faces_p;
    Vec4 *verts_p = findpath_graph_p->verts_p;

    int face_count = findpath_graph_p->num_faces;

    int intersect_index = 0;

    while (face_count--) {
        float dot1 = linev0.dot3(face_p->face_plane) + face_p->face_plane.w;
        float dot2 = linev1.dot3(face_p->face_plane) + face_p->face_plane.w;

        // Does the line go through the face's plane from above?
        if (dot1 >= 0.0f && dot2 < 0.0f) {
            float ratio = dot1 / (dot1 - dot2);
            Vec4 intersection;

            intersection.set((1.0f - ratio) * linev0.x + ratio * linev1.x, (1.0f - ratio) * linev0.y + ratio * linev1.y,
                    (1.0f - ratio) * linev0.z + ratio * linev1.z, 1.0f);

            // Then the point has to lie on the inner side of all edges
            Vec4 *curr_vert_p = verts_p;                  // set, and not used: the loop has its own
            int i;

            for (i = 0; i < face_p->number_of_vertices; i++) {
                Vec4 *curr_vert_p = &verts_p[face_p->vertex_offset_p[i]];
                Vec4 temp_intersection = intersection - *curr_vert_p;

                if (temp_intersection.dot3(face_p->edge_planes_p[i]) < 0.0f) {
                    break;
                }
                curr_vert_p++;
            }

            if (i == face_p->number_of_vertices) {
                intersect_faces[intersect_index] = face_p;
                intersect_intersections[intersect_index] = intersection;
                intersect_index++;

                if (intersect_index > 128) {
                    SHUT_DOWN("More than 128 intersections!!!\n", 812);
                }
            }
        }
        face_p++;
    }

    // The nearest of them
    float dist = 1e7f;
    int intersect;                                        // not used

    face_p = NULL;

    while (intersect_index) {
        float intersect_distance;

        intersect_index--;

        intersect_distance = waypoint.distance(intersect_intersections[intersect_index]);

        if (intersect_distance < dist) {
            face_p = intersect_faces[intersect_index];
            intersection = intersect_intersections[intersect_index];
            dist = intersect_distance;
        }
    }

    if (face_p) {
        return 1;
    }

    return 0;
}

/*
================
free_scene_data
================
*/
void free_scene_data()
{
    if (current_scene_p) {
        current_scene_p->delete_all_prog_added_doors();

        dbg_free(current_scene_p->waypoint_mem_p);
        dbg_free(current_scene_p->room_mem_p);
        dbg_free(current_scene_p->floors_p);
        dbg_free(current_scene_p->elec_objects.object_p);
        current_scene_p = NULL;
    }
}

/*
================
find_two_closest_lights

Finds for a door the nearest light in each of its two rooms. Always returns 0.
================
*/
int find_two_closest_lights(door_data_s &door_data)
{
    for (int s = 0; s < 2; s++) {
        Sector *sector_p = door_data.sectors_pp[s];
        StaticLight *light_p;
        StaticLight *closest_p;
        float closest;

        light_p = sector_p->get_light_p(0);
        closest_p = NULL;
        closest = 9999999.0f;

        for (int i = 0; i < sector_p->m_num_lights; i++, light_p++) {
            float dist = door_data.object_p->m_centre.distance(light_p->m_pos);

            if (dist < closest) {
                closest_p = light_p;
                closest = dist;
            }
        }

        door_data.lights_pp[s] = closest_p;
    }
    return 0;
}

/*
================
Scene::add_locked_door

Puts a locked door that the level itself doesn't have between a room and the one next to it, as a further entry of this room only.
================
*/
door_info_s *Scene::add_locked_door(int floor, int room, int adj_floor, int adj_room, Vec3 &door_vert)
{
    Room &the_room = current_scene_p->floors_p[floor].rooms_p[room];
    door_info_s &info = the_room.door_info[the_room.num_adj_rooms];

    info.door_vert = door_vert;
    info.adj_rooms[0] = adj_floor;
    info.adj_rooms[1] = adj_room;

    info.door_p = (GeometryObject *) dbg_malloc(0, sizeof(GeometryObject), 927, __FILE__, "LockedDoor");
    memset(info.door_p, 0, sizeof(GeometryObject));

    info.door_p->m_centre = door_vert;
    info.door_p->m_centre.y += 40.0f;
    info.door_p->m_radius = 40.0f;

    info.door_p->m_flags = GEOM_HIDDEN | GEOM_LOCKED | GEOM_PROG_ADDED;

    the_room.num_adj_rooms++;

    return &info;
}

/*
================
Scene::delete_all_prog_added_doors

Frees the doors of add_locked_door. The entries behind such a door don't move up, so these doors have to be the last ones of their room.
================
*/
void Scene::delete_all_prog_added_doors()
{
    for (int f = 0; f < current_scene_p->num_floors; f++) {
        Floor &floor = current_scene_p->floors_p[f];

        for (int r = 0; r < floor.num_rooms; r++) {
            Room &room = floor.rooms_p[r];
            int count;

            count = room.num_adj_rooms;
            for (int d = 0; d < count; d++) {
                door_info_s &info = room.door_info[d];

                if (info.door_p && (info.door_p->m_flags & GEOM_PROG_ADDED)) {
                    dbg_free(info.door_p);
                    info.door_p = NULL;
                    room.num_adj_rooms--;
                }
            }
        }
    }
}

/*
================
Scene::flag_outside_rooms
================
*/
void Scene::flag_outside_rooms()
{
    int *data_p = game.get_level_p()->outside_data_p;

    if (data_p) {
        while (*data_p != -1) {
            int f = *data_p++;
            int r = *data_p++;

            floors_p[f].rooms_p[r].is_outside = 1;
        }
    }
}

/*
================
Scene::setup_kinesis_objects

Marks the objects that a ghost can throw about: their names end in _KIN, or in _KIN_ALP when they are partly transparent.
================
*/
void Scene::setup_kinesis_objects()
{
    GeometryObject *object_p = NULL;                      // set, and not used

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];
        int count = 0;                                    // counted, and not used

        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];
            int len = strlen(object.m_name);

            if (len > 4) {
                char *end_p;

                end_p = object.m_name + len - 4;

                if (!strcmp(end_p, "_KIN")) {
                    object.m_flags |= GEOM_KINETIC;
                    count++;
                } else {
                    if (len > 8 && !strcmp(end_p - 4, "_KIN_ALP")) {
                        object.m_flags |= GEOM_KINETIC;
                        count++;
                    }
                }
            }
        }
    }
}

/*
================
Scene::setup_door_data

The name of a door ends in the numbers of the two rooms that it connects, _R1_R2, and _LOCK and _ALP can follow. For each door the sectors of both
rooms are looked up, and the light in each that is nearest to the door goes into the last two words of its m_data_segment.
================
*/
void Scene::setup_door_data()
{
    GeometryObject *object_p = NULL;                      // set, and not used
    door_data_s door_data;

    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];

        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];
            int len = strlen(object.m_name);              // not used

            if (g_scene_graph.object_is_door(object.m_name)) {
                int rooms[2];
                char name[64];
                char *room1_p;
                char *room2_p;
                lbool error;

                strcpy(name, object.m_name);
                strupr(object.m_name);

                room1_p = NULL;
                room2_p = NULL;
                error = 0;

                // Cut off what follows the rooms. room1_p comes to stand on the _ of the last room
                if (stristr(name, "_ALP")) {
                    char *temp_p = NULL;

                    temp_p = strrchr(name, '_');
                    room1_p = temp_p - 1;

                    *temp_p = '\0';
                    room1_p = strrchr(name, '_');

                    if (stristr(name, "_LOCK")) {
                        char *temp_p = NULL;

                        temp_p = strrchr(name, '_');
                        room1_p = temp_p - 1;

                        *temp_p = '\0';
                        room1_p = strrchr(name, '_');
                    } else {
                        room1_p = strrchr(name, '_');
                    }
                } else {
                    if (stristr(name, "_LOCK")) {
                        char *temp_p = NULL;

                        temp_p = strrchr(name, '_');
                        room1_p = temp_p - 1;

                        *temp_p = '\0';
                        room1_p = strrchr(name, '_');
                    } else {
                        room1_p = strrchr(name, '_');
                    }
                }

                if (room1_p) {
                    room2_p = room1_p - 1;

                    *room1_p = '\0';
                    room2_p = strrchr(name, '_');
                    *room1_p = '_';

                    if (room2_p) {
                        if (room1_p[1] != 'R' || room2_p[1] != 'R') {
                            error = 1;
                        } else {
                            *room1_p = '\0';
                            *room2_p = '\0';
                            room1_p += 2;
                            room2_p += 2;

                            if (sscanf(room1_p, "%d", &rooms[0]) != 1) {
                                error = 1;
                            } else {
                                if (sscanf(room2_p, "%d", &rooms[1]) != 1) {
                                    error = 1;
                                }
                            }
                            if (rooms[0] < 0 || rooms[1] < 0) {
                                error = 1;
                            }
                        }
                    } else {
                        error = 1;
                    }
                } else {
                    error = 1;
                }

                if (error) {
                    printf("*** Error Finding Door Connection Data For Object '%s' ***\n", object.m_name);
                    continue;
                }

                Sector *sector1_p = sector_p;
                Sector *sector2_p = NULL;
                int floor = sector_p->m_floor;

                // The first is the room that the door stands in
                if (sector_p->m_room != rooms[0]) {
                    int temp;

                    temp = rooms[0];
                    rooms[0] = rooms[1];
                    rooms[1] = temp;
                }

                for (int s2 = 0; s2 < g_scene_graph.m_num_sectors; s2++) {
                    if (g_scene_graph.m_sectors_p[s2]->m_floor == floor && g_scene_graph.m_sectors_p[s2]->m_room == rooms[1]) {
                        sector2_p = g_scene_graph.m_sectors_p[s2];
                        break;
                    }
                }

                door_data.object_p = &object;
                door_data.lights_pp[0] = door_data.lights_pp[1] = NULL;
                door_data.sectors_pp[0] = sector1_p;
                door_data.sectors_pp[1] = sector2_p;

                find_two_closest_lights(door_data);

                object.m_data_segment[2] = (int) door_data.lights_pp[0];
                object.m_data_segment[3] = (int) door_data.lights_pp[1];
            }
        }
    }
}

/*
================
draw_flag

Draws a mark for a place: a pole of the height size / 2 with a ball at its foot, and at its top a red line of the length size in the direction dir.
================
*/
void draw_flag(Vec4 &point, float size, Vec4 &dir, u_int col)
{
    Vec4 point1;
    Vec4 point2;

    point1 = point2 = point;

    point2.y = point.y + size * 0.5f;

    draw_world_space_line(point1, point2, col, col);
    draw_world_space_sphere(point1, 5.0f, &col);

    point1 = point2 + size * dir;
    point1.w = 1.0f;

    draw_world_space_line(point1, point2, DBG_RED, DBG_RED);
}

float waypoint_draw_line_size = 50.0f;
float waypoint_draw_line_dir_size = 10.0f;
int max_candos_displayed = 16;

/*
================
draw_waypoints

Shows the programmers all places of the current floor where people have something to do in white, the ways between its rooms in blue, and the names of
the first max_candos_displayed places when dbg_show_findpath is 2.
================
*/
void draw_waypoints()
{
    if (current_scene_p) {
        Room *room_p;
        int cd_cnt;

        room_p = current_scene_p->floors_p[current_floor].rooms_p;

        cd_cnt = max_candos_displayed;

        for (int i = 0; i < current_scene_p->floors_p[current_floor].num_rooms; i++) {
            ai_waypoint_s *waypoint_p = room_p->ai_waypoint_p;

            for (int i2 = 0; i2 < room_p->num_things_todo; i2++) {
                if (waypoint_p) {
                    Vec4 point;
                    Vec4 dir;

                    point.x = waypoint_p->point_x;
                    point.y = waypoint_p->point_y;
                    point.z = waypoint_p->point_z;
                    point.w = 1.0f;

                    dir.x = waypoint_p->align_dir_x;
                    dir.y = waypoint_p->align_dir_y;
                    dir.z = waypoint_p->align_dir_z;
                    dir.w = 1.0f;

                    draw_flag(point, waypoint_draw_line_size, dir, DBG_WHITE);

                    if (dbg_show_findpath == 2 && cd_cnt) {
                        if (dbg_printf(point, waypoint_p->waypoint_name)) {
                            cd_cnt--;
                        }
                    }
                }
                waypoint_p++;
            }

            for (int i2 = 0; i2 < room_p->num_adj_rooms; i2++) {
                Vec4 dir;

                dir.x = 0.0f;
                dir.y = 0.0f;
                dir.z = -1.0f;
                dir.w = 1.0f;

                draw_flag(room_p->door_info[i2].door_vert, waypoint_draw_line_size, dir, DBG_BLUE);
            }

            room_p++;
        }
    }
}

/*
================
find_first_fetter

Finds the first fetter of this type in a sector, or in the whole level when sector_p is NULL. handle remembers the search for find_next_fetter.
================
*/
fetter_s *find_first_fetter(fetter_e type, Sector *sector_p, find_fetter_s &handle)
{
    handle.fetter_index = -1;
    handle.fetter_type = type;
    handle.fetter_sector_p = sector_p;

    for (int i = 0; i < g_scene_graph.m_num_fetters; i++) {
        if (g_scene_graph.m_fetters_p[i].fetter == handle.fetter_type) {
            if (!handle.fetter_sector_p || (handle.fetter_sector_p && handle.fetter_sector_p == g_scene_graph.m_fetters_p[i].sector_p)) {
                handle.fetter_index = i + 1;
                return &g_scene_graph.m_fetters_p[i];
            }
        }
    }
    return NULL;
}

/*
================
find_next_fetter

Goes on with a search of find_first_fetter. handle has to be from a call that found something.
================
*/
fetter_s *find_next_fetter(find_fetter_s &handle)
{
    for (int i = handle.fetter_index; i < g_scene_graph.m_num_fetters; i++) {
        if (g_scene_graph.m_fetters_p[i].fetter == handle.fetter_type) {
            if (!handle.fetter_sector_p || (handle.fetter_sector_p && handle.fetter_sector_p == g_scene_graph.m_fetters_p[i].sector_p)) {
                handle.fetter_index = i + 1;
                return &g_scene_graph.m_fetters_p[i];
            }
        }
    }
    return NULL;
}

/*
================
get_num_elec_objects_in_sector
================
*/
int get_num_elec_objects_in_sector(Sector *check_sector_p)
{
    int num_objects = 0;

    for (int i = 0; i < current_scene_p->elec_objects.get_num_elec_obj(); i++) {
        if (check_sector_p == current_scene_p->elec_objects.object_p[i].sector_p) {
            num_objects++;
        }
    }
    return num_objects;
}

/*
================
get_elec_object_X_in_sector

The electrical object number object_number of a sector, counted from 0. NULL when it has fewer.
================
*/
Elec_Obj *get_elec_object_X_in_sector(int object_number, Sector *check_sector_p)
{
    int obj_num = 0;

    for (int i = 0; i < current_scene_p->elec_objects.get_num_elec_obj(); i++) {
        if (check_sector_p == current_scene_p->elec_objects.object_p[i].sector_p) {
            if (obj_num == object_number) {
                return &current_scene_p->elec_objects.object_p[i];
            }
            obj_num++;
        }
    }
    return NULL;
}

/*
================
find_elec_object_in_sector_by_name

Finds the first electrical object of a sector whose kind, obj_type, stands somewhere in name.
================
*/
Elec_Obj *find_elec_object_in_sector_by_name(char *name, Sector *check_sector_p)
{
    for (int i = 0; i < current_scene_p->elec_objects.get_num_elec_obj(); i++) {
        if (check_sector_p == current_scene_p->elec_objects.object_p[i].sector_p) {
            if (stristr(name, current_scene_p->elec_objects.object_p[i].obj_type)) {
                return &current_scene_p->elec_objects.object_p[i];
            }
        }
    }
    return NULL;
}

/*
================
Electrical_Objects::initialise

Collects the objects of all rooms that have ELEC in their name, except the fetters: counts them first, then sets each one up.
================
*/
void Electrical_Objects::initialise()
{
    for (int check_floor = 0; check_floor < current_scene_p->num_floors; check_floor++) {
        for (int check_room = 0; check_room < current_scene_p->floors_p[check_floor].num_rooms; check_room++) {
            Sector *check_sector_p = get_sector_from_floor_and_room(check_floor, check_room);

            if (check_sector_p) {
                for (int i = 0; i < check_sector_p->m_num_objects; i++) {
                    GeometryObject &object = check_sector_p->m_objects_p[i];

                    if (stristr(object.m_name, "ELEC")) {
                        if (!stristr(object.m_name, "FETTER")) {
                            num_elec_obj++;
                        }
                    }
                }
            }
        }
    }
    object_p = (Elec_Obj *) dbg_malloc(0, num_elec_obj * sizeof(Elec_Obj), 1507, __FILE__, "ElecObjects");

    int object_num = 0;

    for (int check_floor = 0; check_floor < current_scene_p->num_floors; check_floor++) {
        for (int check_room = 0; check_room < current_scene_p->floors_p[check_floor].num_rooms; check_room++) {
            Sector *check_sector_p = get_sector_from_floor_and_room(check_floor, check_room);

            if (check_sector_p) {
                for (int i = 0; i < check_sector_p->m_num_objects; i++) {
                    GeometryObject &object = check_sector_p->m_objects_p[i];

                    if (stristr(object.m_name, "ELEC")) {
                        if (!stristr(object.m_name, "FETTER")) {
                            object_p[object_num].initialise(object, check_sector_p);
                            object_num++;
                        }
                    }
                }
            }
        }
    }
}

/*
================
Elec_Obj::get_handle

Returns the game's object for this piece of the level. The first call makes it; the level goes on drawing the piece. 0 when
the level has no piece of that name.
================
*/
obj_handle Elec_Obj::get_handle()
{
    if (m_handle == 0) {
        for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
            Sector *sector_p = g_scene_graph.m_sectors_p[s];

            for (int i = 0; i < sector_p->m_num_objects; i++) {
                GeometryObject &object = sector_p->m_objects_p[i];

                if (!strcmp(object.m_name, object_name)) {
                    GeomObj *go_p;
                    Vec3 pos = object.m_centre;

                    go_p = new GeomObj;
                    go_p->set_name(object.m_name);
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);

                    object.m_flags &= ~GEOM_HIDDEN;

                    return m_handle = go_p->get_handle();
                }
            }
        }
        return m_handle = 0;
    } else {
        return m_handle;
    }
}

/*
================
Elec_Obj::remove_object

Removes the object of get_handle. false when there was none.
================
*/
bool Elec_Obj::remove_object()
{
    if (m_handle) {
        object_mgr.remove_object(m_handle, __FILE__, 1595, 0);
        m_handle = 0;
        return true;
    } else {
        return false;
    }
}

/*
================
Elec_Obj::initialise

Only things that play music are known: what they play is the end of the object's name, from PLAY_MUSIC on.
BUG: the search for the P of PLAY begins at the start of the name each time, so it never ends when the first P of the name isn't that one.
================
*/
void Elec_Obj::initialise(GeometryObject &object, Sector *check_sector_p)
{
    sector_p = check_sector_p;
    object_on = false;
    strcpy(object_name, object.m_name);
    m_handle = 0;
    m_child_handle = 0;
    orig_pos = object.m_centre;

    if (stristr(object.m_name, "PLAY_MUSIC")) {
        char *pos;

        object_type = ELEC_HI_FI;

        pos = strchr(object.m_name, 'P');
        while (pos) {
            if (pos[1] == 'L') {
                sprintf(obj_type, pos);
                break;
            } else {
                pos = strchr(object.m_name, 'P');
            }
        }

        if (!pos) {
            sprintf(obj_type, "ERROR");
        }
    } else {
        object_type = ELEC_ERROR;
        sprintf(obj_type, "ERROR");
    }
}

/*
================
update_electrical_objects

Lets notes rise from each hi-fi that is switched on, and takes them away when it is switched off.
================
*/
void update_electrical_objects()
{
    for (int i = 0; i < current_scene_p->elec_objects.get_num_elec_obj(); i++) {
        switch (current_scene_p->elec_objects.object_p[i].object_type) {
        case ELEC_HI_FI:
            if (current_scene_p->elec_objects.object_p[i].object_on) {
                if (!object_mgr.get_object_ptr(current_scene_p->elec_objects.object_p[i].m_child_handle)) {
                    current_scene_p->elec_objects.object_p[i].m_child_handle =
                            run_effect("MUSICALNOTE", current_scene_p->elec_objects.object_p[i].orig_pos, NULL);
                }
            } else {
                if (object_mgr.get_object_ptr(current_scene_p->elec_objects.object_p[i].m_child_handle)) {
                    object_mgr.remove_object(current_scene_p->elec_objects.object_p[i].m_child_handle, __FILE__, 1678, 0);
                    current_scene_p->elec_objects.object_p[i].m_child_handle = 0;
                }
            }
            break;
        default:
            break;
        }
    }
}

/*
================
update_current_floor_position

Chooses the table of the floors' heights for the level that is played, and how far away a ghost can be put down in it.
================
*/
void update_current_floor_position()
{
    ghost_place_distance = 150.0f;

    switch (game.get_level_number()) {
    case LEVEL_FRONTEND:
        floor_y = floor_y_front_end;
        break;
    case LEVEL_CUCKOOS_NEST:
        floor_y = floor_y_asylum;
        ghost_place_distance = 180.0f;
        break;
    case LEVEL_CALAMITYVILLE_HORROR:
        floor_y = floor_y_country_house;
        break;
    case LEVEL_SUMMONERS_FOLLY:
    case LEVEL_CIRCUMSTANTIAL_EVIDENCE:
        floor_y = floor_y_summoners;
        break;
    case LEVEL_FRAT_BOYZ:
    case LEVEL_WEIRD_SCEANCE:
        floor_y = floor_y_frat_boyz;
        break;
    case LEVEL_ON_THE_BRIDGE:
        floor_y = floor_y_yacht;
        break;
    case LEVEL_GHOULROOM:
        floor_y = floor_y_ghoulroom;
        break;
    case LEVEL_FREE_WILLY_AND_BILLY:
    case LEVEL_GHOST_BREAKERS:
        floor_y = floor_y_police_station;
        break;
    case LEVEL_MASTERCLASS:
        floor_y = floor_y_masterclass;
        break;
    case LEVEL_A_BARRACKS_TOO_FAR:
        floor_y = floor_y_armybase;
        break;
    default:
        floor_y = floor_y_101;
        break;
    }
}

/*
================
reset_ghost_powers
================
*/
void reset_ghost_powers()
{
    for (int i = 0; i < max_ghosts; i++) {
        for (int i2 = 0; i2 < ghosts[i].num_powers; i2++) {
            ghosts[i].power_p[i2].timer = 0.0f;
            ghosts[i].power_p[i2].can_use = 0;
        }
    }
}

float door_dist_check = 50.0f;                            // a door stands in an opening when the two are nearer to each other than this

/*
================
connect_doors

Gives the doors of door_list to the rooms on both sides. A way between two rooms that has a door already gets a second entry for the next one.
================
*/
void connect_doors()
{
    for (int i = 0; i < current_scene_p->num_floors; i++) {
        Floor &floor = current_scene_p->floors_p[i];

        for (int i2 = 0; i2 < floor.num_rooms; i2++) {
            Room &room = floor.rooms_p[i2];

            for (int i3 = 0; i3 < room.num_adj_rooms; i3++) {
                room.door_info[i3].door_p = NULL;
            }
        }
    }

    for (int i = 0; i < current_scene_p->num_floors; i++) {
        Floor &floor = current_scene_p->floors_p[i];

        for (int i2 = 0; i2 < floor.num_rooms; i2++) {
            Room &room = floor.rooms_p[i2];
            List<GeometryObject *>::Element *door_node_p = door_list.Head();

            while (!door_list.IsEnd(door_node_p)) {
                GeometryObject *door_p = door_node_p->Item;
                Vec3 door_point = door_p->m_centre;
                int i3;

                door_point.y -= 42.0f;                    // from its middle to the floor

                for (i3 = 0; i3 < room.num_adj_rooms; i3++) {
                    Vec3 adj_door_point = room.door_info[i3].door_vert;

                    if (door_point.distance(adj_door_point) < door_dist_check) {
                        if (room.door_info[i3].door_p) {
                            room.door_info[room.num_adj_rooms] = room.door_info[i3];
                            room.door_info[room.num_adj_rooms++].door_p = door_p;
                        } else {
                            room.door_info[i3].door_p = door_p;
                        }
                        break;
                    }
                }

                door_node_p = door_node_p->Next;
            }
        }
    }
}

/*
================
debug_draw_doors

Shows the programmers the doors of the current floor: a circle at the door, one at the opening that it belongs to, and a line between them. Two lines
flash above a locked door.
================
*/
void debug_draw_doors()
{
    static int flash = 0;
    int i;

    if (!current_scene_p) {
        return;
    }

    flash++;

    i = current_floor;
    {
        Floor &floor = current_scene_p->floors_p[i];

        for (int i2 = 0; i2 < floor.num_rooms; i2++) {
            Room &room = floor.rooms_p[i2];

            for (int i3 = 0; i3 < room.num_adj_rooms; i3++) {
                GeometryObject *door_p = room.door_info[i3].door_p;

                if (door_p) {
                    Vec4 adj_door_point = room.door_info[i3].door_vert;
                    draw_world_space_circle(adj_door_point, 20.0f, X, NULL);

                    Vec4 door_point = door_p->m_centre;
                    draw_world_space_circle(door_point, 20.0f, X, NULL);

                    draw_world_space_line(adj_door_point, door_point, DBG_WHITE, DBG_WHITE);

                    if ((flash & 0x10) && (door_p->m_flags & GEOM_LOCKED)) {
                        door_point.y += 100.0f;

                        Vec4 door_point2 = door_point;
                        door_point2.y += 30.0f;
                        draw_world_space_line(door_point, door_point2, DBG_WHITE, DBG_WHITE);

                        door_point2 = door_point;
                        door_point2.x += 20.0f;
                        draw_world_space_line(door_point, door_point2, DBG_WHITE, DBG_WHITE);
                    }
                }
            }
        }
    }
}
