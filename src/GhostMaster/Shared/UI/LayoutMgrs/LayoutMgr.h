// LayoutMgr.h -- gives the items of a menu their places, one behind the other
#ifndef LAYOUTMGR_H
#define LAYOUTMGR_H

#include "types.h"
#include "names.h"
#include "Vector.h"

inline const Vec3 &LayoutMgr::get_pos() const
{
    return m_pos;
}

inline const Vec3 &LayoutMgr::get_dir() const
{
    return m_dir;
}

inline void LayoutMgr::set_flag(int flags)
{
    m_flags |= flags;
}

inline void LayoutMgr::clear_flag(int flags)
{
    m_flags &= ~flags;
}

inline void LayoutMgr::toggle_flag(int flags)
{
    m_flags ^= flags;
}

inline int LayoutMgr::get_flags() const
{
    return m_flags;
}

inline bool LayoutMgr::test_flag(int flags) const
{
    return (m_flags & flags) != 0;
}

inline bool LayoutMgr::test_and_clear_flag(int flags)
{
    bool was_set = test_flag(flags);

    clear_flag(flags);
    return was_set;
}

inline void LayoutMgr::set_pos(const Vec3 &pos)
{
    m_pos = pos;
}

inline void LayoutMgr::set_pos(float x, float y, float z)
{
    m_pos.set(x, y, z);
}

// The lowest two bits of the flags, as with Item: 0 left, 1 right, 2 centre
inline void LayoutMgr::set_alignment(int alignment)
{
    m_flags = (m_flags & ~ITEM_ALIGN_MASK) | alignment;
}

inline void LayoutMgr::set_align_centre()
{
    set_alignment(ITEM_ALIGN_CENTRE);
}

inline void LayoutMgr::set_align_left()
{
    set_alignment(0);
}

inline void LayoutMgr::set_align_right()
{
    set_alignment(ITEM_ALIGN_RIGHT);
}

inline void LayoutMgr::reset_processing()
{
    m_count = 0;
    m_num = 0;
}

// Counts the item
inline bool LayoutMgr::process(Item *item_p)
{
    m_count++;
    return true;
}

#endif
