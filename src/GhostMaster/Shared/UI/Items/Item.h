// Item.h -- what everything in a menu has: place, size, colours, and what stands in it
#ifndef ITEM_H
#define ITEM_H

#include "types.h"
#include "names.h"
#include "List.h"
#include "Animator.h"
#include "ItemColour.h"

inline Background::Background()
{
    m_image_textures_p = NULL;
    set_colour(0);
}

inline void Background::set_colour(ulong argb)
{
    m_colour.set_argb(argb);
}

inline void Background::set_colour(const ItemColour &colour)
{
    m_colour = colour;
}

inline void Background::set_alpha(unsigned char alpha)
{
    m_colour.set_alpha(alpha);
}

inline void Item::set_background_image(const char *image_name_p, int columns, int rows)
{
    m_background.set_image(image_name_p, columns, rows);
}

// ---------------------------------------------------------------- ItemIter: goes through the items of a container

inline ItemIter::ItemIter()
{
}

inline ItemIter::ItemIter(List<Item *>::Element *elem_p)
{
    m_curr_elem_p = elem_p;
}

inline ItemIter::ItemIter(const ItemIter &iter)
{
    m_curr_elem_p = iter.m_curr_elem_p;
}

inline Item *ItemIter::get_item() const
{
    return m_curr_elem_p->Item;
}

inline List<Item *>::Element *ItemIter::get_element() const
{
    return m_curr_elem_p;
}

inline void ItemIter::goto_next()
{
    m_curr_elem_p = m_curr_elem_p->Next;
}

inline void ItemIter::goto_prev()
{
    m_curr_elem_p = m_curr_elem_p->Prev;
}

inline void ItemIter::operator=(List<Item *>::Element *elem_p)
{
    m_curr_elem_p = elem_p;
}

inline Item *ItemIter::operator*() const
{
    return get_item();
}

inline ItemIter &ItemIter::operator++()
{
    goto_next();
    return *this;
}

inline ItemIter ItemIter::operator++(int)
{
    ItemIter old_iter(*this);

    goto_next();
    return old_iter;
}

inline ItemIter &ItemIter::operator--()
{
    goto_prev();
    return *this;
}

inline ItemIter ItemIter::operator--(int)
{
    ItemIter old_iter(*this);

    goto_prev();
    return old_iter;
}

inline bool ItemIter::operator==(List<Item *>::Element *elem_p) const
{
    return m_curr_elem_p == elem_p;
}

inline bool ItemIter::operator==(const ItemIter &iter) const
{
    return m_curr_elem_p == iter.m_curr_elem_p;
}

inline bool ItemIter::operator!=(List<Item *>::Element *elem_p) const
{
    return m_curr_elem_p != elem_p;
}

inline bool ItemIter::operator!=(const ItemIter &iter) const
{
    return m_curr_elem_p != iter.m_curr_elem_p;
}

// ----------------------------------------------------------------

inline void ItemContainer::push(Item *item_p)
{
    m_items.AddToTail(item_p);
}

inline void ItemContainer::remove(Item *item_p)
{
    remove(get(item_p), true);
}

inline void ItemContainer::remove(int id)
{
    remove(get(id), true);
}

inline void ItemContainer::remove_head()
{
    remove(get_head(), true);
}

inline void ItemContainer::remove_tail()
{
    remove(get_tail(), true);
}

inline void ItemContainer::pop()
{
    remove(get_tail(), false);
}

inline List<Item *>::Element *ItemContainer::begin() const
{
    return m_items.Head();
}

inline List<Item *>::Element *ItemContainer::end() const
{
    return m_items.Tail()->Next;
}

inline List<Item *>::Element *ItemContainer::get_head() const
{
    return begin();
}

inline List<Item *>::Element *ItemContainer::get_tail() const
{
    return m_items.Tail();
}

inline bool ItemContainer::is_empty() const
{
    return m_items.IsEmpty();
}

inline void ItemContainer::set_safe_to_remove_items()
{
    m_is_safe_to_remove_items = true;
}

inline void ItemContainer::set_not_safe_to_remove_items()
{
    m_is_safe_to_remove_items = false;
}

inline LayoutMgr *ItemContainer::get_layout_manager() const
{
    return m_layout_mgr_p;
}

inline void ItemContainer::set_layout_manager(LayoutMgr *layout_mgr_p)
{
    delete m_layout_mgr_p;
    m_layout_mgr_p = layout_mgr_p;
}

inline void ItemContainer::remove_layout_manager()
{
    set_layout_manager(NULL);
}

inline void ItemContainer::on_layout_refresh()
{
}

inline Item *ItemContainer::get_focus() const
{
    return m_focus_item_p;
}

inline void ItemContainer::remove_focus()
{
    set_focus((Item *) NULL);
}

inline bool ItemContainer::on_focus_change(Item *item_p)
{
    return true;
}

inline void *ItemContainer::operator new(size_t size)
{
    return dbg_malloc(0, size, 163, __FILE__, "ItemContainer");
}

