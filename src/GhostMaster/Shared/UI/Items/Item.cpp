// Item.cpp -- what everything in a menu can do: hold other items, have the focus, move, turn and grow, take part in the input

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "../Items/Item.h"
#include "List.h"
#include "LayoutMgr.h"
#include "Vector.h"
#include "Animator.h"
#include "ItemColour.h"
#include "AppTimer.h"
#include "Font.h"
#include "LayoutObject.h"
#include "Image.h"

bool ItemContainer::m_is_safe_to_remove_items = true;
Vec3 Item::m_g_client_pos(0.0f, 0.0f, 0.0f);
bool Item::m_g_viewport_set = false;
bool Item::m_g_set_viewport_for_children = false;
Vec3 Item::m_g_viewport_start;
Vec3 Item::m_g_viewport_size;
float Item::m_g_viewport_outer_shade_band_size = 40.0f;
bool Item::m_g_ignore_input = false;

/*
================
ItemContainer::ItemContainer

Takes over layout_mgr_p, which may be NULL, and deletes it at its end
================
*/
ItemContainer::ItemContainer(LayoutMgr *layout_mgr_p)
{
    m_layout_mgr_p = NULL;
    set_layout_manager(layout_mgr_p);
    set_safe_to_remove_items();
    clear();
    m_focus_item_p = NULL;
    remove_focus();
}

/*
================
ItemContainer::~ItemContainer
================
*/
ItemContainer::~ItemContainer()
{
    remove_layout_manager();
}

/*
================
ItemContainer::add

Puts the item at the end and returns it. The first one that can have the focus gets it. An item without ITEM_NO_LAYOUT
or ITEM_OWN_PLACE is placed by the layout manager when this container is processed next, or at the container's own place when there is none
================
*/
Item *ItemContainer::add(Item *item_p)
{
    m_items.AddToTail(item_p);
    if (!get_focus() && !item_p->test_flag(ITEM_NO_FOCUS)) {
        set_focus(item_p);
    }
    if (!item_p->test_flag(ITEM_NO_LAYOUT | ITEM_OWN_PLACE)) {
        if (get_layout_manager()) {
            get_layout_manager()->set_flag(LAYOUT_CHANGED);
        } else {
            item_p->set_pos(0.0f, 0.0f, 0.0f);
        }
    }
    return item_p;
}

/*
================
ItemContainer::remove

Takes the item out and deletes it, if delete_item is set. While the items are being processed it is only marked, and
Item::post_process removes it
================
*/
void ItemContainer::remove(List<Item *>::Element *elem_p, bool delete_item)
{
    if (m_is_safe_to_remove_items) {
        if (elem_p->Item == get_focus()) {
            remove_focus();
        }
        if (delete_item) {
            delete elem_p->Item;
        }
        elem_p->Remove();
    } else {
        elem_p->Item->set_flag(ITEM_REMOVE);
    }
}

/*
================
ItemContainer::clear

Takes all items out. While the items are being processed they are marked, to be removed and deleted later
================
*/
void ItemContainer::clear()
{
    if (!m_is_safe_to_remove_items) {
        for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
            remove(*item_iter);
        }
    } else {
        m_items.Reset();
    }
}

/*
================
ItemContainer::get

Finds the item's element of the list. NULL when it isn't in this container
================
*/
List<Item *>::Element *ItemContainer::get(Item *item_p) const
{
    for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
        if (*item_iter == item_p) {
            return item_iter.get_element();
        }
    }
    return NULL;
}

/*
================
ItemContainer::get

Finds the first item with this id
================
*/
List<Item *>::Element *ItemContainer::get(int id) const
{
    for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
        if ((*item_iter)->get_id() == id) {
            return item_iter.get_element();
        }
    }
    return NULL;
}

/*
================
ItemContainer::set_focus

Gives the item the focus, or nobody when it is NULL. The one that loses it gets message 2, the new one message 1. false when it
has the focus already or on_focus_change is against it
================
*/
bool ItemContainer::set_focus(Item *item_p)
{
    if (m_focus_item_p != item_p && on_focus_change(item_p)) {
        if (m_focus_item_p) {
            m_focus_item_p->send_action_msg(2, true);
        }
        m_focus_item_p = item_p;
        if (m_focus_item_p) {
            m_focus_item_p->send_action_msg(1, false);
        }
        return true;
    }
    return false;
}

