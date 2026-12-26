// MemCard.h -- the memory card.
#ifndef MEMCARD_H
#define MEMCARD_H

#include "types.h"

inline int MemoryCard::get_slot()
{
    return m_slot;
}

inline int MemoryCard::get_port()
{
    return m_port;
}

inline int MemoryCard::formatted()
{
    return card_info[m_port].formatted;
}

#endif
