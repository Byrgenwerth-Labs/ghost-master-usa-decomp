// MemCardInterface.h -- the questions and messages about the memory card.
#ifndef MEMCARDINTERFACE_H
#define MEMCARDINTERFACE_H

#include "types.h"

inline MCInterface::MCInterface()
{
    m_current_slot = -1;
    m_save_name[0] = '\0';
}

#endif
