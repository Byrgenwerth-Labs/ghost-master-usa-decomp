// CameraMgr.cpp -- the camera of the moment: which one it is, its matrices for the screen and the planes around what it sees

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Frustum.h"
#include "Vector.h"
#include "BaseCamera.h"
#include "CutSceneCamera.h"
#include "CameraMgr.h"
#include "BaseDisplayMgr.h"
#include "Object.h"
#include "objectmgr.h"
#include "List.h"
#include "MiniFindpath.h"
#include "logging.h"

float g_zbuffer_min_z = 1.0f;
float g_zbuffer_max_z = 2147483648.0f;
float g_guard_band_w = 4000.0f;
float g_guard_band_h = 4000.0f;
float g_guard_band_inner_w = 400.0f;
float g_guard_band_inner_h = 260.0f;
float min_z_value;
float max_z_value;

CameraMgr camera_mgr;

/*
================
CameraMgr::CameraMgr
================
*/
CameraMgr::CameraMgr()
{
    m_current_camera_id = 0;
    m_current_camera_p = NULL;

    m_cutscene_camera_p = NULL;
    m_last_camera_id = 0;
}

/*
================
CameraMgr::~CameraMgr
================
*/
CameraMgr::~CameraMgr()
{
}

/*
================
CameraMgr::init
================
*/
void CameraMgr::init()
{
    m_near_clip = 16.0f;
    m_far_clip = 1000000.0f;
}

Vec3 cam_pos(0.0f, 3.0f, -5.0f);
Vec3 cam_at(0.0f, 0.0f, 0.0f);

/*
================
CameraMgr::execute

Works out this frame's matrices and planes for the camera of the moment. A camera that is gone is forgotten
================
*/
void CameraMgr::execute()
{
    if (!object_mgr.get_object_ptr(m_current_camera_id)) {
        m_current_camera_id = 0;
        m_current_camera_p = NULL;
    }

    if (m_current_camera_p) {
        m_current_camera_p->update();
        generate_frustum();
        init_sce_camera();
    }
}

/*
================
CameraMgr::shutdown
================
*/
void CameraMgr::shutdown()
{
}

/*
================
CameraMgr::switch_to_camera

Makes this camera the one of the moment. Returns the one before, or 0 when that is gone
================
*/
slong CameraMgr::switch_to_camera(slong camera_id)
{
    slong old_cam_id;
    Object *obj_p;
    Camera *camera_p;

    old_cam_id = m_current_camera_id;
    m_current_camera_id = camera_id;

    if (old_cam_id) {
        obj_p = object_mgr.get_object_ptr(old_cam_id);
        if (obj_p) {
            camera_p = (Camera *) obj_p;
            camera_p->set_active(0);
        } else {
            old_cam_id = 0;
        }
    }

    camera_p = (Camera *) object_mgr.get_object_ptr(m_current_camera_id);
    m_current_camera_p = camera_p;
    camera_p->set_active(1);

    return old_cam_id;
}