/*
================
ItemContainer::set_focus

Gives the item with this id the focus. false when there is none, too
================
*/
bool ItemContainer::set_focus(int id)
{
    List<Item *>::Element *elem_p = get(id);

    if (elem_p) {
        Item *item_p = elem_p->Item;

        if (item_p) {
            return set_focus(item_p);
        }
    }
    return false;
}

/*
================
Item::Item
================
*/
Item::Item(LayoutMgr *layout_mgr_p) : ItemContainer(layout_mgr_p)
{
    m_flags = 0;
    m_action_listener_callback = NULL;
    m_user_data_p = NULL;
    set_colour(0xFFB0B0B0);
    set_focus_colour(0xFFFFFFFF);
    set_colour_anim_value(0.0f);
    set_colour_anim(5.0f, 1.25f);
    set_scale(1.0f);
    set_rot(0.0f, 0.0f, 0.0f);
    set_parent(NULL);
    m_debug__angle_at = 99999.0f;
}

/*
================
Item::~Item

Deletes the items in it, too
================
*/
Item::~Item()
{
    remove_background_image();
    for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
        delete *item_iter;
    }
}

/*
================
Item::init

Clears all flags and takes the whole screen
================
*/
void Item::init(int id)
{
    reset_flags();
    set_id(id);
    set_area(0.0f, 0.0f, 640.0f, 480.0f);
}

/*
================
Item::add

Puts the item into this one and returns it
================
*/
Item *Item::add(Item *item_p)
{
    item_p->set_parent(this);
    return ItemContainer::add(item_p);
}

/*
================
Item::set_area_start
================
*/
void Item::set_area_start(float x, float y)
{
    m_pos.set(x, y, 0.0f);
}

/*
================
Item::set_area_size
================
*/
void Item::set_area_size(float width, float height)
{
    m_area_size.set(width, height, 0.0f);
}

/*
================
Item::deactivate

Hides and disables the item. It loses the focus
================
*/
void Item::deactivate(Item *item_p)
{
    item_p->hide(true);
    item_p->disable(true);
    if (get_focus() == item_p) {
        remove_focus();
    }
}

/*
================
Item::deactivate_all
================
*/
void Item::deactivate_all()
{
    for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
        deactivate(*item_iter);
    }
}

/*
================
Item::activate

Shows and enables the item, which may be NULL, and gives it the focus. Hides and disables all others with exclusive, or
otherwise only the one that had the focus
================
*/
void Item::activate(Item *item_p, bool exclusive)
{
    if (!item_p) {
        return;
    }
    if (exclusive) {
        for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
            Item *other_p = *item_iter;                 // our name

            other_p->hide(true);
            other_p->disable(true);
        }
    } else {
        if (get_focus()) {
            get_focus()->hide(true);
            get_focus()->disable(true);
        }
    }
    item_p->show(true);
    item_p->enable(true);
    set_focus(item_p);
    item_p->activate(NULL, true);
}

/*
================
Item::add_action_listener

alc gets every message of this item. user_data_p is only kept for it. false when the item has one already
================
*/
bool Item::add_action_listener(void (*alc)(Item *, int), void *user_data_p)
{
    if (!m_action_listener_callback) {
        m_action_listener_callback = alc;
        set_user_data(user_data_p);
        return true;
    }
    return false;
}

/*
================
Item::get_root
================
*/
LayoutObject *Item::get_root()
{
    return LayoutObject::get_global_instance();
}

/*
================
Item::send_action_msg

Tells the listener of this item, or else of the nearest one above it that has a listener. Returns whether there was one
================
*/
bool Item::send_action_msg(int msg, bool ignore_ancestors)
{
    if (get_action_listener()) {
        get_action_listener()(this, msg);
        return true;
    } else if (!ignore_ancestors) {
        for (Item *parent_p = m_parent_p; parent_p; parent_p = parent_p->m_parent_p) {
            if (parent_p->get_action_listener()) {
                parent_p->get_action_listener()(this, msg);
                return true;
            }
        }
    }
    return false;
}

