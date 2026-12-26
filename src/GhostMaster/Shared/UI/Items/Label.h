// Label.h -- a line of text in a menu
#ifndef LABEL_H
#define LABEL_H

#include "types.h"
#include "Item.h"
#include "ItemText.h"

inline char *Label::get_text() const
{
    return m_text.get();
}

inline Item *Label::add(Item *item_p)
{
    return Item::add(item_p);
}

#endif
