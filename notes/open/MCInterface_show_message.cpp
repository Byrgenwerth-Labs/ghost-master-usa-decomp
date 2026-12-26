// MCInterface::show_message, GhostMaster/Shared/Managers/MemCardInterface.cpp, lines 1131 to 1223. OPEN: 10 of 166 instructions, all the same thing: `flags` is in s4 and
// `flags & 4` in s3, in the original the other way round. The blocks and locals of the records are the same.
// The compiler ranks a register by its uses over the length of its life: flags has 7 in 123 instructions, `flags & 4`, which it takes out of the loop, 5 in 87: 0.1138 against
// 0.1149. Two instructions less in front of the loop or four more in it would turn it. `const lbool can_continue = flags & 4;` in front of the loop gives the right registers, but
// then its andi stands in front of that of `flags & 12` (10 instructions again), and the original computes it behind.
// Tried without effect: both print loops as while, do and for; `flags & 12` as two tests; the buttons in one condition or in two; return and break; `?:` for the text; the tail
// with continue.
// It stands behind void MCInterface::set_message_delay(float num_seconds).

/*
================
MCInterface::show_message

Shows a message until the player presses cross or triangle. Flags: 1 it goes away by itself after m_message_delay seconds, 2 it is
only drawn, for a caller that has a loop of its own, 4 only cross ends it, 8 it can be skipped with triangle, 16 nothing ends it
================
*/
void MCInterface::show_message(int flags, float y_pos, char *text_p, ...)
{
    lbool just_print = flags & 2;
    lbool use_delay = flags & 1;
    int no_control_period = 4;
    char outstr[2048];
    va_list ap;                                             // our name

    if (use_delay) {
        just_print = false;
    }

    big_font_p->set_vertical_alpha_modifiers(1.0f, 1.0f);
    if (!just_print) {
        scene_begin();
        scene_end();
    }

    va_start(ap, text_p);
    vsprintf(outstr, text_p, ap);
    va_end(ap);

    big_font_p->set_scale(1.0f, 1.0f);
    big_font_p->set_mode(FONT_FORMAT_CENTRE);
    big_font_p->set_colour(0xFFC8C8C8);

    while (true) {
        char *t_p;

        if (!just_print) {
            scene_begin();
        }
        draw_backdrop();

        big_font_p->set_pos(0.0f, y_pos);
        t_p = big_font_p->print(outstr);
        while (t_p) {
            t_p = big_font_p->print(t_p);
        }

        if (flags & (4 | 8)) {
            char *text_p;
            char *t_p;

            big_font_p->lf();
            big_font_p->lf();
            big_font_p->lf();
            if (flags & 4) {
                text_p = mc_text.get("TEXT_ID_PRESS_TO_CONTINUE");
            } else {
                text_p = mc_text.get("TEXT_ID_SAVING_PRESS_TO_SKIP");
            }
            t_p = text_p;
            do {
                t_p = big_font_p->print(t_p);
            } while (t_p);
        }

        if (just_print) {
            break;
        } else {
            scene_end();
            if (!(flags & 16)) {
                if (no_control_period) {
                    no_control_period--;
                } else {
                    if (use_delay) {
                        m_message_delay -= app_timer.get_frametime_passed_in_seconds();
                        if (m_message_delay <= 0.0f) {
                            break;
                        }
                    }
                    if (input_mgr.debug_button_hit(BUTTON_CROSS) || (!(flags & 4) && input_mgr.debug_button_hit(BUTTON_TRIANGLE))) {
                        break;
                    }
                }
            }
        }
    }
}