/*
================
CameraMgr::create_cutscene_camera

Begins a scene: a camera at from that looks at lookat, on this floor (below 0: the one shown now). The panel and the bars
of people and ghosts go away. cam_flags: CSC_ in names.h. With CSC_FADE_IN the scene fades in from black
================
*/
void CameraMgr::create_cutscene_camera(Target from, Target lookat, int floor, float fade_time, int cam_flags)
{
    if (m_cutscene_camera_p) {
        SHUT_DOWN("Trying to call create_cutscene_camera() when one already exists!", 366);
    }

    m_cutscene_camera_p = new CutsceneCamera;
    m_cutscene_camera_p->set_name("Cutscene Camera");
    object_mgr.add_object(m_cutscene_camera_p);

    m_cutscene_camera_p->init(from.get_pos());
    m_cutscene_camera_p->set_csc_flags(cam_flags);
    m_cutscene_camera_p->set_from(from);
    m_cutscene_camera_p->set_lookat(lookat);

    m_cutscene_camera_p->set_fov(get_current_camera().get_fov(), get_current_camera().get_fov() - 12.0f);

    if (floor < 0) {
        m_cutscene_camera_p->set_floor(current_floor);
    } else {
        m_cutscene_camera_p->set_floor(floor);
    }

    m_last_camera_id = switch_to_camera(m_cutscene_camera_p->get_handle());

    g_panel_p->roll_in_store_states();

    if (cam_flags & 16) {
        ScreenFadeObject *screen_fade_p;

        m_cutscene_camera_p->set_fade_time(fade_time);
        screen_fade_p = new ScreenFadeObject;
        screen_fade_p->set_name("ScreenFade");
        object_mgr.add_object(screen_fade_p);
        screen_fade_p->init(fade_time, 1.0f, 0.0f, 0, 0, 0, true);
    }

    for (int i = 0; i < num_humans; i++) {
        if (humans[i].npc_handle) {
            BaseBody *body_p = (BaseBody *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

            if (body_p) {
                body_p->set_bar_drawing(0);
            }
        }
    }

    for (int i = 0; i < num_ghosts; i++) {
        if (ghosts[i].npc_handle) {
            BaseBody *body_p = (BaseBody *) object_mgr.get_object_ptr(ghosts[i].npc_handle);    // our name

            if (body_p) {
                body_p->set_bar_drawing(0);
            }
        }
    }
}

/*
================
CameraMgr::remove_cutscene_camera

Ends the scene, if there is one: the camera of before, the panel and the bars of people and ghosts come back
================
*/
void CameraMgr::remove_cutscene_camera()
{
    if (!m_cutscene_camera_p) {
        return;
    }

    g_panel_p->roll_out_restore_states();
    switch_to_camera(m_last_camera_id);
    object_mgr.remove_object(m_cutscene_camera_p, __FILE__, 451, 0);
    m_cutscene_camera_p = NULL;
    m_last_camera_id = 0;

    for (int i = 0; i < num_humans; i++) {
        if (humans[i].npc_handle) {
            BaseBody *body_p = (BaseBody *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

            if (body_p) {
                body_p->set_bar_drawing(2);
            }
        }
    }

    for (int i = 0; i < num_ghosts; i++) {
        if (ghosts[i].npc_handle) {
            BaseBody *body_p = (BaseBody *) object_mgr.get_object_ptr(ghosts[i].npc_handle);    // our name

            if (body_p) {
                body_p->set_bar_drawing(1);
            }
        }
    }
}

/*
================
CameraMgr::sceVu0ViewClipMatrix

Makes the matrix that takes a point as the camera sees it to -1 to 1 within the view. w and h are the size of the
screen, view_dist its distance
================
*/
void CameraMgr::sceVu0ViewClipMatrix(float (*vc)[4], float w, float h, float view_dist, float zmin, float zmax)
{
    sceVu0UnitMatrix(vc);
    vc[0][0] = 2.0f * view_dist / w;
    vc[1][1] = 2.0f * view_dist / h;
    vc[2][2] = (zmax + zmin) / (zmax - zmin);
    vc[3][2] = -2.0f * zmax * zmin / (zmax - zmin);
    vc[2][3] = 1.0f;
    vc[3][3] = 0.0f;
}

/*
================
CameraMgr::create_sce_camera

Makes Sony's camera matrix for a camera at camera_p that looks along camera_zd. camera_yd is down.
Before that the three are turned by the angles in camera_rot
================
*/
void CameraMgr::create_sce_camera(float (*WorldToCameraMatrix)[4], float *camera_rot, float *camera_p, float *camera_zd, float *camera_yd)
{
    sceVu0FMATRIX work;
    sceVu0FVECTOR camera_p2;
    sceVu0FVECTOR camera_zd2;
    sceVu0FVECTOR camera_yd2;

    sceVu0UnitMatrix(work);
    sceVu0RotMatrixX(work, work, camera_rot[0]);
    sceVu0RotMatrixY(work, work, camera_rot[1]);
    sceVu0ApplyMatrix(camera_zd2, work, camera_zd);
    sceVu0ApplyMatrix(camera_yd2, work, camera_yd);
    sceVu0ApplyMatrix(camera_p2, work, camera_p);
    sceVu0CameraMatrix(WorldToCameraMatrix, camera_p2, camera_zd2, camera_yd2);
}

/*
================
CameraMgr::set_clip_matix

Works out the matrix that tells what lies within the guard band: the area around the screen in which the hardware
still cuts triangles off by itself
================
*/
void CameraMgr::set_clip_matix(sceVu0FMATRIX &world_to_cam)
{
    sceVu0FMATRIX temp;

    sceVu0ViewClipMatrix(temp, g_guard_band_w, g_guard_band_h / (448.0f / 480.0f), get_dist_to_screen(), get_near_clip(), get_far_clip());
    sceVu0MulMatrix(m_view_clip_matrix, temp, world_to_cam);
}

float aspect_scale = 1.0f;

/*
================
CameraMgr::init_sce_camera

Works out the matrices from the level to the camera and to the screen
================
*/
void CameraMgr::init_sce_camera()
{
    sceVu0FVECTOR camera_p;
    sceVu0FVECTOR camera_zd;
    sceVu0FVECTOR camera_yd = { 0.0f, -1.0f, 0.0f, 1.0f };
    sceVu0FVECTOR camera_rot = { 0.0f, 0.0f, 0.0f, 1.0f };
    Camera &camera = camera_mgr.get_current_camera();     // our name
    Vec3 cam_pos = camera_mgr.get_current_camera().get_pos();

    camera_p[0] = cam_pos.x;
    camera_p[1] = cam_pos.y;
    camera_p[2] = cam_pos.z;
    camera_p[3] = 1.0f;

    camera_zd[0] = -camera.m_modelview.m_elements.m_4x4[0][2];
    camera_zd[1] = -camera.m_modelview.m_elements.m_4x4[1][2];
    camera_zd[2] = -camera.m_modelview.m_elements.m_4x4[2][2];
    camera_zd[3] = 1.0f;

    create_sce_camera(m_world_to_camera_matrix, camera_rot, camera_p, camera_zd, camera_yd);

    sceVu0ViewScreenMatrix(m_camera_to_screen_matrix, camera_mgr.get_dist_to_screen(), 1.0f, aspect_scale * (448.0f / 480.0f), 2048.0f, 2048.0f,
            min_z_value, max_z_value, 1.0f, get_far_clip());

    sceVu0MulMatrix(m_world_to_screen_matrix, m_camera_to_screen_matrix, m_world_to_camera_matrix);

    set_clip_matix(m_world_to_camera_matrix);
}

/*
================
CameraMgr::generate_frustum

Works out how far the screen is away, and the planes around what the camera sees and around the guard band
================
*/
void CameraMgr::generate_frustum()
{
    if (m_current_camera_p) {
        Matrix &matrix = get_current_camera().m_modelview;    // our name
        float fov = get_current_camera().get_fov();       // our name
        Vec4 pos = get_current_camera().get_pos();

        m_dist_to_screen = display_mgr.get_width() * 0.5f / tanf(fov * geom3d::PI / 180.0f * 0.5f);

        const float y_fov =                               // our name
                atanf(display_mgr.get_height() / (448.0f / 480.0f) * 0.5f / m_dist_to_screen) * 2.0f * 180.0f / geom3d::PI;

        m_view_frustum.generate(pos, matrix, fov, y_fov / fov, get_near_clip(), get_far_clip());

        m_guardband_fov = atanf(g_guard_band_w * 0.5f / m_dist_to_screen) * 2.0f * 180.0f / geom3d::PI;

        const float guardband_y_fov =                     // our name
                atanf(g_guard_band_h / (448.0f / 480.0f) * 0.5f / m_dist_to_screen) * 2.0f * 180.0f / geom3d::PI;

        m_guardband_frustum.generate(pos, matrix, m_guardband_fov, guardband_y_fov / m_guardband_fov, get_near_clip(), get_far_clip());
    }
}

/*
================
CameraMgr::clipplane_dist

How far the point is from the nearer of two planes at these distances from the camera, 0 when it isn't between them
================
*/
float CameraMgr::clipplane_dist(Vec3 &point, float near_clip, float far_clip)
{
    Vec4 near_clip_plane;
    Vec4 far_clip_plane;
    float min_dist;
    float dist;

    min_dist = 100000.0f;

    near_clip_plane = *m_view_frustum.get_plane(0);
    far_clip_plane = *m_view_frustum.get_plane(1);

    near_clip_plane.w -= camera_mgr.get_near_clip();
    far_clip_plane.w += camera_mgr.get_far_clip();

    near_clip_plane.w += near_clip;
    far_clip_plane.w -= far_clip;

    dist = -near_clip_plane.planedist(point);
    if (dist < 0.0f) {
        return 0.0f;
    }
    if (dist < min_dist) {
        min_dist = dist;
    }

    dist = -far_clip_plane.planedist(point);
    if (dist < 0.0f) {
        return 0.0f;
    }
    if (dist < min_dist) {
        min_dist = dist;
    }

    return min_dist;
}
