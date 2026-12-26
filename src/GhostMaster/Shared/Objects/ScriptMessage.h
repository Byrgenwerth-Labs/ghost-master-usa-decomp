// ScriptMessage.h -- what the scripts of a level get and send
#ifndef SCRIPTMESSAGE_H
#define SCRIPTMESSAGE_H

#include "types.h"

inline Vec4 ScriptMessage::get_vector()
{
    return m_hacked_vector;
}

#endif
