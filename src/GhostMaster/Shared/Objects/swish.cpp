// swish.cpp -- the trail that a weapon leaves in the air. The code that drew it is gone

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "swish.h"
#include "Vector.h"
#include "List.h"
#include "objectmgr.h"
#include "Actor.h"
#include "MiniFindpath.h"

bool swish_toggle = false;

/*
================
con_toggle_swish
================
*/
void con_toggle_swish()
{
    swish_toggle = true;
}

/*
================
render_swishes
================
*/
void render_swishes()
{
    Object *obj_p = object_mgr.get_first_object_of_class(&Actor::m_classActor);

    while (obj_p) {
        ((Actor *) obj_p)->m_swish.render();
        obj_p = object_mgr.get_next_object_of_class(obj_p, &Actor::m_classActor);
    }
}

/*
================
SwordSwish::SwordSwish
================
*/
SwordSwish::SwordSwish(int tex_id)
{
    char filename[256];                                   // never used; the debug info lists it

    m_enabled = false;
    m_num_active_nodes = 0;
    m_verts_p = new Vec3[2048];
    m_texcoords_p = new Vec2[2048];
    m_texid = tex_id;
}

/*
================
SwordSwish::~SwordSwish
================
*/
SwordSwish::~SwordSwish()
{
    if (m_verts_p) {
        delete [] m_verts_p;
    }
    if (m_texcoords_p) {
        delete [] m_texcoords_p;
    }
}

/*
================
SwordSwish::add_node

A new place of the hand and of the sword's point, in front of the others. The curve goes smoothly through them.
Nodes that are older than m_duration are dropped. Nothing advances the time, it is 1.0 here and for each node
================
*/
void SwordSwish::add_node(const Vec3 &hand, const Vec3 &sword)
{
    float earliest = 1.0f - m_duration;
    int i;

    if (swish_toggle) {
        if (m_enabled) {
            disable();
        } else {
            enable();
        }
        swish_toggle = false;
    }

    for (i = 0; i < m_num_active_nodes; i++) {
        if (m_nodes[i].m_time < earliest) {
            m_num_active_nodes = i + 1;
        }
    }
    if (!m_enabled) {
        return;
    }
    if (m_num_active_nodes > 0) {
        if (1.0f - m_nodes[0].m_time < m_duration / 64.0f) {
            return;
        }
    }

    for (i = m_num_active_nodes - 1; i > 0; i--) {
        m_nodes[i] = m_nodes[i - 1];
    }
    m_num_active_nodes++;
    if (m_num_active_nodes > 64) {
        m_num_active_nodes = 64;
    }

    m_nodes[0].m_time = 1.0f;
    m_nodes[0].m_hand.m_pos = hand;
    m_nodes[0].m_sword.m_pos = sword;

    if (m_num_active_nodes > 1) {
        Vec3 sword_dir;

        if (m_num_active_nodes > 2) {
            sword_dir = (m_nodes[0].m_sword.m_pos - m_nodes[2].m_sword.m_pos).unit();
        } else {
            sword_dir = (m_nodes[0].m_sword.m_pos - m_nodes[1].m_sword.m_pos).unit();
        }

        const float sword_prev = m_nodes[2].m_sword.m_pos.distance(m_nodes[1].m_sword.m_pos);    // our name
        const float sword_next = m_nodes[0].m_sword.m_pos.distance(m_nodes[1].m_sword.m_pos);    // our name

        m_nodes[1].m_sword.m_prev_cp = m_nodes[1].m_sword.m_pos - sword_dir * (sword_prev / 3.0f);
        m_nodes[1].m_sword.m_next_cp = m_nodes[1].m_sword.m_pos + sword_dir * (sword_next / 3.0f);

        Vec3 hand_dir;

        if (m_num_active_nodes > 2) {
            hand_dir = (m_nodes[0].m_hand.m_pos - m_nodes[2].m_hand.m_pos).unit();
        } else {
            hand_dir = (m_nodes[0].m_hand.m_pos - m_nodes[1].m_hand.m_pos).unit();
        }

        const float hand_prev = m_nodes[2].m_hand.m_pos.distance(m_nodes[1].m_hand.m_pos);    // our name
        const float hand_next = m_nodes[0].m_hand.m_pos.distance(m_nodes[1].m_hand.m_pos);    // our name

        m_nodes[1].m_hand.m_prev_cp = m_nodes[1].m_hand.m_pos - hand_dir * (hand_prev / 3.0f);
        m_nodes[1].m_hand.m_next_cp = m_nodes[1].m_hand.m_pos + hand_dir * (hand_next / 3.0f);
    }
    if (m_num_active_nodes > 0) {
        m_nodes[0].m_sword.m_prev_cp = m_nodes[0].m_sword.m_pos + (m_nodes[1].m_sword.m_pos - m_nodes[0].m_sword.m_pos) / 3.0f;
        m_nodes[0].m_hand.m_prev_cp = m_nodes[0].m_hand.m_pos + (m_nodes[1].m_hand.m_pos - m_nodes[0].m_hand.m_pos) / 3.0f;
    }
}