inline void ItemContainer::operator delete(void *mem_p)
{
    dbg_free(mem_p);
}

inline void Item::set_id(int id)
{
    m_id = id;
}

inline int Item::get_id() const
{
    return m_id;
}

inline void Item::set_pos(float x, float y, float z)
{
    set_start_pos(x, y, z);
    set_end_pos(x, y, z, 0.0f);
}

inline void Item::set_pos(const Vec3 &pos)
{
    set_pos(pos.x, pos.y, pos.z);
}

inline void Item::set_pos(const Vec3 &start_pos, const Vec3 &end_pos, float time)
{
    set_start_pos(start_pos.x, start_pos.y, start_pos.z);
    set_end_pos(end_pos.x, end_pos.y, end_pos.z, time);
}

inline void Item::set_start_pos(float x, float y, float z)
{
    m_pos.set(x, y, z);
    set_flag(ITEM_CHANGED);
}

inline void Item::set_end_pos(float x, float y, float z, float time)
{
    m_pos.set_end(x, y, z, time);
    if (time != 0.0f) {
        set_flag(ITEM_ANIM_POS);
    }
}

inline void Item::set_end_pos(const Vec3 &pos, float time)
{
    set_end_pos(pos.x, pos.y, pos.z, time);
}

inline Vec3 Item::get_pos() const
{
    return m_pos.get();
}

inline Vec3 Item::get_end_pos() const
{
    return m_pos.get_end();
}

inline void Item::set_rot(float x, float y, float z)
{
    set_start_rot(x, y, z);
    set_end_rot(x, y, z, 0.0f);
}

inline void Item::set_rot(const Vec3 &rot)
{
    set_rot(rot.x, rot.y, rot.z);
}

inline void Item::set_rot(const Vec3 &start_rot, const Vec3 &end_rot, float time)
{
    set_start_rot(start_rot.x, start_rot.y, start_rot.z);
    set_end_rot(end_rot.x, end_rot.y, end_rot.z, time);
}

inline void Item::set_start_rot(float x, float y, float z)
{
    m_rot.set(x, y, z);
    set_flag(ITEM_CHANGED);
}

inline void Item::set_end_rot(float x, float y, float z, float time)
{
    m_rot.set_end(x, y, z, time);
    if (time != 0.0f) {
        set_flag(ITEM_ANIM_ROT);
    }
}

// BUG: calls itself without end. rot.x, rot.y, rot.z were meant. Nobody calls it
inline void Item::set_end_rot(const Vec3 &rot, float time)
{
    set_end_rot(rot, time);
}

inline Vec3 Item::get_rot() const
{
    return m_rot.get();
}

inline Vec3 Item::get_end_rot() const
{
    return m_rot.get_end();
}

inline void Item::set_rot_wobble(bool wobble)
{
    m_rot.set_wobble(wobble);
}

inline void Item::set_scale(float x, float y, float z)
{
    set_start_scale(x, y, z);
    set_end_scale(x, y, z, 0.0f);
}

inline void Item::set_scale(float scale)
{
    set_scale(scale, scale, scale);
}

inline void Item::set_scale(const Vec3 &start_scale, const Vec3 &end_scale, float time)
{
    set_start_scale(start_scale.x, start_scale.y, start_scale.z);
    set_end_scale(end_scale.x, end_scale.y, end_scale.z, time);
}

inline void Item::set_start_scale(float x, float y, float z)
{
    m_scale.set(x, y, z);
    set_flag(ITEM_CHANGED);
}

inline void Item::set_end_scale(float x, float y, float z, float time)
{
    m_scale.set_end(x, y, z, time);
    if (time != 0.0f) {
        set_flag(ITEM_ANIM_SCALE);
    }
}

inline void Item::set_end_scale(float scale, float time)
{
    set_end_scale(scale, scale, scale, time);
}

inline Vec3 Item::get_scale() const
{
    return m_scale.get();
}

inline Vec3 Item::get_end_scale() const
{
    return m_scale.get_end();
}

inline void Item::set_alignment(int alignment)
{
    m_flags = (m_flags & ~ITEM_ALIGN_MASK) | ITEM_REALIGN | alignment;
}

inline void Item::set_align_centre()
{
    set_alignment(ITEM_ALIGN_CENTRE);
}

inline void Item::set_align_left()
{
    set_alignment(0);
}

inline void Item::set_align_right()
{
    set_alignment(ITEM_ALIGN_RIGHT);
}

inline void Item::set_align_freely()
{
    m_flags |= ITEM_REALIGN | ITEM_ALIGN_FREELY;
}

inline void Item::set_flag(int flags)
{
    m_flags |= flags;
}

inline void Item::clear_flag(int flags)
{
    m_flags &= ~flags;
}

inline void Item::toggle_flag(int flags)
{
    m_flags ^= flags;
}

inline bool Item::test_flag(int flags) const
{
    return (m_flags & flags) != 0;
}

inline bool Item::test_and_clear_flag(int flags)
{
    bool was_set = test_flag(flags);

    clear_flag(flags);
    return was_set;
}

