// SplineCamera.cpp -- a camera that moves along a path and looks at somebody

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "OrbitCam.h"
#include "BaseCamera.h"
#include "SplineList.h"
#include "LevelData.h"
#include "BaseWorld.h"
#include "Vector.h"
#include "game.h"
#include "entity.h"
#include "SceneGraph.h"
#include "List.h"
#include "SplineCamera.h"
#include "MiniFindpath.h"
#include "logging.h"

Runtimeinfo SplineCamera::m_classSplineCamera = { "SplineCamera", &Camera::m_classCamera };

/*
================
SplineCamera::get_runtime_info
================
*/
Runtimeinfo *SplineCamera::get_runtime_info() const
{
    return &m_classSplineCamera;
}

/*
================
SplineCamera::SplineCamera
================
*/
SplineCamera::SplineCamera()
{
    m_spline_list_p = NULL;
    m_spline_list_node_index = 0;
    m_entity_handle = 0;
    m_last_spline_target_p = NULL;
    m_last_camera_box_p = NULL;
    m_dolly = 0.0f;
    m_time = 0.0f;
}

/*
================
SplineCamera::~SplineCamera
================
*/
SplineCamera::~SplineCamera()
{
}

/*
================
SplineCamera::execute
================
*/
void SplineCamera::execute()
{
    update_position();
    update_direction();
    BaseCamera::execute();
}

/*
================
SplineCamera::set_spline_list

Only the index is kept: update_position looks for the path itself, so list_p goes unused
================
*/
void SplineCamera::set_spline_list(SplineList *list_p, int index)
{
    m_spline_list_node_index = index;
}

/*
================
SplineCamera::set_target_entity
================
*/
void SplineCamera::set_target_entity(obj_handle entity_handle)
{
    m_entity_handle = entity_handle;
    update_direction();
}

/*
================
SplineCamera::update_direction

Turns the camera to somebody and returns how far away they are, 1 if there is nobody to look at
================
*/
float SplineCamera::update_direction()
{
    float length = 1.0f;

    if (m_entity_handle) {
        Vec3 dir = ((Entity *) object_mgr.get_object_ptr(m_entity_handle))->get_pos();

        dir.y -= get_collision_radius();
        dir -= get_pos();
        length = dir.normalize();
        set_dir(dir);
    }

    return length;
}

static float end_time_offset = 0.01f;
static float cam_speed = 0.001f;
static float step_forward = 50.0f;

