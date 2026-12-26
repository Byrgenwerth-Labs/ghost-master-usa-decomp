// Panel::render, GhostMaster/Game/Panel.cpp, 3,168 bytes. OPEN: 36 of 792 instructions differ, all from one place, the first statement of the plasm part.
// `start_x = plasm_x - max_plasm * (pscale * 8.0f) * 0.5f;` (line 3857): the original multiplies pscale by 8 (mul.s f1,f14,f22 at 0x1F86E0) and takes pscale as a copy of the
// register that was just stored (mov.s f14,f0 at 0x1F86C4). Ours knows that pscale is 1 (line 3842) and leaves the multiplication out.
// It is as if a label had stood between the lines 3842 and 3857 until late in the compiler's work: with an `if` there whose two arms are the same, the multiplication and all
// registers behind it are right, but the `if` leaves its own `lw`, and pscale is read from memory. About 45 forms were tried: the order and brackets of the product, a local for
// pscale, the conditions nested, as `?:`, as a bool, with else, switch, loops that run once, tests that are already known.
// Also tried: `scale = 1.0f;` in front of an earlier `if` or in both arms of one, and `pscale = scale;` (the copy of the register comes, but the multiplication is still left out).
// The records have one `if` more behind line 4042, with a call of an inline function in it and no code.
// It stands between Panel::execute and float where_here.

