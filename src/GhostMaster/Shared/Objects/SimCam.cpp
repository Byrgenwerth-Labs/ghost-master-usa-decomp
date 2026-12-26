// SimCam.cpp -- the camera that the player moves over the level, and a plain one that only keeps its distance

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "geom3d.h"
#include "game.h"
#include "entity.h"
#include "OrbitCam.h"
#include "AppTimer.h"
#include "BaseCamera.h"
#include "Actor.h"
#include "SceneGraph.h"
#include "List.h"
#include "MiniFindpath.h"
#include "SimCam.h"
#include "logging.h"

// Which floors may the camera go to? One entry for each floor of the level
int floor_access_ghoulroom[8] = { 0, 1 };
int floor_access_masterclass[8] = { 0, 1 };
int floor_access_haunting101[8] = { 0, 1, 1 };
int floor_access_summoners_folly[8] = { 0, 1 };
int floor_access_frat_boyz[8] = { 0, 1, 1, 0, 1, 1, 1, 1 };
int floor_access_a_barracks_too_far[8] = { 0, 1 };
int floor_access_free_willy_and_billy[8] = { 1, 1 };
int floor_access_cuckoos_nest[8] = { 0, 1, 0, 0, 1, 1, 1, 1 };
int floor_access_CircumstantialEvidence[8] = { 0, 1 };
int floor_access_deadfellas[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int floor_access_calamityville_horror[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int floor_access_ghost_breakers[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int floor_access_on_the_bridge[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int floor_access_weird_sceance[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int floor_access_over_the_cuckoos_nest[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };

// What the camera looks at, its low and its high position, and the height of the ground. setup_camera sets all y from that height
cam_setup_s camera_setup_101 = { Vec3(0.0f, -30.0f, -200.0f), Vec3(0.0f, 60.0f, -300.0f), Vec3(0.0f, 700.0f, -600.0f), 10.0f };
cam_setup_s camera_setup_summoners = { Vec3(-600.0f, -30.0f, 260.0f), Vec3(-600.0f, 60.0f, 160.0f), Vec3(-600.0f, 700.0f, -140.0f), 20.0f };
cam_setup_s camera_setup_circumstantial = { Vec3(204.0f, 60.0f, 207.0f), Vec3(220.0f, 100.0f, 306.0f), Vec3(271.0f, 480.0f, 602.0f), 20.0f };
cam_setup_s camera_setup_police_station = { Vec3(-215.0f, -80.0f, -205.0f), Vec3(-375.0f, -40.0f, -195.0f), Vec3(-675.0f, 450.0f, -235.0f), 10.0f };
cam_setup_s camera_setup_ghoulroom = { Vec3(-750.0f, -30.0f, -200.0f), Vec3(-750.0f, 60.0f, -300.0f), Vec3(-750.0f, 700.0f, -600.0f), 50.0f };
cam_setup_s camera_setup_armybase = { Vec3(897.0f, -65.0f, -1425.0f), Vec3(971.0f, -25.0f, -1490.0f), Vec3(1195.0f, 370.0f, -1688.0f), 5.0f };
cam_setup_s camera_setup_calamityville = { Vec3(0.0f, -30.0f, -200.0f), Vec3(0.0f, 60.0f, -300.0f), Vec3(0.0f, 700.0f, -600.0f), 0.0f };
cam_setup_s camera_setup_cuckoos_nest = { Vec3(0.0f, -30.0f, -200.0f), Vec3(0.0f, 60.0f, -300.0f), Vec3(0.0f, 700.0f, -600.0f), 10.0f };
cam_setup_s camera_setup_frat_house = { Vec3(312.0f, 210.0f, -285.0f), Vec3(212.0f, 210.0f, -285.0f), Vec3(-112.0f, 700.0f, -285.0f), 20.0f };

int current_floor = 1;
int room_focus = -1;
fetter_s *fetter_focus_p = NULL;
int floor_access[8];

float tutorial_start_time = 0.0f;
int tutorial_controler_flags;
int tutorial_stage;
int new_stage;

// What the searches for a floor below have found
Vec4 intersect_intersections[128];
FpFace *intersect_faces[128];
int intersect_index;

float cursor_offset = 50.0f;
Vec3 floor_cam_intersect;
Vec4 dangle_pos;
Vec4 cursor_pos;

float aim_y;
float low_y;
float high_y;

Runtimeinfo SimCamera::m_classSimCamera = { "SimCamera", &Camera::m_classCamera };

/*
================
SimCamera::get_runtime_info
================
*/
Runtimeinfo *SimCamera::get_runtime_info() const
{
    return &m_classSimCamera;
}

Runtimeinfo BobCamera::m_classBobCamera = { "BobCamera", &Camera::m_classCamera };

/*
================
BobCamera::get_runtime_info
================
*/
Runtimeinfo *BobCamera::get_runtime_info() const
{
    return &m_classBobCamera;
}

/*
================
SimCamera::setup_camera

Puts the camera where this level wants it. Levels without a setup of their own have that of the first one
================
*/
void SimCamera::setup_camera()
{
    cam_setup_s cam_setup;

    switch (game.get_level_number()) {
    case LEVEL_GHOULROOM:
        cam_setup = camera_setup_ghoulroom;
        break;

    case LEVEL_FREE_WILLY_AND_BILLY:
    case LEVEL_GHOST_BREAKERS:
        cam_setup = camera_setup_police_station;
        break;

    case LEVEL_SUMMONERS_FOLLY:
    case LEVEL_WEIRD_SCEANCE:
        cam_setup = camera_setup_summoners;
        break;

    case LEVEL_FRAT_BOYZ:
        cam_setup = camera_setup_frat_house;
        break;

    case LEVEL_CIRCUMSTANTIAL_EVIDENCE:
        cam_setup = camera_setup_circumstantial;
        break;

    case LEVEL_A_BARRACKS_TOO_FAR:
        cam_setup = camera_setup_armybase;
        break;

    case LEVEL_CALAMITYVILLE_HORROR:
        cam_setup = camera_setup_calamityville;
        break;

    case LEVEL_CUCKOOS_NEST:
        cam_setup = camera_setup_cuckoos_nest;
        break;

    default:
        cam_setup = camera_setup_101;
        break;
    }

    cam_setup.aim_pos.y = cam_setup.low_y - 40.0f;
    cam_setup.low_pos.y = cam_setup.low_y + 50.0f;
    cam_setup.high_pos.y = cam_setup.low_y + 690.0f;

    m_aim_pos = cam_setup.aim_pos;
    m_low_pos = cam_setup.low_pos;
    m_high_pos = cam_setup.high_pos;

    aim_y = cam_setup.low_y - 55.0f;
    low_y = cam_setup.low_y;
    high_y = cam_setup.low_y + 390.0f;

    m_interp = 0.5f;
}

/*
================
SimCamera::update_floor_access

Which floors may the camera go to in this level? One entry for each floor
================
*/
void SimCamera::update_floor_access()
{
    switch (game.get_level_number()) {
    case LEVEL_GHOULROOM:
        memcpy(floor_access, floor_access_ghoulroom, sizeof(floor_access));
        break;

    case LEVEL_MASTERCLASS:
        memcpy(floor_access, floor_access_masterclass, sizeof(floor_access));
        break;

    case LEVEL_HAUNTING101:
        memcpy(floor_access, floor_access_haunting101, sizeof(floor_access));
        break;

    case LEVEL_SUMMONERS_FOLLY:
        memcpy(floor_access, floor_access_summoners_folly, sizeof(floor_access));
        break;

    case LEVEL_FRAT_BOYZ:
        memcpy(floor_access, floor_access_frat_boyz, sizeof(floor_access));
        break;

    case LEVEL_A_BARRACKS_TOO_FAR:
        memcpy(floor_access, floor_access_a_barracks_too_far, sizeof(floor_access));
        break;

    case LEVEL_FREE_WILLY_AND_BILLY:
        memcpy(floor_access, floor_access_free_willy_and_billy, sizeof(floor_access));
        break;

    case LEVEL_CUCKOOS_NEST:
        memcpy(floor_access, floor_access_cuckoos_nest, sizeof(floor_access));
        break;

    case LEVEL_CIRCUMSTANTIAL_EVIDENCE:
        memcpy(floor_access, floor_access_CircumstantialEvidence, sizeof(floor_access));
        break;

    case LEVEL_CALAMITYVILLE_HORROR:
        memcpy(floor_access, floor_access_calamityville_horror, sizeof(floor_access));
        break;

    case LEVEL_GHOST_BREAKERS:
        memcpy(floor_access, floor_access_ghost_breakers, sizeof(floor_access));
        break;

    case LEVEL_ON_THE_BRIDGE:
        memcpy(floor_access, floor_access_on_the_bridge, sizeof(floor_access));
        break;

    case LEVEL_WEIRD_SCEANCE:
        memcpy(floor_access, floor_access_weird_sceance, sizeof(floor_access));
        break;

    case LEVEL_OVER_THE_CUCKOOS_NEST:
        memcpy(floor_access, floor_access_over_the_cuckoos_nest, sizeof(floor_access));
        break;

    default:
        memcpy(floor_access, floor_access_haunting101, sizeof(floor_access));
        break;
    }
}

/*
================
SimCamera::SimCamera
================
*/
SimCamera::SimCamera()
{
    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);
    set_collision_radius(30.0f);

    setup_camera();

    m_current_floor_y = floor_y[current_floor];
    m_move_to = 0;

    update_floor_access();
}

/*
================
SimCamera::~SimCamera
================
*/
SimCamera::~SimCamera()
{
}

float cam_xz_move_rate = 0.15f;
float pullb = 40.0f;
lbool slow_spin = 0;
float spin_amount = 0.01f;
float dangle_y = 20.0f;

/*
================
SimCamera::execute

Lets the player move over the level: the right stick turns the camera and raises it, the left one moves it, L2 and R2
change the floor, and pressing a stick puts it back to its beginning. goto_ghost sends it to whoever is chosen in the panel.
Then it finds out where the cursor is, and whether the ghost that is being placed is inside a fetter's room
================
*/
void SimCamera::execute()
{
    Actor *spin_actor_p = NULL;
    Vec2 right_joy_pos;
    Vec2 left_joy_pos;
    float frames = app_timer.get_frames_passed();

    if (is_active()) {
        if (input_mgr.button_hit(m_input_handle, BUTTON_ANALOGUE_STICK_L) ||
            input_mgr.button_hit(m_input_handle, BUTTON_ANALOGUE_STICK_R)) {
            setup_camera();
        }

        if (goto_ghost) {
            goto_ghost = 0;

            if (panel_on) {
                switch (panel_side) {
                case 0:
                case 1:
                    if (ghosts[ghost_panel_slot].npc_handle) {
                        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].npc_handle);
                        Vec4 pos = actor_p->get_pos();

                        current_floor = actor_p->get_current_floor();
                        m_move_to = 1;

                        Vec3 cam_pos = get_pos();
                        Vec3 aim_dir = cam_pos - m_aim_pos;

                        aim_dir.normalize();
                        m_move_to_pos = pos + aim_dir * pullb;
                        spin_actor_p = actor_p;
                        slow_spin = 1;
                    }
                    break;

                case 2:
                    if (humans[human_panel_slot].npc_handle && !humans[human_panel_slot].busted) {
                        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[human_panel_slot].npc_handle);

                        if (actor_p) {
                            Vec4 pos = actor_p->get_pos();

                            current_floor = actor_p->get_current_floor();
                            m_move_to = 1;

                            Vec3 cam_pos = get_pos();
                            Vec3 aim_dir = cam_pos - m_aim_pos;

                            aim_dir.normalize();
                            m_move_to_pos = pos + aim_dir * pullb;
                            spin_actor_p = actor_p;
                            slow_spin = 1;
                        }
                    }
                    break;
                }
            }
        }

        if (input_mgr.button_hit(m_input_handle, BUTTON_R2)) {
            current_floor++;

            if (current_floor > current_scene_p->num_floors - 1) {
                current_floor = current_scene_p->num_floors - 1;
                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
            } else {
                if (floor_access[current_floor]) {
                    sound_mgr.play_sfx(SFX_UI_FLOORDOWN);
                } else {
                    current_floor--;
                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                }
            }
        }

        if (input_mgr.button_hit(m_input_handle, BUTTON_L2)) {
            current_floor--;

            if (current_floor < 0) {
                current_floor = 0;
                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
            } else {
                Vec4 intersection;

                if (!check_valid_floor_at_pos(current_floor, cursor_pos, -20.0f, -300.0f, 10.0f, 200.0f, intersection)) {
                    current_floor++;
                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                } else {
                    if (floor_access[current_floor]) {
                        sound_mgr.play_sfx(SFX_UI_FLOORDOWN);
                    } else {
                        current_floor++;
                        sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                    }
                }
            }
        }

        m_current_floor_y += (floor_y[current_floor] - m_current_floor_y) * (0.1f * frames);
        m_aim_pos.y = m_current_floor_y + aim_y;
        m_low_pos.y = m_current_floor_y + low_y;
        m_high_pos.y = m_current_floor_y + high_y;

        input_mgr.get_joy_pos_right(m_input_handle, right_joy_pos);
        input_mgr.get_joy_pos_left(m_input_handle, left_joy_pos);

        // The first level lets the player try the sticks one direction at a time
        if (game.get_level_number() == LEVEL_GHOULROOM) {
            if (!(tutorial_controler_flags & TUTORIAL_RIGHT_Y)) {
                right_joy_pos.y = 0.0f;
            } else {
                if (tutorial_start_time == 0.0f && right_joy_pos.y != 0.0f && tutorial_stage == TUTORIAL_STAGE_2) {
                    tutorial_start_time = app_timer.get_total_time();
                }
            }

            if (!(tutorial_controler_flags & TUTORIAL_RIGHT_X)) {
                right_joy_pos.x = 0.0f;
            } else {
                if (tutorial_start_time == 0.0f && right_joy_pos.x != 0.0f && tutorial_stage == TUTORIAL_STAGE_3) {
                    tutorial_start_time = app_timer.get_total_time();
                }
            }

            if (!(tutorial_controler_flags & TUTORIAL_LEFT_Y)) {
                left_joy_pos.y = 0.0f;
            } else {
                if (tutorial_start_time == 0.0f && left_joy_pos.y != 0.0f && tutorial_stage == 0) {
                    tutorial_start_time = app_timer.get_total_time();
                }
            }

            if (!(tutorial_controler_flags & TUTORIAL_LEFT_X)) {
                left_joy_pos.x = 0.0f;
            } else {
                if (tutorial_start_time == 0.0f && left_joy_pos.x != 0.0f && tutorial_stage == 0) {
                    tutorial_start_time = app_timer.get_total_time();
                }
            }
        }

        if (left_joy_pos.x > 0.4f) {
            left_joy_pos.x = (left_joy_pos.x - 0.4f) / 0.6f;
        } else if (left_joy_pos.x < -0.4f) {
            left_joy_pos.x = (left_joy_pos.x + 0.4f) / 0.6f;
        } else {
            left_joy_pos.x = 0.0f;
        }

        if (left_joy_pos.y > 0.4f) {
            left_joy_pos.y = (left_joy_pos.y - 0.4f) / 0.6f;
        } else if (left_joy_pos.y < -0.4f) {
            left_joy_pos.y = (left_joy_pos.y + 0.4f) / 0.6f;
        } else {
            left_joy_pos.y = 0.0f;
        }

        if (right_joy_pos.x > 0.4f) {
            right_joy_pos.x = (right_joy_pos.x - 0.4f) / 0.6f;
        } else if (right_joy_pos.x < -0.4f) {
            right_joy_pos.x = (right_joy_pos.x + 0.4f) / 0.6f;
        } else {
            right_joy_pos.x = 0.0f;
        }

        if (right_joy_pos.y > 0.4f) {
            right_joy_pos.y = (right_joy_pos.y - 0.4f) / 0.6f;
        } else if (right_joy_pos.y < -0.4f) {
            right_joy_pos.y = (right_joy_pos.y + 0.4f) / 0.6f;
        } else {
            right_joy_pos.y = 0.0f;
        }

        if (right_joy_pos.x > 0.05f || right_joy_pos.x < -0.05f || left_joy_pos.x > 0.05f || left_joy_pos.x < -0.05f ||
            left_joy_pos.y > 0.05f || left_joy_pos.y < -0.05f) {
            slow_spin = 0;
        }

        if (slow_spin) {
            if (spin_actor_p) {
                slow_spin = 0;

                Vec4 see_pos = spin_actor_p->get_pos();   // never used
            }
        }

        if (right_joy_pos.y > 0.0f) {
            m_interp += right_joy_pos.y * (0.03f * frames);

            if (m_interp > 1.0f) {
                m_interp = 1.0f;
            }
        } else if (right_joy_pos.y < 0.0f) {
            m_interp += right_joy_pos.y * (0.03f * frames);

            if (m_interp < 0.0f) {
                m_interp = 0.0f;
            }
        }

        float rotate_angle = 0.0f;

        if (right_joy_pos.x > 0.0f) {
            rotate_angle = right_joy_pos.x * (0.5f * frames) * -5.0f;
        } else if (right_joy_pos.x < 0.0f) {
            rotate_angle = right_joy_pos.x * (0.5f * frames) * -5.0f;
        }

        Vec3 low_xz;
        Vec3 high_xz;

        low_xz = m_low_pos - m_aim_pos;
        high_xz = m_high_pos - m_aim_pos;
        low_xz.y = high_xz.y = 0.0f;
        low_xz.rotate(rotate_angle, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
        high_xz.rotate(rotate_angle, Vec4(0.0f, 1.0f, 0.0f, 0.0f));

        m_low_pos.x = m_aim_pos.x + low_xz.x;
        m_low_pos.z = m_aim_pos.z + low_xz.z;
        m_high_pos.x = m_aim_pos.x + high_xz.x;
        m_high_pos.z = m_aim_pos.z + high_xz.z;

        Vec3 dir;

        joystick_to_world(left_joy_pos, dir, m_aim_pos);

        float finterp = m_interp * 1.4f + 1.0f;                     // the higher, the faster

        if (left_joy_pos.length() > 0.001f) {
            m_move_to = 0;
        }

        if (m_move_to) {
            dir = m_move_to_pos;
            dir.y = m_aim_pos.y;

            Vec4 move_rate = (dir - m_aim_pos) * (cam_xz_move_rate * frames);

            if (move_rate.length() < 0.01f) {
                m_move_to = 0;
            }

            m_high_pos += move_rate;
            m_aim_pos += move_rate;
            m_low_pos += move_rate;
        } else {
            dir.y = 0.0f;
            dir = dir * (frames * 5.0f * finterp);
            m_high_pos += dir;
            m_aim_pos += dir;
            m_low_pos += dir;
        }

        move_xyz();
        aim();
        BaseCamera::execute();
    }

    // Where does the camera look at on the current floor?
    {
        Vec4 floor_plane;
        Vec4 point_on_plane;

        point_on_plane.x = 0.0f;
        point_on_plane.y = floor_y[current_floor];
        point_on_plane.z = 0.0f;
        point_on_plane.w = 1.0f;
        floor_plane.make_plane(Vec3(0.0f, 1.0f, 0.0f), point_on_plane);

        Vec4 pos = get_pos();
        Vec4 dir = get_dir();

        floor_plane.ray_intersects(pos, dir, floor_cam_intersect);
    }

    Vec4 pos;
    Vec4 pos2;
    Npc *ghost_p;

    fetter_focus_p = NULL;
    ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[ghost_panel_slot].npc_handle);

    if (ghost_p) {
        if (select_panel_mode == PS_MOVE_GHOST) {
            pos = cursor_pos;
            pos2 = cursor_pos;
            pos.y += 10.0f;
            pos2.y -= floor_y[1] - floor_y[0];
        } else if (select_panel_mode == PS_DANGLE_GHOST) {
            pos = ghost_p->get_pos();
            pos2 = pos;
            pos.y += 10.0f;
            pos2.y -= ghost_place_distance;
        }

        if (select_panel_mode == PS_MOVE_GHOST || select_panel_mode == PS_DANGLE_GHOST) {
            FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name

            if (findpath_p) {
                Vec4 intersection;
                FpFace *fpface = check_valid_all_floor_at_pos(current_floor, pos, 0.0f, pos2.y - pos.y, 10.0f,
                    ghost_p->get_collision_radius(), intersection);

                if (fpface) {
                    zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

                    if (zone_poly_p) {
                        for (int i = 0; i < g_scene_graph.m_num_fetters; i++) {
                            if (g_scene_graph.m_fetters_p[i].fetter & FETTER_INSIDE_GREEN) {
                                if (zone_poly_p->room == g_scene_graph.m_fetters_p[i].room &&
                                    zone_poly_p->floor == g_scene_graph.m_fetters_p[i].floor) {
                                    fetter_focus_p = &g_scene_graph.m_fetters_p[i];
                                    i = g_scene_graph.m_num_fetters;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    {
        Vec4 pos;

        pos = m_aim_pos;
        pos.y += dangle_y;
        dangle_pos = pos;

        Vec4 dir = get_dir();

        cursor_pos = dangle_pos + dir * cursor_offset;
    }
}

/*
================
check_valid_all_floor_at_pos

Is there floor at pos and everywhere on a circle around it? NULL if not, otherwise the face at pos. intersection is
the last place that was looked at. The circle is looked at in as many places as steps says
================
*/
FpFace *check_valid_all_floor_at_pos(int floor, Vec4 &pos, float ydiff1, float ydiff2, float steps, float radius,
        Vec4 &intersection)
{
    Vec4 local_pos = pos;
    FpFace *middle_face_p;

    middle_face_p = check_valid_floor_at_pos2(floor, pos, ydiff1, ydiff2, intersection);
    if (!middle_face_p) {
        return NULL;
    }

    for (float i = 0.0f; i < 360.0f; i += 360.0f / steps) {
        float rads = i * geom3d::PI / 180.0f;

        local_pos.x = pos.x + cosf(rads) * radius;
        local_pos.z = pos.z + sinf(rads) * radius;

        if (!check_valid_floor_at_pos2(floor, local_pos, ydiff1, ydiff2, intersection)) {
            return NULL;
        }
    }

    return middle_face_p;
}

/*
================
check_valid_floor_at_pos

Is there floor at pos, or at least somewhere on a circle around it? The first face that is found, or NULL. The circle
is looked at in as many places as steps says
================
*/
FpFace *check_valid_floor_at_pos(int floor, Vec4 &pos, float ydiff1, float ydiff2, float steps, float radius,
        Vec4 &intersection)
{
    Vec4 local_pos = pos;
    FpFace *face_p;

    face_p = check_valid_floor_at_pos2(floor, pos, ydiff1, ydiff2, intersection);
    if (face_p) {
        return face_p;
    }

    for (float i = 0.0f; i < 360.0f; i += 360.0f / steps) {
        float rads = i * geom3d::PI / 180.0f;

        local_pos.x = pos.x + cosf(rads) * radius;
        local_pos.z = pos.z + sinf(rads) * radius;

        face_p = check_valid_floor_at_pos2(floor, local_pos, ydiff1, ydiff2, intersection);
        if (face_p) {
            return face_p;
        }
    }

    return NULL;
}

/*
================
check_valid_floor_at_pos2

The face of floor that the upright line through pos crosses, from ydiff1 to ydiff2 above the height of the floor. Of
several faces it is the one nearest to pos, and NULL if that one belongs to another floor. The place on it goes to
intersection
================
*/
FpFace *check_valid_floor_at_pos2(int floor, Vec4 &pos, float ydiff1, float ydiff2, Vec4 &intersection)
{
    FindpathGraph *findpath_graph_p = g_scene_graph.get_findpath_p();    // our name

    if (!findpath_graph_p) {
        SHUT_DOWN("No Findpath Graph found!\n...", 1113);
    }

    Vec4 linev0;
    Vec4 linev1;
    FpFace *face_p;
    Vec4 *verts_p;
    int face_count;
    float dist;

    linev0 = linev1 = pos;
    linev0.y = floor_y[floor] + ydiff1;
    linev1.y = floor_y[floor] + ydiff2;

    face_p = findpath_graph_p->faces_p;
    verts_p = findpath_graph_p->verts_p;
    face_count = findpath_graph_p->num_faces;
    intersect_index = 0;

    while (face_count--) {
        float dot1 = linev0.dot3(face_p->face_plane) + face_p->face_plane.w;
        float dot2 = linev1.dot3(face_p->face_plane) + face_p->face_plane.w;

        if (dot1 >= 0.0f && dot2 < 0.0f) {                  // one end above the face, the other one below it
            float ratio = dot1 / (dot1 - dot2);
            Vec4 intersection;
            int i;

            intersection.set((1.0f - ratio) * linev0.x + ratio * linev1.x, (1.0f - ratio) * linev0.y + ratio * linev1.y,
                (1.0f - ratio) * linev0.z + ratio * linev1.z, 1.0f);

            for (i = 0; i < face_p->number_of_vertices; i++) {
                Vec4 *curr_vert_p = &verts_p[face_p->vertex_offset_p[i]];
                Vec4 temp_intersection = intersection - *curr_vert_p;

                if (temp_intersection.dot3(face_p->edge_planes_p[i]) < 0.0f) {
                    break;                                  // outside this edge
                }
            }

            if (i == face_p->number_of_vertices) {
                intersect_faces[intersect_index] = face_p;
                intersect_intersections[intersect_index] = intersection;
                intersect_index++;

                if (intersect_index > 128) {        // BUG: one too late, there are 128 places
                    SHUT_DOWN("More than 128 intersections!!!\n", 1172);
                }
            }
        }

        face_p++;
    }

    dist = 10000000.0f;
    face_p = NULL;

    while (intersect_index) {
        intersect_index--;

        float temp_dist = pos.distance(intersect_intersections[intersect_index]);    // our name

        if (temp_dist < dist) {
            face_p = intersect_faces[intersect_index];
            intersection = intersect_intersections[intersect_index];
            dist = temp_dist;
        }
    }

    if (face_p) {
        if (face_p->zone_poly_p->floor == floor) {
            return face_p;
        }
    }

    return NULL;
}

/*
================
SimCamera::cant_see_target

Looks for faces of the current floor between the camera and see_pos. Going by its name it should return 1 when there is
one, but it does so when there is none
================
*/
lbool SimCamera::cant_see_target(Vec4 &see_pos)
{
    FindpathGraph *findpath_graph_p = g_scene_graph.get_findpath_p();    // our name

    if (!findpath_graph_p) {
        SHUT_DOWN("No Findpath Graph found!\n...", 1217);
    }

    Vec4 linev0;
    Vec4 linev1;
    Vec4 intersection;                                      // set below, but not used
    Vec4 dir = get_dir();                                 // never used
    FpFace *face_p;
    Vec4 *verts_p;
    int face_count;
    float dist;

    linev0 = get_pos();
    linev1 = see_pos;
    linev1.y += 2.0f;

    face_p = findpath_graph_p->faces_p;
    verts_p = findpath_graph_p->verts_p;
    face_count = findpath_graph_p->num_faces;
    intersect_index = 0;

    while (face_count--) {
        if (face_p->zone_poly_p->floor == current_floor) {
            float dot1 = linev0.dot3(face_p->face_plane) + face_p->face_plane.w;
            float dot2 = linev1.dot3(face_p->face_plane) + face_p->face_plane.w;

            if (dot1 >= 0.0f && dot2 < 0.0f) {                  // one end above the face, the other one below it
                float ratio = dot1 / (dot1 - dot2);
                Vec4 intersection;
                int i;

                intersection.set((1.0f - ratio) * linev0.x + ratio * linev1.x, (1.0f - ratio) * linev0.y + ratio * linev1.y,
                    (1.0f - ratio) * linev0.z + ratio * linev1.z, 1.0f);

                for (i = 0; i < face_p->number_of_vertices; i++) {
                    Vec4 *curr_vert_p = &verts_p[face_p->vertex_offset_p[i]];
                    Vec4 temp_intersection = intersection - *curr_vert_p;

                    if (temp_intersection.dot3(face_p->edge_planes_p[i]) < 0.0f) {
                        break;                                  // outside this edge
                    }
                }

                if (i == face_p->number_of_vertices) {
                    intersect_faces[intersect_index] = face_p;
                    intersect_intersections[intersect_index] = intersection;
                    intersect_index++;

                    if (intersect_index > 128) {        // BUG: one too late, there are 128 places
                        SHUT_DOWN("More than 128 intersections!!!\n", 1283);
                    }
                }
            }
        }

        face_p++;
    }

    dist = 10000000.0f;
    face_p = NULL;

    while (intersect_index) {
        intersect_index--;

        float temp_dist = m_aim_pos.distance(intersect_intersections[intersect_index]);    // our name

        if (temp_dist < dist) {
            face_p = intersect_faces[intersect_index];
            intersection = intersect_intersections[intersect_index];
            dist = temp_dist;
        }
    }

    return !face_p;
}

/*
================
SimCamera::move_xyz

Moves the camera to its place between the low and the high position
================
*/
void SimCamera::move_xyz()
{
    Vec4 temp_cam_pos;

    temp_cam_pos.x = m_low_pos.x + (m_high_pos.x - m_low_pos.x) * m_interp;
    temp_cam_pos.y = m_low_pos.y + (m_high_pos.y - m_low_pos.y) * m_interp;
    temp_cam_pos.z = m_low_pos.z + (m_high_pos.z - m_low_pos.z) * m_interp;

    Vec3 delta = temp_cam_pos - get_pos();
    move_by(delta);
}

/*
================
SimCamera::aim

Turns the camera to what it looks at, and returns how far away that is
================
*/
float SimCamera::aim()
{
    Vec3 dir;
    float dist;                                           // our name

    dir = m_aim_pos - get_pos();
    dist = dir.normalize();
    set_dir(dir);

    return dist;
}

/*
================
BobCamera::BobCamera

Stays where it is and looks down
================
*/
BobCamera::BobCamera()
{
    set_collision_radius(30.0f);
    clear_attrib(ENT_ATTRIB_DO_WORLD_COLLISION | ENT_ATTRIB_DO_ENT_COLLISION | ENT_ATTRIB_DO_SLIDE_COLLISION);

    m_move_pos = get_pos();

    m_aim_pos.x = 0.0f;
    m_aim_pos.y = -1.0f;
    m_aim_pos.z = 0.0f;
}

/*
================
BobCamera::~BobCamera
================
*/
BobCamera::~BobCamera()
{
}

float bob_move_rate = 3.0f;

/*
================
BobCamera::execute

Moves the camera with the left stick, always at the same speed
================
*/
void BobCamera::execute()
{
    Vec2 left_joy_pos;
    float frames = app_timer.get_frames_passed();

    input_mgr.get_joy_pos_left(m_input_handle, left_joy_pos);

    if (left_joy_pos.x > 0.2f) {
        m_move_pos.x += bob_move_rate * frames;
    }
    if (left_joy_pos.x < -0.2f) {
        m_move_pos.x -= bob_move_rate * frames;
    }
    if (left_joy_pos.y > 0.2f) {
        m_move_pos.z += bob_move_rate * frames;
    }
    if (left_joy_pos.y < -0.2f) {
        m_move_pos.z -= bob_move_rate * frames;
    }

    move_xyz();
    aim();

    BaseCamera::execute();
}

/*
================
BobCamera::move_xyz
================
*/
void BobCamera::move_xyz()
{
    Vec4 temp_cam_pos;                                    // never used
    Vec3 delta = m_move_pos - get_pos();

    move_by(delta);
}

/*
================
BobCamera::aim

Turns the camera. What m_aim_pos holds is a direction here, not a place
================
*/
float BobCamera::aim()
{
    Vec3 dir;                                             // never used

    set_dir(m_aim_pos);

    return 0.0f;
}