/*
================
Item::process

Gives the item and what is in it their places, and moves on what is moving. Returns false when the item is disabled
================
*/
bool Item::process()
{
    bool RL = false;                                        // on_layout_refresh() has to be called
    LayoutMgr *layout_mgr_p = get_layout_manager();

    if (layout_mgr_p && layout_mgr_p->test_and_clear_flag(LAYOUT_CHANGED)) {
        layout_mgr_p->reset_processing();

        for (ItemIter item_iter2 = begin(); item_iter2 != end();) {
            ItemIter item_iter = item_iter2;

            // The layout manager is shown a group of items first, and gives them their places afterwards
            for (; item_iter2 != end(); ++item_iter2) {
                if (!(*item_iter2)->test_flag(ITEM_NO_LAYOUT)) {
                    if (!layout_mgr_p->process(*item_iter2)) {
                        break;
                    }
                }
            }

            while (item_iter != item_iter2) {
                Item *item_p = *item_iter++;                // our name

                if (item_p->test_flag(ITEM_NO_LAYOUT)) {
                    continue;
                }
                if (!item_p->test_flag(ITEM_OWN_PLACE)) {
                    Vec3 pos = layout_mgr_p->get_next_pos();

                    item_p->set_area_start(pos);
                }

                if (layout_mgr_p->test_flag(ITEM_ALIGN_CENTRE)) {
                    item_p->set_align_centre();
                } else if (layout_mgr_p->test_flag(ITEM_ALIGN_RIGHT)) {
                    item_p->set_align_right();
                } else {
                    item_p->set_align_left();
                }
            }
        }

        for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
            if (!(*item_iter)->test_flag(ITEM_NO_LAYOUT)) {
                (*item_iter)->set_flag(ITEM_REALIGN);
            }
        }
        RL = true;
    }

    if (test_and_clear_flag(ITEM_REALIGN) && !test_flag(ITEM_NO_LAYOUT)) {
        for (ItemIter item_iter2 = begin(); item_iter2 != end(); ++item_iter2) {
            if (!(*item_iter2)->test_flag(ITEM_NO_LAYOUT)) {
                (*item_iter2)->set_flag(ITEM_REALIGN);
            }
        }

        Item *item_p = this;                                // our name
        Vec3 pos = item_p->get_pos();

        if (item_p->test_flag(ITEM_ALIGN_MASK)) {
            if (!item_p->test_flag(ITEM_ALIGN_FREELY)) {
                pos.x = get_parent()->get_size().x;
            }
            pos.x -= item_p->get_size().x;
            if (item_p->test_flag(ITEM_ALIGN_CENTRE)) {
                pos.x *= 0.5f;
            }
            item_p->set_area_start(pos);
            RL = true;
        } else if (!item_p->test_flag(ITEM_ALIGN_FREELY)) {
            pos.x = 0.0f;
            item_p->set_area_start(pos);
            RL = true;
        }
    }

    if (RL) {
        on_layout_refresh();
    }

    if (test_flag(ITEM_DISABLED)) {
        return false;
    }

    Item *this_parent = get_parent();
    int old_flags = m_flags;                                // our name
    bool pos_done = true;

    set_not_safe_to_remove_items();

    if (test_flag(ITEM_ANIM_POS)) {
        pos_done = update_animator(m_pos);
        if (pos_done) {
            clear_flag(ITEM_ANIM_POS);
        }
        RL = true;
    }

    bool rot_done = true;

    if (test_flag(ITEM_ANIM_ROT)) {
        rot_done = update_animator(m_rot);
        if (rot_done) {
            clear_flag(ITEM_ANIM_ROT);
        }
        RL = true;
    }

    bool scale_done = true;

    if (test_flag(ITEM_ANIM_SCALE)) {
        if (!test_flag(ITEM_NO_LAYOUT)) {
            Item *item_p = this;                            // our name
            Vec3 pos = item_p->get_pos();

            if (item_p->test_flag(ITEM_ALIGN_MASK)) {
                if (!item_p->test_flag(ITEM_ALIGN_FREELY)) {
                    pos.x = this_parent->get_size().x;
                }
                pos.x -= item_p->get_size().x;
                if (item_p->test_flag(ITEM_ALIGN_CENTRE)) {
                    pos.x *= 0.5f;
                }
                item_p->set_area_start(pos);
            } else if (!item_p->test_flag(ITEM_ALIGN_FREELY)) {
                pos.x = 0.0f;
                item_p->set_area_start(pos);
            }
        }

        scale_done = update_animator(m_scale);
        if (scale_done) {
            clear_flag(ITEM_ANIM_SCALE);
        }
        RL = true;
    }

    if (RL) {
        on_layout_refresh();
    }

    if ((old_flags & ITEM_ANIM_MASK) && pos_done && rot_done && scale_done) {
        send_action_msg(3, false);
    }

    return true;
}

