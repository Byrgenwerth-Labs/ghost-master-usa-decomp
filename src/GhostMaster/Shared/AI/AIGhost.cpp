// AIGhost.cpp -- what the ghosts of the player do: stand about, go where the player sends them, and use their powers

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "MiniFindpath.h"
#include "entity.h"
#include "Actor.h"
#include "BaseBody.h"
#include "BaseAI.h"
#include "SceneGraph.h"
#include "SoundMgr.h"

/*
================
AIGhost::AIGhost
================
*/
AIGhost::AIGhost()
{
    m_state_fp = &AIGhost::init_stand_wait;

    m_move_start_sfx_handle = -1;
    m_move_loop_sfx_handle = -1;
}

/*
================
AIGhost::~AIGhost
================
*/
AIGhost::~AIGhost()
{
}

/*
================
AIGhost::display_debug_info
================
*/
void AIGhost::display_debug_info()
{
    BaseAI::display_debug_info();
}

/*
================
AIGhost::sub_process

Once each frame: does what the state at hand does. The states find out again whether somebody is near
================
*/
void AIGhost::sub_process()
{
    ghosts[get_parent_actor()->m_panel_index].near_human = 0;
    (this->*m_state_fp)();
}

/*
================
AIGhost::init_stand_wait
================
*/
void AIGhost::init_stand_wait()
{
    m_state_fp = &AIGhost::stand_wait;
}

/*
================
AIGhost::stand_wait

Turns to the people until there is something to do or the player sends the ghost away
================
*/
void AIGhost::stand_wait()
{
    near_human(10000.0f);

    if (m_cando_p) {
        m_state_fp = &AIGhost::init_cando_anim;
        return;
    }
    if (m_start_ai_findpath) {
        m_start_ai_findpath = 0;
        m_state_fp = &AIGhost::init_move_to_target;
        return;
    }
    // not one that comes out of a chest
    if (get_parent_actor()->m_dangle < 3) {
        actor_turn_to_human(0.04f);
    }
}

/*
================
AIGhost::init_move_to_target

movement_type 0 walks round the walls, 1 flies through them in a straight line, 2 is there at once
================
*/
void AIGhost::init_move_to_target()
{
    Actor *actor_p = get_parent_actor();

    actor_p->m_move_rate = 1.2f;

    switch (ghosts[actor_p->m_panel_index].movement_type) {
    case 0:
        actor_init_move_to_target();
        break;
    case 1:
        actor_p->turn_collision_off();
        break;
    case 2:
        break;
    }
    m_state_fp = &AIGhost::move_to_target;

    if (m_move_loop_sfx_handle != -1) {
        sound_mgr.platform_stop_looped_sfx(m_move_loop_sfx_handle);
        m_move_loop_sfx_handle = -1;
    }
    m_move_start_sfx_handle = sound_mgr.play_sfx(SFX_UI_GHOSTMOVE_START, 1.0f, false);
}

