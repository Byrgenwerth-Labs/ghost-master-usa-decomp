// Menu.cpp -- a menu of selectable items, with focus indicators, sound effects and scrolling

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "MiniFindpath.h"
#include "Animator.h"
#include "AppTimer.h"
#include "objectmgr.h"
#include "geom3d.h"
#include "ItemText.h"
#include "List.h"
#include "Item.h"
#include "Menu.h"

/*
================
Menu::Menu

A menu with focus indicators has two hands that point at the item with the focus
================
*/
Menu::Menu(LayoutMgr *layout_mgr_p, bool has_focus_indicators) : Item(layout_mgr_p)
{
    m_focus_fx_handle = 0;
    m_focus_fx_name_p = NULL;

    m_focus_indicator_1_p = m_focus_indicator_2_p = m_focus_highlight_p = NULL;

    m_old_focus_item_p = NULL;
    m_default_focus_item_p = NULL;

    if (has_focus_indicators) {
        set_flag(MENU_HAS_FOCUS_INDICATORS);
        add_focus_indicators();
    }

    m_movement_type = 1;
    m_movement_listener_callback = NULL;

    m_focus_sfx = SFX_UI_SELECT;
    m_select_sfx = SFX_UI_SELECT;

    m_repeat_rate = 0.0f;
    m_repeat_timer = 0.0f;
    m_repeat_next = false;
}

/*
================
Menu::~Menu
================
*/
Menu::~Menu()
{
    activate_fx(NULL);
}

/*
================
Menu::add

Adds a label with that text
================
*/
Label *Menu::add(int id, const Text &text)
{
    Label *item_p = new Label(id, text, NULL);

    item_p->set_scale(1.0f);
    add(item_p);
    return item_p;
}

/*
================
Menu::add

Adds a label for each text of the table, which ends with an empty one. Their ids count up from first_id
================
*/
void Menu::add(int first_id, const RawText *text_p)
{
    while (!text_p->is_empty()) {
        add(first_id++, Text(*text_p++));
    }
}

/*
================
Menu::remove_all

The two hands are items of the menu, too, and come back
================
*/
void Menu::remove_all()
{
    remove_focus();
    activate_fx(NULL);
    clear();
    if (m_focus_indicator_1_p) {
        add_focus_indicators();
    }
}

/*
================
Menu::set_area_start

Scrolling moves the menu, so it remembers where it began
================
*/
void Menu::set_area_start(float x, float y)
{
    m_orig_pos.set(x, y, 0.0f);
    Item::set_area_start(x, y);
}

/*
================
Menu::activate

Puts every item into the state that it would have reached after a while: size, colour and place. For the places the whole tree is
worked out once without the buttons
================
*/
void Menu::activate(Item *item_p, bool exclusive)
{
    bool old_ignore_input;                              // our name

    Item::activate(item_p, exclusive);
    activate_fx(get_focus());

    if (m_default_focus_item_p) {
        remove_focus();
        set_focus(m_default_focus_item_p);
    }

    for (ItemIter iter = begin(); iter != end(); ++iter) {
        Item *child_p = *iter;                          // our name

        if (!child_p->test_flag(ITEM_NO_FOCUS)) {
            child_p->set_flag(ITEM_REALIGN);
            child_p->clear_flag(ITEM_ANIM_SCALE);

            if (child_p != get_focus()) {
                child_p->set_scale(1.0f);
                child_p->set_colour_anim_value(0.0f);
            } else {
                if (test_flag(MENU_HAS_FOCUS_INDICATORS)) {
                    child_p->set_scale(1.25f);
                }
                child_p->set_colour_anim_value(1.0f);
            }
        }
    }

    old_ignore_input = get_ignore_input();
    set_ignore_input(true);
    get_root()->process();
    set_ignore_input(old_ignore_input);

    if (m_focus_indicator_1_p) {
        m_focus_indicator_1_p->clear_flag(ITEM_ANIM_POS);
    }
    if (m_focus_indicator_2_p) {
        m_focus_indicator_2_p->clear_flag(ITEM_ANIM_POS);
    }
    position_attachments(get_focus(), true);
}

/*
================
Menu::set_focus

The first item to get the focus has its colour at once
================
*/
bool Menu::set_focus(Item *item_p)
{
    Item *old_focus_item_p = get_focus();               // our name

    if (ItemContainer::set_focus(item_p)) {
        if (!old_focus_item_p) {
            item_p->set_colour_anim_value(1.0f);
        }
        return true;
    }
    return false;
}

