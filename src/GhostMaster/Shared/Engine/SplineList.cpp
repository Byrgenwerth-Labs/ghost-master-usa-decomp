// SplineList.cpp -- paths of nodes with control points: places on them, their length, their nearest node

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "SplineList.h"
#include "Vector.h"

/*
================
SplineList::evaluate

A point on the Bezier curve between two nodes: u is 0 at the first and 1 at the second
================
*/
void SplineList::evaluate(SplineNode &spline, SplineNode &next_spline, float u, Vec4 &result)
{
    Vec4 temp;
    Vec4 temp_result(0.0f, 0.0f, 0.0f);

    temp = spline.m_pos * ((1.0f - u) * (1.0f - u) * (1.0f - u));
    temp_result += temp;
    temp = spline.m_next_cp * (3.0f * u * (1.0f - u) * (1.0f - u));
    temp_result += temp;
    temp = next_spline.m_prev_cp * (3.0f * u * u * (1.0f - u));
    temp_result += temp;
    temp = next_spline.m_pos * (u * u * u);
    temp_result += temp;

    result = temp_result;
    result.w = 1.0f;
}

/*
================
SplineList::get_pos

The place between node last_node_index and the next one, value being 0 at the first and 1 at the second, and the
direction of the path there if dir_p isn't NULL. Behind the last node a ring goes on to its first one, and another path
ends
================
*/
bool SplineList::get_pos(int last_node_index, float value, Vec4 &pos, Vec4 *dir_p)
{
    SplineNode *first_node_p;
    SplineNode *last_node_p;

    if (value < 0.0f) {
        value = 0.0f;
    }
    if (value > 1.0f) {
        value = 1.0f;
    }

    if (last_node_index >= m_num_nodes) {
        if (!(m_flags & 1)) {
            pos = m_nodes_p[m_num_nodes - 1].m_pos;

            if (dir_p) {
                // BUG: backwards, from the last node to the one before
                *dir_p = m_nodes_p[m_num_nodes - 2].m_pos - m_nodes_p[m_num_nodes - 1].m_pos;
                dir_p->normalize();
            }
            return true;
        }
        first_node_p = &m_nodes_p[m_num_nodes - 1];
        last_node_p = &m_nodes_p[0];
    } else {
        first_node_p = &m_nodes_p[last_node_index];
        last_node_p = &m_nodes_p[last_node_index + 1];
    }

    evaluate(*first_node_p, *last_node_p, value, pos);

    if (dir_p) {
        Vec4 dir_pos;

        evaluate(*first_node_p, *last_node_p, value + 0.1, dir_pos);
        *dir_p = dir_pos - pos;
        dir_p->normalize();
    }
    return true;
}

/*
================
SplineList::render

Draws the path for the programmers: the nodes, their control points, and the curve in blue and white
================
*/
void SplineList::render()
{
    int i;
    int u_count;
    Vec4 pos;
    Vec4 next_pos;
    float u1;                                             // our name
    float u2;

    for (i = 0; i < m_num_nodes; i++) {
        SplineNode *node_p = &m_nodes_p[i];

        draw_world_space_sphere(node_p->m_pos, 5.0f, NULL);
        draw_world_space_sphere(node_p->m_prev_cp, 1.0f, NULL);
        draw_world_space_sphere(node_p->m_next_cp, 1.0f, NULL);
        draw_world_space_line(node_p->m_next_cp, node_p->m_prev_cp, 0x800000FF, 0x800000FF);
    }

    for (i = 0; i < m_num_nodes - 1; i++) {
        u_int colour;

        for (u_count = 0; u_count < 31; u_count++) {
            if (u_count & 1) {
                colour = DBG_BLUE;
            } else {
                colour = DBG_WHITE;
            }
            u1 = u_count / 32.0f;
            u2 = (u_count + 1) / 32.0f;
            get_pos(i, u1, pos, NULL);
            get_pos(i, u2, next_pos, NULL);
            draw_world_space_line(pos, next_pos, colour, colour);
        }
    }
}