/*
================
AIGhost::move_to_target

One step on the way to the place that the player chose. There the ghost shows itself again and stands about
================
*/
void AIGhost::move_to_target()
{
    Actor *actor_p = get_parent_actor();

    if (ghosts[actor_p->m_panel_index].movement_type == 0) {
        if (m_move_loop_sfx_handle == -1) {
            if (m_move_start_sfx_handle != -1) {
                if (sound_mgr.has_sfx_channel_finished(m_move_start_sfx_handle)) {
                    m_move_start_sfx_handle = -1;
                    m_move_loop_sfx_handle = sound_mgr.play_sfx(SFX_UI_GHOSTMOVE_LOOP, 1.0f, true);
                }
            }
        }
        actor_walk_to_target();
        if (actor_findpath_complete()) {
            actor_init_move_to_target();
        }

        Actor *actor_p = get_parent_actor();

        if (FindpathStatus *findpath_p = actor_p->get_findpath_p()) {    // our name
            int floor = findpath_p->get_face_on_floor();
            int room = findpath_p->get_face_on_room();

            ghosts[actor_p->m_panel_index].floor = floor;
            ghosts[actor_p->m_panel_index].room = room;

            Sector *sector_p = get_sector_from_floor_and_room(floor, room);

            if (sector_p) {
                actor_p->get_tracker().set_current_sector(sector_p);
            }
        }

        if (is_actor_at_end_of_findpath()) {
            actor_stop_findpath();

            Actor *actor_p = get_parent_actor();
            Npc *real_ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[actor_p->m_panel_index].npc_handle);

            if (!ghosts[actor_p->m_panel_index].dont_render) {
                real_ghost_p->set_render_body(true);
            }
            if (object_mgr.get_object_ptr(ghosts[real_ghost_p->m_panel_index].move_particle_handle)) {
                object_mgr.remove_object(ghosts[real_ghost_p->m_panel_index].move_particle_handle, __FILE__, 261, 0);
                ghosts[real_ghost_p->m_panel_index].move_particle_handle = 0;

                Vec3 pos = m_target.get_pos();

                trigger_appear_effect(pos);
            }
            check_for_ghost_attached_particles(real_ghost_p);
            real_ghost_p->set_bar_drawing(1);
            m_state_fp = &AIGhost::init_stand_wait;
            ghosts[actor_p->m_panel_index].moving = 0;
            if (ghosts[actor_p->m_panel_index].cursor_moveto_handle) {
                object_mgr.remove_object(ghosts[actor_p->m_panel_index].cursor_moveto_handle, __FILE__, 277, 0);
            }
            if (m_move_loop_sfx_handle != -1) {
                sound_mgr.platform_stop_looped_sfx(m_move_loop_sfx_handle);
                m_move_loop_sfx_handle = -1;
            }
            sound_mgr.play_sfx(SFX_UI_GHOSTMOVE_END, 1.0f, false);
            return;
        }
    } else if (ghosts[actor_p->m_panel_index].movement_type == 1) {
        Actor *actor_p = get_parent_actor();

        if (m_move_loop_sfx_handle == -1) {
            if (m_move_start_sfx_handle != -1) {
                if (sound_mgr.has_sfx_channel_finished(m_move_start_sfx_handle)) {
                    m_move_start_sfx_handle = -1;
                    m_move_loop_sfx_handle = sound_mgr.play_sfx(SFX_UI_GHOSTMOVE_LOOP, 1.0f, true);
                }
            }
        }

        Vec3 dir;
        Vec3 target;

        target = m_target.get_pos();
        dir = target - actor_p->get_pos();
        dir.normalize();

        Vec3 pos = actor_p->get_pos();

        pos += dir * (actor_p->m_move_rate * 4.0f);
        actor_p->teleport(pos);

        if (pos.distance(target) < 5.0f) {
            Actor *actor_p = get_parent_actor();

            actor_stop_findpath();
            actor_p->teleport(m_target.get_pos());

            Npc *real_ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[actor_p->m_panel_index].npc_handle);

            if (!ghosts[actor_p->m_panel_index].dont_render) {
                real_ghost_p->set_render_body(true);
            }
            if (object_mgr.get_object_ptr(ghosts[real_ghost_p->m_panel_index].move_particle_handle)) {
                object_mgr.remove_object(ghosts[real_ghost_p->m_panel_index].move_particle_handle, __FILE__, 349, 0);
                ghosts[real_ghost_p->m_panel_index].move_particle_handle = 0;

                Vec3 pos = m_target.get_pos();

                trigger_appear_effect(pos);
            }
            check_for_ghost_attached_particles(real_ghost_p);
            real_ghost_p->set_bar_drawing(1);
            m_state_fp = &AIGhost::init_stand_wait;
            // the room that it is in now
            {
                Vec4 pos = actor_p->get_pos();
                Vec4 pos2 = pos;
                Vec4 intersection;

                pos.y += 10.0f;
                pos2.y -= 10.0f;

                zone_polygon_s *zone_poly_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
                int room = zone_poly_p->room;
                int floor = zone_poly_p->floor;

                ghosts[actor_p->m_panel_index].floor = floor;
                ghosts[actor_p->m_panel_index].room = room;
                printf("Move Fl:%d Rm:%d\n", floor, room);
            }
            ghosts[actor_p->m_panel_index].moving = 0;
            object_mgr.remove_object(ghosts[actor_p->m_panel_index].cursor_moveto_handle, __FILE__, 381, 0);
            if (m_move_loop_sfx_handle != -1) {
                sound_mgr.platform_stop_looped_sfx(m_move_loop_sfx_handle);
                m_move_loop_sfx_handle = -1;
            }
            sound_mgr.play_sfx(SFX_UI_GHOSTMOVE_END, 1.0f, false);
            return;
        }
    } else {
        Actor *actor_p = get_parent_actor();

        actor_stop_findpath();
        actor_p->teleport(m_target.get_pos());

        Vec3 pos = m_target.get_pos();

        trigger_appear_effect(pos);

        Npc *real_ghost_p = (Npc *) object_mgr.get_object_ptr(ghosts[actor_p->m_panel_index].npc_handle);

        if (!ghosts[actor_p->m_panel_index].dont_render) {
            real_ghost_p->set_render_body(true);
        }
        if (object_mgr.get_object_ptr(ghosts[real_ghost_p->m_panel_index].move_particle_handle)) {
            object_mgr.remove_object(ghosts[real_ghost_p->m_panel_index].move_particle_handle, __FILE__, 421, 0);
            ghosts[real_ghost_p->m_panel_index].move_particle_handle = 0;
            trigger_disappear_effect((Vec3 &) real_ghost_p->get_rendered_centre());
        }
        check_for_ghost_attached_particles(real_ghost_p);
        real_ghost_p->set_bar_drawing(1);
        m_state_fp = &AIGhost::init_stand_wait;
        // the room that it is in now
        {
            Vec4 pos = actor_p->get_pos();
            Vec4 pos2 = pos;
            Vec4 intersection;

            pos.y += 10.0f;
            pos2.y -= 10.0f;

            zone_polygon_s *zone_poly_p = actor_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
            int room = zone_poly_p->room;
            int floor = zone_poly_p->floor;

            ghosts[actor_p->m_panel_index].floor = floor;
            ghosts[actor_p->m_panel_index].room = room;
            printf("Teleport Fl:%d Rm:%d\n", floor, room);
        }
        ghosts[actor_p->m_panel_index].moving = 0;
        object_mgr.remove_object(ghosts[actor_p->m_panel_index].cursor_moveto_handle, __FILE__, 452, 0);
        return;
    }

    if (m_start_ai_findpath) {
        m_start_ai_findpath = 0;
        m_state_fp = &AIGhost::init_move_to_target;
    }
}

