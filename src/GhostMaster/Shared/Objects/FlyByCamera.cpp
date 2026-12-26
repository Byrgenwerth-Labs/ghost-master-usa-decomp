// FlyByCamera.cpp -- a camera that flies along a path and turns to points of interest on its way

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "OrbitCam.h"
#include "objectmgr.h"
#include "BaseWorld.h"
#include "game.h"
#include "Target.h"
#include "SplineList.h"
#include "Vector.h"
#include "AppTimer.h"
#include "List.h"
#include "MiniFindpath.h"
#include "CheatMgr.h"
#include "FlyByCamera.h"
#include "logging.h"

Runtimeinfo FlyByCamera::m_classFlyByCamera = { "FlyByCamera", &Camera::m_classCamera };

/*
================
FlyByCamera::get_runtime_info
================
*/
Runtimeinfo *FlyByCamera::get_runtime_info() const
{
    return &m_classFlyByCamera;
}

/*
================
FlyByCamera::FlyByCamera
================
*/
FlyByCamera::FlyByCamera()
{
    m_spline_list_p = NULL;
    m_spline_list_node_index = 0;

    m_time = 0.0f;
    m_poi_focus_p = NULL;

    m_swinging_back = 0;

    m_dir_blend = 1.0f;
    m_dir_blend_delta = 0.0f;
    m_timer1 = 0.0f;
}

/*
================
FlyByCamera::~FlyByCamera

Gives back the list of the points of interest, which set_input_data made
================
*/
FlyByCamera::~FlyByCamera()
{
    if (m_input_data_p && m_input_data_p->points_of_interest_p) {
        dbg_free(m_input_data_p->points_of_interest_p);
        m_input_data_p->num_poi = 0;
        m_input_data_p->points_of_interest_p = NULL;
    }
}

/*
================
FlyByCamera::execute

Moves on along the path. At its end the player's own camera takes over from there, and this one goes
================
*/
void FlyByCamera::execute()
{
    if (!update_position()) {
        Vec3 pos = get_pos();

        init_sim_camera(pos);
        object_mgr.remove_object(this, __FILE__, 155, 0);
        return;
    }

    BaseCamera::execute();
}

/*
================
poi_sort_fp

For qsort: the points of interest on an actor (type 1) come before those at a place (type 2)
================
*/
int poi_sort_fp(const flyby_poi_s *node1_p, const flyby_poi_s *node2_p)
{
    if (node1_p->type > node2_p->type) {
        return 1;
    }
    return -1;
}