/*
================
SplineList::get_indices_of_nodes_around_pos

Finds the node nearest to pos and, of its two neighbours, the one on whose side pos lies
================
*/
bool SplineList::get_indices_of_nodes_around_pos(const Vec4 &pos, int &first, int &next)
{
    int nearest_node;
    int next_node;

    nearest_node = get_nearest_node_to_pos(pos);

    if (nearest_node == 0) {
        next_node = 1;
    } else if (nearest_node == get_num_nodes() - 1) {
        next_node = nearest_node - 1;
    } else {
        next_node = nearest_node + 1;

        SplineNode *nearest_node_p = get_node(nearest_node);    // our name
        SplineNode *next_node_p = get_node(next_node);    // our name
        Vec4 pos_dir = pos - nearest_node_p->m_pos;
        Vec4 spline_dir = next_node_p->m_pos - nearest_node_p->m_pos;

        pos_dir.normalize();
        spline_dir.normalize();

        float dot = pos_dir.dot(spline_dir);              // our name

        if (dot < 0.0f) {
            next_node = nearest_node - 1;
        }
    }

    first = nearest_node;
    next = next_node;

    return true;
}

/*
================
SplineList::get_nearest_node_to_pos

The number of the node nearest to pos
================
*/
int SplineList::get_nearest_node_to_pos(const Vec4 &pos)
{
    int i;
    float min_distance = 100000000.0f;
    int nearest_index = 0;
    int num_nodes = get_num_nodes();

    for (i = 0; i < num_nodes; i++) {
        float distance = get_node(i)->m_pos.distance2(pos);    // our name

        if (distance < min_distance) {
            min_distance = distance;
            nearest_index = i;
        }
    }

    return nearest_index;
}

/*
================
SplineList::get_next_node_index_from_pos

The neighbour of node index on whose side pos lies
================
*/
int SplineList::get_next_node_index_from_pos(int &index, const Vec4 &pos)
{
    int nearest_node;
    int next_node;

    nearest_node = index;

    if (nearest_node == 0) {
        next_node = 1;
    } else if (nearest_node == get_num_nodes() - 1) {
        next_node = nearest_node - 1;
    } else {
        next_node = nearest_node + 1;

        SplineNode *nearest_node_p = get_node(nearest_node);    // our name
        SplineNode *next_node_p = get_node(next_node);    // our name
        Vec4 pos_dir = pos - nearest_node_p->m_pos;
        Vec4 spline_dir = next_node_p->m_pos - nearest_node_p->m_pos;

        pos_dir.normalize();
        spline_dir.normalize();

        float dot = pos_dir.dot(spline_dir);              // our name

        if (dot < 0.0f) {
            next_node = nearest_node - 1;
        }
    }

    return next_node;
}

/*
================
SplineList::get_position

The place at u_val, from 0 at the first node to 1 at the last. False if there is none
================
*/
bool SplineList::get_position(float u_val, Vec4 &pos)
{
    int i;

    if (u_val <= 0.0f) {
        pos = m_nodes_p[0].m_pos;
        return true;
    }

    if (u_val >= 1.0f) {
        pos = m_nodes_p[m_num_nodes - 1].m_pos;
        return true;
    }

    for (i = 0; i < m_num_nodes - 1; i++) {
        SplineNode *this_node_p = &m_nodes_p[i];          // our name
        SplineNode *next_node_p = this_node_p + 1;        // our name

        if (u_val >= this_node_p->m_u_val && u_val < next_node_p->m_u_val) {
            float u_diff = next_node_p->m_u_val - this_node_p->m_u_val;

            u_val = (u_diff - (next_node_p->m_u_val - u_val)) / u_diff;
            evaluate(*this_node_p, *next_node_p, u_val, pos);
            return true;
        }
    }

    return false;
}

