// MiniFindpath.cpp -- finds the shortest way for a ghost, from room to room through the doors (A*)

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "List.h"
#include "MiniFindpath.h"

/*
================
MiniFindpath::search

Returns 1 when there is a way. m_positions has it then, from the start to the last door, with m_offset added to each point, and m_distance its length
================
*/
lbool MiniFindpath::search(Vec3 &source_pos, Vec3 &dest_pos, int source_floor, int source_room, int dest_floor, int dest_room)
{
    m_source_floor = source_floor;
    m_source_room = source_room;
    m_source_pos = source_pos;

    m_dest_floor = dest_floor;
    m_dest_room = dest_room;
    m_dest_pos = dest_pos;

    m_num_positions = 0;

    m_num_nodes_used = 0;
    memset(m_node_pool, 0, sizeof(m_node_pool));

    open_list.Reset();
    closed_list.Reset();

    add_node(source_floor, source_room, source_pos, 0.0f, NULL);

    while (!open_list.IsEnd(open_list.Head())) {
        // The one with the lowest cost
        a_node_s *node = open_list.RemoveHead();

        closed_list.AddToTail(node);

        if (dest_floor == node->floor && dest_room == node->room) {
            m_distance = node->cost_g;

            a_node_s *base_node = node;
            int count = 0;

            while (node) {
                node = node->parent_p;
                count++;
            }

            // The parents lead back to the start, so the table is filled from its end
            node = base_node;
            if (count) {
                count--;
                while (node) {
                    m_positions[count - m_num_positions] = node;
                    node->entry_point += m_offset;

                    m_num_positions++;
                    node = node->parent_p;
                }
            }

            open_list.Reset();
            closed_list.Reset();
            return 1;
        }

        // The rooms behind each of its doors
        Room &this_room = current_scene_p->floors_p[node->floor].rooms_p[node->room];
        Vec3 &parent_entry = node->entry_point;

        for (int i = 0; i < this_room.num_adj_rooms; i++) {
            Vec3 &door_vert = (Vec3 &) this_room.door_info[i].door_vert;    // our name
            int cost = (int) (node->cost_g + door_vert.distance_xz(parent_entry));

            add_node(this_room.door_info[i].adj_rooms[0], this_room.door_info[i].adj_rooms[1], door_vert, cost, node);
        }
    }

    return 0;
}

/*
================
MiniFindpath::add_node

Puts a room into the open list, unless there is already a shorter way to it. entry_point is the door that the way enters it through, cost
the length of the way up to there
================
*/
void MiniFindpath::add_node(int floor, int room, Vec3 &entry_point, float cost, a_node_s *parent_p)
{
    a_node_s *found_node = NULL;
    a_node_s *node;
    a_list_node *node_p;
    a_list_node *next_p;

    node_p = closed_list.Head();
    while (!closed_list.IsEnd(node_p)) {
        node = node_p->Item;
        next_p = node_p->Next;

        if (floor == node->floor && room == node->room) {
            if (cost < node->cost_g) {
                node_p->Remove();
                found_node = node;
                break;
            } else {
                return;
            }
        }
        node_p = next_p;
    }

    if (!found_node) {
        node_p = open_list.Head();
        while (!open_list.IsEnd(node_p)) {
            node = node_p->Item;
            next_p = node_p->Next;

            if (floor == node->floor && room == node->room) {
                // BUG: g is always 0, it should be cost_g. A shorter way to a room that waits in the list is never taken
                if (cost < node->g) {
                    node_p->Remove();
                    found_node = node;
                    break;
                } else {
                    return;
                }
            }
            node_p = next_p;
        }
    }

    if (!found_node) {
        found_node = &m_node_pool[m_num_nodes_used++];
    }

    found_node->parent_p = parent_p;
    found_node->floor = floor;
    found_node->room = room;
    found_node->entry_point = entry_point;
    found_node->cost_g = cost;
    found_node->cost_h = entry_point.distance_xz(m_dest_pos);

    int cost_f = (int) (found_node->cost_g + found_node->cost_h);

    open_list.AddSorted(found_node, cost_f);
}

/*
================
MiniFindpath::maintain
================
*/
void MiniFindpath::maintain()
{
    if (dbg_show_findpath) {
        debug_draw();
    }
}

/*
================
MiniFindpath::debug_draw

Draws the way: green from the start and to the end, white between the doors
================
*/
void MiniFindpath::debug_draw()
{
    Vec4 last = get_position(0);

    draw_world_space_line(last, (Vec4 &) m_source_pos, DBG_GREEN, DBG_GREEN);

    for (int i = 1; i < get_num_positions(); i++) {
        Vec4 pos = get_position(i);

        pos.y += 24.0f;
        draw_world_space_line(last, pos, DBG_WHITE, DBG_WHITE);
        last = pos;
    }

    draw_world_space_line(last, (Vec4 &) m_dest_pos, DBG_GREEN, DBG_GREEN);
}
