// CheatMgr.cpp -- cheats: a row of buttons, entered while L1 and R1 are held, switches one on or off or lets the player change its value

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "AppTimer.h"
#include "../UI/Items/Item.h"
#include "Label.h"
#include "List.h"
#include "MiniFindpath.h"
#include "ItemText.h"
#include "LayoutObject.h"
#include "CheatMgr.h"

CheatMgr cheat_mgr;

/*
================
Cheat::set_value_ptr

The cheat changes this value in steps of inc
================
*/
void Cheat::set_value_ptr(float *value_p, float min, float max, float inc)
{
    m_flags &= ~2;
    m_value_p = value_p;
    m_value_min = min;
    m_value_max = max;
    m_value_inc = inc;
}

/*
================
Cheat::set_value_ptr

The same for a whole number. Flag 2 tells the two apart
================
*/
void Cheat::set_value_ptr(int *value_p, int min, int max, int inc)
{
    m_flags |= 2;
    m_int_value_p = value_p;
    m_value_min = min;
    m_value_max = max;
    m_value_inc = inc;
}

/*
================
CheatMgr::CheatMgr
================
*/
CheatMgr::CheatMgr() : m_button_seq_index(0), m_prev_buttons(0), m_layout_object_p(NULL), m_menu_group_p(NULL)
{
    m_label_text[0] = '\0';
    m_current_label_p = NULL;
    m_label_timer = 0.0f;
    m_menu_p = NULL;
    m_cheat_fence_p = NULL;
    m_entering_cheat = false;
    m_current_cheat_p = NULL;

    m_repeat_rate = 0.1f;
    m_repeat_delay = 0.3f;
    m_repeat_timer = app_timer.get_total_time();
    m_repeat_next = false;
}

/*
================
CheatMgr::set_layout_object

The menus that the text about a cheat is to be shown in. Removes it from the old ones; NULL shows none
================
*/
void CheatMgr::set_layout_object(LayoutObject *layout_object_p)
{
    if (m_layout_object_p && m_current_label_p) {
        m_layout_object_p->remove(m_current_label_p);
        m_current_label_p = NULL;
    }
    m_layout_object_p = layout_object_p;
}

/*
================
CheatMgr::set_menu_group
================
*/
void CheatMgr::set_menu_group(Layout *menu_group_p)
{
    m_menu_group_p = menu_group_p;
}

/*
================
CheatMgr::add_cheat

Adds a cheat that changes a value. button_seq_p has a letter for each button: Y triangle, B circle, A cross, X square.
Returns NULL when another cheat has the same buttons
================
*/
Cheat *CheatMgr::add_cheat(const RawText &desc, const char *button_seq_p, float *value_p, float min, float max, float inc)
{
    for (List<Cheat *>::Element *elem_p = m_cheats.Head(); elem_p->Item; elem_p = elem_p->Next) {
        Cheat *cheat_p = elem_p->Item;

        if (strcasecmp(cheat_p->m_button_seq_p, button_seq_p) == 0) {
            return NULL;
        }
    }

    Cheat *new_cheat_p = new Cheat(desc, button_seq_p);         // our name

    new_cheat_p->set_value_ptr(value_p, min, max, inc);
    m_cheats.AddToTail(new_cheat_p);
    return new_cheat_p;
}

/*
================
CheatMgr::add_cheat

The same for a whole number
================
*/
Cheat *CheatMgr::add_cheat(const RawText &desc, const char *button_seq_p, int *int_value_p, int min, int max, int inc)
{
    Cheat *cheat_p = add_cheat(desc, button_seq_p, (float *) NULL, 0.0f, 100.0f, 1.0f);

    if (cheat_p) {
        cheat_p->set_value_ptr(int_value_p, min, max, inc);
    }
    return cheat_p;
}

/*
================
CheatMgr::add_cheat

Adds a cheat that is on or off, as *enabled_p says now. cheat_fn, if there is one, is called at each change
================
*/
Cheat *CheatMgr::add_cheat(const RawText &desc, const char *button_seq_p, bool *enabled_p, cheat_callback cheat_fn)
{
    Cheat *cheat_p = add_cheat(desc, button_seq_p, (float *) NULL, 0.0f, 100.0f, 1.0f);

    if (cheat_p) {
        cheat_p->set_enabled_ptr(enabled_p);
        cheat_p->m_flags &= ~1;
        if (*enabled_p == true) {
            cheat_p->m_flags |= 1;
        }
        if (cheat_fn) {
            cheat_p->add_listener(cheat_fn);
        }
    }
    return cheat_p;
}

/*
================
CheatMgr::remove_cheats

Removes the cheats that were added since set_fence, or all when there is no fence
================
*/
void CheatMgr::remove_cheats()
{
    List<Cheat *>::Element *fence_p = m_cheat_fence_p ? m_cheat_fence_p : m_cheats.Head();

    while (m_cheats.Tail() != fence_p) {
        m_cheats.RemoveTail();
    }
}

/*
================
CheatMgr::set_fence

The cheats that are there now stay at the next remove_cheats
================
*/
void CheatMgr::set_fence()
{
    m_cheat_fence_p = m_cheats.Tail();
}

/*
================
CheatMgr::clear_fence
================
*/
void CheatMgr::clear_fence()
{
    m_cheat_fence_p = NULL;
}