/*
================
SplineList::get_next_node

A path that isn't a ring (flag 1) ends at its last node: there the last one is returned
================
*/
int SplineList::get_next_node(int current_node_index)
{
    if (current_node_index == m_num_nodes - 1) {
        if (m_flags & 1) {
            return 0;
        } else {
            return current_node_index;
        }
    }

    return current_node_index + 1;
}

/*
================
SplineList::get_prev_node

A path that isn't a ring (flag 1) begins at its first node: there the first one is returned
================
*/
int SplineList::get_prev_node(int current_node_index)
{
    if (current_node_index == 0) {
        if (m_flags & 1) {
            return m_num_nodes - 1;
        } else {
            return 0;
        }
    }

    return current_node_index - 1;
}

/*
================
SplineList::normalise_u_values

Gives each node its share of the way, from 0 to 1, measured along straight lines between the nodes
================
*/
lbool SplineList::normalise_u_values()
{
    float spline_length = get_total_linear_length();
    int num_nodes = m_num_nodes;
    SplineNode *this_node_p = &m_nodes_p[0];

    this_node_p->m_u_val = 0.0f;

    for (int i = 0; i < num_nodes - 1; i++) {
        SplineNode *this_node_p = &m_nodes_p[i];
        SplineNode *next_node_p = &m_nodes_p[i + 1];

        next_node_p->m_u_val = this_node_p->m_u_val + this_node_p->m_pos.distance(next_node_p->m_pos) / spline_length;
    }

    this_node_p = &m_nodes_p[num_nodes - 1];
    this_node_p->m_u_val = 1.0f;

    return 1;
}

/*
================
SplineList::normalise_u_values_accurate

The same measured along the curve. The length of the whole depends on the shares, so it is done three times over
================
*/
lbool SplineList::normalise_u_values_accurate()
{
    for (int j = 0; j < 3; j++) {
        float spline_length = get_total_linear_length_accurate(0.0001f);
        int num_nodes = m_num_nodes;
        SplineNode *this_node_p = &m_nodes_p[0];

        this_node_p->m_u_val = 0.0f;

        for (int i = 0; i < num_nodes - 1; i++) {
            SplineNode *this_node_p = &m_nodes_p[i];
            SplineNode *next_node_p = &m_nodes_p[i + 1];
            float u;
            float node_distance = 0.0f;
            Vec4 pos;
            Vec4 last_pos;

            get_pos(i, 0.0f, last_pos, NULL);
            u = 0.0001f;

            while (u < 1.0f) {
                get_pos(i, u, pos, NULL);
                node_distance += pos.distance(last_pos);
                last_pos = pos;
                u += 0.0001f;
            }

            next_node_p->m_u_val = this_node_p->m_u_val + node_distance / spline_length;
        }

        this_node_p = &m_nodes_p[num_nodes - 1];
        this_node_p->m_u_val = 1.0f;
    }

    return 1;
}

/*
================
SplineList::get_total_linear_length_accurate

The length of the curve, measured in steps of u_step
================
*/
float SplineList::get_total_linear_length_accurate(float u_step)
{
    float spline_length = 0.0f;
    Vec4 pos;
    Vec4 last_pos;
    float u;

    get_position(0.0f, last_pos);
    u = u_step;

    while (u < 1.0f) {
        get_position(u, pos);
        spline_length += pos.distance(last_pos);
        last_pos = pos;
        u += u_step;
    }

    return spline_length;
}

/*
================
SplineList::get_total_linear_length

The length of the straight lines from node to node
================
*/
float SplineList::get_total_linear_length()
{
    float length = 0.0f;

    for (int i = 0; i < m_num_nodes - 1; i++) {
        SplineNode *this_node_p = &m_nodes_p[i];
        SplineNode *next_node_p = &m_nodes_p[i + 1];

        length += this_node_p->m_pos.distance(next_node_p->m_pos);
    }

    return length;
}