/*
================
SplineCamera::update_position

Follows somebody: every place that can be watched has a path for the camera and a second one, called TARGET, that
the watched one moves along. The camera goes as far along its own path as they are along theirs. L2 brings it nearer.
With nobody to watch it flies along a path of its own
================
*/
void SplineCamera::update_position()
{
    Vec3 ent_pos;
    char cam_name[256];
    char *cn_p;

    if (m_entity_handle) {
        SplineList *spline_p;
        SplineList *spline_target_p;

        get_entity_pos();
        ent_pos = m_entity_pos;

        // The two paths, then the place on them
        {
            char *sector_name_p;
            int nearest_node;
            int prev_node;
            int next_node;
            SplineNode *nearest_node_p;
            SplineNode *next_nearest_node_p;

            sector_name_p = get_sector_name_containing_entity(m_entity_handle);

            if (!m_last_camera_box_p) {
                m_last_camera_box_p = game.get_world().get_level().get_camera_bounding_box(sector_name_p, ent_pos);
            } else {
                if (!game.get_world().get_level().check_point_inside_bounding_box(ent_pos, *m_last_camera_box_p)) {
                    NamedNAABBox *camera_box_p = game.get_world().get_level().get_camera_bounding_box(sector_name_p, ent_pos);

                    if (camera_box_p) {
                        m_last_camera_box_p = camera_box_p;
                    }
                }
            }

            if (m_last_camera_box_p) {
                // The box's name with SPL_ for its first four letters is the camera's path, and with TARGET behind it the other
                strcpy(cam_name, m_last_camera_box_p->m_name);
                strupr(cam_name);

                cam_name[0] = 'S';
                cam_name[1] = 'P';
                cam_name[2] = 'L';
                cam_name[3] = '_';
                cam_name[12] = '\0';

                spline_p = game.get_world().get_level().get_sector_spline_list(sector_name_p, cam_name);

                if (!spline_p) {
                    SHUT_DOWN_WITH(281, "No Camera Spline for box %s\n", m_last_camera_box_p->m_name);
                }

                cam_name[4] = 'T';
                cam_name[5] = 'A';
                cam_name[6] = 'R';
                cam_name[7] = 'G';
                cam_name[8] = 'E';
                cam_name[9] = 'T';

                spline_target_p = game.get_world().get_level().get_sector_spline_list(sector_name_p, cam_name);

                if (!spline_target_p) {
                    SHUT_DOWN_WITH(295, "No Target Spline for box %s, camera %s\n", m_last_camera_box_p->m_name, spline_p->m_name);
                }
            } else {
                spline_target_p = game.get_world().get_level().get_nearest_sector_spline_list(sector_name_p, ent_pos, "SPL_TARGET",
                    m_spline_list_p);

                if (spline_target_p) {
                    strcpy(cam_name, spline_target_p->m_name);
                    strupr(cam_name);

                    // TARGET becomes CAMERA
                    cn_p = strstr(cam_name, "TARGET");
                    *cn_p++ = 'C';
                    *cn_p++ = 'A';
                    *cn_p++ = 'M';
                    *cn_p++ = 'E';
                    *cn_p++ = 'R';
                    *cn_p = 'A';

                    spline_p = game.get_world().get_level().get_sector_spline_list(sector_name_p, cam_name);
                } else {
                    SHUT_DOWN("No Target Splines in this sector\n", 321);
                }
            }

            m_spline_list_p = spline_target_p;

            // The watched one is between two nodes of the target path: which two?
            nearest_node = spline_target_p->get_nearest_node_to_pos(m_entity_pos);
            nearest_node_p = spline_target_p->get_node(nearest_node);
            ent_pos.y = nearest_node_p->m_pos.y;

            next_node = spline_target_p->get_next_node(nearest_node);
            prev_node = spline_target_p->get_prev_node(nearest_node);

            if (next_node != nearest_node && prev_node != nearest_node) {
                Vec4 vec_to_ent;
                Vec4 vec_to_ent2;
                Vec3 next_pos;
                Vec3 prev_pos;
                Vec4 node_plane;

                SplineNode *next_node_p = spline_target_p->get_node(next_node);    // our name
                SplineNode *prev_node_p = spline_target_p->get_node(prev_node);    // our name

                next_pos = next_node_p->m_pos;
                next_pos.y = nearest_node_p->m_pos.y;
                prev_pos = prev_node_p->m_pos;
                prev_pos.y = nearest_node_p->m_pos.y;

                // A plane through the nearest node halves the angle between its two neighbours
                vec_to_ent = next_pos - nearest_node_p->m_pos;
                vec_to_ent.normalize3();
                vec_to_ent2 = prev_pos - nearest_node_p->m_pos;
                vec_to_ent2.normalize3();
                vec_to_ent += vec_to_ent2;
                vec_to_ent.normalize3();

                {
                    Vec4 p1;
                    Vec4 p2;

                    p1 = nearest_node_p->m_pos + vec_to_ent * 50.0f;
                    p1.w = 0.0f;
                    p2 = p1;
                    p2.y += 1.0f;
                    node_plane.make_plane(nearest_node_p->m_pos, p1, p2);
                }

                if (node_plane.planetest(ent_pos)) {
                    if (node_plane.planetest(next_pos)) {
                        next_nearest_node_p = spline_target_p->get_node(next_node);
                    } else {
                        next_nearest_node_p = spline_target_p->get_node(prev_node);
                    }
                } else {
                    if (node_plane.planetest(next_pos)) {
                        next_nearest_node_p = spline_target_p->get_node(prev_node);
                    } else {
                        next_nearest_node_p = spline_target_p->get_node(next_node);
                    }
                }
            } else {
                if (next_node == nearest_node) {
                    next_nearest_node_p = spline_target_p->get_node(prev_node);
                } else {
                    next_nearest_node_p = spline_target_p->get_node(next_node);
                }
            }

            float u;                                      // our name

            // How far along the target path are they?
            {
                Vec3 intersection;
                float dist_to_next;

                if (!nearest_node_p->m_pos.nearlyEquals(next_nearest_node_p->m_pos, 0.001f)) {
                    bob_sphere_to_line(ent_pos, (ent_pos - next_nearest_node_p->m_pos).length(), nearest_node_p->m_pos,
                        next_nearest_node_p->m_pos, intersection);
                } else {
                    intersection = nearest_node_p->m_pos;
                }

                float node_dist = (nearest_node_p->m_pos - next_nearest_node_p->m_pos).length();    // our name
                float dist = (nearest_node_p->m_pos - intersection).length();    // our name

                dist_to_next = dist / node_dist;
                u = nearest_node_p->m_u_val + dist_to_next * (next_nearest_node_p->m_u_val - nearest_node_p->m_u_val);
            }

            // The camera goes as far along its own path
            {
                Vec4 new_pos;
                float length;
                Vec4 dir;

                spline_p->get_position(u, new_pos);
                length = update_direction();
                dir = get_dir();

                if (input_mgr.button_down(m_input_handle, BUTTON_L2)) {
                    m_dolly += 0.01f;

                    if (m_dolly > 0.8f) {
                        m_dolly = 0.0f;
                    }
                } else {
                    if (m_dolly > 0.01f) {
                        m_dolly -= 0.001f;
                    }
                }

                new_pos += dir * (m_dolly * length);

                if (m_last_spline_target_p == spline_target_p) {
                    Vec3 velocity;

                    velocity = new_pos - get_pos();
                    move_by(velocity);
                } else {
                    if (m_last_spline_target_p) {
                        set_joy_reset(500.0f);
                    }
                    teleport(new_pos);
                    m_last_spline_target_p = spline_target_p;
                }
            }
        }
    } else {
        Vec4 new_pos;
        Vec4 end_pos;
        Vec4 dir;
        float end_time;
        SplineList *spline_p;

        spline_p = game.get_world().get_level().get_sector_spline_list("SEC_1_10_L", "SPL_11O_PATH");

        m_time += cam_speed;

        if (m_time > 0.999f) {
            m_time = 0.0f;
        }

        end_time = m_time + end_time_offset;

        if (end_time > 1.0f) {
            end_time = 1.0f;
        }

        spline_p->get_position(m_time, new_pos);
        spline_p->get_position(end_time, end_pos);
        dir = end_pos - new_pos;
        dir.normalize();
        dir.w = 1.0f;

        end_pos = new_pos + dir * step_forward;
        end_pos.y = 0.75f;
        dir = end_pos - new_pos;
        dir.normalize();
        dir.w = 1.0f;

        teleport(new_pos);
        set_dir(dir);
    }
}

/*
================
SplineCamera::get_nearest_node_to_entity
================
*/
int SplineCamera::get_nearest_node_to_entity()
{
    if (!m_entity_handle) {
        return 0;
    }

    get_entity_pos();
    return m_spline_list_p->get_nearest_node_to_pos(m_entity_pos);
}

/*
================
SplineCamera::get_entity_pos

Notes where the watched one is
================
*/
void SplineCamera::get_entity_pos()
{
    m_entity_pos = ((Entity *) object_mgr.get_object_ptr(m_entity_handle))->get_pos();
    m_entity_pos.w = 1.0f;
}

/*
================
SplineCamera::get_sector_name_containing_entity
================
*/
char *SplineCamera::get_sector_name_containing_entity(int entity_handle)
{
    return ((Entity *) object_mgr.get_object_ptr(entity_handle))->get_tracker().get_current_sector()->get_name();
}