/*
================
CheatMgr::execute

While L1 and R1 are held, takes up to four buttons and looks for the cheat that has them. Left and right change the value of the
cheat found last. What happens is shown for three seconds
================
*/
void CheatMgr::execute()
{
    int buttons = input_mgr.repeatable_button_down_with_analog(LayoutObject::get_input_handle(), -1);
    bool left_flipper_pressed = (buttons & BUTTON_L1) != 0;
    bool right_flipper_pressed = (buttons & BUTTON_R1) != 0;

    if (!m_current_label_p && m_layout_object_p) {
        m_current_label_p = new Label(NULL);
        m_current_label_p->set_pos(0.0f, 20.0f, 0.0f);
        m_current_label_p->set_align_centre();
        m_current_label_p->set_flash(true);
        m_current_label_p->set_flag(ITEM_OWN_PLACE);
        m_current_label_p->hide(true);
        m_layout_object_p->add(m_current_label_p);
    }

    if (!m_current_cheat_p || !m_entering_cheat) {
        m_repeat_timer = app_timer.get_total_time();
        m_repeat_next = false;
    }

    m_entering_cheat = false;
    if (left_flipper_pressed && right_flipper_pressed) {
        bool update_label = false;
        char c = 0;

        m_entering_cheat = true;

        if ((buttons & BUTTON_TRIANGLE) && !(m_prev_buttons & BUTTON_TRIANGLE)) {
            c = 'Y';
        } else if ((buttons & BUTTON_CIRCLE) && !(m_prev_buttons & BUTTON_CIRCLE)) {
            c = 'B';
        } else if ((buttons & BUTTON_CROSS) && !(m_prev_buttons & BUTTON_CROSS)) {
            c = 'A';
        } else if ((buttons & BUTTON_SQUARE) && !(m_prev_buttons & BUTTON_SQUARE)) {
            c = 'X';
        }

        if (c && m_button_seq_index != 4) {
            m_button_seq[m_button_seq_index++] = c;
            m_button_seq[m_button_seq_index] = '\0';

            for (List<Cheat *>::Element *elem_p = m_cheats.Head(); elem_p->Item; elem_p = elem_p->Next) {
                Cheat *cheat_p = elem_p->Item;

                if (strcasecmp(cheat_p->m_button_seq_p, m_button_seq) == 0) {
                    m_current_cheat_p = cheat_p;
                    m_current_cheat_p->m_flags ^= 1;
                    if (m_current_cheat_p->m_cheat_callback) {
                        m_current_cheat_p->m_cheat_callback(m_current_cheat_p);
                    }
                    if (m_current_cheat_p->m_enabled_p) {
                        *m_current_cheat_p->m_enabled_p = m_current_cheat_p->m_flags & 1;
                    }
                    if (get_random_number(10.0f) == 0.0f) {
                        sound_mgr.play_sfx(SFX_MORTAL_FART);
                    } else {
                        sound_mgr.play_sfx(SFX_UI_SELECT);
                    }
                    m_button_seq_index = 0;
                    update_label = true;
                    break;
                }
            }
        }

        if (m_current_cheat_p) {
            if (((m_current_cheat_p->m_flags & 2) && m_current_cheat_p->m_int_value_p) || m_current_cheat_p->m_value_p) {
                if (buttons & (BUTTON_LEFT | BUTTON_RIGHT)) {
                    if (m_repeat_rate == 0.0f || m_repeat_timer - app_timer.get_total_time() <= 0.0f) {
                        m_repeat_timer = app_timer.get_total_time() + (m_repeat_next ? m_repeat_rate : m_repeat_delay);
                        m_repeat_next = true;

                        float dir = m_current_cheat_p->m_value_inc;

                        if (buttons & BUTTON_LEFT) {
                            dir = -dir;
                        }
                        if (m_current_cheat_p->m_flags & 2) {
                            int new_int_value = *m_current_cheat_p->m_int_value_p + (int) dir;

                            if (new_int_value >= m_current_cheat_p->m_value_min && new_int_value <= m_current_cheat_p->m_value_max) {
                                *m_current_cheat_p->m_int_value_p = new_int_value;
                                sound_mgr.play_sfx(SFX_UI_SCOREUP);
                            } else {
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            }
                        } else {
                            float new_value = *m_current_cheat_p->m_value_p + dir;

                            if (new_value >= m_current_cheat_p->m_value_min && new_value <= m_current_cheat_p->m_value_max) {
                                *m_current_cheat_p->m_value_p = new_value;
                                sound_mgr.play_sfx(SFX_UI_SCOREUP);
                            } else {
                                sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                            }
                        }
                        update_label = true;
                    }
                } else {
                    m_repeat_timer = app_timer.get_total_time();
                    m_repeat_next = false;
                }
            }
        }

        if (update_label) {
            if ((m_current_cheat_p->m_flags & 2) && m_current_cheat_p->m_int_value_p) {
                sprintf(m_label_text, "Cheat '%s' (%d)", m_current_cheat_p->m_desc.get(), *m_current_cheat_p->m_int_value_p);
            } else if (m_current_cheat_p->m_value_p) {
                // BUG: %d for a float
                sprintf(m_label_text, "Cheat '%s' (%d)", m_current_cheat_p->m_desc.get(), *m_current_cheat_p->m_value_p);
            } else {
                sprintf(m_label_text, "Cheat '%s' %s", m_current_cheat_p->m_desc.get(), m_current_cheat_p->m_flags & 1 ? "enabled" : "disabled");
            }
            m_current_label_p->set_text(RawText(m_label_text));
            m_current_label_p->show(true);
            m_label_timer = 3.0f;
        }
    } else {
        m_button_seq_index = 0;
        m_current_cheat_p = NULL;
    }

    if (m_label_timer > 0.0f) {
        m_label_timer -= app_timer.get_frametime_passed_in_seconds();
        if (m_label_timer <= 0.0f) {
            m_current_label_p->hide(true);
        }
    }

    m_prev_buttons = buttons;
}