/*
================
SwordSwish::render

Works out the corners of the trail: a smooth curve through the nodes, in more pieces where the sword turns more.
Nothing draws them any more
================
*/
void SwordSwish::render()
{
    if (m_num_active_nodes < 2) {
        return;
    }

    float basetime = m_nodes[0].m_time;
    float blend[16][6];
    int dest;

    for (int b = 0; b < 16; b++) {
        const float t = b / 16.0f;                        // our name
        const float t1 = 1.0f - t;                        // our name

        blend[b][0] = t1 * t1 * t1;
        blend[b][1] = 3.0f * t * t1 * t1;
        blend[b][2] = 3.0f * t * t * t1;
        blend[b][3] = t * t * t;
        blend[b][4] = t;
        blend[b][5] = t1;
    }

    dest = 0;
    for (int i = 0; i < m_num_active_nodes - 2; i++) {
        SwordSwishNode &prev_swish = m_nodes[i + 1];
        SwordSwishNode &curr_swish = m_nodes[i];
        const float prev_age = (basetime - prev_swish.m_time) / m_duration;    // our name
        const float curr_age = (basetime - curr_swish.m_time) / m_duration;    // our name
        const float dot = curr_swish.get_dir().dot(prev_swish.get_dir());    // our name
        int subdiv = 1;

        if (dot < 0.98) {
            subdiv = 2;
        }
        if (dot < 0.95) {
            subdiv = 4;
        }
        if (dot < 0.85) {
            subdiv = 8;
        }
        if (dot < 0.7) {
            subdiv = 16;
        }

        for (int step = 0; step < 16; step += 16 / subdiv) {
            m_verts_p[dest] = blend[step][0] * curr_swish.m_hand.m_pos + blend[step][1] * curr_swish.m_hand.m_prev_cp +
                    blend[step][2] * prev_swish.m_hand.m_next_cp + blend[step][3] * prev_swish.m_hand.m_pos;
            m_texcoords_p[dest] = blend[step][4] * Vec2(prev_age, 1.0f) +
                    blend[step][5] * Vec2(curr_age, 1.0f);
            dest++;

            m_verts_p[dest] = blend[step][0] * curr_swish.m_sword.m_pos + blend[step][1] * curr_swish.m_sword.m_prev_cp +
                    blend[step][2] * prev_swish.m_sword.m_next_cp + blend[step][3] * prev_swish.m_sword.m_pos;
            m_texcoords_p[dest] = blend[step][4] * Vec2(prev_age, 0.0f) +
                    blend[step][5] * Vec2(curr_age, 0.0f);
            dest++;
        }
    }

    m_verts_p[dest] = m_nodes[m_num_active_nodes - 2].m_hand.m_pos;
    m_texcoords_p[dest] = Vec2(1.0f, 1.0f);
    dest++;
    m_verts_p[dest] = m_nodes[m_num_active_nodes - 2].m_sword.m_pos;
    m_texcoords_p[dest] = Vec2(1.0f, 0.0f);
}
