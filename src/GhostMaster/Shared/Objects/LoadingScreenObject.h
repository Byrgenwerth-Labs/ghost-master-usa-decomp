// LoadingScreenObject.h -- the picture that is shown while a level loads
#ifndef LOADINGSCREENOBJECT_H
#define LOADINGSCREENOBJECT_H

#include "types.h"
#include "LayoutObject.h"

inline void LoadingScreenObject::remove_loading_screen()
{
    set_loading_screen(NULL);
}

inline LoadingScreenObject *LoadingScreenObject::get_global_instance()
{
    return m_g_loading_screen_p;
}

#endif