/*
================
Menu::process

When the focus has changed the menu scrolls as far as it takes to see the item. Then the buttons move the focus, or tell the item
that it has been chosen
================
*/
bool Menu::process()
{
    if (!Item::process()) {
        return false;
    }

    if (m_focus_changed) {
        Item *focus_item_p = get_focus();                   // our name

        if (focus_item_p && !test_flag(MENU_NO_SCROLL)) {
            Vec3 new_item_pos = focus_item_p->get_pos();
            Vec3 new_item_size = focus_item_p->get_end_size();
            Vec3 menu_pos = get_pos();
            Vec3 menu_size = get_end_size();
            float diff;

            diff = menu_pos.y + new_item_pos.y + new_item_size.y - (m_orig_pos.y + menu_size.y);
            if (diff > 0.0f) {
                menu_pos.y -= diff + 1.0f;
                set_end_pos(menu_pos, 0.25f);
            }

            diff = menu_pos.y + new_item_pos.y - m_orig_pos.y;
            if (diff < 0.0f) {
                menu_pos.y -= diff;
                set_end_pos(menu_pos, 0.25f);
            }

            diff = menu_pos.x + new_item_pos.x + new_item_size.x - (m_orig_pos.x + menu_size.x);
            if (diff > 0.0f) {
                menu_pos.x -= diff + 1.0f;
                set_end_pos(menu_pos, 0.25f);
            }

            diff = menu_pos.x + new_item_pos.x - m_orig_pos.x;
            if (diff < 0.0f) {
                menu_pos.x -= diff;
                set_end_pos(menu_pos, 0.25f);
            }
        }

        position_attachments(get_focus(), m_old_focus_item_p == NULL);
        if (get_focus() && !get_focus()->test_flag(ITEM_ANIM_MASK)) {
            m_focus_changed = false;
        }
    }

    if (get_focus() && !get_ignore_input()) {
        Item *new_focus_item_p = get_focus();
        int (*get_button_pressed)(int) = m_repeat_rate != 0.0f ? get_repeatable_button_down_with_analog : get_button_hit_with_analog;

        if (get_button_pressed(BUTTON_LEFT)) {
            if (m_movement_type == 1) {
                get_focus()->send_action_msg(4, false);
            } else {
                new_focus_item_p = find_nearest_item_in_dir(get_focus(), geom3d::PI);
            }
        } else if (get_button_pressed(BUTTON_RIGHT)) {
            if (m_movement_type == 1) {
                get_focus()->send_action_msg(5, false);
            } else {
                new_focus_item_p = find_nearest_item_in_dir(get_focus(), 0.0f);
            }
        } else if (get_button_pressed(BUTTON_UP)) {
            new_focus_item_p = find_nearest_item_in_dir(get_focus(), -geom3d::HALF_PI);
        } else if (get_button_pressed(BUTTON_DOWN)) {
            new_focus_item_p = find_nearest_item_in_dir(get_focus(), geom3d::HALF_PI);
        }

        if (new_focus_item_p != get_focus() && new_focus_item_p) {
            if (m_repeat_rate == 0.0f || m_repeat_timer - app_timer.get_total_time() <= 0.0f) {
                m_repeat_timer = app_timer.get_total_time() + (m_repeat_next ? m_repeat_rate : m_repeat_delay);
                set_focus(new_focus_item_p);
                if (m_repeat_next) {
                    new_focus_item_p->set_colour_anim_value(1.0f);
                }
                m_repeat_next = true;
            }
        } else {
            m_repeat_timer = app_timer.get_total_time();
            m_repeat_next = false;
        }

        if (get_button_hit_with_analog(BUTTON_CROSS)) {
            if (get_focus()) {
                get_focus()->send_action_msg(0, false);
                if (m_select_sfx != -1) {
                    sound_mgr.play_sfx(m_select_sfx);
                }
            }
        }
    }

    return post_process();
}

/*
================
Menu::display

The items are only seen within the area where the menu began, however far it has scrolled
================
*/
bool Menu::display()
{
    if (!test_flag(MENU_NO_SCROLL)) {
        Vec3 pos = get_client_pos() + m_orig_pos;
        Vec3 size = get_size();

        set_viewport_for_children(pos, size);
        set_viewport_outer_shade_band_size(40.0f);
    }

    return Item::display();
}

