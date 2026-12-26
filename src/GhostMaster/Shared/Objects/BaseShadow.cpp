// BaseShadow.cpp -- the shadow of a body, what all platforms share of it

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
BaseShadow::create
================
*/
void BaseShadow::create(BaseBody *parent_p, shadow_type_e type)
{
    m_type = type;
    m_parent_body_p = parent_p;
}
