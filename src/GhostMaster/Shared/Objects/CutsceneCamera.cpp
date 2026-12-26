// CutsceneCamera.cpp -- the camera of the scenes in between: moves and turns from target to target, and fades out

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Target.h"
#include "OrbitCam.h"
#include "AppTimer.h"
#include "CutSceneCamera.h"
#include "Vector.h"
#include "BaseCamera.h"
#include "entity.h"
#include "List.h"
#include "MiniFindpath.h"

Runtimeinfo CutsceneCamera::m_classCutsceneCamera = { "CutsceneCamera", &Camera::m_classCamera };

/*
================
CutsceneCamera::get_runtime_info
================
*/
Runtimeinfo *CutsceneCamera::get_runtime_info() const
{
    return &m_classCutsceneCamera;
}

/*
================
CutsceneCamera::CutsceneCamera

Remembers the floor that is shown, and takes the health bars away. Both come back when the scene is over
================
*/
CutsceneCamera::CutsceneCamera()
{
    m_letterbox_pos = 0.0f;
    m_letterbox_pos_delta = 1.0f;
    m_cut_flags = 0;

    m_old_floor = current_floor;

    m_fade_down_done = 0;

    Finished_Early_Callback = NULL;

    m_magic_timing_tweaker = 1.0f;

    m_fade_time = 0.0f;

    m_otcn_cludge_heath_bars = final_fight_on_last_level_display_health_bars;

    final_fight_on_last_level_display_health_bars = 0;
}

/*
================
CutsceneCamera::~CutsceneCamera
================
*/
CutsceneCamera::~CutsceneCamera()
{
    input_mgr.remove_client(m_input_handle);

    final_fight_on_last_level_display_health_bars = m_otcn_cludge_heath_bars;
}

/*
================
CutsceneCamera::execute

Moves and turns the camera. The black bars come in and the field of view changes within a second.
names.h has the flags that say how a scene ends. With CSC_FADE_OUT the screen fades to black before its time is up
================
*/
void CutsceneCamera::execute()
{
    current_floor = m_floor;

    if (m_input_handle == -1) {
        input_mgr.add_client(m_input_handle, 4);
        input_mgr.set_client_exclusive(m_input_handle);
    }

    update_position();
    update_direction();

    if (m_letterbox_pos < 1.0f) {
        float delta_fov;

        m_letterbox_pos += m_letterbox_pos_delta * get_frametime();

        delta_fov = m_target_fov - m_source_fov;
        m_fov += delta_fov * get_frametime();

        if (fabsf(m_fov - m_target_fov) < 0.05f) {
            m_fov = m_target_fov;
        }
    } else {
        m_letterbox_pos = 1.0f;
        m_fov = m_target_fov;
    }

    BaseCamera::execute();

    if ((m_cut_flags & CSC_SKIPPABLE) && input_mgr.button_hit(m_input_handle, BUTTON_CROSS)) {
        m_cut_timer = 0.0f;
        current_floor = m_old_floor;
        camera_mgr.remove_cutscene_camera();

        if (Finished_Early_Callback) {
            Finished_Early_Callback();
        }
        return;
    }

    if ((m_cut_flags & CSC_WITH_SPEECH) && sound_mgr.has_speech_finished()) {
        m_cut_timer = 0.0f;
        current_floor = m_old_floor;
        camera_mgr.remove_cutscene_camera();
        return;
    }

    if (m_cut_flags & CSC_TIMED) {
        m_cut_timer -= app_timer.get_frames_passed();

        if (m_cut_flags & CSC_FADE_OUT) {
            if (!m_fade_down_done && m_cut_timer <= get_fade_time() * 60.0f) {
                ScreenFadeObject *screen_fade_p;

                m_fade_down_done = 1;
                screen_fade_p = new ScreenFadeObject;
                screen_fade_p->set_name("ScreenFade");
                object_mgr.add_object(screen_fade_p);
                screen_fade_p->init(m_cut_timer / 60.0f, 0.0f, 1.0f, 0, 0, 0, true);
            }
        }

        if (m_cut_timer <= 0.0f) {
            m_cut_timer = 0.0f;
            current_floor = m_old_floor;
            camera_mgr.remove_cutscene_camera();
        }
    }
}

/*
================
CutsceneCamera::set_fov

The field of view goes from the first one to the second while the black bars come in
================
*/
void CutsceneCamera::set_fov(float source_fov, float target_fov)
{
    m_source_fov = source_fov;
    m_fov = source_fov;
    m_target_fov = target_fov;
}

