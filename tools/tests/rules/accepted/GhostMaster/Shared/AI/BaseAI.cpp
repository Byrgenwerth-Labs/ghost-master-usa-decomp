// BaseAI.cpp -- example for tools/rules.c: a test with nothing under it that the original shows and accepted.csv lists. Nothing may be reported about it
#include "library.h"
#include "functions.h"
#include "globals.h"
#include "Vector.h"

/*
================
ai_probe

Not a function of the game: it makes the compiler write the ones of Vector.h.
================
*/
static float ai_probe(Vec4 &v, Vec4 &w)    //! R7
{
    return v.set_length(1.0f, w) + v.set_length(1.0f);
}

/*
================
ai_probe_caller
================
*/
float ai_probe_caller(Vec4 &v, Vec4 &w)    //! R7
{
    return ai_probe(v, w);
}