inline void Item::reset_flags()
{
    m_flags = 0;
}

inline int Item::get_flags() const
{
    return m_flags;
}

inline void Item::set_area(float x, float y, float w, float h)
{
    set_area_size(w, h);
    set_area_start(x, y);
}

inline void Item::set_area(const Vec3 &start, const Vec3 &size)
{
    set_area(start.x, start.y, size.x, size.y);
}

inline void Item::set_area_start(const Vec3 &start)
{
    set_area_start(start.x, start.y);
}

inline void Item::set_area_end(float x, float y)
{
    m_area_size.set(x - m_pos.get().x, y - m_pos.get().y, 0.0f);
}

inline void Item::set_area_end(const Vec3 &end)
{
    set_area_size(end.x, end.y);
}

inline void Item::set_area_size(const Vec3 &size)
{
    set_area_size(size.x, size.y);
}

inline Vec3 Item::get_area_start() const
{
    return m_pos.get();
}

inline Vec3 Item::get_area_end() const
{
    return m_pos.get() + m_area_size;
}

inline Vec3 Item::get_area_size() const
{
    return m_area_size;
}

inline Vec3 Item::get_size() const
{
    return m_area_size * m_scale.get();
}

inline Vec3 Item::get_end_size() const
{
    return m_area_size * m_scale.get_end();
}

inline void Item::set_colour(ulong colour)
{
    m_colour = colour;
}

inline void Item::set_focus_colour(ulong colour)
{
    m_focus_colour = colour;
}

inline void Item::set_colour_anim(float speed_up, float speed_down)
{
    m_colour_speed_up = speed_up;
    m_colour_speed_down = speed_down;
}

inline void Item::set_colour_anim_value(float value)
{
    m_colour_anim_value = value;
}

inline void Item::set_flash(bool flag)
{
    m_flags = (m_flags & ~ITEM_FLASHES) | (flag ? ITEM_FLASHES : 0);
}

inline ItemColour Item::get_colour() const
{
    return m_colour.lerp(m_focus_colour, m_colour_anim_value);
}

inline ItemColour Item::get_focus_colour() const
{
    return m_focus_colour;
}

inline float Item::get_colour_anim_value() const
{
    return m_colour_anim_value;
}

inline float Item::get_colour_speed_up() const
{
    return m_colour_speed_up;
}

inline float Item::get_colour_speed_down() const
{
    return m_colour_speed_down;
}

inline void Item::show(bool flag)
{
    m_flags = (m_flags & ~ITEM_HIDDEN) | (flag ? 0 : ITEM_HIDDEN);
}

inline void Item::hide(bool flag)
{
    show(!flag);
}

inline void Item::enable(bool flag)
{
    m_flags = (m_flags & ~ITEM_DISABLED) | (flag ? 0 : ITEM_DISABLED);
}

inline void Item::disable(bool flag)
{
    enable(!flag);
}

inline void Item::deactivate()
{
    deactivate(this);
}

inline bool Item::is_visible() const
{
    return !(m_flags >> 3 & 1);
}

inline bool Item::is_enabled() const
{
    return !(m_flags >> 4 & 1);
}

inline void Item::set_background_colour(const ItemColour &colour)
{
    m_background.set_colour(colour);
}

inline void Item::set_background_alpha(ubyte alpha)
{
    m_background.set_alpha(alpha);
}

inline void Item::remove_background_image()
{
    m_background.set_image(NULL, 0, 0);
}

inline bool Item::has_children() const
{
    return !is_empty();
}

inline Item *Item::get_child(int id) const
{
    return get(id)->Item;
}

inline void Item::remove_action_listener()
{
    m_action_listener_callback = NULL;
}

inline void (*Item::get_action_listener() const)(Item *, int)
{
    return m_action_listener_callback;
}

inline void Item::set_user_data(void *user_data_p)
{
    m_user_data_p = user_data_p;
}

inline void Item::set_user_data(int user_data)
{
    m_user_data_p = (void *) user_data;
}

inline void *Item::get_user_data() const
{
    return m_user_data_p;
}

inline void Item::set_parent(Item *parent_p)
{
    m_parent_p = parent_p;
}

inline Item *Item::get_parent() const
{
    return m_parent_p;
}

inline void Item::set_ignore_input(bool ignore)
{
    m_g_ignore_input = ignore;
}

inline bool Item::get_ignore_input()
{
    return m_g_ignore_input;
}

inline Vec3 &Item::get_client_pos()
{
    return m_g_client_pos;
}

inline void Item::set_client_pos(const Vec3 &pos)
{
    m_g_client_pos = pos;
}

inline void Item::set_viewport_for_children(const Vec3 &start, const Vec3 &size)
{
    m_g_set_viewport_for_children = true;
    m_g_viewport_start = start;
    m_g_viewport_size = size;
}

inline void Item::set_viewport_outer_shade_band_size(float size)
{
    m_g_viewport_outer_shade_band_size = size;
}

#endif