/*
================
FlyByCamera::set_input_data

Starts a flight: takes the path and finds its points of interest among the locators of the level. Such a locator has
all that is to be known in its name: a P, the number of the flight, S and the speed, R and the radius, and perhaps
behind a _ the actor to look at
================
*/
void FlyByCamera::set_input_data(flyby_cam_data_s *data_p)
{
    int poi_id;
    int num_poi;
    char *name_p;
    Locator *locator_p;
    flyby_poi_s *poi_p;

    m_input_data_p = data_p;

    set_spline_list(game.get_world().get_level().get_spline_list(data_p->object_name_p), 0);

    if (data_p->looped) {
        m_spline_list_p->m_flags |= 1;
    } else {
        m_spline_list_p->m_flags &= ~1;
    }
    m_input_data_p->num_poi = 0;
    m_input_data_p->points_of_interest_p = NULL;

    poi_id = m_input_data_p->points_of_interest_id;

    if (poi_id < 0) {
        return;
    }

    num_poi = 0;
    locator_p = game.get_world().find_first_player_start();

    while (locator_p) {
        name_p = locator_p->m_name;
        strupr(name_p);

        if (name_p[6] == 'P') {
            int id = name_p[7] - '0';

            if (poi_id == id) {
                num_poi++;
            }
        }
        locator_p = game.get_world().find_next_player_start();
    }

    m_input_data_p->num_poi = num_poi;
    m_input_data_p->points_of_interest_p = (flyby_poi_s *) dbg_malloc(0, num_poi * sizeof(flyby_poi_s), 237, __FILE__, NULL);
    memset(m_input_data_p->points_of_interest_p, 0, num_poi * sizeof(flyby_poi_s));

    locator_p = game.get_world().find_first_player_start();

    poi_p = m_input_data_p->points_of_interest_p;

    while (locator_p) {
        name_p = locator_p->m_name;

        if (name_p[6] == 'P') {
            int id = name_p[7] - '0';

            if (poi_id == id) {
                if (name_p[9] != 'S' || name_p[14] != 'R') {
                    char error[256];

                    sprintf(error, "Point Of Interest '%s' Does Not Have 'R' (Radius) or 'S' (Speed) In Name", name_p);
                    SHUT_DOWN(error, 257);
                }

                char temp[32];

                temp[0] = name_p[10];
                temp[1] = name_p[11];
                temp[2] = name_p[12];
                temp[3] = ' ';
                temp[4] = name_p[15];
                temp[5] = name_p[16];
                temp[6] = name_p[17];
                temp[7] = '\0';

                if (sscanf(temp, "%f%f", &poi_p->new_speed, &poi_p->radius) != 2) {
                    char error[256];

                    sprintf(error, "Error Parsing Speed or Radius For Point Of Interest '%s'", name_p);
                    SHUT_DOWN(error, 276);
                }
                poi_p->new_speed *= 0.0001f;

                if (name_p[18] == '_') {
                    char *actor_name_p = &name_p[19];
                    Actor *actor_p = NULL;

                    for (int i = 0; i < num_humans; i++) {
                        actor_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);

                        if (actor_p) {
                            if (strcasecmp(actor_name_p, humans[i].name) == 0) {
                                break;
                            }
                            actor_p = NULL;
                        }
                    }

                    if (!actor_p) {
                        for (int i = 0; i < num_ghosts; i++) {
                            actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[i].npc_handle);

                            if (actor_p) {
                                if (strcasecmp(actor_name_p, ghosts[i].name) == 0) {
                                    break;
                                }
                                actor_p = NULL;
                            }
                        }
                    }

                    if (actor_p) {
                        poi_p->type = 1;
                        poi_p->target.set(actor_p, actor_p->find_limb("MDL-jnt-HEADBONE"), poi_p->radius);
                    } else {
                        printf("Locator Error: Didn't Find Actor '%s' In Human Or Ghost Lists!\n", actor_name_p);
                        poi_p->type = 2;
                        poi_p->target.set(locator_p->m_position, poi_p->radius);
                    }
                } else {
                    poi_p->type = 2;
                    poi_p->target.set(locator_p->m_position, poi_p->radius);
                }

                printf("Found POI '%s'\n", locator_p->m_name);
                poi_p++;
            }
        }
        locator_p = game.get_world().find_next_player_start();
    }

    qsort(m_input_data_p->points_of_interest_p, num_poi, sizeof(flyby_poi_s),
        (int (*)(const void *, const void *)) poi_sort_fp);
}

/*
================
FlyByCamera::set_spline_list

Puts the camera on a path
================
*/
void FlyByCamera::set_spline_list(SplineList *list_p, int index)
{
    m_spline_list_p = list_p;
    m_spline_list_node_index = index;
    update_position();
    m_spline_list_p->normalise_u_values_accurate();
}

/*
================
FlyByCamera::find_nearest_poi

The first point of interest that the camera has come near enough to. NULL if there is none
================
*/
flyby_poi_s *FlyByCamera::find_nearest_poi()
{
    flyby_poi_s *poi_p;

    if (!m_input_data_p) {
        return NULL;
    }

    poi_p = m_input_data_p->points_of_interest_p;

    for (int i = 0; i < m_input_data_p->num_poi; i++) {
        Vec3 pos = get_pos();
        float dist = pos.distance(poi_p->target.get_pos());    // our name

        if (dist <= poi_p->target.get_radius() + m_input_data_p->radius) {
            return poi_p;
        }
        poi_p++;
    }

    return NULL;
}