/*
================
Menu::on_focus_change

The item with the focus is a quarter larger
================
*/
bool Menu::on_focus_change(Item *item_p)
{
    if (test_flag(MENU_HAS_FOCUS_INDICATORS)) {
        if (item_p) {
            if (get_focus()) {
                item_p->set_end_scale(1.25f, 0.3f);
            } else {
                item_p->set_scale(1.25f);
            }
        }

        if (get_focus()) {
            if (item_p) {
                get_focus()->set_end_scale(1.0f, 0.3f);
            } else {
                get_focus()->set_scale(1.0f);
            }
        }
    }

    if (get_focus() && item_p) {
        if (m_focus_sfx != -1) {
            sound_mgr.play_sfx(m_focus_sfx);
        }
    }

    m_focus_changed = true;
    m_old_focus_item_p = get_focus();

    return true;
}

/*
================
Menu::on_layout_refresh
================
*/
void Menu::on_layout_refresh()
{
    position_attachments(get_focus(), true);
}

/*
================
Menu::position_attachments

Puts the two hands beside the item with the focus. Unless it has to be instantly, they take a quarter of a second for the way.
Without such an item they are hidden
================
*/
void Menu::position_attachments(Item *item_p, bool instantly)
{
    activate_fx(item_p);

    if (item_p) {
        m_focus_indicator_1_anim_count = m_focus_indicator_2_anim_count = 0;

        if (m_focus_indicator_1_p) {
            Vec3 pos = item_p->get_pos();

            pos.x -= m_focus_indicator_1_p->get_size().x;
            pos.y -= item_p->get_end_scale().y * 16.0f;
            m_focus_indicator_1_p->show(true);
            if (instantly) {
                m_focus_indicator_1_p->set_pos(pos);
            }
            m_focus_indicator_1_p->set_end_pos(pos, 0.25f);
        }

        if (m_focus_indicator_2_p) {
            Vec3 pos = item_p->get_pos();

            pos.x += item_p->get_size().x;
            pos.y -= item_p->get_end_scale().y * 16.0f;
            m_focus_indicator_2_p->show(true);
            if (instantly) {
                m_focus_indicator_2_p->set_pos(pos);
            }
            m_focus_indicator_2_p->set_end_pos(pos, 0.25f);
        }
    } else {
        if (m_focus_indicator_1_p) {
            m_focus_indicator_1_p->hide(true);
        }
        if (m_focus_indicator_2_p) {
            m_focus_indicator_2_p->hide(true);
        }
        if (m_focus_highlight_p) {
            m_focus_highlight_p->hide(true);
        }
    }
}

/*
================
Menu::set_focus_fx

The name of a particle effect that plays at the item with the focus
================
*/
void Menu::set_focus_fx(const char *name_p)
{
    m_focus_fx_name_p = (char *) name_p;
    activate_fx(get_focus());
}

/*
================
Menu::activate_fx

Ends the effect and starts it anew at the first child of item_p
================
*/
void Menu::activate_fx(Item *item_p)
{
    if (m_focus_fx_handle) {
        ParticleSystem *psys_p = (ParticleSystem *) object_mgr.get_object_ptr(m_focus_fx_handle);   // our name

        if (psys_p) {
            object_mgr.remove_object(psys_p, __FILE__, 603, 0);
        }
        m_focus_fx_handle = 0;
    }

    if (m_focus_fx_name_p && item_p) {
        Item *child_item_p = NULL;

        for (ItemIter item_iter = item_p->begin(); item_iter != item_p->end(); ++item_iter) {
            child_item_p = *item_iter;
            break;
        }

        if (child_item_p) {
            m_focus_fx_handle = run_effect(m_focus_fx_name_p, child_item_p->get_pos(), NULL);
        }
    }
}

/*
================
Menu::add_focus_indicators
================
*/
void Menu::add_focus_indicators()
{
    m_focus_indicator_1_p = new Image("StandAloneTex\\Point_HandR", 1, -1);
    m_focus_indicator_1_p->set_flag(ITEM_ALIGN_RIGHT | ITEM_ALIGN_FREELY | ITEM_NO_LAYOUT | ITEM_NO_FOCUS | ITEM_NO_VIEWPORT);
    add(m_focus_indicator_1_p)->set_id(32000);
    m_focus_indicator_1_p->add_action_listener(on_focus_indicator_action, this);

    m_focus_indicator_2_p = new Image("StandAloneTex\\Point_Hand", 1, -1);
    m_focus_indicator_2_p->set_flag(ITEM_ALIGN_FREELY | ITEM_NO_LAYOUT | ITEM_NO_FOCUS | ITEM_NO_VIEWPORT);
    add(m_focus_indicator_2_p)->set_id(32001);
    m_focus_indicator_2_p->add_action_listener(on_focus_indicator_action, this);
}