/*
================
AIGhost::init_wait
================
*/
void AIGhost::init_wait()
{
    m_state_fp = &AIGhost::wait;
}

/*
================
AIGhost::wait

Turns to the people until there is something to do or the timer has run out
================
*/
void AIGhost::wait()
{
    actor_turn_to_human(0.04f);

    if (m_cando_p) {
        m_state_fp = &AIGhost::init_cando_anim;
        return;
    }
    if (timer_finished()) {
        m_state_fp = &AIGhost::init_stand_wait;
    }
}

/*
================
AIGhost::init_cando_anim

Begins the next step of the thing to do
================
*/
void AIGhost::init_cando_anim()
{
    process_cando();
    m_state_fp = &AIGhost::cando_anim;
}

/*
================
AIGhost::cando_anim

Waits for the end of the step, then goes on to the next one. Another thing to do begins at once
================
*/
void AIGhost::cando_anim()
{
    near_human(10000.0f);

    if (m_save_cando_p != m_last_cando_p) {
        m_state_fp = &AIGhost::init_cando_anim;
        return;
    }
    actor_turn_to_human(0.04f);
    if (check_cando_end()) {
        if (m_cando_p->type != CANDO_TERMINATE) {
            m_state_fp = &AIGhost::init_cando_anim;
            return;
        }
        force_actor_to_stand();
        m_cando_p = NULL;
        m_state_fp = &AIGhost::init_stand_wait;
        return;
    }
    if (m_start_ai_findpath) {
        m_start_ai_findpath = 0;
        m_state_fp = &AIGhost::init_move_to_target;
    }
}