static float end_time_offset = 0.01f;
static float step_forward = 500.0f;
float cam_door_open_rad = 90.0f;
Vec3 cam_door_open_offset(0.0f, -50.0f, 0.0f);
float in_steps = 100.0f;
float out_steps = 100.0f;
float speed_scale = 1.0f;
float look_time = 20.0f;

/*
================
FlyByCamera::update_position

Moves the camera along its path and turns it: ahead along the path, or to a point of interest once it is near, and
with a smooth change between the two. False at the end of the path
================
*/
lbool FlyByCamera::update_position()
{
    Vec4 new_pos;
    Vec4 end_pos;
    Vec4 spline_dir;
    float end_time;
    float frames = app_timer.get_frames_passed() * speed_scale;

    if (!m_spline_list_p || !m_input_data_p) {
        return 0;
    }

    Vec3 pos = get_pos();                                 // never used

    m_time += m_input_data_p->speed * 0.0001f * frames;

    if (!(m_spline_list_p->m_flags & 1)) {
        if (m_time > 0.999f) {
            m_time = 0.0f;
        }
    } else {
        if (m_time > 1.0f) {
            m_time -= 1.0f;
        }
    }

    end_time = m_time + end_time_offset;

    if (!(m_spline_list_p->m_flags & 1)) {
        if (end_time > 1.0f) {
            return 0;
        }
    } else {
        if (end_time > 1.0f) {
            end_time -= 1.0f;
        }
    }

    m_spline_list_p->get_position(m_time, new_pos);
    teleport(new_pos);

    m_spline_list_p->get_position(end_time, end_pos);
    spline_dir = end_pos - new_pos;
    spline_dir.normalize();
    spline_dir.w = 1.0f;

    end_pos = new_pos + spline_dir * step_forward;
    end_pos.y = 0.75f;
    spline_dir = end_pos - new_pos;
    spline_dir.normalize();
    spline_dir.w = 1.0f;

    Vec4 poi_dir;

    if (m_poi_focus_p) {
        poi_dir = m_poi_focus_p->target.get_pos() - get_pos();
        poi_dir.normalize();
        m_dest_dir = poi_dir;
    }

    if (m_swinging_back) {
        if (m_input_data_p->num_poi != 1 && m_dir_blend == 0.0f) {
            m_timer1 -= frames;

            if (m_timer1 <= 0.0f) {
                m_timer1 = 0.0f;
                m_dir_blend_delta = 1.0f / out_steps;
            }
        }

        if (m_dir_blend == 1.0f && find_nearest_poi() != m_poi_focus_p) {
            m_poi_focus_p = NULL;
            m_swinging_back = 0;
        }
    } else {
        if (!m_poi_focus_p) {
            m_poi_focus_p = find_nearest_poi();
        }

        if (m_poi_focus_p) {
            Vec4 poi_dir = m_poi_focus_p->target.get_pos() - get_pos();

            poi_dir.normalize();

            Vec3 temp1 = spline_dir;                        // both are worked out and then not used
            Vec3 temp2 = poi_dir;

            temp1.y = temp2.y = 0.0f;
            temp1.normalize();
            temp2.normalize();

            m_dir_blend_delta = -(1.0f / in_steps);
            m_swinging_back = 0;

            if (m_dir_blend == 0.0f) {
                m_timer1 = look_time;
                m_dir_blend_delta = 0.0f;
                m_swinging_back = 1;
            }
        } else {
            m_dir_blend_delta = 0.0f;
            m_dir_blend = 1.0f;
        }
    }

    Vec4 delta = spline_dir * m_dir_blend + m_dest_dir * (1.0f - m_dir_blend);

    delta.normalize();
    set_dir(delta);

    if (m_dir_blend_delta != 0.0f) {
        m_dir_blend += m_dir_blend_delta * frames;

        if (m_dir_blend < 0.0f) {
            m_dir_blend = 0.0f;
        }
        if (m_dir_blend > 1.0f) {
            m_dir_blend = 1.0f;
        }
    }

    return 1;
}
