// CheatMgr.h -- the cheats, which are entered as a row of buttons.
#ifndef CHEATMGR_H
#define CHEATMGR_H

#include "types.h"
#include "../UI/Items/Item.h"
#include "ItemText.h"

inline Cheat::Cheat(const RawText &desc, const char *button_seq_p) :
        m_flags(0), m_desc(desc), m_button_seq_p((char *) button_seq_p), m_enabled_p(NULL), m_cheat_callback(NULL)
{
    m_value_p = NULL;
}

inline void Cheat::set_enabled_ptr(bool *enabled_p)
{
    m_enabled_p = enabled_p;
}

inline bool Cheat::add_listener(cheat_callback cheat_fn)
{
    m_cheat_callback = cheat_fn;
    return true;
}

inline void CheatMgr::clear_layout_object()
{
    set_layout_object(NULL);
}

inline void CheatMgr::clear_menu_group()
{
    set_menu_group(NULL);
}

inline bool CheatMgr::is_entering_cheat() const
{
    return m_entering_cheat;
}

#endif
