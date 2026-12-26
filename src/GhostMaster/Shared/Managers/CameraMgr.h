// CameraMgr.h -- the camera of the moment, and its matrices
#ifndef CAMERAMGR_H
#define CAMERAMGR_H

#include "types.h"
#include "Vector.h"
#include "Object.h"
#include "Frustum.h"

inline Camera &CameraMgr::get_current_camera()
{
    return *m_current_camera_p;
}

inline lbool CameraMgr::current_camera_valid()
{
    return m_current_camera_id != 0;
}

inline sceVu0FMATRIX &CameraMgr::get_world_to_screen_matrix()
{
    return m_world_to_screen_matrix;
}

inline sceVu0FMATRIX &CameraMgr::get_world_to_camera_matrix()
{
    return m_world_to_camera_matrix;
}

inline sceVu0FMATRIX &CameraMgr::get_camera_to_screen_matrix()
{
    return m_camera_to_screen_matrix;
}

inline sceVu0FMATRIX &CameraMgr::get_view_clip_matrix()
{
    return m_view_clip_matrix;
}

inline sceVu0FMATRIX &CameraMgr::get_view_clip_matrix_near()
{
    return m_view_clip_matrix_near;
}

inline void CameraMgr::set_near_clip(float near_clip)
{
    m_near_clip = near_clip;
}

inline void CameraMgr::set_far_clip(float far_clip)
{
    m_far_clip = far_clip;
}

inline float CameraMgr::get_near_clip()
{
    return m_near_clip;
}

inline float CameraMgr::get_far_clip()
{
    return m_far_clip;
}

inline int CameraMgr::get_cut_scene_camera()
{
    return m_cutscene_camera_p->get_handle();
}

inline CutsceneCamera *CameraMgr::get_cut_scene_camera_p()
{
    return m_cutscene_camera_p;
}

inline float CameraMgr::get_dist_to_screen() const
{
    return m_dist_to_screen;
}

inline lbool CameraMgr::point_in_frustum(const Vec4 &point)
{
    return m_view_frustum.point_inside(point);
}

inline lbool CameraMgr::point_in_frustum(const Vec4 &point, float near_clip, float far_clip, float &min_dist)
{
    return m_view_frustum.point_inside(point, near_clip, far_clip, min_dist);
}

// How far the point lies behind the near plane
inline float CameraMgr::near_clip_dist(const Vec3 &point)
{
    return m_view_frustum.get_plane(0)->planedist(point);
}

inline Vec4 *CameraMgr::get_frustum_plane(int plane)
{
    return m_view_frustum.get_plane(plane);
}

inline Vec4 *CameraMgr::get_guardband_frustum_plane(int plane)
{
    return m_guardband_frustum.get_plane(plane);
}

#endif