/*
================
Panel::render

Draws the whole panel: the plasm lamp, the wheels of the ghosts and the people, who calms down or is busted beyond the screen, the clock and the
texts
================
*/
void Panel::render()
{
    float frames;
    float scale;
    lbool draw_offscreen_humans;
    lbool draw_offscreen_ghosts;

    if (game.get_state() != GS_RUN_GAME) {
        return;
    }
    if (!m_active || game_paused) {
        if (g_text_box_when_paused) {
            draw_text_in_box();
        }
        return;
    }
    if (g_panel_deglitchifier) {
        g_panel_deglitchifier--;
    }
    dbg_text_set_drop_shadow(2.0f, 2.0f);
    frames = app_timer.get_frames_passed();
    reset_engine_text_z_pos();

    pscale = 1.0f;
    if (game.get_level_number() != LEVEL_GHOULROOM) {
        if (roll_on && !camera_mgr.get_cut_scene_camera_p() && !g_panel_deglitchifier) {
            float start_x;

            // The plasm: a lamp and a bar with a piece for each unit
            plasm_x = plasm_x2;
            plasm_y = plasm_y2;
            start_x = plasm_x - max_plasm * (pscale * 8.0f) * 0.5f;
            draw_panel_sprite(lantern_bar_tex_id[0], start_x + lan_x, plasm_y + lan_y, pscale, 0x80808080, 0.0f, 0, 0.0f);
            for (int i = 0; i < max_plasm; i++) {
                if (i < plasm) {
                    if (i < 3) {
                        draw_panel_sprite(lantern_bar_tex_id[4], start_x, plasm_y, pscale, 0x80808080, 0.0f, 0, 0.0f);
                    } else {
                        draw_panel_sprite(lantern_bar_tex_id[2], start_x, plasm_y, pscale, 0x80808080, 0.0f, 0, 0.0f);
                    }
                } else {
                    if (i < 3) {
                        draw_panel_sprite(lantern_bar_tex_id[3], start_x, plasm_y, pscale, 0x80808080, 0.0f, 0, 0.0f);
                    } else {
                        draw_panel_sprite(lantern_bar_tex_id[1], start_x, plasm_y, pscale, 0x80808080, 0.0f, 0, 0.0f);
                    }
                }
                start_x += pscale * 8.0f;
            }
            draw_panel_sprite(lantern_bar_tex_id[5], start_x, plasm_y, pscale, 0x80808080, 0.0f, 0, 0.0f);
            dbg_text_set_colour(0x80FFFFFF);
            dbg_text_set_pos(start_x + plasm_ax, plasm_y + plasm_ay, 0.04f);

            if (display_plasm < plasm) {
                display_plasm++;
                if (!(display_plasm & 1)) {
                    sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
                }
            } else if (display_plasm > plasm) {
                display_plasm--;
            }
        }
    }
    update_electrical_objects();

    ghost_panel_wheel_angle += (ghost_panel_slot * angle_of_ghosts - ghost_panel_wheel_angle) * (frames * 0.1f);
    human_panel_wheel_angle += (human_panel_slot * angle_of_humans - human_panel_wheel_angle) * (frames * 0.1f);
    if (panel_on) {
        x_move_rate = 0.1f;
    } else {
        x_move_rate = 0.6f;
    }
    ghost_ellip_width += (panel_on * (1 - draw_panel_side) * ELLIPSE_WIDTH_GHOST - ghost_ellip_width) * (off_on_speed * frames);
    ghost_ellip_height += (panel_on * (1 - draw_panel_side) * ELLIPSE_HEIGHT_GHOST - ghost_ellip_height) * (off_on_speed * frames);
    human_ellip_width += (panel_on * draw_panel_side * ELLIPSE_WIDTH_HUMAN - human_ellip_width) * (off_on_speed * frames);
    human_ellip_height += (panel_on * draw_panel_side * ELLIPSE_HEIGHT_HUMAN - human_ellip_height) * (off_on_speed * frames);

    scale = ghost_ellip_width / (ELLIPSE_WIDTH_GHOST / 0.4f) + 0.6f;
    if (!g_panel_deglitchifier) {
        for (int i = 0; i < num_ghosts; i++) {
            display_panel_face(ghosts[i].tex_id, ghosts_slot[i].old_bar_pos,
                    0.0f - (ELLIPSE_WIDTH_GHOST - ghost_ellip_width) * x_move_rate + ghost_x, ghost_ellip_width, ELLIPSE_HEIGHT_GHOST, scale, true, i);
        }
    }

    // What the open wheel doesn't show comes to the edge of the screen
    draw_offscreen_humans = 0;
    draw_offscreen_ghosts = 0;
    switch (select_panel_mode) {
    case PS_OFF:
        draw_offscreen_humans = 1;
        draw_offscreen_ghosts = 1;
        break;

    case PS_SELECT_GHOST:
    case PS_SELECT_GHOST_POWER:
    case PS_MOVE_GHOST:
    case PS_DANGLE_GHOST:
        draw_offscreen_humans = 1;
        break;

    case PS_SELECT_HUMAN_INFO:
    case PS_SELECT_HUMAN:
        draw_offscreen_ghosts = 1;
        break;
    }

    if (roll_on) {
        if (draw_offscreen_ghosts) {
            if (offscreen_ghost_fade != 0.0f) {
                for (int i = 0; i < num_ghosts; i++) {
                    int col = (int) offscreen_ghost_fade - 32;

                    if (col < 0) {
                        col = 0;
                    }
                    if (ghosts[i].calm_count > 0.0f && ghosts[i].calm_count < calm_alert_onscreen) {
                        float time;                      // our name
                        float calm_fade;
                        unsigned int ncol;
                        float rotate;
                        float pos_x;
                        float pos_y;
                        float real_scale;
                        float frac_rotate;
                        float frac_real_scale;
                        float frac_pos_x;
                        float frac_pos_y;

                        calm_fade = calm_alert_onscreen - (ghosts[i].calm_count + 128.0f);
                        if (calm_fade < 0.0f) {
                            col += (int) calm_fade;
                        }
                        if (col < 0) {
                            ghosts[i].offscreen_x_pos = 0.0f;
                            col = 0;
                        }
                        ncol = (col << 24) + 0x808080;

                        time = app_timer.get_total_time();

                        // The picture shakes as long as the ghost isn't calm again
                        real_scale = 0.5f;
                        pos_y = busted_y;
                        rotate = 0.0f;
                        pos_x = ghosts[i].offscreen_x_pos;
                        frac_rotate = sinf(time * rotate_shake_rate * geom3d::PI / 180.0f)
                                * ((rotate_shake_max - rotate_shake_min) * 0.5f) + 0.0f;
                        frac_real_scale = sinf(time * scale_shake_rate * geom3d::PI / 180.0f)
                                * ((scale_shake_max - scale_shake_min) * 0.5f) + 0.0f;
                        frac_pos_x = sinf(time * x_shake_rate * geom3d::PI / 180.0f)
                                * ((x_shake_max - x_shake_min) * 0.5f) + 0.0f;
                        frac_pos_y = sinf(time * y_shake_rate * geom3d::PI / 180.0f)
                                * ((y_shake_max - y_shake_min) * 0.5f) + 0.0f;
                        rotate += frac_rotate * ghosts[i].calm;
                        pos_x += frac_pos_x * ghosts[i].calm * 0.5f;
                        pos_y += frac_pos_y * ghosts[i].calm * 0.5f;
                        real_scale += frac_real_scale * ghosts[i].calm;
                        if (!g_panel_deglitchifier) {
                            draw_panel_sprite(ring_grey_id, pos_x, pos_y, real_scale, ncol, 0.0f, 0, rotate);
                            draw_panel_sprite(ghosts[i].tex_id, pos_x, pos_y, real_scale, ncol, 0.0f, 0, rotate);
                        }
                    }
                }
            }
        }
    }

    if (roll_on) {
        if (draw_offscreen_humans) {
            if (offscreen_human_fade != 0.0f) {
                for (int i = 0; i < num_humans; i++) {
                    int col = (int) offscreen_human_fade - 32;
                    float calm_fade;
                    unsigned int ncol;

                    if (col < 0) {
                        col = 0;
                    }
                    calm_fade = humans[i].busted_count - 128.0f;
                    if (calm_fade < 0.0f) {
                        col += (int) calm_fade;
                    }
                    if (col < 0) {
                        col = 0;
                    }
                    ncol = (col << 24) + 0x808080;
                    if (!g_panel_deglitchifier) {
                        if (humans[i].busted_count > 0.0f) {
                            draw_panel_sprite(ring_grey_id, humans[i].offscreen_x_pos, busted_y, 0.5f, ncol, 0.0f, 0, 0.0f);
                            draw_panel_sprite(humans[i].tex_id, humans[i].offscreen_x_pos, busted_y, 0.5f, ncol, 0.0f, 0, 0.0f);
                            if (((int) humans[i].busted_count & busted_mask) == 0) {
                                draw_panel_sprite(busted_id, humans[i].offscreen_x_pos, busted_y, 1.0f, ncol, 0.0f, 0, 0.0f);
                            }
                        }
                    }
                }
            }
        }
    }

    scale = human_ellip_width / (ELLIPSE_WIDTH_HUMAN / 0.4f) + 0.6f;
    for (int i = 0; i < num_humans; i++) {
        if (draw_panel_side) {
            if (i == human_panel_slot) {
                if (panel_on) {
                    if (humans[i].npc_handle) {
                        Actor *actor_p = (Actor *) object_mgr.get_object_ptr(humans[i].npc_handle);    // our name

                        if (actor_p) {
                            FindpathStatus *findpath_p = actor_p->get_findpath_p();    // our name

                            if (findpath_p) {
                                findpath_p->get_face_on_floor();
                                findpath_p->get_face_on_room();
                            }
                        }
                    }
                }
            }
        }

        if (human_panel_slot == i) {
            humans[i].face_size += (bigger_size_max - humans[i].face_size) * (bigger_size_rate * frames);
            if (humans[i].face_size > bigger_size_max) {
                humans[i].face_size = bigger_size_max;
            }
        } else {
            humans[i].face_size += (bigger_size_min - humans[i].face_size) * (bigger_size_rate * frames);
            if (humans[i].face_size < bigger_size_min) {
                humans[i].face_size = bigger_size_min;
            }
        }
        if (i == human_panel_slot) {
            humans[i].bar_pos = human_panel_wheel_angle + 180.0f + i * -angle_of_humans;
        } else {
            if (i < human_panel_slot) {
                humans[i].bar_pos = human_panel_wheel_angle + 180.0f + i * -angle_of_humans + bar_move_gap;
            } else {
                humans[i].bar_pos = human_panel_wheel_angle + 180.0f + i * -angle_of_humans - bar_move_gap;
            }
        }
        humans[i].old_bar_pos += (humans[i].bar_pos - humans[i].old_bar_pos) * (bar_move_rate * frames);
        if (!g_panel_deglitchifier) {
            display_panel_face(humans[i].tex_id, humans[i].old_bar_pos,
                    640.0f + (ELLIPSE_WIDTH_HUMAN - human_ellip_width) * x_move_rate + human_x, human_ellip_width, ELLIPSE_HEIGHT_HUMAN, scale, false, i);
        }
        humans[i].old_power_turn_radius +=
                (humans[i].power_turn_radius - humans[i].old_power_turn_radius) * (power_turn_radius_rate * frames);
    }

    if (!g_panel_deglitchifier) {
        if (game.get_level_number() != LEVEL_GHOULROOM && game.get_level_number() != LEVEL_MASTERCLASS) {
            render_clock();
        }
        draw_text_in_box();
        display_error_text();
    }
    dbg_text_set_drop_shadow(0.0f, 0.0f);
    if (!g_panel_deglitchifier) {
        display_help();
    }
}
