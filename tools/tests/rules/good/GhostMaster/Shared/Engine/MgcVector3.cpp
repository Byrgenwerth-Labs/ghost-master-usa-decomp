// MgcVector3.cpp -- example for tools/rules.c: a conversion. Nothing may be reported about it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
MgcVector3::operator MgcReal *
================
*/
MgcVector3::operator MgcReal *()
{
    return &x;
}
