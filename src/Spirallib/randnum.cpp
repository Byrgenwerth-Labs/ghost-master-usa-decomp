// randnum.cpp -- random numbers

#include "library.h"
#include "functions.h"
#include "globals.h"

/*
================
set_var_param_plusminus

A value that lies at most var away from mean.
================
*/
float set_var_param_plusminus(float mean, float var)
{
    return mean + var * (((float) rand() * 2.0f - RAND_MAX) / RAND_MAX);
}

/*
================
get_random_number

A whole number from a to b.
================
*/
slong get_random_number(slong a, slong b)
{
    float norm_rand = (float) rand() / RAND_MAX;

    return a + (slong) (norm_rand * (b - a));
}

/*
================
get_frandom_number
================
*/
float get_frandom_number(float a, float b)
{
    float norm_rand = (float) rand() / RAND_MAX;

    return a + norm_rand * (b - a);
}

/*
================
get_random_number

A whole number from 0 to b.
================
*/
float get_random_number(float b)
{
    return get_random_number(0, (slong) b);
}

/*
================
get_frandom_number
================
*/
float get_frandom_number(float b)
{
    return get_frandom_number(0.0f, b);
}

/*
================
get_random_bool
================
*/
lbool get_random_bool()
{
    return rand() & 1;
}

/*
================
get_weighted_index

An index below num_index. The weights aren't used: each index is as likely as any other.
================
*/
slong get_weighted_index(slong num_index, slong *weight_array)
{
    return rand() % num_index;
}