/*
================
Item::post_process

Goes through the items in this one. Those that shall go are removed here, where nobody is in the middle of the list
================
*/
bool Item::post_process()
{
    clear_flag(ITEM_CHANGED);
    set_safe_to_remove_items();
    if (has_children()) {
        for (ItemIter item_iter = begin(); item_iter != end(); ) {
            Item *item_p = *item_iter++;                // our name

            if (item_p->test_flag(ITEM_REMOVE)) {
                remove(item_p);
            } else {
                item_p->process();
            }
        }
    }
    return true;
}

/*
================
Item::display

Draws the picture behind the item and then what is in it. m_g_client_pos is where the item in hand begins. In a viewport that is
smaller than its items they fade out over a band at its upper and lower edge. The colour goes on towards that of the focus, or
back; when the item flashes, it goes to and fro
================
*/
bool Item::display()
{
    if (test_flag(ITEM_HIDDEN | ITEM_REMOVE)) {
        return false;
    }

    Vec3 last_pos = get_pos();
    float alpha_top_modifier;
    float alpha_bottom_modifier;

    m_g_client_pos += last_pos;
    alpha_top_modifier = alpha_bottom_modifier = 1.0f;

    if (m_g_viewport_set && !test_flag(ITEM_NO_VIEWPORT)) {
        float diff = m_g_viewport_start.y - m_g_client_pos.y;

        if (diff > 0.0f) {
            float n = diff / m_g_viewport_outer_shade_band_size;

            if (n > 1.0f) {
                n = 1.0f;
            }

            float diff2 = diff - get_end_size().y;
            float n2 = diff2 / m_g_viewport_outer_shade_band_size;

            if (n2 > 1.0f) {
                n2 = 1.0f;
            }
            if (n2 < 0.0f) {
                n2 = 0.0f;
            }
            alpha_top_modifier = 1.0f - n;
            alpha_bottom_modifier = 1.0f - n2;
        }

        diff = (m_g_client_pos.y + get_end_size().y) - (m_g_viewport_start.y + m_g_viewport_size.y);
        if (diff > 0.0f) {
            float n = diff / m_g_viewport_outer_shade_band_size;

            if (n > 1.0f) {
                n = 1.0f;
            }

            float diff2 = diff - get_end_size().y;
            float n2 = diff2 / m_g_viewport_outer_shade_band_size;

            if (n2 > 1.0f) {
                n2 = 1.0f;
            }
            if (n2 < 0.0f) {
                n2 = 0.0f;
            }
            alpha_top_modifier = 1.0f - n2;
            alpha_bottom_modifier = 1.0f - n;
        }

        if (alpha_top_modifier == 0.0f && alpha_bottom_modifier == 0.0f) {
            m_g_client_pos -= last_pos;
            return false;
        }
    }
    big_font_p->set_vertical_alpha_modifiers(alpha_top_modifier, alpha_bottom_modifier);

    if (!test_flag(ITEM_FLASHES)) {
        bool has_focus = get_parent() && this == get_parent()->get_focus();

        if (has_focus) {
            set_flag(ITEM_LIGHTS_UP);
        } else {
            clear_flag(ITEM_LIGHTS_UP);
        }
    }

    float colour_anim_value = get_colour_anim_value();
    float time_elapsed = app_timer.get_frametime_passed_in_seconds();

    if (test_flag(ITEM_LIGHTS_UP)) {
        if (colour_anim_value < 1.0f) {
            colour_anim_value += get_colour_speed_up() * time_elapsed;
            if (colour_anim_value >= 1.0f) {
                colour_anim_value = 1.0f;
            }
        } else if (test_flag(ITEM_FLASHES)) {
            clear_flag(ITEM_LIGHTS_UP);
        }
    } else {
        if (colour_anim_value > 0.0f) {
            colour_anim_value -= get_colour_speed_down() * time_elapsed;
            if (colour_anim_value <= 0.0f) {
                colour_anim_value = 0.0f;
            }
        } else if (test_flag(ITEM_FLASHES)) {
            set_flag(ITEM_LIGHTS_UP);
        }
    }
    set_colour_anim_value(colour_anim_value);

    Vec3 pos = get_client_pos();

    if (test_flag(ITEM_BEHIND)) {
        pos.z = 2621.4f;
    } else {
        pos.z = 655.35f;
    }
    m_background.display(pos, get_size());

    if (has_children()) {
        bool old_viewport_set;

        set_not_safe_to_remove_items();
        old_viewport_set = m_g_viewport_set;
        if (m_g_set_viewport_for_children) {
            m_g_viewport_set = true;
        }
        for (ItemIter item_iter = begin(); item_iter != end(); ++item_iter) {
            (*item_iter)->display();
        }
        m_g_viewport_set = old_viewport_set;
        set_safe_to_remove_items();
    }

    m_g_client_pos -= last_pos;
    m_g_set_viewport_for_children = false;
    return true;
}

