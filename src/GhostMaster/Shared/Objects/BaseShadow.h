// BaseShadow.h -- what a shadow knows about its body
#ifndef BASESHADOW_H
#define BASESHADOW_H

#include "types.h"

inline BaseBody *BaseShadow::get_parent_body_p()
{
    return m_parent_body_p;
}

#endif