/*
================
Menu::on_focus_indicator_action

A hand that has arrived goes 30 to the other side again: they point at the item with the focus by going to and fro
================
*/
void Menu::on_focus_indicator_action(Item *item_p, int action)
{
    Menu *menu_p = (Menu *) item_p->get_user_data();

    if (menu_p->get_focus() && menu_p->get_focus()->test_flag(ITEM_ANIM_MASK)) {
        return;
    }

    if (item_p == menu_p->m_focus_indicator_1_p) {
        if (!(menu_p->m_focus_indicator_1_anim_count & 1)) {
            menu_p->position_attachments(menu_p->get_focus(), true);
        }

        Vec3 pos = menu_p->m_focus_indicator_1_p->get_pos();

        pos.x += (menu_p->m_focus_indicator_1_anim_count & 1) ? 30.0f : -30.0f;
        menu_p->m_focus_indicator_1_p->set_end_pos(pos, 1.0f);
        menu_p->m_focus_indicator_1_anim_count++;
    } else if (item_p == menu_p->m_focus_indicator_2_p) {
        Vec3 pos = menu_p->m_focus_indicator_2_p->get_pos();

        pos.x += (menu_p->m_focus_indicator_2_anim_count & 1) ? -30.0f : 30.0f;
        menu_p->m_focus_indicator_2_p->set_end_pos(pos, 1.0f);
        menu_p->m_focus_indicator_2_anim_count++;
    }
}

/*
================
Menu::find_nearest_item_in_dir

The item that gets the focus when the player goes from item_p in the direction of angle: 0 is right, half pi down. In a list, type 1
down and type 2 across, it is the one before or behind; from the ends it goes round to the other end. Otherwise it is the nearest
item in that half of the screen. A listener can choose for itself
================
*/
Item *Menu::find_nearest_item_in_dir(Item *item_p, float angle)
{
    Item *nearest_item_p = NULL;
    float best_heuristic = 1e9f;

    if (m_movement_listener_callback) {
        Item *chosen_item_p = m_movement_listener_callback(item_p, angle);

        if (chosen_item_p) {
            return chosen_item_p;
        }
    }

    if (m_movement_type == 1 || m_movement_type == 2) {
        ItemIter item_iter;
        float angle_prev;
        float angle_next;

        for (item_iter = begin(); item_iter != end(); ++item_iter) {
            if (*item_iter == item_p) {
                break;
            }
        }

        if (m_movement_type == 1) {
            angle_prev = -geom3d::HALF_PI;
            angle_next = geom3d::HALF_PI;
        } else {
            angle_prev = geom3d::PI;
            angle_next = 0.0f;
        }

        if (angle == angle_prev) {
            bool at_beginning = item_iter == begin();

            while (!at_beginning && (*--item_iter)->test_flag(ITEM_NO_FOCUS)) {
                if (item_iter == begin()) {
                    at_beginning = true;
                }
            }

            if (at_beginning) {
                // BUG: it goes back two steps each time
                for (item_iter = end(); item_iter-- != begin(); --item_iter) {
                    if (!(*item_iter)->test_flag(ITEM_NO_FOCUS)) {
                        break;
                    }
                }
            }
        } else if (angle == angle_next) {
            // BUG: one step only, also when the next item can't get the focus
            ++item_iter;
            if (item_iter == end()) {
                for (item_iter = begin(); item_iter != end(); ++item_iter) {
                    if (!(*item_iter)->test_flag(ITEM_NO_FOCUS)) {
                        break;
                    }
                }
            }
        }
        return *item_iter;
    }

    for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
        Item *other_item_p = *item_iter;                    // our name

        other_item_p->m_debug__angle_at = 99999.0f;
        if (other_item_p != item_p && !other_item_p->test_flag(ITEM_NO_FOCUS)) {
            Vec3 pos = item_p->get_pos();
            Vec3 pos2 = other_item_p->get_pos();
            Vec3 delta = pos2 - pos;
            float angle_at = atan2f(delta.y, delta.x);
            float angle_diff = angle_at - angle;

            other_item_p->m_debug__angle_at = angle_at;
            if (angle_diff < 0.0f) {
                angle_diff = -angle_diff;
            }
            if (angle_diff > geom3d::HALF_PI) {
                continue;
            }

            float heuristic = pos.distance(pos2);           // our name

            if (heuristic < best_heuristic) {
                best_heuristic = heuristic;
                nearest_item_p = other_item_p;
            }
        }
    }

    return nearest_item_p;
}

/*
================
Menu::add_movement_listener

The callback chooses where the focus goes. Returns false when there is one already
================
*/
bool Menu::add_movement_listener(Item *(*mlc)(Item *, float))
{
    if (!m_movement_listener_callback) {
        m_movement_listener_callback = mlc;
        return true;
    }
    return false;
}
