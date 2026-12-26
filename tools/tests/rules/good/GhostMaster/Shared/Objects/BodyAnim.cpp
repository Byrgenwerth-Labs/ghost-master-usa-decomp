// BodyAnim.cpp -- example for tools/rules.c: an inline function with a name of ours, which no record has. Nothing may be reported about it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
float_mod

What is left of a when b has been taken away from it as often as it goes
================
*/
static inline float float_mod(float a, float b)           // our name
{
    int quotient = (int) (a / b);

    return a - b * quotient;
}
