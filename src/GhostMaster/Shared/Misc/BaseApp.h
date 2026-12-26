// BaseApp.h -- the program as a whole, the part that is the same on every machine
#ifndef BASEAPP_H
#define BASEAPP_H

#include "types.h"

inline bool BaseApp::get_show_frontend()
{
    return m_show_frontend;
}

inline bool BaseApp::get_load_game_data()
{
    return m_load_game_data;
}

#endif
