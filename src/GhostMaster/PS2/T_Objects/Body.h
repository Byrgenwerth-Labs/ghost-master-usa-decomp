// Body.h -- a body made of limbs, as the PlayStation 2 draws it
#ifndef BODY_H
#define BODY_H

#include "types.h"
#include "BaseBody.h"

// Whether render() draws the body at all
inline lbool Body::get_render_on_off()
{
    return m_render_on_off;
}

#endif