/*
================
CutsceneCamera::set_lookat
================
*/
void CutsceneCamera::set_lookat(Vec4 &lookat)
{
    m_lookat.set(lookat, 5.0f);
}

/*
================
CutsceneCamera::set_lookat
================
*/
void CutsceneCamera::set_lookat(Actor *actor_p, int limb_index)
{
    m_lookat.set(actor_p, limb_index, 5.0f);
}

/*
================
CutsceneCamera::set_from
================
*/
void CutsceneCamera::set_from(Vec4 &from)
{
    m_from.set(from, 5.0f);
}

/*
================
CutsceneCamera::set_from_dest

Lets the camera move towards this place while the scene goes on. It doesn't stop there
================
*/
void CutsceneCamera::set_from_dest(Vec4 &from, float speed)
{
    m_from_dest.set(from, 5.0f);
    m_from_dest_speed = speed;
    set_csc_flags(CSC_MOVES);
}

/*
================
CutsceneCamera::set_from
================
*/
void CutsceneCamera::set_from(Actor *actor_p, int limb_index)
{
    m_from.set(actor_p, limb_index, 5.0f);
}

/*
================
CutsceneCamera::update_direction

Looks at the target. When that is gone, the scene is over
================
*/
void CutsceneCamera::update_direction()
{
    if (!m_lookat.is_valid()) {
        camera_mgr.remove_cutscene_camera();
        return;
    }

    Vec3 dir = m_lookat.get_pos() - get_pos();

    dir.normalize();
    set_dir(dir);
}

/*
================
CutsceneCamera::update_position

Moves the camera to its target. A target that is a place moves towards the second one, if there is one.
When the camera looks at an actor it also changes to the actor's floor, moves up or down until it sees the actor from
between 120 and 135 degrees, and comes no closer than the target's radius
================
*/
void CutsceneCamera::update_position()
{
    float frames;

    frames = app_timer.get_frames_passed();

    if (m_cut_flags & CSC_MOVES) {
        Vec3 dir = m_from_dest.get_pos() - m_from.get_pos();

        dir.normalize();

        if (m_from.get_type() == TARGET_POSITION) {
            Vec4 pos = m_from.get_pos();
            Vec4 vel = dir * m_from_dest_speed;

            vel *= app_timer.get_frames_passed() * m_magic_timing_tweaker;
            pos += vel;
            m_from.set_position(pos);
        }
    }

    if (m_from.get_type() == TARGET_POSITION && m_lookat.is_actor()) {
        Vec4 from = m_from.get_pos();
        Vec4 to = m_lookat.get_pos();
        int actor_floor;

        actor_floor = m_lookat.get_actor()->get_floor();

        if (m_floor != actor_floor) {
            set_floor(actor_floor);
            from.y = floor_y[actor_floor];
            m_from.set_position(from);
        }

        Vec3 vec = to - from;
        Vec3 up(0.0f, 1.0f, 0.0f);
        float angle = vec.angle_between(up) * 180.0f / geom3d::PI;

        if (angle < 120.0f) {
            from.y += frames * 0.5f;
            m_from.set_position(from);
        } else if (angle > 135.0f) {
            from.y -= frames * 0.5f;
            m_from.set_position(from);
        }

        to.y = from.y;

        float dist = from.distance(to);                   // our name

        if (dist > m_from.get_radius()) {
            Vec4 dir = to - from;

            dir.normalize();
            dir *= m_from.get_radius();
            from = to - dir;
            m_from.set_position(from);
        }
    }

    set_pos((Vec3 &) m_from.get_pos());

    set_rendered_centre_and_radius(m_from.get_pos(), 100.0f);
}

float cut_z = 1.01f;

float cam_icon_x = 64.0f;

float cam_icon_y = 50.0f;

float m_flash_count = 0.0f;

int m_icon_tex_id = 0;

/*
================
CutsceneCamera::render

Draws the black bars at the top and the bottom of the screen
================
*/
void CutsceneCamera::render()
{
    float h;

    h = m_letterbox_pos * 64.0f;

    Vec4 v1(0.0f, 0.0f, cut_z, 0.0f);
    Vec4 v2(0.0f, 480.0f - h, cut_z, 0.0f);

    draw_screen_space_rectangle(v1, 640.0f, h, 0, 0, 0, false, (ubyte) (m_letterbox_pos * 128.0f));
    draw_screen_space_rectangle(v2, 640.0f, h, 0, 0, 0, false, (ubyte) (m_letterbox_pos * 128.0f));
}