/*
================
Item::get_button_hit

While the screen fades no button counts
================
*/
int Item::get_button_hit(int buttons)
{
    return LayoutObject::screen_is_fading() ? 0 : input_mgr.button_hit(LayoutObject::get_input_handle(), buttons);
}

/*
================
Item::get_button_hit_with_analog
================
*/
int Item::get_button_hit_with_analog(int buttons)
{
    return LayoutObject::screen_is_fading() ? 0 : input_mgr.button_hit_with_anolog(LayoutObject::get_input_handle(), buttons);
}

/*
================
Item::get_repeatable_button_down_with_analog
================
*/
int Item::get_repeatable_button_down_with_analog(int buttons)
{
    return LayoutObject::screen_is_fading() ? 0 : input_mgr.repeatable_button_down_with_analog(LayoutObject::get_input_handle(), buttons);
}

/*
================
Item::update_animator

Returns whether it has arrived
================
*/
bool Item::update_animator(Vec3Animator &vec3_animator)
{
    vec3_animator.update();
    set_flag(ITEM_CHANGED);
    return vec3_animator.at_end();
}

/*
================
Background::display

Without an image it is a plain rectangle, if its colour isn't quite transparent
================
*/
bool Background::display(const Vec3 &pos, const Vec3 &size)
{
    if (m_image_textures_p) {
        m_image_textures_p->render(pos, size, m_colour, NULL);
    } else {
        if (m_colour.get_alpha()) {
            Vec4 v1(pos.x, pos.y, 1.0f, 0.0f);

            render_mgr.add_blend_mode_to_dma_chain_with_tag(BLEND_MODE_ALPHA);
            draw_screen_space_rectangle(v1, size.x, size.y, m_colour.get_red(), m_colour.get_green(),
                    m_colour.get_blue(), true, m_colour.get_alpha());
        }
    }
    return true;
}

/*
================
Background::set_image

NULL takes the image away
================
*/
void Background::set_image(const char *name_p, int columns, int rows)
{
    if (m_image_textures_p) {
        if (name_p && strcasecmp(m_image_textures_p->get_name(), name_p) == 0) {
            return;
        }
        delete m_image_textures_p;
        m_image_textures_p = NULL;
        set_colour(0);
    }
    if (name_p) {
        m_image_textures_p = new ImageTextures(name_p, columns, rows);
        set_colour(0xFFFFFFFF);
    }
}
